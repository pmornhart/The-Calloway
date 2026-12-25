# Stand: The Calloway (Übergabe 2026-12-25)

**Was es ist:** Gangsterboss-Story-Game mit eigener Geschichte. Unreal Engine 5 (C++), Third-Person, offene Stadt Port Halden, Held Lucian Calloway. Mindestens 40 Stunden Spielzeit, immer gleich leicht.

## Aktueller Stand
- **Spielkern fertig und getestet** (`Source/TheCalloway/Core`, ohne Unreal): 29 Story-Missionen in 8 Kapiteln, 3 Enden, 530 weitere Missionen (Bezirkskriege, Aufträge, Treue, 60 Geschäfte, Kopfgelder, Kurier, 12 Coups, Rennen, Kampfabende), 12 Bezirke, 60 Orte, 120 Buchseiten, Speichern, Routenplanung.
- `Tests/pruefen.sh`: alles grün (6 Mio. Prüfungen). Simulierte Spielzeit **41,9 h** (nur Story mit Pflicht-Bezirken 7,3 h). Mehr als die Hälfte davon ist Fahren, Nebenmissionen sind aus Bausteinen gebaut.
- **Unreal-Teil geschrieben, in Unreal noch nie gebaut:** Stadt (32×24 Felder, prozedural), Figuren, Kampf, Wagen, Verkehr, Telefon, Karte, Navi, Anzeige. `Tests/ue_pruefen.sh` prüft Schreibweise und Typen gegen eine Attrappe (`Tests/ue_attrappe/ue.h`), das ersetzt keinen echten Build. Die Prüfung achtet auch darauf, dass alles, was der Code nur über den Namen lädt, in `Config/DefaultGame.ini` fürs fertige Paket eingetragen ist.
- **Offene Stadt fertig geschrieben:** Daten in `Story/stadt.txt`, Kern in `Core/CallowayStadt.cpp`, geprüft mit den Tests `stadt` und `waffe0` bis `waffe5`. 20 Läden, 6 Waffen (alle auf 3 % gleich schnell, die Schussfolgen sind per Simulation abgestimmt, nicht von Hand ändern), 8 Wagen, 22 Kleidungsstücke, 12 Verstecke, Polizei mit 3 Stufen (schießt nie, ruht in Missionskämpfen), 4 Arten Anrufe, 12 Arten endloser Aufträge. Speicherformat 4, alte Stände (2 und 3) laden weiter: `Tests/staende` nie ändern. Unreal-Seite: Ladenmenü, Versteck, Garage, Stadt-App, Streifen, Waffenanzeige. Nur gegen die Attrappe geprüft.
- **Handy, Wohnungen und Clubs fertig geschrieben** (Daten `Story/handy.txt`, Kern `Core/CallowayHandy.cpp`, Test `handy`): 15 Chats, 28 Beiträge im Netzwerk „Hafenblick“, 5 Radiosender, 8 Wohnungen, 6 Clubs. Ein Abend sind 600 Sekunden, Miete macht nie Schulden, nichts davon macht stärker. Texte werden nicht gesprochen. Bilder zu Beiträgen: `Rohdaten/Bilder/<Kennung>.jpg`, ohne Bild eine Farbfläche (noch gibt es keine). Unreal-Seite nur gegen die Attrappe geprüft.
- **Szenenkamera** in `CallowayMode.cpp` (`Frame`, `FrameCall`, `Shot`): Totale, Schuss und Gegenschuss, Telefonate mit vier Einstellungen, auch im Wagen, mit langsamer Fahrt. Die Haltung mit Handy am Ohr und ein Handy-Modell fehlen im Spiel noch.
- **Klang:** Regen, Stadt, Hafen, Bahnhof, Menschen, Fabrik, Clubs, Schritte, Schüsse, Motor, Reifen, Türen, Sirene und Donner sind echte Aufnahmen (alle CC0, `Rohdaten/Sounds/QUELLEN.txt`). `UpdateAmbience` in `CallowayMode.cpp` blendet je Bezirk über, dämpft im Wagen und unter Gesprächen und streut Autos, Hupen, Schiffshörner und Donner ein. Künstlich sind noch Musik, Radiosender und kleine Bedientöne. Geprüft nur per Messung, nicht im laufenden Spiel.
- Schon gesprochene Zeilen schützt `Story/stimmen_fest.json`: `story_bauen.py` bricht ab, wenn eine davon verändert wird.
- **Windows-Skripte:** `Einrichten`, `Starten`, `Update`, `Paket`, `Menschen`, `Stimmen` (je `.bat` + `Skripte/*.ps1`). Auf Schreibweise geprüft, auf Windows noch nicht gelaufen.
- **Launcher fertig geschrieben** (`Launcher/`, Go + Wails, ein Programm ohne Installation): laden, fortsetzen, nur Änderungen holen, reparieren, Spielstand sichern und zurückholen, Selbst-Update, Werkstatt mit Hochladen. Logik ohne Fenster getestet (`go test ./...`), Oberfläche im Browser geprüft (`go run ./cmd/browser`). `.github/workflows/launcher.yml` baut und startet ihn auf echtem Windows und legt ein Foto in den Zweig `pruefbilder`. Freigeben: Nummer in `Launcher/VERSION` erhöhen und nach main hochladen, GitHub prüft und veröffentlicht dann von selbst (so gewollt seit 25.12.2026). Ohne neue Nummer wird nur geprüft. Update-Quelle: GitHub Releases, `stand.json` im neuesten Release.
- **Setup-Exe** (`Launcher/cmd/setup`, eigenes Windows-Fenster ohne Wails): holt den Launcher aus dem neuesten Release, prüft die Prüfsumme, startet ihn. Zeigt wie der Launcher Prozent, Menge, Tempo und Restzeit (gemeinsame Messung in `Launcher/tempo`). Bild ohne Windows: `go run ./cmd/setup -aus bild.png`. Ohne Freigabe prüfen: `cmd/probehaus` plus `--probe http://127.0.0.1:8099`, so läuft auch die Prüfung auf GitHub. Freigegeben ist Version 0.1.0.
- **Stimmen:** 1665 Zeilen, 81.377 Zeichen, 94 Sprecher. Davon werden gerade die 1572 Zeilen der Geschichte aufgenommen, die 93 der offenen Stadt kommen danach. ElevenLabs hat ein Tageslimit, es geht dann am nächsten Tag weiter. ElevenLabs ist als Anbindung in Claude verbunden. Entschieden ist „gleiche Stimme mit Regie“: Jede Zeile bekommt Anweisungen in eckigen Klammern (`Story/regie.json`, geprüft von `Tools/regie_pruefen.py`), gesprochen mit dem Modell `eleven_v4`. Die erste Szene `heimkehr` (14 Zeilen) ist so aufgenommen und per Spracherkennung geprüft. 911 Aufnahmen liegen als `Rohdaten/Stimmen/VO_*.ogg` im Repo (WAV bleibt ausgeschlossen). `stimmen_bauen.py` erkennt beide Endungen als fertig. Alle 94 Figuren haben eine feste eigene Stimme in `Story/besetzung.json` (Feld `stimme`).
- `Tools/stimmen_bauen.py` (Weg mit eigenem Schlüssel) spricht dieselbe Regie-Fassung. Getestet mit `Tests/stimmen_test.py` gegen einen nachgebauten Server, noch nie gegen den echten.
- **Echte Menschen:** `Content/Python/calloway_menschen.py` legt 12 Hauptfiguren als MetaHumans an (Unreal 5.8+). Nach Epics Anleitung geschrieben, in Unreal noch nicht gelaufen. Das Spiel sucht `/Game/Personen/<Name>/BP_<Name>` und nimmt sonst die Standardfigur.
- Bilder in `Doku/Bilder`: Straße, Penthouse und Schuldbuch sind in Blender gerendert, das Porträt von Lucian kommt aus einem KI-Bildgenerator (die alten 3D-Porträts sind raus, Augen und Haut wirkten künstlich). Handbuch `Doku/The-Calloway-Handbuch.docx` ist gebaut, seine Spielzeit-Grafik holt sich die Zahlen aus der Simulation. Fortschrittsseite: Artifact „The Calloway Fortschritt“.
- **GitHub:** Repo `pmornhart/The-Calloway` ist angelegt und als `origin` verbunden. Öffentlich. Der VibeWorks-Repo-Check (`.github/workflows/vibeworks-check.yml`) läuft bei jedem Hochladen mit.

