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
    return "EINRICHTEN FERTIG" in e.stdout, e.stdout, e.stderr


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


def main():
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
