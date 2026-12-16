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
    New-Item -ItemType Directory -Force dist/experimental | Out-Null
    & $compiler @flags -shared src/plugin.cpp build/ViceHook.lib -luser32 '-Wl,--strip-all' -o dist/experimental/CAMStar-Editor.asi
    if ($LASTEXITCODE) {throw 'Plugin build failed'}
    New-Item -ItemType Directory -Force dist/experimental/CAMStar-Editor | Out-Null
    Copy-Item -LiteralPath assets/camstar-wordmark.png,assets/camstar-icon.png -Destination dist/experimental/CAMStar-Editor
    if ($Test) {
        & $compiler @flags tests/tests.cpp -o build/tests.exe
        if ($LASTEXITCODE) {throw 'Test build failed'}
        & .\build\tests.exe
        if ($LASTEXITCODE) {throw 'Tests failed'}
    }
    tar.exe -a -cf dist/CAMStar-Editor-0.1.2-experimental.zip README.md THIRD_PARTY.md third_party/Kerosene-LICENSE third_party/vicehook/LICENSE third_party/vicehook/NOTICE.md -C dist/experimental CAMStar-Editor.asi CAMStar-Editor/camstar-wordmark.png CAMStar-Editor/camstar-icon.png
    if ($LASTEXITCODE) {throw 'Packaging failed'}
} finally {
    Pop-Location
}
