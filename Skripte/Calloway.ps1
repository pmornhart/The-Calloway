# Calloway.ps1 - gemeinsame Helfer für Einrichten, Starten, Update, Paket, Menschen und Stimmen
$ErrorActionPreference = 'Stop'
$Projekt = Split-Path -Parent $PSScriptRoot
$UProject = Join-Path $Projekt 'TheCalloway.uproject'
$LogOrdner = Join-Path $Projekt 'Saved\Logs'
New-Item -ItemType Directory -Force -Path $LogOrdner | Out-Null

function Titel($text) { Write-Host ''; Write-Host "=== $text ===" -ForegroundColor Cyan }
# Im Launcher gibt es kein Fenster, das offen bleiben müsste.
function Ende($code) { if ($env:CALLOWAY_LAUNCHER -ne '1') { Write-Host ''; Read-Host 'Enter zum Schließen' | Out-Null }; exit $code }
function Fehler($text) { Write-Host $text -ForegroundColor Red; Ende 1 }

# Sucht die neueste installierte Unreal Engine zwischen 5.5 und 5.9 (Epic Launcher, Registry oder übliche Ordner).
function Suche-Engine {
    $funde = @()
    $datei = Join-Path $env:ProgramData 'Epic\UnrealEngineLauncher\LauncherInstalled.dat'
    if (Test-Path -LiteralPath $datei) {
        try {
            foreach ($e in (Get-Content -LiteralPath $datei -Raw -Encoding UTF8 | ConvertFrom-Json).InstallationList) {
                if ($e.AppName -match '^UE_(5\.\d+)$') { $funde += [pscustomobject]@{ Version = [version]$Matches[1]; Pfad = $e.InstallLocation } }
            }
        } catch { }
    }
    $reg = 'HKLM:\SOFTWARE\EpicGames\Unreal Engine'
    if (Test-Path $reg) {
        foreach ($k in Get-ChildItem $reg) {
            $pfad = (Get-ItemProperty $k.PSPath -ErrorAction SilentlyContinue).InstalledDirectory
            if ($pfad -and $k.PSChildName -match '^5\.\d+$') { $funde += [pscustomobject]@{ Version = [version]$k.PSChildName; Pfad = $pfad } }
        }
    }
    # Der neue Epic-Launcher führt keine dieser Listen mehr: übliche Ordner auf allen Laufwerken durchsehen, die Version steht in Build.version.
    $orte = @((Join-Path $env:USERPROFILE 'Epic Games'))
    foreach ($l in [IO.DriveInfo]::GetDrives() | Where-Object { $_.DriveType -eq 'Fixed' -and $_.IsReady }) {
        foreach ($o in 'Epic Games', 'Program Files\Epic Games', 'Unreal Engine') { $orte += Join-Path $l.RootDirectory.FullName $o }
    }
    foreach ($o in $orte | Where-Object { Test-Path -LiteralPath $_ }) {
        foreach ($d in Get-ChildItem -LiteralPath $o -Directory -Filter 'UE_5*' -ErrorAction SilentlyContinue) {
            $stand = Join-Path $d.FullName 'Engine\Build\Build.version'
            if (-not (Test-Path -LiteralPath $stand)) { continue }
            try { $v = Get-Content -LiteralPath $stand -Raw -Encoding UTF8 | ConvertFrom-Json } catch { continue }
            $funde += [pscustomobject]@{ Version = [version]"$($v.MajorVersion).$($v.MinorVersion)"; Pfad = $d.FullName }
        }
    }
    $funde | Where-Object { $_.Version -ge [version]'5.5' -and $_.Version -le [version]'5.9' -and (Test-Path -LiteralPath (Join-Path $_.Pfad 'Engine\Build\BatchFiles\Build.bat')) } |
        Sort-Object Version -Descending | Select-Object -First 1
}

function Brauche-Engine {
    $e = Suche-Engine
    if (-not $e) {
        Write-Host 'Keine Unreal Engine 5.5 bis 5.9 gefunden.' -ForegroundColor Red
        Write-Host 'Epic Games Launcher öffnen, unter "Unreal Engine" > "Bibliothek" die Version 5.8 oder 5.9 installieren, dann nochmal starten.'
        Ende 1
    }
    Write-Host "Unreal Engine $($e.Version) gefunden: $($e.Pfad)"
    if ($e.Version -lt [version]'5.8') { Write-Host 'Hinweis: Echte Menschen (MetaHuman) per Skript gehen erst ab 5.8.' -ForegroundColor Yellow }
    # Version in die Projektdatei schreiben, damit auch der Doppelklick auf die .uproject passt
    $text = Get-Content -LiteralPath $UProject -Raw -Encoding UTF8
    $neu = $text -replace '"EngineAssociation":\s*"[^"]*"', ('"EngineAssociation": "' + $e.Version + '"')
    if ($neu -ne $text) { [IO.File]::WriteAllText($UProject, $neu, (New-Object Text.UTF8Encoding $false)) }
    $e
}

