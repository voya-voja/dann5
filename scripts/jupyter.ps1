# Opens the dann5 notebooks in JupyterLab.
#
#       .\scripts\jupyter.ps1 [notebook]
#
# It starts in the repository's notebooks folder and stays in the
# foreground: Ctrl-C stops the server.
$ErrorActionPreference = "Stop"
. (Join-Path (Split-Path -Parent $PSCommandPath) "_dann5env.ps1")
Assert-Dann5Env

Set-Location (Join-Path $DANN5_ROOT "notebooks")
Write-Host "JupyterLab in $(Get-Location) -- Ctrl-C to stop"
& (Join-Path $DANN5_VENV "Scripts\jupyter.exe") lab @args
