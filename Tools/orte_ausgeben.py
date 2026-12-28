"""Schreibt die Haeuser aus Tools/orte_bauen.py ins Spiel: Modelle nach Rohdaten/Modelle und die Tabelle Source/TheCalloway/Core/OrteData.inl.

Rahmen im Spiel (Zentimeter): Ursprung Mitte der Haustuer an der Vorderwand, X laengs der Hauswand, Y ins Haus hinein, die Strasse liegt bei -Y.
Gezeichnet wird spiegelbildlich dazu (x nach rechts, wenn man vor dem Haus steht), deshalb X = -x."""
import math, os
import bpy
import numpy as np
import orte_teile as T
import autos_bauen as A
import beute_bauen  # noqa: F401  traegt weitere Stoffe ein
from autos_bauen import ausgeben

FARBE = ("warm", "gold", "weiss", "kalt", "rot", "blau", "gruen", "pink", "lila", "tuerkis", "orange")
TUT = {"steht": 0, "redet": 1, "raucht": 2, "putzt": 3, "tippt": 4, "spielt": 5, "tanzt": 6, "schreibt": 7, "schaut": 8, "arbeitet": 9, "singt": 10, "bedient": 11, "trinkt": 12, "boxt": 13, "jongliert": 14}
ART = {"sitzen": 0, "trinken": 1, "ansehen": 2, "hoeren": 3, "buero": 4, "schlafzimmer": 5}


def f_(w, n=1): s = f"{float(w) + 0.:.{n}f}".rstrip("0").rstrip("."); s = "0" if s in ("-0", "") else s; return s + ("f" if "." in s else ".f")
def dreh(g): return (180. - g + 180.) % 360. - 180.
def text(s): return '"' + s.replace("\\", "\\\\").replace('"', '\\"') + '"'
def kiste(q): return (-q[1] * 100, -q[0] * 100, q[2] * 100, q[3] * 100)


def boden(netze, x, y, hoch=1.35):
    """Hoehe der Flaeche, auf der jemand bei x, y steht (Buehne, Podest)"""
    best = 0.
    for P, N in netze:
        a, b, c = P[:, 0], P[:, 1], P[:, 2]; w = (b[:, 0] - a[:, 0]) * (c[:, 1] - a[:, 1]) - (b[:, 1] - a[:, 1]) * (c[:, 0] - a[:, 0]); ok = np.abs(w) > 1e-9; w = np.where(ok, w, 1.)
        u = ((x - a[:, 0]) * (c[:, 1] - a[:, 1]) - (y - a[:, 1]) * (c[:, 0] - a[:, 0])) / w; v = ((b[:, 0] - a[:, 0]) * (y - a[:, 1]) - (b[:, 1] - a[:, 1]) * (x - a[:, 0])) / w
        ok &= (u >= -.001) & (v >= -.001) & (u + v <= 1.001) & (N[:, 0, 2] > .7); h = (a[:, 2] + u * (b[:, 2] - a[:, 2]) + v * (c[:, 2] - a[:, 2]))[ok]; h = h[h < hoch]
        if len(h): best = max(best, float(h.max()))
    return best if best > .03 else 0.


def rueck(g, x, y, r, weit=1.1):
    """Naechste Stelle, an der ein Mensch frei steht"""
    K = [q for q in g.huelle + g.hind if q[5] > .4 and q[4] < 1.85]
    def frei(a, b): return all((a - min(max(a, q[0]), q[1])) ** 2 + (b - min(max(b, q[2]), q[3])) ** 2 >= r * r for q in K)
    for i in range(int(weit / .05)):
        n = max(1, i * 5)
        for j in range(n):
            a, b = x + i * .05 * math.cos(2 * math.pi * j / n), y + i * .05 * math.sin(2 * math.pi * j / n)
            if frei(a, b): return a, b
    return x, y


