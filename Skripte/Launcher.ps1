# Launcher.ps1 - holt den neuesten Launcher von GitHub und startet ihn mit der Werkstatt für diesen Ordner
. (Join-Path $PSScriptRoot 'Calloway.ps1')
$da = Join-Path $env:LOCALAPPDATA 'Programs\TheCalloway\The Calloway Launcher.exe'
if (-not (Test-Path -LiteralPath $da)) {
    Titel 'Launcher holen'
    $repo = (Get-Content -LiteralPath (Join-Path $PSScriptRoot 'quelle.txt') | Where-Object { $_ -match '^https://' } | Select-Object -First 1) -replace '\.git$', ''
    $neu = Join-Path $env:TEMP 'The Calloway Launcher.exe'
    [Net.ServicePointManager]::SecurityProtocol = [Net.SecurityProtocolType]::Tls12
    $ProgressPreference = 'SilentlyContinue'
    try {
        # Größe und Prüfsumme stehen in stand.json. Passt etwas nicht, wird nichts gestartet.
        $stand = Invoke-RestMethod -UseBasicParsing "$repo/releases/latest/download/stand.json"
        if ($stand -is [string]) { $stand = $stand | ConvertFrom-Json }
        $d = $stand.launcher.datei
        Invoke-WebRequest -UseBasicParsing "$repo/releases/download/$($d.tag)/$($d.name)" -OutFile $neu
    } catch { Fehler "Der Launcher lässt sich gerade nicht laden: $($_.Exception.Message)" }
    if ((Get-FileHash -LiteralPath $neu -Algorithm SHA256).Hash -ne $d.sha256) { Remove-Item -LiteralPath $neu; Fehler 'Die Datei kam beschädigt an. Bitte nochmal versuchen.' }
    $da = $neu
}
Start-Process -FilePath $da -ArgumentList '--projekt', ('"' + $Projekt + '"')