function Pruefe-VisualStudio {
    $vswhere = Join-Path ${env:ProgramFiles(x86)} 'Microsoft Visual Studio\Installer\vswhere.exe'
    $ok = $false
    if (Test-Path -LiteralPath $vswhere) {
        $ok = [bool](& $vswhere -latest -prerelease -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath)
    }
    if (-not $ok) {
        Write-Host 'Visual Studio mit C++ fehlt.' -ForegroundColor Red
        Write-Host 'Visual Studio 2022 Community (kostenlos) installieren und dabei "Spieleentwicklung mit C++" ankreuzen: https://visualstudio.microsoft.com/de/downloads/'
        Ende 1
    }
}

# Kopiert die Standard-Figur mit Animationen aus der Engine ins Projekt, solange etwas davon fehlt. Ohne die Animationen gehen alle Figuren steif mit abstehenden Armen.
function Hole-Figuren($engine) {
    $ziel = Join-Path $Projekt 'Content\Characters\Mannequins'
    $noetig = @('Meshes', 'Rigs', 'Anims\Unarmed\ABP_Unarmed.uasset')
    $fehlt = { @($noetig | Where-Object { -not (Test-Path -LiteralPath (Join-Path $ziel $_)) }) }
    if ((& $fehlt).Count -eq 0) { Write-Host 'Figuren sind schon da.'; return }
    $quelle = Join-Path $engine.Pfad 'Templates\TemplateResources\High\Characters\Content\Mannequins'
    if (-not (Test-Path -LiteralPath $quelle)) {
        $treffer = Get-ChildItem -Path (Join-Path $engine.Pfad 'Templates') -Recurse -Filter 'SKM_Manny*.uasset' -ErrorAction SilentlyContinue | Select-Object -First 1
        if ($treffer) { $quelle = Split-Path -Parent (Split-Path -Parent $treffer.FullName) }
    }
    if (-not (Test-Path -LiteralPath $quelle)) { Write-Host 'Standard-Figuren nicht gefunden. Im Launcher bei der Engine unter "Optionen" die "Vorlagen und Feature-Pakete" mitinstallieren.' -ForegroundColor Yellow; return }
    Write-Host "Kopiere Figuren aus $quelle"
    robocopy $quelle $ziel /E /NFL /NDL /NJH /NJS /R:1 /W:1 | Out-Null
    if ($LASTEXITCODE -ge 8) { Write-Host 'Kopieren der Figuren ist fehlgeschlagen.' -ForegroundColor Yellow }
    $rest = & $fehlt
    if ($rest.Count -gt 0) { Write-Host ('Von den Bewegungen der Figuren fehlt noch: ' + ($rest -join ', ')) -ForegroundColor Yellow }
}

# Der Compiler meldet Fehler in der Sprache von Visual Studio, also auch auf Deutsch. Schreibt die Fehlerzeilen zusätzlich in eine kleine Datei zum Schicken, ohne Benutzernamen.
function Zeige-Fehler($log) {
    $zeilen = @(Select-String -LiteralPath $log -Pattern '(fatal )?(error|fehler)\s*[A-Z]*\d*\s*:', '\berror\b', 'nicht aufgel', 'unresolved' | ForEach-Object { $_.Line.Trim() } | Select-Object -Unique)
    if ($zeilen.Count -eq 0) { $zeilen = @(Get-Content -LiteralPath $log -Tail 40) }
    $zeilen | Select-Object -First 15 | ForEach-Object { Write-Host $_ }
    $kurz = Join-Path $LogOrdner 'Fehler-fuer-Claude.txt'
    $zeilen | Select-Object -First 300 | ForEach-Object { $_ -replace '(?i)C:\\Users\\[^\\]+', 'C:\Users\...' } | Out-File -LiteralPath $kurz -Encoding UTF8
    Write-Host "Diese kleine Datei an Claude schicken: $kurz" -ForegroundColor Yellow
}

