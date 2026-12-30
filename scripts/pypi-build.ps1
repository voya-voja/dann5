# Builds the dann5 source distribution and wheel into pypi_package\dist.
#
#       .\scripts\pypi-build.ps1 [-NoStage]
#
# The modules this build produced are staged into pypi_package\dann5 first
# (stage-modules.ps1), so the wheel holds the code you just built and not
# whatever was left there. -NoStage packages what is already there, which
# is what CI does when it has staged them itself.
#
# The wheel is tagged for the Python that builds it, e.g.
# cp312-cp312-win_amd64: see BinaryDistribution in setup.py.
#
# dist\ is EMPTIED first. It is in .gitignore, so it survives branch
# switches, and an old wheel left in it would be installed or uploaded
# along with the new one: 'twine upload dist/*' uploads every file there.
param([switch]$NoStage)

$ErrorActionPreference = "Stop"
. (Join-Path (Split-Path -Parent $PSCommandPath) "_dann5env.ps1")
Assert-Dann5Env

if (-not $NoStage) { & (Join-Path $DANN5_SCRIPTS "stage-modules.ps1") }

Set-Location (Join-Path $DANN5_ROOT "pypi_package")
$setup   = Get-Content setup.py -Raw
$version = [regex]::Match($setup, "version\s*=\s*[`"']([^`"']+)").Groups[1].Value
Write-Host "Building dann5 $version"

if ((Test-Path dist) -and (Get-ChildItem dist | Measure-Object).Count -gt 0) {
    Write-Host "Emptying $(Get-Location)\dist:"
    Get-ChildItem dist | ForEach-Object { Write-Host "    $($_.Name)" }
    Remove-Item -Recurse -Force dist
}
Remove-Item -Recurse -Force build, *.egg-info -ErrorAction SilentlyContinue

& $DANN5_PYTHON -m build --sdist
& $DANN5_PYTHON -m build --wheel
& (Join-Path $DANN5_VENV "Scripts\twine.exe") check (Join-Path "dist" "*")

Write-Host ""
Write-Host "Built into $(Get-Location)\dist:"
Get-ChildItem dist | ForEach-Object { Write-Host "    $($_.Name)" }
Write-Host ""
Write-Host "Next:  $DANN5_SCRIPTS\pypi-install-local.ps1   (install it here)"
Write-Host "   or:  $DANN5_SCRIPTS\pypi-deploy.ps1 $version  (upload it to PyPI)"
