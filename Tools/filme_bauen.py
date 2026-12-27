#!/usr/bin/env python3
"""Baut aus Story/filme.txt die Tabelle Core/FilmData.inl. Gelesen wird die Datei auch von story_bauen.py, damit die Saetze zu den Stimmen kommen."""
import math, re, sys, hashlib
from pathlib import Path
ROOT = Path(__file__).resolve().parent.parent
RAEUME = ["Bar", "Salon", "Theater", "Halle", "Turm", "Zimmer", "Buero", "Kontor", "Bahnsteig", "Deck", "Kai", "Friedhof", "Leer"]
WETTER = ["klar", "wolkig", "regen", "gewitter", "nebel"]  # wie EWetter
ART = {"laeuft": 1, "durch": 2, "raus": 6, "schiebt": 8}  # wie FWeg::Art: laeuft schon, bleibt nicht stehen, geht hinaus und nach dem Schnitt weiter
HALTUNG = ["steht", "sitzt", "hockt", "schirm"]

def woerter():
    """Alle Regieworte, die FSpiel::Tue kennt, dazu das Telefon aus CallowayFilm.cpp."""
    t = (ROOT / "Source/TheCalloway/Core/CallowaySzene.h").read_text(encoding="utf-8-sig")
    return set(re.findall(r'Was == "(\w+)"', t)) | set(re.findall(r'"(\w+)"', re.search(r"GestenNamen\[GesteAnzahl\] = \{(.*?)\}", t, re.S)[1])) | {"handy", "ohr", "liest", "leer", "traegt_koffer", "traegt_buch", "traegt_paket", "traegt_umschlag"}
def raum(name):
    if m := re.fullmatch(r"haus:(\w+)", name):
        if not (ROOT / f"Rohdaten/Modelle/SM_Innen_{m[1]}.fbx").exists(): raise ValueError(f"Haus {m[1]} hat kein Inneres")
        return name
    return RAEUME[RAEUME.index(name)]
def mund(f, b, vor, nach):
    """Wer steht in diesem Bild gross und von vorn da, ohne zu sprechen? Dann spricht scheinbar er, und sein Mund bleibt zu."""
    aus = []
    for auge, ziel, w, wo in ((b["von"], b["auf"], b["w"], vor), (b["nach"], b["bis"], b["wbis"], nach)):
        blick = [z - a for z, a in zip(ziel, auge)]; lang = math.dist(ziel, auge)
        for r in f["rollen"]:
            (x, y, z), grad = wo[r["kurz"]]
            if z < -3 or lang < .01: continue
            zu = [x - auge[0], y - auge[1], z + (1.25 if r["haltung"] in (1, 2) else 1.62) - auge[2]]; d = math.hypot(*zu)
            neben = math.degrees(math.acos(max(-1, min(1, sum(p * q for p, q in zip(zu, blick)) / (d * lang))))); dreh = abs((math.degrees(math.atan2(-zu[1], -zu[0])) - grad + 180) % 360 - 180)
            if neben < w * .5 and dreh < 75 and .24 / (2 * d * math.tan(math.radians(w / 2))) > .06: aus.append(r["name"])
    return aus
def pruefe(f):
    """Dinge, die beim Ansehen wie Fehler aussehen: stummer Mund, dieselbe Person zweimal."""
    wo = {r["kurz"]: (r["ort"], r["grad"]) for r in f["rollen"]}
    for nr, b in enumerate(f["bilder"], 1):
        vor = dict(wo)
        for w in sorted(b["wege"], key=lambda w: w["ab"]):
            if w["wer"] in wo: wo[w["wer"]] = (w["ziel"], w["grad"]); vor.update({w["wer"]: wo[w["wer"]]} if w["ab"] + w["dauer"] < .1 else {})
        for ist in (vor, wo):
            da = [r["name"] for r in f["rollen"] if ist[r["kurz"]][0][2] > -3 and not r["name"].startswith("Passant")]
            if len(set(da)) < len(da): sys.exit(f"filme.txt {f['id']}, Bild {nr}: Jemand ist zweimal da")
        if b["schwarz"] or any(t["was"] == "ohr" for t in b["tun"]): continue  # am Telefon hoert er zu
        for z in f["zeilen"][b["satz"]:b["satz"] + b["n"]]:
            if z["wer"] in [r["name"] for r in f["rollen"] if vor[r["kurz"]][0][2] > -3]: continue
            if stumm := mund(f, b, vor, wo): sys.exit(f"filme.txt {f['id']}, Bild {nr}: {z['wer']} spricht, aber man sieht den stillen Mund von {stumm[0]}")

