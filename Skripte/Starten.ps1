# Starten.ps1 - startet das fertige Paket, sonst das Spiel direkt aus dem Projekt
. (Join-Path $PSScriptRoot 'Calloway.ps1')
$paket = Get-ChildItem -Path (Join-Path $Projekt 'Paket') -Recurse -Filter 'TheCalloway.exe' -ErrorAction SilentlyContinue | Select-Object -First 1
if ($paket) { Start-Process -FilePath $paket.FullName; exit 0 }
$engine = Brauche-Engine
if (-not (Test-Path -LiteralPath (Join-Path $Projekt 'Binaries\Win64\UnrealEditor-TheCalloway.dll'))) {
    Write-Host 'Das Spiel ist noch nicht gebaut. Bitte zuerst Einrichten.bat starten.' -ForegroundColor Yellow
    Ende 1
}
Start-Process -FilePath (Join-Path $engine.Pfad 'Engine\Binaries\Win64\UnrealEditor.exe') -ArgumentList ('"' + $UProject + '"'), '-game', '-fullscreen', '-nosplash'
