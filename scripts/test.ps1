# Runs the dann5 tests.
#
#       .\scripts\test.ps1 [-What cpp|py|all] [-Suites qwhole,paging]
#
#   cpp   the C++ unit tests (ctest, one test per suite), built in build\
#   py    the Python unit tests, which exercise the d5, d5o and d5q modules
#   all   both (the default)
param([ValidateSet("cpp", "py", "all")][string]$What = "all",
      [string[]]$Suites = @())

. (Join-Path (Split-Path -Parent $PSCommandPath) "_dann5env.ps1")
$status = 0

function Invoke-Cpp {
    $build = Join-Path $DANN5_ROOT "build"
    if (-not (Test-Path $build)) {
        Write-Error "No build folder. Configure it first:`n    cmake -S `"$DANN5_ROOT`" -B `"$build`""
        return 1
    }
    & cmake --build $build --config Release
    if ($LASTEXITCODE -ne 0) { return $LASTEXITCODE }
    if ($Suites.Count -gt 0) {
        Push-Location (Join-Path $DANN5_ROOT "d5_ta")
        & (Join-Path $build "d5_ta\Release\d5_ut.exe") @Suites
        $rc = $LASTEXITCODE; Pop-Location; return $rc
    }
    & ctest --test-dir $build -C Release --output-on-failure
    return $LASTEXITCODE
}

function Invoke-Py {
    if (-not (Test-Path $DANN5_ACTIVATE)) {
        Write-Error "There is no dann5 environment at $DANN5_VENV.`nCreate it with:  $DANN5_SCRIPTS\venv-create.ps1"
        return 1
    }
    & $DANN5_PYTHON -c "import dann5.d5, dann5.d5o, dann5.d5q"
    if ($LASTEXITCODE -ne 0) {
        Write-Error "The dann5 modules do not import.`nBuild and install them:  $DANN5_SCRIPTS\pypi-install-local.ps1"
        return 1
    }
    $tests = Join-Path $DANN5_ROOT "d5_ta\d5_py"
    if (-not (Test-Path $tests)) { Write-Host "No Python tests in $tests yet."; return 0 }
    Push-Location $tests
    & $DANN5_PYTHON -m pytest -q
    $rc = $LASTEXITCODE; Pop-Location; return $rc
}

switch ($What) {
    "cpp" { $status = Invoke-Cpp }
    "py"  { $status = Invoke-Py }
    "all" { $status = Invoke-Cpp; Write-Host ""; $rc = Invoke-Py
            if ($status -eq 0) { $status = $rc } }
}
exit $status
