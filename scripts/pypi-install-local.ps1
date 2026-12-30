# Builds dann5 from this repository and installs it into the dann5
# environment, so that the environment holds the code you are working on.
#
#       .\scripts\pypi-install-local.ps1 [-NoBuild]
param([switch]$NoBuild)

$ErrorActionPreference = "Stop"
. (Join-Path (Split-Path -Parent $PSCommandPath) "_dann5env.ps1")
Assert-Dann5Env

if (-not $NoBuild) { & (Join-Path $DANN5_SCRIPTS "pypi-build.ps1") }

Set-Location (Join-Path $DANN5_ROOT "pypi_package")
$wheel = Get-ChildItem dist\dann5-*.whl -ErrorAction SilentlyContinue | Select-Object -First 1
if (-not $wheel) { Write-Error "No wheel in $(Get-Location)\dist. Run pypi-build.ps1."; exit 1 }

& $DANN5_PYTHON -m pip install --force-reinstall $wheel.FullName
Write-Host ""
& $DANN5_PYTHON -c "import dann5, dann5.d5, dann5.d5o, dann5.d5q; print('dann5', dann5.__file__); print('d5, d5o and d5q all import')"