def auf_der_theke(netze, moebel, q, kx, ky, schon=(), viele=10):
    """Freie Stellen auf der Theke q an der Seite des Kunden, fuer Waren: 36 cm auseinander, nichts steht im Weg"""
    laengs = 0 if q[1] - q[0] > q[3] - q[2] else 1; a, b, c, d = (q[0], q[1], q[2], q[3]) if laengs == 0 else (q[2], q[3], q[0], q[1]); mitte, seite = (kx, ky) if laengs == 0 else (ky, kx)
    rand = c + .15 if abs(seite - c) < abs(seite - d) else d - .15; n = max(1, int((b - a - .30) / .06)); stellen = sorted((a + .15 + (b - a - .30) * i / n for i in range(n + 1)), key=lambda t: abs(t - mitte)); aus = []
    E = np.concatenate([P for P, _ in netze]); lo, hi = E.min(1), E.max(1); da = [(p[0], p[1]) for p in schon]
    for t in stellen:
        x, y = (t, rand) if laengs == 0 else (rand, t)
        if any(math.hypot(x - u, y - v) < .36 for u, v in da): continue
        z = max([boden([n_], x, y, q[5] + .28) for n_ in netze]); z = z if z > q[5] - .45 else q[5]
        im_weg = (hi[:, 0] > x - .10) & (lo[:, 0] < x + .10) & (hi[:, 1] > y - .10) & (lo[:, 1] < y + .10) & (lo[:, 2] < z + .32) & (hi[:, 2] > z + .03)
        if im_weg.any() or any(abs(m[1] - x) < .22 and abs(m[2] - y) < .22 and z - .1 < m[3] < z + .5 for m in moebel): continue
        da.append((x, y)); aus.append((x, y, z, (90. if rand > (c + d) / 2 else -90.) if laengs == 0 else (0. if rand > (c + d) / 2 else 180.), 0.))
        if len(aus) == viele: break
    return aus


def nachtrag(g):
    """Jede sichtbare Wand in Koerperhoehe braucht einen festen Koerper, sonst laeuft man hinein. Wo stoss() fehlt, wird hier einer gesetzt.
    Tueren, Durchgaenge und alle Plaetze, an denen jemand steht oder sitzt, bleiben frei."""
    zelle, neu = .25, 0
    fest = [q for q in g.huelle + g.hind if q[5] > .4 and q[4] < 1.85]
    platz = [(p["x"], p["y"]) for p in g.leute + g.sitze + g.tun] + ([g.theke[:2]] if g.theke else [])
    wege = [(q[0] - .1, q[1] + .1, q[2] - .5, q[3] + .5) for q in g.gaenge]
    for t in g.tueren:
        w = math.radians(t["dreh"]); x, y = t["x"] + math.cos(w) * t["breit"], t["y"] + math.sin(w) * t["breit"]
        wege.append((min(x, t["x"]) - .1, max(x, t["x"]) + .1, min(y, t["y"]) - .9, max(y, t["y"]) + .9))
    for art, ziel in (("haus", g.huelle), ("innen", g.hind)):
        if not g.netze[art]: continue
        P = np.concatenate([p for p, _, _ in g.netze[art]]).reshape(-1, 3, 3); n = np.cross(P[:, 1] - P[:, 0], P[:, 2] - P[:, 0]); lang = np.linalg.norm(n, axis=1); P = P[(lang > 1e-6) & (np.abs(n[:, 2]) < .5 * np.maximum(lang, 1e-9))]
        offen = {}
        for h in (.55, 1.1):
            for d in P[(P[:, :, 2].min(1) <= h) & (P[:, :, 2].max(1) > h)]:
                s = [d[i] + (d[(i + 1) % 3] - d[i]) * (h - d[i][2]) / (d[(i + 1) % 3][2] - d[i][2]) for i in range(3) if (d[i][2] > h) != (d[(i + 1) % 3][2] > h)]
                if len(s) < 2: continue
                m = max(1, math.ceil(float(np.linalg.norm(s[1] - s[0])) / .1))
                for i in range(m):
                    x, y = (s[0] + (s[1] - s[0]) * (i + .5) / m)[:2]
                    if any(q[0] - .42 < x < q[1] + .42 and q[2] - .42 < y < q[3] + .42 and q[5] > h - .3 for q in fest): continue
                    if any(q[0] < x < q[1] and q[2] < y < q[3] for q in wege) or any(math.hypot(x - a, y - b) < .62 for a, b in platz): continue
                    k = (math.floor(x / zelle), math.floor(y / zelle)); u = offen.setdefault(k, [x, x, y, y, 0.]); u[0], u[1], u[2], u[3], u[4] = min(u[0], x), max(u[1], x), min(u[2], y), max(u[3], y), max(u[4], min(3., float(d[:, 2].max())))
        while offen:  # Nachbarfelder zu moeglichst langen Kaesten verbinden
            k = min(offen); a, b = k; best = []
            for dx, dy in ((1, 0), (0, 1)):
                r = [k]
                while (r[-1][0] + dx, r[-1][1] + dy) in offen: r.append((r[-1][0] + dx, r[-1][1] + dy))
                if len(r) > len(best): best = r
            u = [offen.pop(q) for q in best]; x0, x1, y0, y1 = min(q[0] for q in u), max(q[1] for q in u), min(q[2] for q in u), max(q[3] for q in u)
            if len(best) == 1 and max(x1 - x0, y1 - y0) < .06: continue
            x0, x1 = min(x0, (x0 + x1) / 2 - .06), max(x1, (x0 + x1) / 2 + .06); y0, y1 = min(y0, (y0 + y1) / 2 - .06), max(y1, (y0 + y1) / 2 + .06)
            ziel.append((x0, x1, y0, y1, 0., max(q[4] for q in u))); neu += 1
    return neu


