# Uploads one version of dann5 to PyPI.
#
#       .\scripts\pypi-deploy.ps1 4.0.0
#
# The version has to be named, and only that version's files are uploaded:
# 'twine upload dist/*' would send up every file in dist, old ones too.
#
# The PyPI token is NOT in this repository and never should be. twine reads
# it from %USERPROFILE%\.pypirc or from $env:TWINE_USERNAME = "__token__"
# and $env:TWINE_PASSWORD.
param([Parameter(Mandatory = $true)][string]$Version)

$ErrorActionPreference = "Stop"
. (Join-Path (Split-Path -Parent $PSCommandPath) "_dann5env.ps1")
Assert-Dann5Env

Set-Location (Join-Path $DANN5_ROOT "pypi_package")
$files = @()
$sdist = "dist\dann5-$Version.tar.gz"
if (-not (Test-Path $sdist)) { Write-Error "missing: $(Get-Location)\$sdist -- run pypi-build.ps1"; exit 1 }
$files += $sdist
$wheels = Get-ChildItem "dist\dann5-$Version-*.whl" -ErrorAction SilentlyContinue
if (-not $wheels) { Write-Error "no wheel for $Version in $(Get-Location)\dist -- run pypi-build.ps1"; exit 1 }
$files += $wheels.FullName

$twine = Join-Path $DANN5_VENV "Scripts\twine.exe"
& $twine check @files
Write-Host ""
Write-Host "About to upload dann5 $Version to PyPI:"
$files | ForEach-Object { Write-Host "    $_" }
Write-Host "A version on PyPI cannot be replaced or re-used, only yanked."
$deploy = Read-Host "Upload (y/n)? [n]"
if ($deploy -ne "y") { Write-Host "Not uploaded."; exit 0 }

& $twine upload @files