# Ist das Spiel beim Probestart abgestürzt, steht der Grund gleich hier und nicht erst nach dem Klick auf "Spielen".
function Melde-Absturz($log, $code) {
    if (-not (Test-Path -LiteralPath $log)) { return }
    $zeilen = @(Select-String -LiteralPath $log -Pattern 'Fatal error', 'Assertion failed', 'Unhandled Exception', 'Critical error', 'LogWindows: Error:' | ForEach-Object { $_.Line.Trim() -replace '^(\[[^\]]*\])+', '' -replace '(?i)C:\\Users\\[^\\]+', 'C:\Users\...' } | Where-Object { $_ -notmatch 'LoginId|EpicAccountId' } | Select-Object -Unique -First 60)
    if (-not $zeilen -or $code -eq 0) { return }
    $kurz = Join-Path $LogOrdner 'Fehler-fuer-Claude.txt'
    $zeilen | Out-File -LiteralPath $kurz -Encoding UTF8
    Write-Host 'Der Probestart ist abgestürzt. Das ist der Grund:' -ForegroundColor Yellow
    $zeilen | Select-Object -First 25 | ForEach-Object { Write-Host $_ }
    Write-Host "Diese kleine Datei an Claude schicken: $kurz" -ForegroundColor Yellow
}

# Zählzeilen von Unreal ("[12/345] Compile", "Cooked packages 10 Packages Remain 90 Total 100") für die Restzeit im Launcher.
function Melde-Stand($z) {
    if ($env:CALLOWAY_LAUNCHER -ne '1') { return }
    if ($z -match 'CALLOWAY-STAND (\d+) (\d+)' -or $z -match 'Cooked packages (\d+) Packages Remain \d+ Total (\d+)' -or $z -match '^\s*\[(\d+)/(\d+)\] ') { Write-Host "#stand $($Matches[1]) $($Matches[2])" }
}

function Baue-Editor($engine) {
    $ErrorActionPreference = 'Continue' # sonst bricht PowerShell 5.1 bei jeder Warnung des Programms ab
    $log = Join-Path $LogOrdner 'Einrichten-Build.log'
    Write-Host 'Baue das Spiel (beim ersten Mal 5 bis 15 Minuten) ...'
    & (Join-Path $engine.Pfad 'Engine\Build\BatchFiles\Build.bat') TheCallowayEditor Win64 Development "-Project=$UProject" -WaitMutex -NoHotReload *>&1 | ForEach-Object { $z = "$_"; $z; Melde-Stand $z } | Out-File -LiteralPath $log -Encoding UTF8
    if ($LASTEXITCODE -ne 0) {
        Write-Host 'Der Build ist fehlgeschlagen. Die letzten Fehlerzeilen:' -ForegroundColor Red
        Zeige-Fehler $log
        Write-Host "Ganzes Protokoll: $log"
        Ende 1
    }
    Write-Host 'Build fertig.' -ForegroundColor Green
}

function Starte-Python($engine, $skript, $name, [switch]$Still) {
    $ErrorActionPreference = 'Continue' # sonst bricht PowerShell 5.1 bei jeder Warnung des Programms ab
    $log = Join-Path $LogOrdner "$name.log"
    $cmd = Join-Path $engine.Pfad 'Engine\Binaries\Win64\UnrealEditor-Cmd.exe'
    Write-Host 'Unreal legt jetzt Materialien, Modelle und Klänge an. Das kann 5 bis 20 Minuten dauern, hier bewegt sich dabei nichts.'
    Write-Host 'Dieses Fenster bitte offen lassen, sonst bricht es ab.' -ForegroundColor Yellow
    & $cmd $UProject -run=pythonscript "-script=$skript" -unattended -nosplash -nopause -stdout -AllowStdOutLogVerbosity *>&1 | ForEach-Object { $z = "$_"; $z; Melde-Stand $z } | Out-File -LiteralPath $log -Encoding UTF8
    if ($LASTEXITCODE -ne 0 -and $Still) { return $false }
    if ($LASTEXITCODE -ne 0) { Write-Host "$name hat Fehler gemeldet. Protokoll: $log" -ForegroundColor Yellow; return $false }
    return $true
}

