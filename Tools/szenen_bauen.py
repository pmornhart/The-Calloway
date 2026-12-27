"""Baut aus Story/szenen.txt die Szenenregie Source/TheCalloway/Core/SzenenData.inl. Mit --check nur pruefen."""
import json
import os
import re
import sys

WURZEL = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
ZIEL = os.path.join(WURZEL, "Source/TheCalloway/Core/SzenenData.inl")
RAEUME = os.path.join(WURZEL, "Source/TheCalloway/Core/RaeumeData.inl")
ART = ["sitzt", "steht", "leer", "reihe"]
KAMERA = ["", "totale", "paar", "schulter", "nah", "gross", "tief", "haende"]


def main():
    zeilen = json.load(open(os.path.join(WURZEL, "Story/stimmen.json"), encoding="utf-8"))
    kern = open(os.path.join(WURZEL, "Source/TheCalloway/Core/CallowaySzene.h"), encoding="utf-8").read()
    worte = set(re.findall(r'Was == "(\w+)"', kern)) | set(re.search(r"GestenNamen\[\w+\] = \{(.*?)\}", kern).group(1).replace('"', "").split(", ")) | {"liest", "leer", "erst_dort", "wind"} | {a + b for a in ("gibt_", "traegt_") for b in ("kiste", "koffer", "umschlag", "akten", "buch", "schluessel", "paket", "schirm")}
    fehler, aus, raeume = [], {}, []
    sprecher = {(x["mission"], x["sprecher"]) for x in zeilen}
    for nr, z in enumerate(open(os.path.join(WURZEL, "Story/szenen.txt"), encoding="utf-8"), 1):
        z = z.strip()
        if not z or z.startswith("#"): continue
        teile = [x.strip() for x in z.split("|")]
        if teile[0] == "raum":
            if len(teile) != 5: fehler.append(f"Zeile {nr}: raum | Mission | Person | Zimmer | {'/'.join(ART)}"); continue
            _, mission, wer, zimmer, art = teile
            if (mission, wer) not in sprecher: fehler.append(f"Zeile {nr}: {wer} spricht nicht in {mission}")
            if not os.path.exists(os.path.join(WURZEL, "Rohdaten/Modelle", f"SM_Raum_{zimmer}.fbx")): fehler.append(f"Zeile {nr}: Zimmer {zimmer} gibt es nicht")
            if art not in ART: fehler.append(f"Zeile {nr}: „{art}“ kenne ich nicht"); continue
            raeume.append((mission, wer, zimmer, ART.index(art))); continue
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
    oktal = lambda s: "".join(chr(b) if b < 128 else f"\\{b:03o}" for b in s.encode("utf-8"))
    zimmer = "// Erzeugt von Tools/szenen_bauen.py aus Story/szenen.txt. Nicht von Hand aendern.\n" + "".join(f'{{"{m}", "{oktal(w)}", "{z}", {a}}},\n' for m, w, z, a in raeume)
    for ziel, inhalt in ((ZIEL, text), (RAEUME, zimmer)):
        if "--check" in sys.argv:
            if open(ziel, encoding="utf-8").read() != inhalt: sys.exit(f"{os.path.basename(ziel)} ist veraltet. Bitte Tools/szenen_bauen.py laufen lassen.")
        else: open(ziel, "w", encoding="utf-8", newline="\n").write(inhalt)
    print(f"OK (szenen): Regie für {len(aus)} Sätze, {len(raeume)} Gespräche in Zimmern")


if __name__ == "__main__":
    main()
