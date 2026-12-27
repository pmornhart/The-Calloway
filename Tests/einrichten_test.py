"""Spielt Content/Python/calloway_einrichten.py gegen ein nachgemachtes Unreal durch: Abstuerze an einzelnen Dateien und Fehler in Python
duerfen das Einrichten nie dauerhaft aufhalten. Aufruf: python3 Tests/einrichten_test.py"""
import json
import os
import shutil
import subprocess
import sys
import tempfile

W = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
KIND = r'''
import json, os, sys, types
from unittest.mock import MagicMock
root, absturz, python = sys.argv[1], set(json.loads(sys.argv[2])), set(json.loads(sys.argv[3]))
da = os.path.join(root, "Saved", "da.json")
try: assets = set(json.load(open(da)))
except OSError: assets = set()
def merke(): json.dump(sorted(assets), open(da, "w"))
u = MagicMock(); u.Paths.convert_relative_path_to_full.return_value = root
u.log_error = lambda t: print("FEHLER", t); u.log = lambda t: print("LOG", t); u.log_warning = lambda t: print("WARNUNG", t)
class Task(dict):
    def set_editor_property(self, k, v): self[k] = v
u.AssetImportTask = Task
class SkeletalMesh: pass
u.SkeletalMesh = SkeletalMesh
def holen(liste):
    for t in liste:
        n = os.path.basename(t["filename"])
        if n in absturz: print("ABSTURZ", n); sys.stdout.flush(); os._exit(3)
        if n in python: raise RuntimeError("kaputt " + n)
        assets.add(t["destination_path"] + "/" + os.path.splitext(n)[0])
        if n.startswith("SK_"): assets.add(t["destination_path"] + "/" + os.path.splitext(n)[0] + "_Skeleton")
    merke()
werk = u.AssetToolsHelpers.get_asset_tools.return_value; werk.import_asset_tasks = holen
def lege(name, ordner, *a): assets.add(f"{ordner}/{name}"); merke(); return MagicMock()
werk.create_asset = lege
E = u.EditorAssetLibrary; E.does_asset_exist = lambda p: p in assets
def weg(p): assets.discard(p); merke()
E.delete_asset = weg
sys.modules["unreal"] = u; sys.dont_write_bytecode = True
exec(compile(open(os.path.join(root, "Content", "Python", "calloway_einrichten.py"), encoding="utf-8").read(), "einrichten", "exec"), {"__name__": "__main__"})
'''


def lauf(root, absturz=(), python=()):
    e = subprocess.run([sys.executable, "-c", KIND, root, json.dumps(list(absturz)), json.dumps(list(python))], capture_output=True, text=True)
    with open(os.path.join(root, "Saved", "Einrichten-lauf.txt"), encoding="ascii") as z:
        wort = z.read()  # nur darauf hoert Calloway.ps1
    assert (wort == "fertig") == ("EINRICHTEN FERTIG" in e.stdout) and wort in ("laeuft", "fertig"), wort
    return wort == "fertig", e.stdout, e.stderr


def baue(modelle):
    root = tempfile.mkdtemp()
    shutil.copytree(os.path.join(W, "Content", "Python"), os.path.join(root, "Content", "Python"), ignore=shutil.ignore_patterns("__pycache__"))
    for ordner, dateien in (("Modelle", modelle), ("Stimmen", ["VO_%03d.ogg" % i for i in range(130)]), ("Texturen", ["T_X.jpg"]), ("Bilder", []), ("Sounds", ["Regen.ogg"])):
        os.makedirs(os.path.join(root, "Rohdaten", ordner))
        for d in dateien:
            with open(os.path.join(root, "Rohdaten", ordner, d), "w") as f:
                f.write(d)
    return root


def bis_fertig(root, hoechstens, **wie):
    for n in range(1, hoechstens + 1):
        ok, aus, err = lauf(root, **wie)
        if ok:
            return n, aus
        assert "ABSTURZ" in aus, aus[-1500:] + err[-3000:]
    raise AssertionError("wird nie fertig")


UNREAL = r"""#!/bin/bash
# Wie das echte: Zeilen von unreal.log fehlen in der Ausgabe, zu sehen sind nur wichtigere
W="$(dirname "$0")"; P="$W/../../.."; n=$(( $(cat "$W/zahl" 2>/dev/null || echo 0) + 1 )); echo $n > "$W/zahl"
echo "[1][  0]LogPythonScriptCommandlet: Display: Running Python script"
tu=$(sed -n "${n}p" "$W/plan")
case "$tu" in
  gut) printf fertig > "$P/Saved/Einrichten-lauf.txt"; exit 0;;
  rot) printf fertig > "$P/Saved/Einrichten-lauf.txt"; echo "[1][  0]LogX: Error: etwas Fremdes"; exit 1;;
  eigen) printf fertig > "$P/Saved/Einrichten-lauf.txt"; echo "[1][  0]LogPython: Error: Calloway: Bild fehlt"; exit 1;;
  sturz) printf laeuft > "$P/Saved/Einrichten-lauf.txt"; echo "Fatal error"; exit 3;;
  tot) echo "Fatal error"; exit 3;;
esac
"""


