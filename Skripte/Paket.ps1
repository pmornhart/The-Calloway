# Paket.ps1 - baut das fertige Spiel in den Ordner Paket (dauert lange, braucht viel Platz)
. (Join-Path $PSScriptRoot 'Calloway.ps1')
Titel 'Fertiges Spiel bauen'
# Der Launcher baut neben das alte Spiel und tauscht am Ende. So bleibt es die ganze Zeit spielbar.
$ziel = if ($env:CALLOWAY_PAKET) { $env:CALLOWAY_PAKET } else { Join-Path $Projekt 'Paket' }
if (-not $env:CALLOWAY_PAKET -and (Get-Process -Name 'TheCalloway', 'TheCalloway-Win64-Shipping' -ErrorAction SilentlyContinue)) { Fehler 'Das Spiel läuft noch. Bitte erst beenden, dann nochmal starten.' }
$engine = Brauche-Engine
Pruefe-VisualStudio
$frei = [math]::Floor((New-Object IO.DriveInfo ([IO.Path]::GetPathRoot($Projekt))).AvailableFreeSpace / 1GB)
if ($frei -lt 20) { Write-Host "Auf dem Laufwerk sind nur noch $frei GB frei. Das kann knapp werden." -ForegroundColor Yellow }

# Ohne Materialien, Modelle und Stimmen wäre das Paket leer. Fehlt etwas oder ist es alt, erst nachholen.
if (-not (Inhalte-Aktuell)) {
    Titel 'Materialien, Modelle und Stimmen anlegen'
    Hole-Figuren $engine
    Baue-Editor $engine
    if (-not (Lege-InhalteAn $engine)) { Fehler 'Materialien und Modelle sind nicht vollständig, deshalb wurde kein Paket gebaut. Bitte Einrichten.bat starten.' }
}

Titel 'Spiel packen'
$log = Join-Path $LogOrdner 'Paket.log'
$ErrorActionPreference = 'Continue' # sonst bricht PowerShell 5.1 bei jeder Warnung des Programms ab
Write-Host 'Baue und packe (30 Minuten oder länger). Zwischendurch bewegt sich hier eine Weile nichts.'
function Packe([string[]]$dazu) {
    & (Join-Path $engine.Pfad 'Engine\Build\BatchFiles\RunUAT.bat') BuildCookRun "-project=$UProject" -noP4 -unattended -platform=Win64 -clientconfig=Shipping -build -cook -stage -pak -prereqs -nodebuginfo -archive "-archivedirectory=$ziel" -utf8output @dazu *>&1 | ForEach-Object {
        $z = "$_"; $z
        Melde-Stand $z
        if ($z -match 'Packages Cooked: (\d+), Packages Incrementally Skipped: (\d+)') { Write-Host "Neu umgerechnet: $($Matches[1]), unverändert übernommen: $($Matches[2])" }
        if ($z -match '^\*+ (\w+) COMMAND STARTED') { Write-Host ('=== ' + @{ BUILD = 'Programm bauen'; COOK = 'Inhalte umrechnen (dauert am längsten)'; STAGE = 'Paket schnüren'; PACKAGE = 'Paket schnüren'; ARCHIVE = 'Paket ablegen' }[$Matches[1]] + ' ===') }
    } | Out-File -LiteralPath $log -Encoding UTF8
}
# Nur Geändertes umrechnen. Das Ergebnis vom letzten Mal liegt in Saved\Cooked bzw. im Zwischenspeicher von Unreal.
# Klappt das nicht, einmal alles frisch. CALLOWAY_FRISCH=1 erzwingt das von Hand.
$frisch = $env:CALLOWAY_FRISCH -eq '1'
if (-not $frisch) { Packe @('-cookincremental') }
if ($frisch -or ($LASTEXITCODE -ne 0 -and (Select-String -LiteralPath $log -Pattern 'COOK COMMAND STARTED' -Quiet))) {
    if (-not $frisch) { Copy-Item -LiteralPath $log -Destination (Join-Path $LogOrdner 'Paket-erster-Versuch.log') -Force; Write-Host 'Das schnelle Umrechnen hat nicht geklappt. Jetzt noch einmal alles frisch.' -ForegroundColor Yellow }
    Packe @()
}
if ($LASTEXITCODE -ne 0) {
    Write-Host 'Das Paket konnte nicht gebaut werden. Die letzten Fehlerzeilen:' -ForegroundColor Red
    Zeige-Fehler $log
    Write-Host "Ganzes Protokoll: $log"
    Ende 1
}
$ErrorActionPreference = 'Stop'
if (-not (Test-Path -LiteralPath (Join-Path $ziel 'Windows\TheCalloway.exe'))) { Fehler "Unreal meldet Erfolg, aber in $ziel liegt kein Spiel. Protokoll: $log" }
Set-Content -LiteralPath (Join-Path $ziel 'version.txt') -Value (Spiel-Version) -Encoding ASCII

# Das fertige Spiel speichert woanders als das aus dem Quellcode. Gibt es dort noch nichts, den bisherigen Stand mitnehmen.
$alt = Join-Path $Projekt 'Saved\SaveGames'; $neu = Join-Path $env:LOCALAPPDATA 'TheCalloway\Saved\SaveGames'
if ((Test-Path -LiteralPath $alt) -and -not (Test-Path -LiteralPath (Join-Path $neu '*.sav'))) {
    New-Item -ItemType Directory -Force -Path $neu | Out-Null
    Copy-Item -Path (Join-Path $alt '*') -Destination $neu -Recurse
    Write-Host 'Dein Spielstand ist mitgekommen.'
}
Write-Host 'Fertig. Das Spiel startest du im Launcher mit "Spielen" oder mit Starten.bat.' -ForegroundColor Green
Ende 0
