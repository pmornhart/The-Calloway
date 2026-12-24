# Calloway.ps1 - gemeinsame Helfer für Einrichten, Starten, Update, Paket, Menschen und Stimmen
$ErrorActionPreference = 'Stop'
$Projekt = Split-Path -Parent $PSScriptRoot
$UProject = Join-Path $Projekt 'TheCalloway.uproject'
$LogOrdner = Join-Path $Projekt 'Saved\Logs'
New-Item -ItemType Directory -Force -Path $LogOrdner | Out-Null

function Titel($text) { Write-Host ''; Write-Host "=== $text ===" -ForegroundColor Cyan }
function Ende($code) { Write-Host ''; Read-Host 'Enter zum Schließen' | Out-Null; exit $code }
function Fehler($text) { Write-Host $text -ForegroundColor Red; Ende 1 }

# Sucht die neueste installierte Unreal Engine zwischen 5.5 und 5.9 (Epic Launcher oder Registry).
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

# Kopiert die Standard-Figur mit Animationen aus der Engine ins Projekt (nur beim ersten Mal).
function Hole-Figuren($engine) {
    $ziel = Join-Path $Projekt 'Content\Characters\Mannequins'
    if (Test-Path -LiteralPath (Join-Path $ziel 'Meshes')) { Write-Host 'Figuren sind schon da.'; return }
    $quelle = Join-Path $engine.Pfad 'Templates\TemplateResources\High\Characters\Content\Mannequins'
    if (-not (Test-Path -LiteralPath $quelle)) {
        $treffer = Get-ChildItem -Path (Join-Path $engine.Pfad 'Templates') -Recurse -Filter 'SKM_Manny*.uasset' -ErrorAction SilentlyContinue | Select-Object -First 1
        if ($treffer) { $quelle = Split-Path -Parent (Split-Path -Parent $treffer.FullName) }
    }
    if (-not (Test-Path -LiteralPath $quelle)) { Write-Host 'Standard-Figuren nicht gefunden. Im Launcher bei der Engine unter "Optionen" die "Vorlagen und Feature-Pakete" mitinstallieren.' -ForegroundColor Yellow; return }
    Write-Host "Kopiere Figuren aus $quelle"
    robocopy $quelle $ziel /E /NFL /NDL /NJH /NJS /R:1 /W:1 | Out-Null
    if ($LASTEXITCODE -ge 8) { Write-Host 'Kopieren der Figuren ist fehlgeschlagen.' -ForegroundColor Yellow }
}

function Baue-Editor($engine) {
    $log = Join-Path $LogOrdner 'Einrichten-Build.log'
    Write-Host 'Baue das Spiel (beim ersten Mal 5 bis 15 Minuten) ...'
    & (Join-Path $engine.Pfad 'Engine\Build\BatchFiles\Build.bat') TheCallowayEditor Win64 Development "-Project=$UProject" -WaitMutex -NoHotReload *> $log
    if ($LASTEXITCODE -ne 0) {
        Write-Host 'Der Build ist fehlgeschlagen. Die letzten Fehlerzeilen:' -ForegroundColor Red
        Select-String -LiteralPath $log -Pattern 'error' | Select-Object -Last 15 | ForEach-Object { Write-Host $_.Line }
        Write-Host "Ganzes Protokoll: $log"
        Write-Host 'Schick diese Datei an Claude, dann wird der Fehler behoben.'
        Ende 1
    }
    Write-Host 'Build fertig.' -ForegroundColor Green
}

function Starte-Python($engine, $skript, $name) {
    $log = Join-Path $LogOrdner "$name.log"
    $cmd = Join-Path $engine.Pfad 'Engine\Binaries\Win64\UnrealEditor-Cmd.exe'
    & $cmd $UProject -run=pythonscript "-script=$skript" -unattended -nosplash -nopause -stdout *> $log
    if ($LASTEXITCODE -ne 0) { Write-Host "$name hat Fehler gemeldet. Protokoll: $log" -ForegroundColor Yellow; return $false }
    return $true
}

# Sichert Spielstände, bevor etwas überschrieben wird.
function Sichere-Spielstand {
    $ziel = Join-Path $Projekt ('Sicherung\' + (Get-Date -Format 'yyyy-MM-dd_HH-mm-ss'))
    $orte = @((Join-Path $Projekt 'Saved\SaveGames'), (Join-Path $Projekt 'Saved\SaveGames'), (Join-Path $env:LOCALAPPDATA 'TheCalloway\Saved\SaveGames'), (Join-Path $env:LOCALAPPDATA 'TheCalloway\Saved\SaveGames'))
    $n = 0
    foreach ($o in $orte) {
        if (Test-Path -LiteralPath $o) { $n++; robocopy $o (Join-Path $ziel "$n") /E /NFL /NDL /NJH /NJS /R:1 /W:1 | Out-Null }
    }
    if ($n) { Write-Host "Spielstand gesichert nach $ziel" }
}
