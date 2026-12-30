# Where the dann5 environment lives, and where this repository is.
# Dot-sourced by every other PowerShell script in this folder.
#
# $env:DANN5_VENV overrides the location, e.g.
#       $env:DANN5_VENV = "D:\Envs\dann5"

$DANN5_SCRIPTS = Split-Path -Parent $PSCommandPath
$DANN5_ROOT    = Split-Path -Parent $DANN5_SCRIPTS

if (-not $env:DANN5_VENV -or $env:DANN5_VENV -eq "") {
    $env:DANN5_VENV = Join-Path $HOME "Envs\dann5"
}
$DANN5_VENV     = $env:DANN5_VENV
$DANN5_ACTIVATE = Join-Path $DANN5_VENV "Scripts\Activate.ps1"
$DANN5_PYTHON   = Join-Path $DANN5_VENV "Scripts\python.exe"

function Assert-Dann5Env {
    if (-not (Test-Path $DANN5_ACTIVATE)) {
        Write-Error "There is no dann5 environment at $DANN5_VENV.`nCreate it with:  $DANN5_SCRIPTS\venv-create.ps1"
        exit 1
    }
}
