param([string]$Compiler)
$ErrorActionPreference = 'Stop'
if (-not $Compiler) { $Compiler = 'zig' }
Push-Location $PSScriptRoot
try {
    Get-Content Arcade/Arcade.ino | Where-Object { $_ -notmatch '^\s*#\s*include\s*[<"](Adafruit_GFX\.h|Adafruit_ST7735\.h|SPI\.h|EEPROM\.h)[>"]' } |
        Set-Content SketchBody.inc -Encoding ascii
    & $Compiler c++ -shared -O2 -target x86_64-windows-gnu simulator.cpp -o arcade.dll
    if ($LASTEXITCODE -ne 0) { throw 'Simulator build failed.' }
} finally {
    Remove-Item -LiteralPath SketchBody.inc -ErrorAction SilentlyContinue
    Pop-Location
}
