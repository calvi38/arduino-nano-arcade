param([string]$Cli = 'arduino-cli')
$ErrorActionPreference = 'Stop'
& $Cli compile --fqbn arduino:avr:nano --output-dir (Join-Path $PSScriptRoot 'nano-build') (Join-Path $PSScriptRoot 'Arcade')
if ($LASTEXITCODE -ne 0) { throw 'Nano build failed.' }
