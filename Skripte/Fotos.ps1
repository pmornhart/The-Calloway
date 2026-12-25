# Fotos.ps1 - baut das Spiel neu, startet es im Fenster und fotografiert zehn feste Szenen nach Saved\Fotos. Der Spielstand bleibt unberührt.
. (Join-Path $PSScriptRoot 'Calloway.ps1')
Titel 'Fotos aus dem Spiel'
$engine = Brauche-Engine
Pruefe-VisualStudio
Hole-Figuren $engine
Baue-Editor $engine
$ordner = Join-Path $Projekt 'Saved\Fotos'
New-Item -ItemType Directory -Force -Path $ordner | Out-Null
Get-ChildItem -LiteralPath $ordner -File | Where-Object { $_.Extension -in '.png', '.txt' } | Remove-Item -Force
Write-Host 'Das Spiel öffnet sich gleich im Fenster und schließt sich von selbst. Bitte nicht anklicken.'
Write-Host 'Beim ersten Mal baut Unreal dabei Shader, das kann 10 bis 20 Minuten dauern.'
$log = Join-Path $LogOrdner 'Fotos.log'
$p = Start-Process -FilePath (Join-Path $engine.Pfad 'Engine\Binaries\Win64\UnrealEditor.exe') -ArgumentList ('"' + $UProject + '"'), '-game', '-windowed', '-ResX=1920', '-ResY=1080', '-nosplash', '-nosound', '-CallowayFotos', ('-abslog="' + $log + '"') -PassThru
if (-not $p.WaitForExit(45 * 60 * 1000)) { $p.Kill(); Fehler "Das Spiel hat nach 45 Minuten nicht von selbst aufgehört. Protokoll: $log" }
$bilder = @(Get-ChildItem -LiteralPath $ordner -Filter '*.png' -ErrorAction SilentlyContinue)
if ($bilder.Count -lt 10) { Fehler "Nur $($bilder.Count) von 10 Bildern sind da. Protokoll: $log" }
Write-Host "Fertig: 10 Bilder in $ordner" -ForegroundColor Green
Ende 0
