"""Heisst jedes Bauteil einer Unreal-Klasse anders?

Unreal legt jede Klasse schon beim Laden einmal an. Zwei Bauteile mit demselben Namen sind dort ein sofortiger Absturz, und die Attrappe in Tests/ue_attrappe merkt davon nichts.
Aufruf: python3 Tests/bauteile_pruefen.py [Ordner]
"""
import glob
import os
import re
import sys

Q = sys.argv[1] if len(sys.argv) > 1 else os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "Source", "TheCalloway")
VON_UNREAL = {"collisioncylinder", "charmovecomp", "charactermesh0", "arrow"}  # bringt ACharacter schon mit
RUF = re.compile(r"\b(?:CreateDefaultSubobject\s*<[^>]*>|Part)\s*\(")
fehler = anzahl = 0


def melde(wo, text):
    global fehler
    fehler += 1
    print(f"FEHLER {wo}: {text}")


def rumpf(t, ab):
    """Text zwischen der naechsten { und ihrer }"""
    a = t.index("{", ab)
    tief = 0
    for m in re.finditer(r'"(?:[^"\\\n]|\\.)*"|[{}]', t[a:]):
        tief += {"{": 1, "}": -1}.get(m.group(), 0)
        if not tief:
            return t[a:a + m.end()]
    return t[a:]


for p in sorted(glob.glob(os.path.join(Q, "*.cpp"))):
    t = re.sub(r"//[^\n]*", "", open(p, encoding="utf-8-sig").read())
    name = os.path.basename(p)
    for m in re.finditer(r"^(\w+)::\1\s*\(", t, re.M):  # der Konstruktor
        k = rumpf(t, m.end())
        namen = []
        for r in RUF.finditer(k):
            rest = k[r.end():]
            fest = re.match(r'\s*TEXT\("([^"]+)"\)\s*\)', rest)
            if fest:
                namen.append(fest.group(1))
            elif re.match(r"\s*H\.Name\s*\)", rest):  # aus der Liste Held
                liste = re.search(r"FHeld Held\[\] = \{(.*?)\};", k, re.S)
                namen += re.findall(r'TEXT\("([^"]+)"\)', liste.group(1)) if liste else []
            else:
                melde(name, f"{m.group(1)}: der Name muss fest dastehen, nicht {rest[:60]!r}")
        anzahl += len(namen)
        klein = [n.lower() for n in namen]  # Unreal unterscheidet Gross und Klein nicht
        for n in sorted(set(namen)):
            if klein.count(n.lower()) > 1:
                melde(name, f"{m.group(1)}: „{n}“ gibt es mehrfach")
            if n.lower() in VON_UNREAL:
                melde(name, f"{m.group(1)}: „{n}“ gehoert schon Unreal")
if anzahl < 20:
    melde("Quellen", f"nur {anzahl} Bauteile gefunden, die Pruefung greift nicht")
print("bauteile:", "OK," if not fehler else f"{fehler} Fehler,", anzahl, "Bauteile")
sys.exit(bool(fehler))
