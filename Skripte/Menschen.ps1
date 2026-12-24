# Menschen.ps1 - öffnet Unreal und legt die echten Menschen (MetaHuman) an. Braucht Unreal 5.8+ und die Epic-Anmeldung im Editor.
. (Join-Path $PSScriptRoot 'Calloway.ps1')
Titel 'Echte Menschen anlegen (MetaHuman)'
$engine = Brauche-Engine
if ($engine.Version -lt [version]'5.8') { Fehler 'Dafür wird Unreal Engine 5.8 oder neuer gebraucht.' }
Write-Host 'Unreal öffnet sich jetzt. Oben rechts bei Epic anmelden, falls gefragt. Das Anlegen dauert etwa 2 Minuten pro Figur.'
Write-Host 'Das Ergebnis steht danach in Saved\Logs\Menschen.txt.'
Start-Process -FilePath (Join-Path $engine.Pfad 'Engine\Binaries\Win64\UnrealEditor.exe') -ArgumentList ('"' + $UProject + '"'), '-ExecCmds="py calloway_menschen.py"'
Ende 0
