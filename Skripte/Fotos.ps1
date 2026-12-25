# Fotos.ps1 - baut das Spiel neu, legt Materialien und Bilder an, startet es im Fenster und fotografiert neunzehn feste Szenen nach Saved\Fotos. Der Spielstand bleibt unberührt.
. (Join-Path $PSScriptRoot 'Calloway.ps1')
Titel 'Fotos aus dem Spiel'
$engine = Brauche-Engine
Pruefe-VisualStudio
Hole-Figuren $engine
Baue-Editor $engine
Write-Host 'Lege Materialien und Bilder an (etwa eine Minute) ...'
Starte-Python $engine (Join-Path $Projekt 'Content\Python\calloway_einrichten.py') 'Einrichten-Inhalte' | Out-Null
$ordner = Join-Path $Projekt 'Saved\Fotos'
New-Item -ItemType Directory -Force -Path $ordner | Out-Null
Get-ChildItem -LiteralPath $ordner -File | Where-Object { $_.Extension -in '.png', '.txt' } | Remove-Item -Force
Write-Host 'Das Spiel öffnet sich gleich im Fenster und schließt sich von selbst. Bitte nicht anklicken.'
Write-Host 'Beim ersten Mal baut Unreal dabei Shader, das kann 10 bis 20 Minuten dauern.'
$log = Join-Path $LogOrdner 'Fotos.log'
$p = Start-Process -FilePath (Join-Path $engine.Pfad 'Engine\Binaries\Win64\UnrealEditor.exe') -ArgumentList ('"' + $UProject + '"'), '-game', '-windowed', '-ResX=1920', '-ResY=1080', '-nosplash', '-nosound', '-CallowayFotos', ('-abslog="' + $log + '"') -PassThru
if (-not $p.WaitForExit(45 * 60 * 1000)) { $p.Kill(); Fehler "Das Spiel hat nach 45 Minuten nicht von selbst aufgehört. Protokoll: $log" }
$bilder = @(Get-ChildItem -LiteralPath $ordner -Filter '*.png' -ErrorAction SilentlyContinue)
if ($bilder.Count -lt 19) { Fehler "Nur $($bilder.Count) von 19 Bildern sind da. Protokoll: $log" }
Write-Host "Fertig: 19 Bilder in $ordner" -ForegroundColor Green
# Alles in eine kleine Datei packen, die man in den Chat mit Claude ziehen kann: Bilder als JPG, Bericht und nur die Fehlerzeilen der Protokolle
$packen = Join-Path $env:TEMP ('Calloway-Fotos-' + [Guid]::NewGuid().ToString('N'))
New-Item -ItemType Directory -Force -Path $packen | Out-Null
try {
    Add-Type -AssemblyName System.Drawing
    foreach ($b in $bilder) {
        $bild = [System.Drawing.Image]::FromFile($b.FullName)
        $jpg = New-Object System.Drawing.Bitmap $bild.Width, $bild.Height, ([System.Drawing.Imaging.PixelFormat]::Format24bppRgb)
        $z = [System.Drawing.Graphics]::FromImage($jpg); $z.DrawImage($bild, 0, 0, $bild.Width, $bild.Height); $z.Dispose()
        $jpg.Save((Join-Path $packen ($b.BaseName + '.jpg')), [System.Drawing.Imaging.ImageFormat]::Jpeg); $jpg.Dispose(); $bild.Dispose()
    }
    Copy-Item -LiteralPath (Join-Path $ordner 'bericht.txt') -Destination $packen -ErrorAction SilentlyContinue
    foreach ($name in 'Fotos.log', 'Einrichten-Inhalte.log') {
        $quelle = Join-Path $LogOrdner $name
        if (Test-Path -LiteralPath $quelle) {
            # Ohne Benutzernamen und Rechnernamen, nur was mit dem Spiel zu tun hat
            Get-Content -LiteralPath $quelle | Where-Object { $_ -match 'Error|Warning|Calloway:' -and $_ -notmatch 'LogInit|LogCsv|Login|Token|Account' } | Select-Object -Last 400 |
                ForEach-Object { $_.Replace($env:USERPROFILE, '~').Replace($env:USERPROFILE.Replace('\', '/'), '~').Replace($env:USERNAME, 'nutzer').Replace($env:COMPUTERNAME, 'pc') } | Set-Content -LiteralPath (Join-Path $packen ($name + '.txt')) -Encoding UTF8
        }
    }
    $zip = Join-Path $ordner 'Fotos-fuer-Claude.zip'
    if (Test-Path -LiteralPath $zip) { Remove-Item -LiteralPath $zip -Force }
    Compress-Archive -Path (Join-Path $packen '*') -DestinationPath $zip
    Write-Host 'Diese Datei in den Chat mit Claude ziehen: Fotos-fuer-Claude.zip (der Ordner öffnet sich jetzt).' -ForegroundColor Green
    Start-Process explorer.exe -ArgumentList ('/select,"' + $zip + '"')
}
catch { Write-Host "Das Packen hat nicht geklappt ($($_.Exception.Message)). Die Bilder liegen trotzdem im Ordner." -ForegroundColor Yellow }
finally { Remove-Item -LiteralPath $packen -Recurse -Force -ErrorAction SilentlyContinue }
Ende 0
