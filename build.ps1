param([string]$Bin = "", [switch]$Test)
$ErrorActionPreference = 'Stop'
Push-Location $PSScriptRoot
try {
    if (!$Bin) {
        $Bin = Split-Path (Get-Command x86_64-w64-mingw32-clang++.exe).Source
    }
    $compiler = Join-Path $Bin 'x86_64-w64-mingw32-clang++.exe'
    $dlltool = Join-Path $Bin 'x86_64-w64-mingw32-dlltool.exe'
    New-Item -ItemType Directory -Force build,dist | Out-Null
    & $dlltool -d third_party/vicehook/ViceHook.def -l build/ViceHook.lib
    if ($LASTEXITCODE) {throw 'Failed to create ViceHook import library'}
    $flags = @('-std=c++17','-Wall','-Wextra','-O2','-static','-Isrc','-Ithird_party/vicehook')
    & $compiler @flags -shared src/plugin.cpp build/ViceHook.lib -luser32 '-Wl,--strip-all' -o dist/CineCam-Director.asi
    if ($LASTEXITCODE) {throw 'Plugin build failed'}
    if ($Test) {
        & $compiler @flags tests/tests.cpp -o build/tests.exe
        if ($LASTEXITCODE) {throw 'Test build failed'}
        & .\build\tests.exe
        if ($LASTEXITCODE) {throw 'Tests failed'}
    }
} finally {
    Pop-Location
}
