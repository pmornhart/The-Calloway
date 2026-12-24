# Update.ps1 - holt die neueste Version von GitHub und baut neu. Spielstände und Einstellungen bleiben erhalten.
. (Join-Path $PSScriptRoot 'Calloway.ps1')
Titel 'The Calloway aktualisieren'
if (-not (Get-Command git -ErrorAction SilentlyContinue)) { Fehler 'Git fehlt. Bitte von https://git-scm.com installieren und nochmal starten.' }
Sichere-Spielstand
$quelle = (Get-Content -LiteralPath (Join-Path $PSScriptRoot 'quelle.txt') -Encoding UTF8 | Where-Object { $_ -and -not $_.StartsWith('#') } | Select-Object -First 1).Trim()
$alt = ''
$frisch = -not (Test-Path -LiteralPath (Join-Path $Projekt '.git'))
if ($frisch) {
    # Aus der ZIP installiert: Ordner einmalig mit GitHub verbinden. Eigene Dateien (Saved, Paket, Sicherung) bleiben liegen.
    & git -C $Projekt init -b main | Out-Null
    & git -C $Projekt remote add origin $quelle
} else { $alt = (& git -C $Projekt rev-parse --short HEAD) }

function Abbruch($text) {
    if ($frisch) { Remove-Item -LiteralPath (Join-Path $Projekt '.git') -Recurse -Force }
    Fehler "$text Es wurde nichts verändert."
}
& git -C $Projekt fetch origin main
if ($LASTEXITCODE -ne 0) { Abbruch 'Das Update konnte nicht geholt werden (Internet oder GitHub-Anmeldung prüfen).' }
& git -C $Projekt rev-parse --verify --quiet 'origin/main:TheCalloway.uproject' | Out-Null
if ($LASTEXITCODE -ne 0) { Abbruch 'Auf GitHub liegt noch keine Version des Spiels.' }
if (-not $frisch) {
    & git -C $Projekt merge-base --is-ancestor HEAD origin/main
    if ($LASTEXITCODE -ne 0) { Abbruch 'In diesem Ordner liegen eigene Commits, die nicht auf GitHub sind.' }
    # Selbst geänderte Projektdateien erst sichern, dann ersetzen. Die .uproject ändern die Skripte selbst (Engine-Version).
    $eigene = @(& git -C $Projekt -c core.quotepath=off diff --name-only HEAD | Where-Object { $_ -and $_ -ne 'TheCalloway.uproject' })
    $ablage = Join-Path $Projekt ('Sicherung/Geaendert_' + (Get-Date -Format 'yyyy-MM-dd_HH-mm-ss'))
    foreach ($d in $eigene) {
        $von = Join-Path $Projekt $d
        if (-not (Test-Path -LiteralPath $von)) { continue }
        $nach = Join-Path $ablage $d
        New-Item -ItemType Directory -Force -Path (Split-Path -Parent $nach) | Out-Null
        Copy-Item -LiteralPath $von -Destination $nach -Force
    }
    if ($eigene.Count) { Write-Host "Von dir geänderte Projektdateien liegen als Kopie in $ablage" -ForegroundColor Yellow }
}
& git -C $Projekt reset --hard origin/main
if ($LASTEXITCODE -ne 0) { Fehler 'Das Update konnte nicht eingespielt werden. Ist Unreal noch offen? Bitte schließen und nochmal starten.' }
if ($frisch) { & git -C $Projekt branch --set-upstream-to=origin/main main | Out-Null }
$neu = (& git -C $Projekt rev-parse --short HEAD)
if ($alt -eq $neu) { Write-Host 'Schon aktuell.' -ForegroundColor Green; Ende 0 }
Write-Host "Neue Version: $neu"
$engine = Brauche-Engine
Hole-Figuren $engine
Baue-Editor $engine
Starte-Python $engine (Join-Path $Projekt 'Content\Python\calloway_einrichten.py') 'Einrichten-Inhalte' | Out-Null
Write-Host 'Update fertig.' -ForegroundColor Green
Ende 0
