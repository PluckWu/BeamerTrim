param([switch]$Test)
$ErrorActionPreference = "Stop"
Set-Location $PSScriptRoot
$cmake = (Get-Command cmake -ErrorAction SilentlyContinue).Source
if (!$cmake) {
    $vs = & "${env:ProgramFiles(x86)}\Microsoft Visual Studio\Installer\vswhere.exe" -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath
    $cmake = Join-Path $vs "Common7\IDE\CommonExtensions\Microsoft\CMake\CMake\bin\cmake.exe"
}
& $cmake -S . -B build -G "Visual Studio 17 2022" -A x64
if ($LASTEXITCODE) { exit $LASTEXITCODE }
& $cmake --build build --config Release --parallel
if ($LASTEXITCODE) { exit $LASTEXITCODE }
if ($Test) {
    & $cmake --build build --config Release --target trim-test
    if ($LASTEXITCODE) { exit $LASTEXITCODE }
    python tests/native.py
    if ($LASTEXITCODE) { exit $LASTEXITCODE }
}