# Materialien, Modelle, Klänge und Stimmen anlegen. Die Merkdatei sagt später, ob sie noch zum Stand der Quellen passen.
$InhalteMerker = Join-Path $Projekt 'Saved\Inhalte-fertig.txt'
# Unreal meldet schon wegen einer einzigen roten Zeile einen Fehler, auch wenn alles angekommen ist. Deshalb zählt,
# was calloway_einrichten.py selbst in Saved\Einrichten-lauf.txt schreibt. Aufs Protokoll ist kein Verlass: Unreal lässt dort normale Zeilen weg.
# Stürzt es ab, geht der nächste Anlauf dort weiter, eine kaputte Datei bleibt am Ende einfach weg (Waechter in calloway_einrichten.py).
function Lege-InhalteAn($engine) {
    $log = Join-Path $LogOrdner 'Einrichten-Inhalte.log'
    $kurz = Join-Path $LogOrdner 'Fehler-fuer-Claude.txt'
    Remove-Item -LiteralPath $kurz -Force -ErrorAction SilentlyContinue
    $lauf = Join-Path $Projekt 'Saved\Einrichten-lauf.txt'
    $nochmal = $false
    for ($n = 1; $n -le 10; $n++) {
        Remove-Item -LiteralPath $lauf -Force -ErrorAction SilentlyContinue
        $glatt = Starte-Python $engine (Join-Path $Projekt 'Content\Python\calloway_einrichten.py') 'Einrichten-Inhalte' -Still
        $wort = if (Test-Path -LiteralPath $lauf) { [IO.File]::ReadAllText($lauf).Trim() } else { '' }
        $da = $wort -eq 'fertig'
        if ($glatt -and $da) { break }
        # Unreal schreibt jede rote Zeile am Ende noch einmal, deshalb ohne Zeitstempel und nur einmal
        $rot = @(Select-String -LiteralPath $log -Pattern 'Error: ', 'Fatal error', 'Assertion failed', 'Unhandled Exception', 'brach ab bei' | ForEach-Object { $_.Line.Trim() -replace '^(\[[^\]]*\])+', '' -replace '(?i)C:\\Users\\[^\\]+', 'C:\Users\...' } | Select-Object -Unique)
        if (-not $rot) { $rot = @(Get-Content -LiteralPath $log -Tail 25 -Encoding UTF8 | ForEach-Object { $_ -replace '(?i)C:\\Users\\[^\\]+', 'C:\Users\...' }) }
        "=== Anlauf $n, fertig: $da ===" | Out-File -LiteralPath $kurz -Append -Encoding UTF8
        $rot | Select-Object -First 200 | Out-File -LiteralPath $kurz -Append -Encoding UTF8
        if ($da) {
            $eigene = @($rot | Where-Object { $_ -match 'Calloway: ' })
            if ($eigene -and -not $nochmal) { $nochmal = $true; Write-Host 'Ein paar Teile fehlen noch. Ich hole sie nach.' -ForegroundColor Yellow; continue }
            $rot | Select-Object -First 12 | ForEach-Object { Write-Host $_ }
            Write-Host 'Unreal hat etwas gemeldet, das Spiel ist aber fertig und lässt sich spielen.' -ForegroundColor Yellow
            Write-Host "Für Claude liegt alles hier: $kurz"
            if ($eigene) { return $true } # ohne Merkdatei, dann versucht es das nächste Update noch einmal
            break
        }
        $kam = $wort -eq 'laeuft' # so weit kommt es nur, wenn Unreal überhaupt startet
        if ($n -lt 10 -and ($kam -or $n -lt 3)) { Write-Host "Unreal hat mittendrin aufgehört. Ich mache dort weiter (Anlauf $($n + 1)) ..." -ForegroundColor Yellow; continue }
        $rot | Select-Object -First 25 | ForEach-Object { Write-Host $_ }
        Write-Host "Diese kleine Datei an Claude schicken: $kurz" -ForegroundColor Yellow
        return $false
    }
    Set-Content -LiteralPath $InhalteMerker -Value (Get-Date -Format 's') -Encoding UTF8
    return $true
}

function Inhalte-Aktuell {
    if (-not (Test-Path -LiteralPath $InhalteMerker) -or -not (Test-Path -LiteralPath (Join-Path $Projekt 'Content\Calloway'))) { return $false }
    $seit = (Get-Item -LiteralPath $InhalteMerker).LastWriteTime
    $neuer = Get-ChildItem -LiteralPath (Join-Path $Projekt 'Rohdaten'), (Join-Path $Projekt 'Content\Python') -Recurse -File |
        Where-Object { $_.LastWriteTime -gt $seit -and $_.Extension -ne '.pyc' } | Select-Object -First 1
    return -not $neuer
}

# Versionsnummer des Spiels aus der Projektdatei
function Spiel-Version {
    $z = Select-String -LiteralPath (Join-Path $Projekt 'Config\DefaultGame.ini') -Pattern '^ProjectVersion=(\d+\.\d+\.\d+)' | Select-Object -First 1
    if ($z) { $z.Matches[0].Groups[1].Value } else { '0.0.0' }
}

# Sichert Spielstände, bevor etwas überschrieben wird.
function Sichere-Spielstand {
    $ziel = Join-Path $Projekt ('Sicherung\' + (Get-Date -Format 'yyyy-MM-dd_HH-mm-ss'))
    $orte = @((Join-Path $Projekt 'Saved\SaveGames'), (Join-Path $env:LOCALAPPDATA 'TheCalloway\Saved\SaveGames'))
    $n = 0
    foreach ($o in $orte) {
        if (Test-Path -LiteralPath $o) { $n++; robocopy $o (Join-Path $ziel "$n") /E /NFL /NDL /NJH /NJS /R:1 /W:1 | Out-Null }
    }
    if ($n) { Write-Host "Spielstand gesichert nach $ziel" }
}
