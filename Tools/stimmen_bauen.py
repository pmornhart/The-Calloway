#!/usr/bin/env python3
"""Laesst alle Sprachzeilen aus Story/stimmen.json von ElevenLabs sprechen.

Ergebnis: Rohdaten/Stimmen/VO_<id>.wav, Einrichten.bat holt sie ins Spiel.
Schluessel: Umgebungsvariable ELEVENLABS_API_KEY (Stimmen.bat fragt danach, gespeichert wird er nirgends).
Jede Figur bekommt eine feste eigene Stimme (Story/besetzung.json, Feld "stimme" = Stimmen-ID fuer eigene Wahl).
Regie: Steht eine Zeile in Story/regie.json, wird diese Fassung gesprochen (mit Anweisungen wie [softly] oder [short pause]).
Das verstehen nur die Modelle eleven_v3 und eleven_v4; bei anderen Modellen wird der reine Text gesprochen.
Fertige Dateien werden uebersprungen, ein abgebrochener Lauf macht also einfach weiter.
"""
import argparse, concurrent.futures, hashlib, json, os, re, sys, time, urllib.error, urllib.parse, urllib.request, wave

WURZEL = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
ZIEL = os.path.join(WURZEL, "Rohdaten", "Stimmen")
RATE = 24000


def anfrage(adresse, schluessel, pfad, daten=None, versuche=4):
    # Der Schluessel geht nur verschluesselt raus; unverschluesselt nur an den eigenen Rechner (Testserver).
    if not re.match(r"https://|http://(127\.0\.0\.1|localhost)(:\d+)?(/|$)", adresse):
        sys.exit("Die Adresse muss mit https:// beginnen.")
    kopf = {"xi-api-key": schluessel, "Accept": "*/*"}
    if daten is not None:
        kopf["Content-Type"] = "application/json"
    for n in range(versuche):
        try:
            req = urllib.request.Request(adresse + pfad, data=None if daten is None else json.dumps(daten).encode("utf-8"), headers=kopf)
            with urllib.request.urlopen(req, timeout=120) as antwort:  # nosec B310 - Adresse ist oben auf https geprueft
                return antwort.read()
        except urllib.error.HTTPError as e:
            text = e.read().decode("utf-8", "replace")[:300]
            if e.code in (429, 500, 502, 503, 504) and n + 1 < versuche:
                time.sleep(3 * (n + 1))
                continue
            raise RuntimeError(f"ElevenLabs meldet {e.code}: {text}") from None
        except urllib.error.URLError as e:
            if n + 1 < versuche:
                time.sleep(3 * (n + 1))
                continue
            raise RuntimeError(f"Keine Verbindung zu ElevenLabs: {e.reason}") from None


def alle_stimmen(adresse, schluessel):
    stimmen, marke = [], None
    while True:
        q = {"page_size": 100}
        if marke:
            q["next_page_token"] = marke
        seite = json.loads(anfrage(adresse, schluessel, "/v2/voices?" + urllib.parse.urlencode(q)))
        stimmen += seite.get("voices", [])
        marke = seite.get("next_page_token")
        if not seite.get("has_more") or not marke:
            return stimmen


def alter_gruppe(jahre):
    return "young" if jahre < 35 else "middle_aged" if jahre < 60 else "old"


def besetzen(besetzung, stimmen):
    """Feste, wiederholbare Zuordnung: gleiches Geschlecht, moeglichst gleiches Alter, Hauptrollen ohne Doppelung."""
    def passt(st, rolle, streng):
        etikett = st.get("labels") or {}
        g = (etikett.get("gender") or "").lower()
        if g and g != ("female" if rolle["geschlecht"] == "w" else "male"):
            return False
        a = (etikett.get("age") or "").lower().replace(" ", "_").replace("-", "_")
        return not streng or not a or a == alter_gruppe(rolle["alter"])
    vergeben, plan = {}, {}
    for name, rolle in besetzung.items():          # wichtigste Rollen zuerst
        if rolle.get("stimme"):
            plan[name] = rolle["stimme"]
            vergeben[rolle["stimme"]] = vergeben.get(rolle["stimme"], 0) + 1
            continue
        beste = None
        for wahl in ([s for s in stimmen if passt(s, rolle, True)], [s for s in stimmen if passt(s, rolle, False)], stimmen):
            if not wahl:
                continue
            start = int(hashlib.sha1(name.encode("utf-8"), usedforsecurity=False).hexdigest(), 16) % len(wahl)
            kandidat = min(wahl[start:] + wahl[:start], key=lambda s: vergeben.get(s["voice_id"], 0))
            if beste is None or vergeben.get(kandidat["voice_id"], 0) < vergeben.get(beste["voice_id"], 0):
                beste = kandidat          # lieber eine freie Stimme mit anderem Alter als eine doppelte
            if not vergeben.get(beste["voice_id"], 0):
                break
        plan[name] = beste["voice_id"]
        vergeben[beste["voice_id"]] = vergeben.get(beste["voice_id"], 0) + 1
    return plan