def tempo(f):
    """Wer geht, geht wie ein Mensch: nicht schleichen, nicht rasen. Und niemand springt ins Bild, das macht nur ein Schnitt."""
    wo = {r["kurz"]: (r["ort"], r["grad"]) for r in f["rollen"]}
    for nr, b in enumerate(f["bilder"], 1):
        for w in sorted(b["wege"], key=lambda w: w["ab"]):
            if w["wer"] not in wo: continue
            weg = math.dist(wo[w["wer"]][0][:2], w["ziel"][:2]); wo[w["wer"]] = (w["ziel"], w["grad"]); sag = f"filme.txt {f['id']}, Bild {nr}, {w['wer']}"
            if w["dauer"] < .06:
                if w["ab"] > 0: sys.exit(f"{sag}: springt mitten im Bild")
            elif weg > .32 and not .42 < weg / w["dauer"] < 1.75: sys.exit(f"{sag}: geht {weg / w['dauer']:.2f} m je Sekunde")
def vo_id(wer, text): return "VO_" + hashlib.sha1(f"{wer}|{text}".encode(), usedforsecurity=False).hexdigest()[:10]
def c(s): return '"' + "".join(ch if 32 <= ord(ch) < 127 and ch not in '"\\' else "".join(f"\\{b:03o}" for b in ch.encode()) for ch in s) + '"'

def lies(text):
    filme, f, b = [], None, None
    def punkt(s):
        x = [float(v) for v in s.replace(",", " ").split()]
        if len(x) != 3: raise ValueError(f"Punkt braucht drei Zahlen: {s}")
        return x
    for nr, roh in enumerate(text.splitlines(), 1):
        z = roh.split("#")[0].strip() if roh.lstrip().startswith("#") else roh.strip()
        if not z: continue
        bed = ""; m = re.match(r"\[(!?\w+)\]\s*(.*)", z)
        if m: bed, z = m.groups()
        w, _, rest = z.partition(" "); t = [x.strip() for x in rest.split("|")]
        try:
            if w == "@film": f = dict(id=t[0], titel=t[1], raum="", ort="", uhr=-1, wetter=-1, rollen=[], dinge=[], lichter=[], bilder=[], zeilen=[]); filme.append(f); b = None
            elif w == "raum": f["raum"] = raum(rest)
            elif w == "ort": f["ort"] = rest
            elif w == "uhr": h, m = rest.split(":"); f["uhr"] = int(h) * 60 + int(m)
            elif w == "wetter": f["wetter"] = WETTER.index(rest)
            elif w == "wer":  # wer KURZ | Name | x y Grad | Haltung [hut] [jung] [trauer] [rund] | [Look]
                x = [float(v) for v in t[2].split()]; h = t[3].split()
                f["rollen"].append(dict(kurz=t[0], name=t[1], look=t[4] if len(t) > 4 else "", ort=[x[0], x[1], x[3] if len(x) > 3 else 0.], grad=x[2], haltung=HALTUNG.index(h[0]), hut="hut" in h, jung="jung" in h, trauer="trauer" in h, rund="rund" in h))
            elif w == "ding":  # ding KURZ | Modell | x y z Grad [Groesse]
                x = [float(v) for v in t[2].split()]; f["dinge"].append(dict(kurz=t[0], modell=t[1], ort=x[:3], grad=x[3], gross=x[4] if len(x) > 4 else 1.))
            elif w == "licht":  # licht x y z | RRGGBB | Candela | Radius [| KURZ]
                f["lichter"].append(dict(kurz=t[4] if len(t) > 4 else "", ort=punkt(t[0]), farbe=int(t[1], 16), cd=float(t[2]), radius=float(t[3])))
            elif w == "bild":  # bild Sekunden | von x y z [> x y z] | auf x y z [> x y z] | Winkel [> Winkel] | auf ab
                von = [punkt(p) for p in t[1].removeprefix("von ").split(">")]; auf = [punkt(p) for p in t[2].removeprefix("auf ").split(">")]; wi = [float(v) for v in t[3].split(">")]; bl = t[4].split() if len(t) > 4 else []
                b = dict(dauer=float(t[0]), von=von[0], nach=von[-1], auf=auf[0], bis=auf[-1], w=wi[0], wbis=wi[-1], rein="auf" in bl, raus="ab" in bl, schwarz="schwarz" in bl, ab=.6, satz=len(f["zeilen"]), n=0, schrift="", unter="", wege=[], tun=[]); f["bilder"].append(b)
            elif w == "ab": b["ab"] = float(rest)
            elif w == "schrift": b["schrift"] = t[0]; b["unter"] = t[1] if len(t) > 1 else ""
            elif w == "geht":  # geht KURZ | x y z Grad [Neigung] | ab | Dauer
                x = [float(v) for v in t[1].split()]; b["wege"].append(dict(wer=t[0], ziel=x[:3], grad=x[3], kipp=x[4] if len(x) > 4 else 0., ab=float(t[2]), dauer=float(t[3]), art=sum(ART[v] for v in (t[4].split() if len(t) > 4 else []))))
            elif w == "tut": b["tun"].append(dict(wer=t[0], was=t[1], ab=float(t[2]) if len(t) > 2 else 0.))
            elif w == "ton": b["tun"].append(dict(wer="", was=t[0], ab=float(t[1]) if len(t) > 1 else 0.))
            else:
                m = re.match(r"([A-ZÄÖÜ][\w ]+?): (.+)", z)
                if not m or b is None: raise ValueError("nicht verstanden")
                f["zeilen"].append(dict(bed=bed, wer=m[1], text=m[2], vo=vo_id(m[1], m[2]))); b["n"] += 1
        except (ValueError, IndexError, TypeError) as e: sys.exit(f"filme.txt Zeile {nr}: {e}: {z}")
    worte = woerter()
    for f in filme:
        da = {r["kurz"] for r in f["rollen"]} | {d["kurz"] for d in f["dinge"]} | {l["kurz"] for l in f["lichter"] if l["kurz"]}
        for b in f["bilder"]:
            if fremd := ({x["wer"] for x in b["wege"]} | {x["wer"] for x in b["tun"] if x["wer"]}) - da: sys.exit(f"filme.txt {f['id']}: {fremd} gibt es dort nicht")
            if fremd := {x["was"][6:] for x in b["tun"] if x["wer"] and x["was"].startswith("blick ")} - da: sys.exit(f"filme.txt {f['id']}: Blick zu {fremd}, das gibt es dort nicht")
            if fremd := {x["was"] for x in b["tun"] if x["wer"] and not x["was"].startswith("blick")} - worte: sys.exit(f"filme.txt {f['id']}: Regiewort {fremd} gibt es nicht")
        for d in f["dinge"]:
            if not (ROOT / "Rohdaten/Modelle" / f"{d['modell']}.fbx").exists(): sys.exit(f"filme.txt {f['id']}: Modell {d['modell']} fehlt")
        if not f["bilder"] or not (f["raum"] or f["ort"]): sys.exit(f"filme.txt {f['id']}: ohne Bild oder Ort")
        pruefe(f); tempo(f)
    if len({f["id"] for f in filme}) != len(filme): sys.exit("filme.txt: Kennung doppelt")
    return filme

