Lies zuerst den Projektstand: @STAND.md

# The Calloway

Gangsterboss-Story-Game in Unreal Engine 5 (C++), offene Stadt Port Halden, Third-Person.

- Git-Texte enden mit „Verfasst mit Claude 🤖“. Repo öffentlich: keine persönlichen Daten, Tarife oder Zugänge in Dateien schreiben. Update-Funktion: `Update.bat`. Kein Proxmox.
- Story und alle Texte stehen in `Story/*.txt`. Nach jeder Änderung `python3 Tools/story_bauen.py` (erzeugt `Source/TheCalloway/Core/StoryData.inl` und `Story/stimmen.json`).
- Vor jedem Commit: `Tests/pruefen.sh` (Spielkern) und `Tests/ue_pruefen.sh` (Unreal-Code gegen Attrappe). Bei Änderungen an Shadern zusätzlich `python3 Tests/shader_pruefen.py`.
- Der Spielkern in `Source/TheCalloway/Core` bleibt frei von Unreal, damit er hier testbar ist.
- Schwierigkeit bleibt überall gleich leicht: Der Test `balance` prüft das, nie abschalten.
- `.h`/`.cpp` mit Umlauten und alle `.ps1` als UTF-8 mit BOM. Zu jeder `.ps1` eine `.bat`.
- Bei jeder Programmänderung Doku mitziehen: `README.md`, `ANLEITUNG.txt`, `Doku/The-Calloway-Handbuch.docx` (`python3 Tools/doku_bauen.py`), `STAND.md`.
- Keine Schlüssel oder Passwörter ins Repo. ElevenLabs-Schlüssel nur über `Stimmen.bat` bzw. Umgebungsvariable.
- **Neuigkeiten (Vorgabe von Philip):** Zu jeder neuen Spielversion und jeder neuen Launcher-Version kommt oben in `Doku/neuigkeiten.json` ein Eintrag, was neu ist: kurz, einfaches Deutsch, nichts aus der Geschichte verraten. Der Launcher und die Seite auf GitHub zeigen genau diesen Text. `Tests/neuigkeiten_pruefen.py` schlägt an, wenn er fehlt.
