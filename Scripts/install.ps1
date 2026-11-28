# Run from an ADMINISTRATOR PowerShell, from the project root, after building Release.
$src = "build\BONK_artefacts\Release\VST3\BONK.vst3"
$dst = "C:\Program Files\Common Files\VST3"
if (-not (Test-Path $src)) { Write-Error "Build output not found: $src. Build first (see README.md)."; exit 1 }
Copy-Item -Recurse -Force $src $dst
if (Test-Path "$dst\BONK.vst3") { Write-Host "Installed: $dst\BONK.vst3" } else { Write-Error "Copy failed." }