## Offen / Nächste Schritte
1. **Erster echter Build auf dem Windows-PC** (`Einrichten.bat`). Fehler aus `Saved\Logs\Einrichten-Build.log` beheben. Erst danach gibt es echte Bilder aus dem Spiel.
2. `Menschen.bat` in Unreal 5.8/5.9 ausprobieren: Namen der Körperwerte (Height, Muscularity, Fat), Pfad des gebauten Blueprints und Kleidung prüfen. Gesichter werden von Hand gewählt in MetaHuman Creator.
3. Stimmen: Regie ist fertig (`Story/regie.json`). Restliche Zeilen über die Anbindung sprechen lassen (eine Zeile je Aufruf, nie doppelt senden, das kostet doppelt). Neue Aufnahmen als OGG (Vorbis, Mono, `-q:a 5`) ins Repo legen, Zahl in `ANLEITUNG.txt` nachziehen. Die 911 vorhandenen Aufnahmen sind per Spracherkennung abgehört, keine ist abgeschnitten. Bei 25 Sätzen klingt „Sie“ am Anfang für die Erkennung wie „Die“ oder ähnlich. Zweifelhaft und von Hand anzuhören: VO_6defd063f2, VO_63471d9c3c, VO_d56ee2a2a1, VO_b992e2d94a, VO_b47fdfb85d, VO_86dcbfe6db, VO_342c8c0b6a, VO_efddb9d11e. Neue Aufnahmen genauso prüfen.
4. City Sample (kostenlos auf Fab) für Häuser in Kinoqualität einbauen. Bisher eigene prozedurale Stadt.
5. Lippenbewegung zu den Stimmen (MetaHuman Audio Driven Animation), Zwischensequenzen, mehr Abwechslung in den Nebenmissionen.
6. **Offene Stadt im echten Spiel ausprobieren** (nach dem ersten Build): Lage der Ladentüren, Verhalten der Streifen, Sitz von Hut und Schuhen, Lesbarkeit der Menüs.
7. **Launcher:** Erste Spielversion hochladen (geht erst nach dem ersten echten Build), dann Installieren und Update einmal mit dem richtigen Spiel ausprobieren. Der Launcher ist nicht signiert.

