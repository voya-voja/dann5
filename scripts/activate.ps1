# Activates the dann5 environment in this PowerShell session.
#
#       . .\scripts\activate.ps1
#
# Dot-source it (note the leading dot and space). Run without the dot, the
# PATH change still takes, but 'deactivate' is not defined afterwards.
#
# Set $env:DANN5_VENV to use an environment somewhere other than
# ~\Envs\dann5. If PowerShell refuses to run the script, allow signed and
# local scripts once, for your account only:
#       Set-ExecutionPolicy -Scope CurrentUser RemoteSigned

. (Join-Path (Split-Path -Parent $PSCommandPath) "_dann5env.ps1")
Assert-Dann5Env

. $DANN5_ACTIVATE
Write-Host "dann5 environment active: $DANN5_VENV"
& python -c "import dann5" 2>$null
if ($LASTEXITCODE -ne 0) {
    Write-Host "    (dann5 is not installed yet: run scripts\pypi-install-local.ps1)"
}