def netz(name, liste, umdrehen=True):
    for _, _, m in liste:
        for q in ({m} if isinstance(m, str) else set(m)): A.STOFFE.setdefault(q, ((.2, .2, .2), 0., .5))
    return T.netz_fertig(name, liste, umdrehen)


def schreibe(B, W, nur, fbx):
    ziel = os.path.join(W, "Rohdaten", "Modelle"); modelle, felder, haus = [], {k: [] for k in ("Kiste", "Flur", "Tuer", "Moebel", "Lampe", "Mensch", "Sitz", "Tun", "Ware")}, []; alle = set(); gross = 0
    for id_ in B.ORTE:
        o = B.ORTE[id_]; g = B.baue(id_); neu = nachtrag(g); von = {k: len(v) for k, v in felder.items()}; netze = [(np.concatenate([p for p, _, _ in g.netze[q]]).reshape(-1, 3, 3), np.concatenate([n for _, n, _ in g.netze[q]]).reshape(-1, 3, 3)) for q in ("haus", "innen") if g.netze[q]]
        begehbar = o["begehbar"]
        if fbx and id_ in nur:
            for art, name in (("haus", "Haus"), ("innen", "Innen"), ("tuer", "Tuer")):
                if not g.netze[art] or (art == "innen" and not begehbar): continue
                n = netz(f"SM_{name}_{id_}", g.netze[art]); ausgeben(n, ziel); gross += os.path.getsize(f"{ziel}/{n.name}.fbx"); m = n.data; bpy.data.objects.remove(n); bpy.data.meshes.remove(m)
        K = lambda q: "{" + ",".join(f_(w) for w in (*kiste(q), q[4] * 100, q[5] * 100)) + "}"
        huelle = [K(q) for q in g.huelle]; hind = [K(q) for q in g.hind]; felder["Kiste"] += huelle + hind
        felder["Flur"] += ["{" + ",".join(f_(w) for w in (*kiste(q), q[4] * 100)) + f",{int(i not in g.himmel)}" + "}" for i, q in enumerate(g.raeume)] + ["{" + ",".join(f_(w) for w in (*kiste(q), 0)) + ",0}" for q in g.gaenge]
        felder["Tuer"] += ["{" + f"{f_(-t['x'] * 100)},{f_(t['y'] * 100)},{f_(t['breit'] * 100)},{f_((-t['dreh'] + 180) % 360 - 180)},{int(t['art'] == 'schiebe')},{t['spiegel']}" + "}" for t in g.tueren]
        for n, x, y, z, b, s, aussen in g.moebel:
            alle.add(n); d = dreh(b) + (90 if n in T.WAGEN else 0); name = "SM_" + (n if n in T.FERTIG or n not in T.BAUER else "M_" + n)
            if name not in modelle: modelle.append(name)
            felder["Moebel"].append((int(not aussen), "{" + f"{modelle.index(name)},{f_(-x * 100)},{f_(y * 100)},{f_(z * 100)},{f_((d + 180) % 360 - 180)},{f_(s, 2)},{int(aussen)}" + "}"))
        felder["Moebel"][von["Moebel"]:] = [t for _, t in sorted(felder["Moebel"][von["Moebel"]:], key=lambda q: q[0])]
        felder["Lampe"] += ["{" + f"{f_(-l[0] * 100)},{f_(l[1] * 100)},{f_(l[2] * 100)},{FARBE.index(l[3])},{f_(l[4], 2)},{f_(l[5] * 100)},0" + "}" for l in g.lichter]
        felder["Lampe"] += ["{" + f"{f_(-l[1] * 100)},{f_(l[2] * 100)},{f_(l[3] * 100)},{FARBE.index(l[4])},{f_(l[5], 2)},{f_(900)},1" + "}" for l in g.aussen if l[0] == "licht"]
        theke_i = None
        if g.theke:
            x, y, b = g.theke; pers = [p for p in g.leute if p["art"] == "personal"]; theke_i = min(pers, key=lambda p: abs(math.hypot(p["x"] - x, p["y"] - y) - 1.6) + (0 if p["tut"] == "bedient" else .3)); x, y = rueck(g, x, y, .40); g.theke = (x, y, b)
        for p in g.leute:
            if not boden(netze, p["x"], p["y"]): p["x"], p["y"] = rueck(g, p["x"], p["y"], .27)
        for p in g.tun:
            if not p["sitzt"] and p["art"] != "sitzen": p["x"], p["y"] = rueck(g, p["x"], p["y"], .40)
        felder["Mensch"] += ["{" + f"{f_(-p['x'] * 100)},{f_(p['y'] * 100)},{f_(boden(netze, p['x'], p['y']) * 100)},{f_(dreh(p['blick']))},{TUT[p['tut']]},{int(p['art'] == 'personal')}" + "}" for p in g.leute]
        felder["Sitz"] += ["{" + f"{f_(-p['x'] * 100)},{f_(p['y'] * 100)},{f_(p['h'] * 100)},{f_(dreh(p['blick']))},{int(p['wer'] == 'gast')}" + "}" for p in g.sitze]
        felder["Tun"] += ["{" + f"{f_(-p['x'] * 100)},{f_(p['y'] * 100)},{f_(p['h'] * 100)},{f_(dreh(p['blick']))},{ART[p['art']]},{int(p['sitzt'])},{text(p['text'])},{text(p['sagt'])}" + "}" for p in g.tun]
        WARE = lambda liste: ["{" + f"{f_(-p[0] * 100)},{f_(p[1] * 100)},{f_(p[2] * 100)},{f_(dreh(p[3]))},{f_(p[4])}" + "}" for p in liste]; felder["Ware"] += WARE(g.regale)
        kunde, wirt, theke = (0, 0, 0), (0, 0, 0), None
        if g.theke:
            x, y, b = g.theke; i = theke_i; kunde, wirt = (-x * 100, y * 100, dreh(b)), (-i["x"] * 100, i["y"] * 100, dreh(i["blick"]))
            for q in g.hind + g.huelle:  # die Theke ist das Hindernis zwischen beiden
                if .6 < q[5] < 1.5 and q[4] < .5 and any(q[0] <= x + (i["x"] - x) * s <= q[1] and q[2] <= y + (i["y"] - y) * s <= q[3] for s in (.2, .3, .4, .5, .6, .7, .8)) and (theke is None or q[5] > theke[5]): theke = q
            if theke: felder["Ware"] += WARE(auf_der_theke(netze, g.moebel, theke, x, y, g.regale))
            else: print("  keine Theke zwischen Kunde und Bedienung:", id_)
        R = lambda k, a=None, n=None: "{" + f"k{k}+{von[k] if a is None else a},{len(felder[k]) - von[k] if n is None else n}" + "}" if (len(felder[k]) - von[k] if n is None else n) else "{nullptr,0}"
        haus.append("{" + ",".join([text(id_), f_(o["b"] * 100), f_(o["t"] * 100), f_(o["vor"] * 100), f_(g.hoch * 100), str(int(begehbar)), text(o["grund"]), text(g.klang), str(int(g.dunkel)), str(int(bool(g.theke))), "{" + ",".join(f_(w) for w in kunde) + "}", "{" + ",".join(f_(w) for w in wirt) + "}", "{" + ",".join(f_(w) for w in ((*kiste(theke), theke[4] * 100, theke[5] * 100) if theke else (0,) * 6)) + "}",
                             R("Kiste", von["Kiste"], len(huelle)), R("Kiste", von["Kiste"] + len(huelle), len(hind)), R("Flur"), R("Tuer"), R("Moebel"), R("Lampe"), R("Mensch"), R("Sitz"), R("Tun"), R("Ware"), str(len(g.regale))]) + "},")
        print("##", id_, f"{gross / 1e6:.0f} MB", f"{neu} feste Koerper nachgetragen" if neu else "", flush=True)
    if fbx:
        for n in sorted(alle):
            if n in T.BAUER and n not in T.FERTIG and (len(nur) == len(B.ORTE) or not os.path.exists(f"{ziel}/SM_M_{n}.fbx")):
                b = T.neu("_" + n); T.zeichne(n); q = netz(f"SM_M_{n}", b.netze["haus"], False); ausgeben(q, ziel); bpy.data.objects.remove(q)
    with open(os.path.join(W, "Source", "TheCalloway", "Core", "OrteData.inl"), "w", encoding="utf-8-sig", newline="\n") as d:
        d.write("// Erzeugt von Tools/orte_bauen.py, nicht von Hand aendern\nstatic const char* const kModelle[]={" + ",".join(map(text, modelle)) + "};\n")
        for k, v in felder.items():
            d.write(f"static const F{'Kasten' if k == 'Kiste' else k} k{k}[]={{\n")
            for i in range(0, len(v), 8): d.write(",".join(v[i:i + 8]) + ",\n")
            d.write("};\n")
        d.write("static const FHaus kHaeuser[]={\n" + "\n".join(haus) + "\n};\n")
    print("Tabelle:", {k: len(v) for k, v in felder.items()}, len(modelle), "Moebelmodelle", f"{gross / 1e6:.0f} MB Haeuser")
