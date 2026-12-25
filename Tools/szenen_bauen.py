"""Baut aus Story/szenen.txt die Szenenregie Source/TheCalloway/Core/SzenenData.inl. Mit --check nur pruefen."""
import json
import os
import re
import sys

WURZEL = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
ZIEL = os.path.join(WURZEL, "Source/TheCalloway/Core/SzenenData.inl")
KAMERA = ["", "totale", "paar", "schulter", "nah", "gross", "tief", "haende"]


def main():
    zeilen = json.load(open(os.path.join(WURZEL, "Story/stimmen.json"), encoding="utf-8"))
    kern = open(os.path.join(WURZEL, "Source/TheCalloway/Core/CallowaySzene.h"), encoding="utf-8").read()
    worte = set(re.findall(r'Was == "(\w+)"', kern)) | set(re.search(r"GestenNamen\[\w+\] = \{(.*?)\}", kern).group(1).replace('"', "").split(", "))
    fehler, aus = [], {}
    for nr, z in enumerate(open(os.path.join(WURZEL, "Story/szenen.txt"), encoding="utf-8"), 1):
        z = z.strip()
        if not z or z.startswith("#"): continue
        teile = [x.strip() for x in z.split("|")]
        if len(teile) != 4: fehler.append(f"Zeile {nr}: vier Felder erwartet"); continue
        mission, anfang, regie, kamera = teile
        treffer = {x["id"] for x in zeilen if x["mission"] == mission and x["text"].startswith(anfang)}
        if len(treffer) != 1: fehler.append(f"Zeile {nr}: „{anfang}“ passt in {mission} auf {len(treffer)} Sätze"); continue
        for w in regie.split():
            m = re.fullmatch(r"([LP]):(\w+)(@\d+(\.\d+)?)?", w)
            if not m or m.group(2) not in worte: fehler.append(f"Zeile {nr}: „{w}“ kenne ich nicht")
        if kamera not in KAMERA: fehler.append(f"Zeile {nr}: Kamera „{kamera}“ kenne ich nicht")
        k = treffer.pop()
        if k in aus: fehler.append(f"Zeile {nr}: „{anfang}“ steht doppelt")
        aus[k] = (regie, max(0, KAMERA.index(kamera) if kamera in KAMERA else 0))
    if fehler: sys.exit("\n".join(fehler))
    text = "// Erzeugt von Tools/szenen_bauen.py aus Story/szenen.txt. Nicht von Hand aendern. Sortiert nach Kennung.\n" + "".join(f'{{"{k}", "{r}", {c}}},\n' for k, (r, c) in sorted(aus.items()))
    if "--check" in sys.argv:
        if open(ZIEL, encoding="utf-8").read() != text: sys.exit("SzenenData.inl ist veraltet. Bitte Tools/szenen_bauen.py laufen lassen.")
    else: open(ZIEL, "w", encoding="utf-8", newline="\n").write(text)
    print(f"OK (szenen): Regie für {len(aus)} Sätze")


if __name__ == "__main__":
    main()
