"""Macht aus Story/plausch.txt die Tabelle Core/PlauschData.inl. Mit --check wird nur geprüft, ob sie aktuell ist."""
import os
import sys

W = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
GESTEN = {"hand", "beide", "achseln", "zeig", "kinn", "arme_runter", "gefaltet"}


def c(s):
    return '"' + "".join(chr(b) if 32 <= b < 127 and b not in (34, 92, 63) else "\\%03o" % b for b in s.encode("utf-8")) + '"'


def main():
    nr, zeilen = -1, []
    for n, roh in enumerate(open(os.path.join(W, "Story", "plausch.txt"), encoding="utf-8"), 1):
        z = roh.strip()
        if not z or z.startswith("#"):
            continue
        if z == "@":
            nr += 1
            continue
        satz, _, geste = z[3:].rpartition(" | ")
        if z[:3] not in ("A: ", "B: ") or geste not in GESTEN or not satz or nr < 0:
            sys.exit(f"Story/plausch.txt Zeile {n}: nicht verstanden: {z}")
        zeilen.append(f"{{{nr}, {int(z[0] == 'B')}, {c(satz)}, \"{geste}\"}},")
    neu = "// Erzeugt von Tools/plausch_bauen.py aus Story/plausch.txt. Nicht von Hand aendern.\n" + "\n".join(zeilen) + "\n"
    ziel = os.path.join(W, "Source", "TheCalloway", "Core", "PlauschData.inl")
    if "--check" in sys.argv:
        if not os.path.exists(ziel) or open(ziel, encoding="utf-8").read() != neu:
            sys.exit("PlauschData.inl ist alt: python3 Tools/plausch_bauen.py")
    else:
        open(ziel, "w", encoding="utf-8", newline="\n").write(neu)
    print(f"OK (plausch): {nr + 1} Gespraeche, {len(zeilen)} Saetze")


main()
