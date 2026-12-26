"""Hat jedes Fach jedes Hausmodells ein Material? Liest die Fachnamen aus den FBX-Dateien und sucht M_<Fach> in calloway_orte.py und calloway_einrichten.py.
Zaehlt nebenbei die Faecher, denn jedes Fach kostet die Grafikkarte einen eigenen Aufruf. Aufruf: python3 Tests/faecher_pruefen.py"""
import glob
import os
import re
import sys

W = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
sys.path.insert(0, os.path.join(W, "Content", "Python")); sys.dont_write_bytecode = True
import calloway_orte as orte  # noqa: E402

HOECHSTENS = 28  # Faecher je Modell


def main():
    text = open(os.path.join(W, "Content", "Python", "calloway_einrichten.py"), encoding="utf-8-sig").read()
    # Namen stehen dort als "M_X" oder in den Listen, vor die erst die Schleife "M_" setzt
    namen = set(re.findall(r'"M_(\w+)"', text)) | set(orte.STOFF) | {"BlinkerL", "BlinkerR"}
    for teil in re.findall(r"for name, farbe, rau, metall in \((.*?)\):\n\s+einfach\(\"M_\" \+ name", text, re.S):
        namen |= set(re.findall(r'\("(\w+)"', teil))
    # Dazu alle uebrigen Modelle, die als Moebel in den Haeusern stehen
    tabelle = open(os.path.join(W, "Source", "TheCalloway", "Core", "OrteData.inl"), encoding="utf-8-sig").read()
    moebel = set(re.findall(r'"(SM_\w+)"', tabelle[tabelle.index("kModelle[]"):].split("};")[0]))
    fehler = modelle = 0
    for pfad in sorted(glob.glob(os.path.join(W, "Rohdaten", "Modelle", "SM_*.fbx"))):
        name = os.path.basename(pfad)[:-4]
        if not name.startswith(("SM_Haus_", "SM_Innen_", "SM_Tuer_", "SM_M_")) and name not in moebel:
            continue
        faecher = {f.decode() for f in re.findall(rb"(\w+)\x00\x01Material", open(pfad, "rb").read())}; modelle += 1
        offen = sorted(f for f in faecher if f not in namen and not f.startswith("Scheibe"))
        if offen or not faecher:
            fehler += 1; print(f"FEHLER: {name}: kein Material fuer {', '.join(offen) or 'irgendein Fach'}")
        if len(faecher) > HOECHSTENS:
            fehler += 1; print(f"FEHLER: {name}: {len(faecher)} Faecher, hoechstens {HOECHSTENS}")
    if modelle < 200:
        fehler += 1; print(f"FEHLER: nur {modelle} Hausmodelle gefunden")
    print(f"{'NICHT OK' if fehler else 'OK'} (faecher): {modelle} Hausmodelle, jedes Fach auf ein Material geprueft, {fehler} Fehler")
    return bool(fehler)


if __name__ == "__main__":
    sys.exit(main())
