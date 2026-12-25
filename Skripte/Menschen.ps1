# Menschen.ps1 - öffnet Unreal und legt die echten Menschen (MetaHuman) an. Braucht Unreal 5.8+ und die Epic-Anmeldung im Editor.
. (Join-Path $PSScriptRoot 'Calloway.ps1')
Titel 'Echte Menschen anlegen (MetaHuman)'
$engine = Brauche-Engine
if ($engine.Version -lt [version]'5.8') { Fehler 'Dafür wird Unreal Engine 5.8 oder neuer gebraucht.' }
Write-Host 'Unreal öffnet sich jetzt und arbeitet von selbst los. Falls der Browser aufgeht: bei Epic anmelden und zustimmen.'
Write-Host 'Das Fenster von Unreal kann dabei minutenlang hängen, das ist normal. Nicht schließen.'
Write-Host 'Wie weit es ist, steht laufend in Saved\Logs\Menschen.txt. Ganz unten steht ENDE, wenn alles durch ist.'
Start-Process -FilePath (Join-Path $engine.Pfad 'Engine\Binaries\Win64\UnrealEditor.exe') -ArgumentList ('"' + $UProject + '"'), '-ExecCmds="py calloway_menschen.py"'
Ende 0
