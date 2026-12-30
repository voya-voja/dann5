# Creates the dann5 environment and installs what the library, the tests
# and the notebooks need (scripts\requirements.txt). dann5 itself is built
# from this repository afterwards, by pypi-install-local.ps1.
#
#       .\scripts\venv-create.ps1 [-Python py -3.12]
#
# dann5 4.0 supports Python 3.11 to 3.13. Set $env:DANN5_VENV to put the
# environment somewhere other than ~\Envs\dann5.
param([string]$Python = "py -3")

$ErrorActionPreference = "Stop"
. (Join-Path (Split-Path -Parent $PSCommandPath) "_dann5env.ps1")

$pyParts = $Python -split '\s+'
$pyExe   = $pyParts[0]
$pyArgs  = @($pyParts[1..($pyParts.Length - 1)])

& $pyExe @pyArgs -c @"
import sys
if sys.version_info < (3, 11) or sys.version_info >= (3, 14):
    sys.exit('dann5 4.0 supports Python 3.11 to 3.13, this is %d.%d'
             % sys.version_info[:2])
"@
if ($LASTEXITCODE -ne 0) { exit 1 }

if (Test-Path $DANN5_VENV) {
    Write-Host "An environment already exists at $DANN5_VENV."
    $again = Read-Host "Delete it and start again (y/n)? [n]"
    if ($again -ne "y") { Write-Host "Keeping it."; exit 0 }
    Remove-Item -Recurse -Force $DANN5_VENV
}

Write-Host "Creating $DANN5_VENV ..."
New-Item -ItemType Directory -Force -Path (Split-Path -Parent $DANN5_VENV) | Out-Null
& $pyExe @pyArgs -m venv $DANN5_VENV

& $DANN5_PYTHON -m pip install --upgrade pip
& $DANN5_PYTHON -m pip install -r (Join-Path $DANN5_SCRIPTS "requirements.txt")
& $DANN5_PYTHON -m ipykernel install --user --name dann5 --display-name "dann5"

Write-Host ""
Write-Host "Done. Next:"
Write-Host "    . $DANN5_SCRIPTS\activate.ps1"
Write-Host "    $DANN5_SCRIPTS\pypi-install-local.ps1     # build and install dann5"
Write-Host "    $DANN5_SCRIPTS\jupyter.ps1                # open the notebooks"
