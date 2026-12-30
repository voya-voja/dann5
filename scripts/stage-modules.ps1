# Copies the d5, d5o and d5q modules this build produced into
# pypi_package\dann5, so that the package holds the code you just built.
#
#       .\scripts\stage-modules.ps1 [-Build path] [-Config Release]
#
# The folder is EMPTIED of modules first. A wheel carries one platform's
# modules for one Python version, and setup.py names them by pattern, so a
# module left over from another build would be packaged along with them.
param([string]$Build = "", [string]$Config = "Release")

$ErrorActionPreference = "Stop"
. (Join-Path (Split-Path -Parent $PSCommandPath) "_dann5env.ps1")

if ($Build -eq "") { $Build = Join-Path $DANN5_ROOT "build" }
$dest = Join-Path $DANN5_ROOT "pypi_package\dann5"
if (-not (Test-Path $Build)) { Write-Error "no build folder: $Build"; exit 1 }

$modules = Get-ChildItem -Path $Build -Recurse -Depth 3 `
            -Include d5*.pyd, d5*.so, d5*.dylib -File |
           Where-Object { $_.FullName -notmatch "CMakeFiles" } |
           Sort-Object Name
if (-not $modules) {
    Write-Error "no d5, d5o or d5q module under $Build -- build them first:`n    cmake --build `"$Build`" --config $Config"
    exit 1
}

$old = Get-ChildItem -Path $dest -Include *.pyd, *.so, *.dylib -File -ErrorAction SilentlyContinue
if ($old) {
    Write-Host "Removing the modules already in pypi_package\dann5:"
    $old | ForEach-Object { Write-Host "    $($_.Name)"; Remove-Item $_.FullName -Force }
}

Write-Host "Staging into pypi_package\dann5:"
foreach ($m in $modules) {
    Copy-Item $m.FullName -Destination $dest -Force
    Write-Host "    $($m.Name)"
}
