# Update.ps1 - holt die neueste Version von GitHub und baut neu. Spielstände und Einstellungen bleiben erhalten.
. (Join-Path $PSScriptRoot 'Calloway.ps1')
Titel 'The Calloway aktualisieren'
Sichere-Spielstand
$quelle = (Get-Content -LiteralPath (Join-Path $PSScriptRoot 'quelle.txt') -Encoding UTF8 | Where-Object { $_ -and -not $_.StartsWith('#') } | Select-Object -First 1).Trim()

function Baue-Neu {
    # Im Launcher folgt gleich Paket.ps1 und baut alles, was nötig ist. Hier noch einmal zu bauen kostet nur Zeit.
    if ($env:CALLOWAY_NUR_HOLEN -eq '1') { Write-Host 'Die neue Version ist da.' -ForegroundColor Green; Ende 0 }
    $engine = Brauche-Engine
    Hole-Figuren $engine
    Baue-Editor $engine
    if (Inhalte-Aktuell) { Write-Host 'Modelle, Bilder und Stimmen sind unverändert.' }
    elseif (-not (Lege-InhalteAn $engine)) { Fehler 'Der Bau hat geklappt, aber Materialien und Modelle sind nicht vollständig. Bitte Einrichten.bat starten.' }
    Write-Host 'Update fertig.' -ForegroundColor Green
    Ende 0
}

# Ohne Git: die neueste Version als ZIP von GitHub holen. Ersetzte und weggefallene Dateien liegen danach in Sicherung.
function Hole-Zip($quelle) {
    $web = $quelle -replace '\.git$', ''
    $temp = Join-Path $env:TEMP ('Calloway-Update-' + [Guid]::NewGuid().ToString('N'))
    New-Item -ItemType Directory -Force -Path $temp | Out-Null
    try {
        [Net.ServicePointManager]::SecurityProtocol = [Net.SecurityProtocolType]::Tls12
        $ProgressPreference = 'SilentlyContinue'
        $zip = Join-Path $temp 'neu.zip'
        # Der Launcher hat sie schon geladen und dabei Tempo und Restzeit gezeigt.
        if ($env:CALLOWAY_ZIP -and (Test-Path -LiteralPath $env:CALLOWAY_ZIP)) { $zip = $env:CALLOWAY_ZIP }
        else {
            Write-Host 'Git ist nicht installiert, hole die neueste Version als ZIP (gut 300 MB). Dabei bewegt sich hier eine Weile nichts ...'
            Invoke-WebRequest -UseBasicParsing "$web/archive/refs/heads/main.zip" -OutFile $zip
        }
        Write-Host 'Packe die neue Version aus und vergleiche sie ...'
        Add-Type -AssemblyName System.IO.Compression.FileSystem
        [IO.Compression.ZipFile]::ExtractToDirectory($zip, (Join-Path $temp 'neu'))
        $neu = (Get-ChildItem -LiteralPath (Join-Path $temp 'neu') -Directory | Select-Object -First 1).FullName
        if (-not $neu -or -not (Test-Path -LiteralPath (Join-Path $neu 'TheCalloway.uproject'))) { throw 'In der ZIP liegt kein Spiel.' }
        $liste = Join-Path $Projekt 'Saved/Update-Dateien.txt'
        $ablage = Join-Path $Projekt ('Sicherung/Geaendert_' + (Get-Date -Format 'yyyy-MM-dd_HH-mm-ss'))
        $dateien = @(Get-ChildItem -LiteralPath $neu -Recurse -File -Force | ForEach-Object { $_.FullName.Substring($neu.Length + 1) })
        $anders = 0
        foreach ($d in $dateien) {
            $von = Join-Path $neu $d; $nach = Join-Path $Projekt $d
            if (Test-Path -LiteralPath $nach) {
                if ((Get-FileHash -LiteralPath $von).Hash -eq (Get-FileHash -LiteralPath $nach).Hash) { continue }
                $kopie = Join-Path $ablage $d
                New-Item -ItemType Directory -Force -Path (Split-Path -Parent $kopie) | Out-Null
                Copy-Item -LiteralPath $nach -Destination $kopie -Force
            }
            New-Item -ItemType Directory -Force -Path (Split-Path -Parent $nach) | Out-Null
            Copy-Item -LiteralPath $von -Destination $nach -Force
            # Die ZIP bringt alte Uhrzeiten mit. Ohne frische Zeit hält Unreal die neuen Dateien für schon gebaut und baut nichts.
            (Get-Item -LiteralPath $nach -Force).LastWriteTime = Get-Date
            $anders++
        }
        # Was es beim letzten Update noch gab und jetzt nicht mehr, wandert in die Sicherung. Eigene Dateien stehen nicht in der Liste.
        if (Test-Path -LiteralPath $liste) {
            foreach ($d in Get-Content -LiteralPath $liste -Encoding UTF8 | Where-Object { $_ -and $dateien -notcontains $_ }) {
                $weg = Join-Path $Projekt $d
                if (-not (Test-Path -LiteralPath $weg)) { continue }
                $kopie = Join-Path $ablage $d
                New-Item -ItemType Directory -Force -Path (Split-Path -Parent $kopie) | Out-Null
                Move-Item -LiteralPath $weg -Destination $kopie -Force
                $anders++
            }
        }
        New-Item -ItemType Directory -Force -Path (Split-Path -Parent $liste) | Out-Null
        Set-Content -LiteralPath $liste -Value $dateien -Encoding UTF8
        if (Test-Path -LiteralPath $ablage) { Write-Host "Die alten Fassungen liegen in $ablage" -ForegroundColor Yellow }
        return $anders
    }
    finally { Remove-Item -LiteralPath $temp -Recurse -Force -ErrorAction SilentlyContinue }
}

if ($env:CALLOWAY_ZIP -or -not (Get-Command git -ErrorAction SilentlyContinue)) {
    try { $anders = Hole-Zip $quelle } catch { Fehler "Das Update hat nicht geklappt: $($_.Exception.Message) Ist Unreal noch offen? Bitte schließen und nochmal starten." }
    if ($anders -eq 0) { Write-Host 'Schon aktuell.' -ForegroundColor Green; Ende 0 }
    Write-Host "$anders Dateien erneuert."
    Baue-Neu
}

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
Baue-Neu
