@echo off
REM Activates the dann5 environment in this cmd session.
REM
REM     scripts\activate.bat
REM
REM For PowerShell use scripts\activate.ps1 instead: a .bat cannot
REM activate a PowerShell session. Set DANN5_VENV to use an environment
REM somewhere other than %USERPROFILE%\Envs\dann5.

if "%DANN5_VENV%"=="" set "DANN5_VENV=%USERPROFILE%\Envs\dann5"

if not exist "%DANN5_VENV%\Scripts\activate.bat" (
    echo There is no dann5 environment at %DANN5_VENV%.
    echo Create it with:  powershell -File "%~dp0venv-create.ps1"
    exit /b 1
)

call "%DANN5_VENV%\Scripts\activate.bat"
echo dann5 environment active: %DANN5_VENV%
python -c "import dann5" 2>nul
if errorlevel 1 echo     (dann5 is not installed yet: run scripts\pypi-install-local.ps1)
