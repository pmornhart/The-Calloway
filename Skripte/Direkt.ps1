# Direkt.ps1 - macht das Spiel auf diesem PC spielbar, ohne ein Paket zum Weitergeben zu schnüren. Das spart den längsten Teil.
. (Join-Path $PSScriptRoot 'Calloway.ps1')
Titel 'Spiel vorbereiten'
$marke = Join-Path $Projekt 'Saved\Spielbar.txt'
$engine = Brauche-Engine
Pruefe-VisualStudio

# Solange das Spiel aus diesem Ordner läuft, sind seine Dateien gesperrt.
function Laeuft-Spiel { [bool](Get-CimInstance Win32_Process -Filter "Name LIKE 'UnrealEditor%'" -ErrorAction SilentlyContinue | Where-Object { $_.CommandLine -and $_.CommandLine.Contains($UProject) }) }
if (Laeuft-Spiel) {
    Write-Host 'Das Spiel ist noch offen. Es geht weiter, sobald es zu ist.' -ForegroundColor Yellow
    while (Laeuft-Spiel) { Start-Sleep -Seconds 5 }
}
Remove-Item -LiteralPath $marke -Force -ErrorAction SilentlyContinue

Hole-Figuren $engine
Baue-Editor $engine
if (Inhalte-Aktuell) { Write-Host 'Modelle, Bilder und Stimmen sind unverändert.' }
else {
    Titel 'Materialien, Modelle und Stimmen anlegen'
    if (-not (Lege-InhalteAn $engine)) { Fehler 'Materialien und Modelle sind nicht vollständig. Das Protokoll liegt in Saved\Logs\Einrichten-Inhalte.log' }
}

# Einmal unsichtbar starten, damit die Oberflächen fertig sind und beim Spielen nichts grau ist. Klappt das nicht, holt das Spiel es selbst nach.
Titel 'Grafik vorbereiten'
$warm = Join-Path $LogOrdner 'Grafik.log'
$p = Start-Process -FilePath (Join-Path $engine.Pfad 'Engine\Binaries\Win64\UnrealEditor.exe') -ArgumentList ('"' + $UProject + '"'), '-game', '-RenderOffScreen', '-ResX=1280', '-ResY=720', '-nosplash', '-nosound', '-unattended', '-CallowayWarm', ('-abslog="' + $warm + '"') -PassThru
$null = $p.Handle # sonst kennt PowerShell 5.1 später den Rückgabewert nicht
if (-not $p.WaitForExit(20 * 60 * 1000)) { $p.Kill(); Write-Host 'Die Grafik ist noch nicht ganz fertig. Der Rest kommt beim Spielen.' -ForegroundColor Yellow }
else { Melde-Absturz $warm $p.ExitCode }

[IO.File]::WriteAllLines($marke, [string[]]@((Spiel-Version), (Join-Path $engine.Pfad 'Engine\Binaries\Win64\UnrealEditor.exe')), (New-Object Text.UTF8Encoding $false))
Write-Host 'Fertig. Das Spiel startest du im Launcher mit "Spielen".' -ForegroundColor Green
Ende 0
