"""Prueft Doku/neuigkeiten.json: Zu jeder Version von Spiel und Launcher steht dort, was neu ist. Neueste zuerst."""
import json, os, re, sys
W = os.path.dirname(os.path.dirname(os.path.abspath(__file__))); lies = lambda p: open(os.path.join(W, p), encoding="utf-8").read()
alle = json.loads(lies("Doku/neuigkeiten.json")); fehler = []
jetzt = {"spiel": re.search(r"^ProjectVersion=(\S+)", lies("Config/DefaultGame.ini"), re.M).group(1), "launcher": lies("Launcher/VERSION").strip()}
zahl = lambda v: tuple(int(q) for q in v.split("."))
for art, version in jetzt.items():
    l = [n["version"] for n in alle if n["art"] == art]
    if version not in l: fehler.append(f"{art} {version}: kein Eintrag, was neu ist")
    if l != sorted(set(l), key=zahl, reverse=True): fehler.append(f"{art}: nicht neueste zuerst oder doppelt")
    if l and zahl(l[0]) > zahl(version): fehler.append(f"{art} {l[0]} gibt es noch nicht")
for n in alle:
    wer = f"{n['art']} {n['version']}"
    if n["art"] not in jetzt or not re.fullmatch(r"\d{4}-\d\d-\d\d", n["datum"]): fehler.append(f"{wer}: Art oder Datum falsch")
    if not 3 <= len(n["titel"]) <= 60: fehler.append(f"{wer}: Titel fehlt oder ist zu lang")
    if not n["text"] or any(not 10 <= len(t) <= 200 for t in n["text"]): fehler.append(f"{wer}: Text fehlt oder ist zu lang")
if fehler: print("\n".join(fehler)); sys.exit(1)
print(f"OK: {len(alle)} Versionen beschrieben, Spiel {jetzt['spiel']}, Launcher {jetzt['launcher']}")