def powershell(plan, gut, laeufe, merker):
    """Laesst Lege-InhalteAn wirklich laufen, gegen ein Unreal, das nach Plan durchkommt oder abstuerzt"""
    root = tempfile.mkdtemp()
    shutil.copytree(os.path.join(W, "Skripte"), os.path.join(root, "Skripte"))
    bin_ = os.path.join(root, "Engine", "Binaries", "Win64")
    os.makedirs(bin_)
    os.makedirs(os.path.join(root, "Saved"))
    with open(os.path.join(root, "Saved", "Einrichten-lauf.txt"), "w") as f:
        f.write("fertig")  # Rest vom letzten Mal, darf nie zaehlen
    with open(os.path.join(bin_, "plan"), "w") as f:
        f.write("\n".join(plan) + "\n")
    with open(os.path.join(bin_, "UnrealEditor-Cmd.exe"), "w") as f:
        f.write(UNREAL)
    os.chmod(os.path.join(bin_, "UnrealEditor-Cmd.exe"), 0o755)
    ruf = f". '{root}/Skripte/Calloway.ps1'; $e = [pscustomobject]@{{ Pfad = '{root}' }}; $r = Lege-InhalteAn $e; Write-Host \"ERGEBNIS $($r -eq $true) $(@($r).Count)\""
    a = subprocess.run([PWSH, "-NoProfile", "-Command", ruf], capture_output=True, text=True, env={**os.environ, "CALLOWAY_LAUNCHER": "1", "DOTNET_SYSTEM_GLOBALIZATION_INVARIANT": "1"})
    with open(os.path.join(bin_, "zahl")) as f:
        zahl = int(f.read())
    da = os.path.exists(os.path.join(root, "Saved", "Inhalte-fertig.txt"))
    assert f"ERGEBNIS {gut} 1" in a.stdout and zahl == laeufe and da == merker, (plan, zahl, da, a.stdout[-1500:], a.stderr[-1500:])
    shutil.rmtree(root)


PWSH = os.environ.get("CALLOWAY_PWSH") or shutil.which("pwsh")


def main():
    if PWSH:
        powershell(["gut"], True, 1, True)  # der haeufigste Fall: ein Lauf, fertig
        powershell(["sturz", "sturz", "sturz", "sturz", "gut"], True, 5, True)
        powershell(["rot"], True, 1, True)
        powershell(["eigen", "gut"], True, 2, True)
        powershell(["eigen", "eigen"], True, 2, False)
        powershell(["tot"] * 3, False, 3, False)
        powershell(["sturz"] * 10, False, 10, False)
        print("Einrichten: Lege-InhalteAn in PowerShell geprueft")
    else:
        print("Einrichten: kein PowerShell da, Lege-InhalteAn nicht geprueft (CALLOWAY_PWSH setzen)")
    modelle = ["SM_%02d.fbx" % i for i in range(90)] + ["SK_Eins.fbx", "SK_Zwei.fbx"]
    root = baue(modelle)
    n, aus = bis_fertig(root, 1)
    assert "92 von 92 Modelldateien" in aus and "nicht geklappt: Traceback" not in aus.replace("ergraut", ""), [z for z in aus.split("\n") if "geklappt" in z or "Error" in z][:9]
    n, aus = bis_fertig(root, 1)
    assert "0 von 92 Modelldateien sind neu" in aus  # beim zweiten Mal ist nichts mehr zu tun
    shutil.rmtree(root)
    root = baue(modelle)  # eine Figur, ein Modell und eine Stimme reissen Unreal jedes Mal mit
    n, aus = bis_fertig(root, 10, absturz=("SK_Eins.fbx", "SM_40.fbx", "VO_050.ogg"))
    da = json.load(open(os.path.join(root, "Saved", "da.json")))
    assert "/Game/Modelle/SM_89" in da and "/Game/Modelle/SK_Zwei" in da and "/Game/Modelle/SK_Eins" not in da and "/Game/Stimmen/VO_129" in da
    assert "sind nicht angekommen: SK_Eins.fbx, SM_40.fbx" in aus, aus[-900:]
    with open(os.path.join(root, "Rohdaten", "Modelle", "SM_40.fbx"), "w") as f:
        f.write("neue Fassung")
    bis_fertig(root, 1, absturz=("SK_Eins.fbx",))  # die neue Fassung wird wieder versucht
    assert "/Game/Modelle/SM_40" in json.load(open(os.path.join(root, "Saved", "da.json")))
    shutil.rmtree(root)
    root = baue(modelle)
    bis_fertig(root, 1, python=("SM_10.fbx",))  # Fehler in Python halten gar nichts auf
    shutil.rmtree(root)
    print("Einrichten: haelt Abstuerze und Fehler aus,", n, "Anlaeufe bei drei kaputten Dateien")


if __name__ == "__main__":
    main()
