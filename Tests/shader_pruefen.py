"""Uebersetzt alle Bausteine aus Content/Python/calloway_shader.py mit einem echten HLSL-Uebersetzer (glslangValidator), so aehnlich
eingepackt, wie Unreal es mit einem Custom-Knoten macht. Findet Tippfehler und falsche Typen, ersetzt aber keinen Bau in Unreal.
Aufruf: python3 Tests/shader_pruefen.py"""
import os
import re
import shutil
import subprocess
import sys
import tempfile

W = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
sys.path.insert(0, os.path.join(W, "Content", "Python")); sys.dont_write_bytecode = True
import calloway_shader as s  # noqa: E402
import calloway_orte as orte  # noqa: E402

TYP = {"Voll": "float", "Nr": "float", "Hebung": "float", "Rost": "float", "Leib": "float3", "Relief": "float3", "Blut": "float", "Trauer": "float", "Pos": "float3", "Cam": "float3", "Nrm": "float3", "T": "float", "Uv": "float2", "UvA": "float2", "UvB": "float2", "UvC": "float2", "Farbe": "float3", "Stark": "float", "Los": "float", "Ton": "float3", "Ring": "float3", "Lg": "float4", "Feucht": "float", "Regen": "float", "Licht": "float", "Lampen": "float", "Menge": "float",
       "Zenit": "float3", "Horizont": "float3", "Sonne": "float3", "SonneFa": "float3", "Mond": "float3", "Phase": "float", "Wolken": "float", "Sterne": "float", "Tag": "float", "Blitz": "float", "Dunst": "float", "Mitte": "float", "Rand": "float", "Leucht": "float", "Lo": "float3", "Rau": "float", "Seite": "float", "Weg": "float", "MitteS": "float3", "HalbS": "float3", **{f"Loch{i}": "float3" for i in range(1, 7)}, **{f"Beule{i}": "float3" for i in range(1, 9)}}
FLOAT1 = {"STRASSE_RAU", "RINGBAHN_RAU", "GELAENDE_RAU", "BEULEN_RAU", "DACH_RAU", "BODEN_RAU", "FENSTER_RAU", "RASEN_RAU", "LAUB_DECKT", "FERN_RAU", "STAHL_RAU", "FAHRBAHN_RAU", "HAUT_RAU", "REGEN", "DAMPF", "GLAS_DICHTE"}
BLATT = {"PLAKAT", "STADTPLAN", "SCHILD_LICHT", "SCHILD_BLECH", "AUSLAGE", "LAUB", "LAUB_DURCH", "LAUB_DECKT", "KENNZEICHEN"}  # hier ist Bild ein ganzes Bild, sonst eine schon gelesene Farbe
FLOAT4 = {"LAGE"}
FLOAT2 = {"GLAS_BRUCH"}
KEIN = {"BEULEN_KERN", "RASEN", "RINGBAHN", "GELAENDE", "DACH", "ZUFALL", "BELAG", "TROPFEN", "FENSTER", "FERN", "STAHL", "WERK", "FAHRBAHN", "HAUT_HOEHE", "FLAECHE", "MASER", "ZIEGELWAND"}  # nur Vorspann fuer andere


def heraus(code):
    """glslangValidator stolpert ueber Funktionen in einem struct (Absturz, erfundene Rekursion), Unreal nicht. Deshalb hier als freie Funktionen."""
    if "struct Z {" not in code:
        return "", code
    a, b = code.index("struct Z {"), code.index("} z;"); kopf = code[a + 10:b]; rest = code[:a] + code[b + 4:]
    muster = "|".join(sorted(re.findall(r"\b(?:float|float2|float3) (\w+)\((?=float2|int2)", kopf), key=len, reverse=True))
    return re.sub(r"(?<![\w.])(%s)\(" % muster, r"z_\1(", kopf), re.sub(r"\bz\.(%s)\(" % muster, r"z_\1(", rest)


def main():
    if not shutil.which("glslangValidator"):
        print("glslangValidator fehlt (Paket glslang-tools), Shader nicht geprueft"); return 0
    schlecht = zahl = 0
    with tempfile.TemporaryDirectory() as t:
        alle = [(n, c) for n, c in vars(s).items() if n != "FENSTER_WAND"] + [("FENSTER_WAND_" + k, s.FENSTER_WAND.replace("MUSTER", m)) for k, m in s.MUSTER.items()] + [("HAUS_" + k, s.FLAECHE + m) for k, m in orte.MUSTER.items()]
        for name, code in alle:
            if not name.isupper() or not isinstance(code, str) or name in KEIN:
                continue
            for a, b in (("BLOCK", "1.0"), ("GROESSE", ".11"), ("FARBE", ".018,.019,.023"), ("NASS", ".04"), ("STARK", ".16"), ("TROCKEN", ".46"), ("BREITE", "2.6"), ("RAHMEN", ".56"), ("ANTEIL", ".34"), ("WAND", ".07,.04,.03"), ("LEER", ".6" if name in FLOAT1 else "float3(0,0,0)")):
                code = code.replace(a, b)
            for weg in ("0.0", "1.0") if "WEG" in code else ("0",):
                typ = "float" if name in FLOAT1 else "float4" if name in FLOAT4 else "float2" if name in FLOAT2 else "float3"
                if name.startswith("FENSTER_"):
                    code = code if s.FENSTER[:40] in code else "@" + code
                    kopf = s.FENSTER
                    for a, b in (("BREITE", "2.6"), ("RAHMEN", ".56"), ("ANTEIL", ".34"), ("LEER", ".6" if typ == "float" else "float3(0,0,0)")):
                        kopf = kopf.replace(a, b)
                    code = code.replace("@", kopf)
                bild = "" if name in BLATT else ", float3 Bild"
                welt = "Texture2D Bild, Vorn, Hinten; SamplerState BildSampler, VornSampler, HintenSampler;\n" if name in BLATT else ""
                hilfe, rumpf = heraus(code.replace("WEG", weg))
                quelle = "#define Texture2DSample(t, s, u) t.Sample(s, u)\n" + welt + hilfe + "\n%s Knoten(%s%s)\n{\n%s\n}\n" % (typ, ", ".join(f"{b} {a}" for a, b in TYP.items()), bild, rumpf)
                werte = ", ".join({"float": "a.x", "float2": "a.xy", "float3": "a.xyz", "float4": "a"}[b] for b in TYP.values()) + ("" if name in BLATT else ", a.yzw")
                quelle += "float4 main(float4 a : TEXCOORD0) : SV_Target { %s r = Knoten(%s); return float4(%s, 1); }\n" % (typ, werte, "r,r,r" if typ == "float" else "r.xyz" if typ == "float4" else "r.xyx" if typ == "float2" else "r")
                p = os.path.join(t, name + ".frag"); open(p, "w").write(quelle)
                e = subprocess.run(["glslangValidator", "-D", "-V", "-e", "main", "--auto-map-bindings", "--auto-map-locations", "-o", p + ".spv", p], capture_output=True, text=True)
                zahl += 1
                if e.returncode:
                    schlecht += 1; print("FEHLER", name, e.returncode, *(e.stdout + e.stderr).splitlines()[:6], sep="\n  ")
    print(f"{'OK' if not schlecht else 'NICHT OK'} (shader): {zahl} Bausteine uebersetzt, {schlecht} mit Fehler")
    return bool(schlecht)


if __name__ == "__main__":
    sys.exit(main())
