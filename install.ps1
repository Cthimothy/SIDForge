# Copies the built SIDForge plugins to the standard Windows plugin folders.
# Run from an administrator PowerShell after building (Release).
$ErrorActionPreference = 'Stop'
$art = Join-Path $PSScriptRoot 'build\SIDForge_artefacts\Release'

$vst3Dest = 'C:\Program Files\Common Files\VST3'
$clapDest = 'C:\Program Files\Common Files\CLAP'
New-Item -ItemType Directory -Force $vst3Dest, $clapDest | Out-Null

Copy-Item -Recurse -Force (Join-Path $art 'VST3\SIDForge.vst3') $vst3Dest
Copy-Item -Force (Join-Path $art 'CLAP\SIDForge.clap') $clapDest

Write-Host "Installed:"
Write-Host "  $vst3Dest\SIDForge.vst3"
Write-Host "  $clapDest\SIDForge.clap"
Write-Host "Standalone app: $art\Standalone\SIDForge.exe"