## Wichtige Infos
- Story ändern: Textdateien in `Story/`, dann `python3 Tools/story_bauen.py` (`--check` prüft nur).
- Sprach-IDs sind `VO_<sha1 der Zeile, 10 Zeichen>`, Dateien `Rohdaten/Stimmen/VO_*.ogg` (oder `.wav`), im Spiel `/Game/Stimmen`.
- Speicherformat „CALLOWAY 4“ (lädt auch 2 und 3), Datei `Saved/SaveGames/Calloway.sav`.
- Unreal 5.9 braucht Visual Studio 2022 17.14+ und Windows SDK 10.0.22621+.
- In der Cloud lässt sich Unreal nicht bauen. Dort nur Spielkern, Tests, Skripte, Doku.

## Vorgaben
- Repo öffentlich (Entscheidung vom 24.12.2026), Update-Funktion ja, „Verfasst mit Claude 🤖“ ja, kein Proxmox.
- Grafik: echte Menschen, keine Billig-Optik. Augen nicht zu groß und nicht starrend.
- **Story-Szenen sind eine Mischung** (Entscheidung vom 25.12.2026): Grundlage sind Echtzeit-Szenen im Spiel mit den Spielfiguren und eigener Kameraführung. Ein wenig KI ist erlaubt, muss aber in der Grafik des Spiels aussehen, nie wie ein eigener Film. Der KI-Clip vom Telefonat ist nur Stilvorlage.
- Mindestens 40 Stunden reine Spielzeit, offene Welt, immer gleich leicht.
- Doku bei jeder Änderung mitziehen (Word mit Bildern, ANLEITUNG.txt), Lieferung als ZIP, Bedienung per `.bat`, `Update.bat` behält Spielstände.

Diese Datei wird beim Arbeiten aktuell gehalten.
