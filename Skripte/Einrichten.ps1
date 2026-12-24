# Einrichten.ps1 - baut The Calloway auf diesem PC: Engine suchen, Figuren holen, bauen, Materialien und Sounds anlegen
. (Join-Path $PSScriptRoot 'Calloway.ps1')
Titel 'The Calloway einrichten'
$engine = Brauche-Engine
Pruefe-VisualStudio
Hole-Figuren $engine
Baue-Editor $engine
Titel 'Materialien, Sounds und Stimmen anlegen'
if (Starte-Python $engine (Join-Path $Projekt 'Content\Python\calloway_einrichten.py') 'Einrichten-Inhalte') { Write-Host 'Inhalte fertig.' -ForegroundColor Green }
Write-Host ''
Write-Host 'Fertig. Spiel starten mit Starten.bat.' -ForegroundColor Green
Write-Host 'Echte Menschen (MetaHuman) kommen mit Menschen.bat dazu, siehe ANLEITUNG.txt.'
Ende 0