def main():
    p = argparse.ArgumentParser(description=__doc__.split("\n")[0])
    p.add_argument("--probe", type=int, default=0, help="nur die ersten N Zeilen sprechen (Hoerprobe)")
    p.add_argument("--nur", default="", help="nur diese Figur, z. B. --nur Lucian")
    p.add_argument("--modell", default="eleven_v4", help="eleven_v4 und eleven_v3 spielen die Regie, aeltere Modelle sprechen den reinen Text")
    p.add_argument("--gleichzeitig", type=int, default=2)
    p.add_argument("--plan", action="store_true", help="nur zeigen, was gesprochen wuerde und wie viele Zeichen das kostet")
    p.add_argument("--adresse", default="https://api.elevenlabs.io", help=argparse.SUPPRESS)
    a = p.parse_args()

    zeilen = json.load(open(os.path.join(WURZEL, "Story", "stimmen.json"), encoding="utf-8"))
    besetzung = json.load(open(os.path.join(WURZEL, "Story", "besetzung.json"), encoding="utf-8"))
    fehlt = sorted({z["sprecher"] for z in zeilen} - set(besetzung))
    if fehlt:
        sys.exit("In Story/besetzung.json fehlen: " + ", ".join(fehlt))
    if a.nur:
        zeilen = [z for z in zeilen if z["sprecher"] == a.nur]
    if a.probe:
        zeilen = zeilen[: a.probe]
    os.makedirs(ZIEL, exist_ok=True)
    # Aufnahmen aus dem Repo liegen als .ogg da. Beides zaehlt als fertig, sonst wuerde doppelt bezahlt.
    offen = [z for z in zeilen if not any(os.path.exists(os.path.join(ZIEL, z["id"] + e)) for e in (".wav", ".ogg"))]
    regie = {}
    if a.modell.startswith(("eleven_v3", "eleven_v4")) and os.path.exists(os.path.join(WURZEL, "Story", "regie.json")):
        regie = json.load(open(os.path.join(WURZEL, "Story", "regie.json"), encoding="utf-8"))
    sprechtext = lambda z: regie.get(z["id"], z["text"])
    zeichen = sum(len(sprechtext(z)) for z in offen)
    print(f"{len(zeilen)} Zeilen, davon {len(offen)} noch offen, das sind {zeichen} Zeichen" + (f" (mit Regie fuer {sum(z['id'] in regie for z in offen)} Zeilen)." if regie else "."))
    if a.plan or not offen:
        return 0

    schluessel = os.environ.get("ELEVENLABS_API_KEY") or ("ueber-proxy" if os.environ.get("CLAUDE_CODE_REMOTE") else "")
    if not schluessel:
        sys.exit("Kein Schluessel: Stimmen.bat starten oder ELEVENLABS_API_KEY setzen.")
    try:
        stimmen = alle_stimmen(a.adresse, schluessel)
    except RuntimeError as e:
        sys.exit(str(e))
    if not stimmen:
        sys.exit("In deinem ElevenLabs-Konto sind keine Stimmen. Dort unter 'Voices' ein paar deutsche Stimmen hinzufuegen.")
    menge = {}
    for z in json.load(open(os.path.join(WURZEL, "Story", "stimmen.json"), encoding="utf-8")):
        menge[z["sprecher"]] = menge.get(z["sprecher"], 0) + len(z["text"])
    besetzung = dict(sorted(besetzung.items(), key=lambda kv: -menge.get(kv[0], 0)))
    plan = besetzen(besetzung, stimmen)
    namen = {s["voice_id"]: s.get("name", "?") for s in stimmen}
    for name in list(besetzung)[:6]:
        print(f"  {name}: {namen.get(plan[name], plan[name])}")

    def sprich(z):
        pfad = os.path.join(ZIEL, z["id"] + ".wav")
        roh = anfrage(a.adresse, schluessel, f"/v1/text-to-speech/{plan[z['sprecher']]}?output_format=pcm_{RATE}",
                      {"text": sprechtext(z), "model_id": a.modell, "language_code": "de"})
        if len(roh) < RATE // 5:
            raise RuntimeError("Antwort war leer")
        with wave.open(pfad + ".teil", "wb") as w:
            w.setnchannels(1); w.setsampwidth(2); w.setframerate(RATE); w.writeframes(roh)
        os.replace(pfad + ".teil", pfad)

    fertig = fehler = 0
    with concurrent.futures.ThreadPoolExecutor(max(1, a.gleichzeitig)) as pool:
        lauf = {pool.submit(sprich, z): z for z in offen}
        for f in concurrent.futures.as_completed(lauf):
            try:
                f.result(); fertig += 1
            except Exception as e:                      # eine kaputte Zeile haelt den Rest nicht auf
                fehler += 1
                if fehler <= 5:
                    print(f"  Fehler bei {lauf[f]['id']}: {e}")
                if fehler == 5 and fertig == 0:
                    print("Abbruch: nichts geht durch. Schluessel, Guthaben und Tarif pruefen.")
                    pool.shutdown(cancel_futures=True); return 1
            if (fertig + fehler) % 50 == 0:
                print(f"  {fertig + fehler} von {len(offen)} ...")
    print(f"Fertig: {fertig} gesprochen, {fehler} Fehler. Dateien in Rohdaten/Stimmen.")
    return 1 if fehler else 0


if __name__ == "__main__":
    sys.exit(main())