def bauen(filme, orte):
    a = []
    def liste(xs, schreib): a.append(len(xs)); [schreib(x) for x in xs]
    k = lambda v: a.append(round(v * 1000)); p = lambda v: [k(x) for x in v]
    def rolle(r): a.extend([r["kurz"], r["name"], r["look"]]); p(r["ort"]); k(r["grad"]); a.extend([r["haltung"], int(r["hut"]), int(r["jung"]), int(r["trauer"]), int(r["rund"])])
    def ding(d): a.extend([d["kurz"], d["modell"]]); p(d["ort"]); k(d["grad"]); k(d["gross"])
    def licht(l): a.append(l["kurz"]); p(l["ort"]); a.append(l["farbe"]); k(l["cd"]); k(l["radius"])
    def weg(w): a.append(w["wer"]); p(w["ziel"]); k(w["grad"]); k(w["kipp"]); k(w["ab"]); k(w["dauer"]); a.append(w["art"])
    def tun(t): a.extend([t["wer"], t["was"]]); k(t["ab"])
    def bild(b): k(b["dauer"]); k(b["w"]); k(b["wbis"]); p(b["von"]); p(b["nach"]); p(b["auf"]); p(b["bis"]); a.extend([int(b["rein"]), int(b["raus"]), int(b["schwarz"])]); k(b["ab"]); a.extend([b["satz"], b["n"], b["schrift"], b["unter"]]); liste(b["wege"], weg); liste(b["tun"], tun)
    def film(f):
        a.extend([f["id"], f["titel"], f["raum"], orte.index(f["ort"]) if f["ort"] else -1, f["uhr"], f["wetter"]])
        liste(f["rollen"], rolle); liste(f["dinge"], ding); liste(f["lichter"], licht); liste(f["bilder"], bild); liste(f["zeilen"], lambda l: a.extend([l["bed"], l["wer"], l["text"], l["vo"]]))
    liste(filme, film)
    return "// Erzeugt von Tools/filme_bauen.py aus Story/filme.txt. Nicht von Hand aendern.\nstatic const char* const GFilm[] = {\n" + "\n".join(",".join(c(str(x)) for x in a[i:i + 10]) + "," for i in range(0, len(a), 10)) + "\n};\n"

def orte():
    return re.findall(r"^ort (\w+) ", (ROOT / "Story/welt.txt").read_text(encoding="utf-8"), re.M)

if __name__ == "__main__":
    filme = lies((ROOT / "Story/filme.txt").read_text(encoding="utf-8")); ziel = ROOT / "Source/TheCalloway/Core/FilmData.inl"; neu = bauen(filme, orte())
    if "--check" in sys.argv: sys.exit(0 if ziel.exists() and ziel.read_text(encoding="utf-8") == neu else "veraltet: FilmData.inl")
    ziel.write_text(neu, encoding="utf-8", newline="\n"); print(f"{len(filme)} Filmszenen, {sum(len(f['bilder']) for f in filme)} Bilder, {sum(len(f['zeilen']) for f in filme)} Sätze, rund {sum(b['dauer'] for f in filme for b in f['bilder']) / 60:.1f} Minuten")
