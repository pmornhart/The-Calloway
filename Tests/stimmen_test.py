#!/usr/bin/env python3
"""Prueft Tools/stimmen_bauen.py gegen einen nachgebauten ElevenLabs-Server auf dem eigenen Rechner.
Arbeitet in einem Wegwerf-Ordner, die echten Aufnahmen in Rohdaten/Stimmen bleiben unberuehrt. Kostet nichts."""
import contextlib, http.server, io, json, os, shutil, sys, tempfile, threading, wave

WURZEL = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
sys.path.insert(0, os.path.join(WURZEL, "Tools"))
import stimmen_bauen  # noqa: E402

gesehen, serverfehler = [], []


def pruefe(stimmt, meldung):
    if not stimmt:
        sys.exit(f"FEHLER (stimmen): {meldung}")


class Server(http.server.BaseHTTPRequestHandler):
    def log_message(self, *a): pass

    def antwort(self, daten, art):
        self.send_response(200); self.send_header("Content-Type", art); self.send_header("Content-Length", str(len(daten))); self.end_headers(); self.wfile.write(daten)

    def do_GET(self):
        if not self.path.startswith("/v2/voices") or self.headers.get("xi-api-key") != "test-schluessel":
            serverfehler.append("unerwartete Anfrage " + self.path)
        stimmen = [{"voice_id": f"stimme{i}", "name": f"Stimme {i}", "labels": {"gender": "male" if i % 2 else "female", "age": ("young", "middle_aged", "old")[i % 3]}} for i in range(12)]
        self.antwort(json.dumps({"voices": stimmen, "has_more": False}).encode(), "application/json")

    def do_POST(self):
        gesehen.append((self.path, json.loads(self.rfile.read(int(self.headers["Content-Length"])))))
        self.antwort(b"\x01\x00" * 6000, "audio/pcm")


def lauf(adresse, *mehr):
    """Startet das Werkzeug wie von der Kommandozeile. Liefert (Rueckgabewert, Ausgabe)."""
    sys.argv = ["stimmen_bauen.py", "--adresse", adresse, *mehr]
    aus = io.StringIO()
    try:
        with contextlib.redirect_stdout(aus):
            return stimmen_bauen.main() or 0, aus.getvalue()
    except SystemExit as e:
        return (e.code if isinstance(e.code, int) else 1), aus.getvalue() + str(e.code)


def main():
    server = http.server.ThreadingHTTPServer(("127.0.0.1", 0), Server)
    hier = f"http://127.0.0.1:{server.server_address[1]}"
    threading.Thread(target=server.serve_forever, daemon=True).start()
    os.environ["ELEVENLABS_API_KEY"] = "test-schluessel"
    with tempfile.TemporaryDirectory() as ordner:
        shutil.copytree(os.path.join(WURZEL, "Story"), os.path.join(ordner, "Story"))
        stimmen_bauen.WURZEL, stimmen_bauen.ZIEL = ordner, os.path.join(ordner, "Rohdaten", "Stimmen")
        zeilen = json.load(open(os.path.join(ordner, "Story", "stimmen.json"), encoding="utf-8"))
        besetzung = json.load(open(os.path.join(ordner, "Story", "besetzung.json"), encoding="utf-8"))
        erste = zeilen[0]; regie = {erste["id"]: "[calm] " + erste["text"]}
        json.dump(regie, open(os.path.join(ordner, "Story", "regie.json"), "w", encoding="utf-8"), ensure_ascii=False)
        wav = lambda z: os.path.join(ordner, "Rohdaten", "Stimmen", z["id"] + ".wav")
        n = 12
        # 1. Neues Modell: die Regie-Fassung geht raus, feste Stimmen aus besetzung.json werden benutzt
        rc, text = lauf(hier, "--probe", str(n)); pruefe(rc == 0, text)
        pruefe(len(gesehen) == n, f"{len(gesehen)} statt {n} Anfragen")
        gesendet = {k["text"] for _, k in gesehen}
        pruefe(regie[erste["id"]] in gesendet and erste["text"] not in gesendet, "Regie-Fassung wurde nicht gesendet")
        pruefe(all(k["model_id"] == "eleven_v4" and k["language_code"] == "de" for _, k in gesehen), "falsches Modell oder falsche Sprache")
        for z in zeilen[:n]:
            pfade = [p for p, k in gesehen if k["text"] == regie.get(z["id"], z["text"])]
            pruefe(len(pfade) == 1, f"{z['id']} wurde {len(pfade)}-mal gesendet")
            fest = besetzung[z["sprecher"]].get("stimme")
            pruefe(not fest or f"/v1/text-to-speech/{fest}?" in pfade[0], f"{z['sprecher']} spricht nicht mit der festen Stimme")
            with wave.open(wav(z)) as w:
                pruefe((w.getnchannels(), w.getsampwidth(), w.getframerate(), w.getnframes()) == (1, 2, 24000, 6000), "WAV hat das falsche Format")
        # 2. Zweiter Lauf: nichts wird doppelt gesprochen (das wuerde doppelt kosten)
        rc, text = lauf(hier, "--probe", str(n)); pruefe(rc == 0 and len(gesehen) == n, "fertige Zeilen wurden erneut gesendet")
        zweite = zeilen[1]; os.rename(wav(zweite), wav(zweite)[:-4] + ".ogg")
        rc, text = lauf(hier, "--probe", str(n)); pruefe(rc == 0 and len(gesehen) == n, "eine Aufnahme als .ogg wurde erneut gesendet")
        # 3. Aelteres Modell: der reine Text geht raus
        os.remove(wav(erste))
        rc, text = lauf(hier, "--probe", "1", "--modell", "eleven_multilingual_v2"); pruefe(rc == 0, text)
        pruefe(gesehen[-1][1] == {"text": erste["text"], "model_id": "eleven_multilingual_v2", "language_code": "de"}, gesehen[-1])
        # 4. Fremde Adresse ohne Verschluesselung wird abgelehnt, bevor der Schluessel rausgeht
        os.remove(wav(erste))
        rc, text = lauf("http://fremd.example", "--probe", "1"); pruefe(rc != 0 and "https" in text, "unverschluesselte Adresse wurde nicht abgelehnt: " + text)
    server.shutdown()
    pruefe(not serverfehler, serverfehler)
    print(f"OK (stimmen): {len(gesehen)} Anfragen an den Testserver, Regie, feste Stimmen, kein doppeltes Senden")


if __name__ == "__main__":
    main()
