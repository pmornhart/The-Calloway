# Paket.ps1 - baut ein fertiges Spiel zum Weitergeben in den Ordner Paket (dauert lange, braucht viel Platz)
. (Join-Path $PSScriptRoot 'Calloway.ps1')
Titel 'Fertiges Spiel bauen'
$engine = Brauche-Engine
Pruefe-VisualStudio
$log = Join-Path $LogOrdner 'Paket.log'
$ErrorActionPreference = 'Continue' # sonst bricht PowerShell 5.1 bei jeder Warnung des Programms ab
Write-Host 'Baue und packe (30 Minuten oder länger) ...'
& (Join-Path $engine.Pfad 'Engine\Build\BatchFiles\RunUAT.bat') BuildCookRun "-project=$UProject" -noP4 -platform=Win64 -clientconfig=Shipping -build -cook -stage -pak -prereqs -archive "-archivedirectory=$(Join-Path $Projekt 'Paket')" -utf8output *> $log
if ($LASTEXITCODE -ne 0) { Write-Host "Das Paket konnte nicht gebaut werden. Protokoll: $log" -ForegroundColor Red; Ende 1 }
Write-Host 'Fertig. Das Spiel liegt im Ordner Paket und startet mit Starten.bat.' -ForegroundColor Green
Ende 0
