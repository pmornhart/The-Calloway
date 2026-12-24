# Stimmen.ps1 - lässt alle Sprachzeilen von ElevenLabs sprechen. Der Schlüssel wird nur für diesen Lauf benutzt und nirgends gespeichert.
. (Join-Path $PSScriptRoot 'Calloway.ps1')
Titel 'Stimmen aufnehmen (ElevenLabs)'
$py = Get-Command python -ErrorAction SilentlyContinue
if (-not $py) { Fehler 'Python fehlt. Bitte von https://www.python.org installieren (Haken bei "Add to PATH") und nochmal starten.' }
if (-not $env:ELEVENLABS_API_KEY) {
    $sicher = Read-Host 'ElevenLabs-Schlüssel einfügen (wird nicht angezeigt)' -AsSecureString
    $env:ELEVENLABS_API_KEY = [Runtime.InteropServices.Marshal]::PtrToStringAuto([Runtime.InteropServices.Marshal]::SecureStringToBSTR($sicher))
}
$probe = Read-Host 'Erst eine Hörprobe mit 12 Zeilen machen? (J/N)'
$extra = @(); if ($probe -match '^[jJyY]') { $extra = @('--probe', '12') }
& python (Join-Path $Projekt 'Tools\stimmen_bauen.py') @extra
$code = $LASTEXITCODE
$env:ELEVENLABS_API_KEY = $null
if ($code -ne 0) { Ende 1 }
Write-Host 'Die Dateien liegen in Rohdaten\Stimmen. Danach Einrichten.bat starten, damit sie ins Spiel kommen.' -ForegroundColor Green
Ende 0
