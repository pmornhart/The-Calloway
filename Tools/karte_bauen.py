"""Malt die beiden Stadtkarten: Navi und Nahansicht (Rohdaten/Bilder/Karte_Stadt.jpg) und die Uebersicht im Telefon (Karte_Plan.jpg), dazu die Rahmen darum.
Strassen, Haeuser, Parks und Kueste kommen aus demselben Spielkern wie die Stadt selbst (Tests/stadtbild_test.cpp, Aufruf „lage“).
Nach jeder Aenderung an Strassennetz (Tools/stadt_bauen.py), Kueste, Bloecken oder Haeusern neu laufen lassen. Braucht g++, numpy und Pillow.
Aufruf: python3 Tools/karte_bauen.py"""
import json
import math
import os
import re
import subprocess
import sys
import tempfile

import numpy as np
from PIL import Image, ImageChops, ImageDraw, ImageFilter, ImageFont

WURZEL = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
KERN = os.path.join(WURZEL, "Source", "TheCalloway", "Core")
ZIEL = os.path.join(WURZEL, "Rohdaten", "Bilder")
Image.MAX_IMAGE_PIXELS = None


def fenster():
    """Ausschnitt der Bilder in Metern, steht in Core/CallowayKarte.h, damit Spiel und Bild zusammenpassen."""
    text = open(os.path.join(KERN, "CallowayKarte.h"), encoding="utf-8-sig").read()
    return [float(re.search(r"constexpr float %s = (-?[\d.]+)f?" % n, text)[1]) for n in ("kBildX", "kBildY", "kBildMeter")]


def daten():
    with tempfile.TemporaryDirectory() as t:
        teile = ["Core", "Stadt", "Handy", "Wetter", "Stadtbild", "Karte", "Lage", "Bruecke", "Ring", "Land", "Netz", "Becken"]
        laeufe = [subprocess.Popen(["g++", "-std=c++20", "-O1", "-I" + KERN, "-c", os.path.join(KERN, f"Calloway{n}.cpp"), "-o", f"{t}/{n}.o"]) for n in teile]
        laeufe.append(subprocess.Popen(["g++", "-std=c++20", "-O1", "-I" + KERN, "-c", os.path.join(WURZEL, "Tests", "stadtbild_test.cpp"), "-o", f"{t}/test.o"]))
        if any(p.wait() for p in laeufe):
            sys.exit("Spielkern laesst sich nicht uebersetzen")
        subprocess.check_call(["g++"] + [f"{t}/{n}.o" for n in teile + ["test"]] + ["-o", f"{t}/lage"])
        d = json.loads(subprocess.check_output([f"{t}/lage", "lage"]))
        d["teile"] += d["landteile"]
        return d


class Blatt:
    """Zeichenflaeche in Metern mit doppelter Aufloesung, am Ende sauber verkleinert."""

    def __init__(self, kante, mx, my, meter):
        self.kante, self.gross = kante, kante * 2
        self.ox, self.oy, self.f = mx - meter / 2, my - meter / 2, self.gross / meter

    def neu(self, wert=0):
        b = Image.new("L", (self.gross, self.gross), wert)
        return b, ImageDraw.Draw(b)

    def p(self, punkte, dx=0.0, dy=0.0):
        return [((x + dx - self.ox) * self.f, (y + dy - self.oy) * self.f) for x, y in punkte]

    def zug(self, d, punkte, breite, farbe):
        q, w = self.p(punkte), breite * self.f
        d.line(q, fill=farbe, width=max(1, round(w)), joint="curve")
        for x, y in (q[0], q[-1]):
            d.ellipse((x - w / 2, y - w / 2, x + w / 2, y + w / 2), fill=farbe)

    def fertig(self, b):
        return np.asarray(b.resize((self.kante, self.kante), Image.BOX), np.float32) / 255.0

    def weich(self, maske, meter):
        """Unscharf machen, grosse Weiten klein gerechnet."""
        b = Image.fromarray((np.clip(maske, 0, 1) * 255).astype(np.uint8))
        teil = max(1, min(8, int(meter * self.f / 2 / 6)))
        k = b.resize((self.kante // teil, self.kante // teil), Image.BOX).filter(ImageFilter.GaussianBlur(meter * self.f / 2 / teil))
        return np.asarray(k.resize((self.kante, self.kante), Image.BICUBIC), np.float32) / 255.0


def huelle(p):
    p = sorted(set((round(x, 2), round(y, 2)) for x, y in p))

    def halb(q):
        h = []
        for c in q:
            while len(h) > 1 and (h[-1][0] - h[-2][0]) * (c[1] - h[-2][1]) - (h[-1][1] - h[-2][1]) * (c[0] - h[-2][0]) <= 0:
                h.pop()
            h.append(c)
        return h[:-1]
    return halb(p) + halb(p[::-1])


def rauschen(kante, felder, saat):
    r = np.random.default_rng(saat)
    b = Image.fromarray((r.random((felder, felder)) * 255).astype(np.uint8)).resize((kante, kante), Image.BICUBIC)
    return np.asarray(b, np.float32) / 255.0


def farbe(hexa):
    return np.array([int(hexa[i:i + 2], 16) for i in (0, 2, 4)], np.float32) / 255.0


def misch(bild, ton, maske):
    bild += (ton - bild) * maske[..., None]


def flaeche(b, z, ringe, wert=255):
    z.polygon(b.p(ringe[0]), fill=wert)
    for loch in ringe[1:]:
        z.polygon(b.p(loch), fill=0)


def umfang(ring):
    x, y = np.array(ring).T
    return abs((np.roll(x, 1) * y - x * np.roll(y, 1)).sum())


def masken(d, b):
    """Strassen in ihrer echten Breite nach Rang, Gehwege, Bloecke nach Art, Parks mit Wegen, Kanaele und Gleise."""
    m = {}
    i, z = b.neu()
    z.polygon(b.p(d["kueste"]), fill=255)
    z.polygon(b.p(d["see"]), fill=0)
    m["insel"] = b.fertig(i)
    kanal = Image.new("1", (b.gross, b.gross))
    for ring in d["kanaele"]:
        k = Image.new("1", (b.gross, b.gross))
        ImageDraw.Draw(k).polygon(b.p(ring), fill=1)
        kanal = ImageChops.logical_xor(kanal, k)
    m["kanal"] = b.fertig(kanal.convert("L"))
    m["land"] = m["insel"] * (1 - m["kanal"])
    i, z = b.neu()
    for k in range(len(d["ufer"])):
        if d["ufer"][k]:
            b.zug(z, [d["kueste"][k], d["kueste"][(k + 1) % len(d["ufer"])]], 40.0, 255)
    m["kai"] = b.fertig(i)
    i, z = b.neu()
    for s in d["strassen"]:
        b.zug(z, s["p"], 2 * (s["halb"] + s["weg"]), 255)
    m["gehweg"] = b.fertig(i)
    for name, netze in (("platte", [d["platte"]]), ("rasen", d["rasen"])):  # derselbe Boden wie im Spiel
        i, z = b.neu()
        for q in netze:
            punkte = b.p(q["p"])
            for n in range(0, len(q["e"]), 3):
                z.polygon([punkte[k] for k in q["e"][n:n + 3]], fill=255, outline=255)
        m[name] = b.fertig(i)
    i, z = b.neu()
    for s in d["strassen"]:
        b.zug(z, s["p"], 2 * s["halb"], 255)
    m["strasse"] = b.fertig(i)
    for stufe in range(6):  # die groessere Strasse liegt oben
        i, z = b.neu()
        for s in sorted(d["strassen"], key=lambda s: s["rang"]):
            b.zug(z, s["p"], 2 * s["halb"], 255 if s["rang"] == stufe else 0)
        m["rang%d" % stufe] = b.fertig(i)
    arten = {"bau": 0, "park": 1, "platz": 2, "rondell": 3, "rand": 4}
    bild = {n: b.neu() for n in arten}
    alle, za = b.neu()
    for k in sorted(d["bloecke"], key=lambda k: -umfang(k["ringe"][0])):
        for n, art in arten.items():
            flaeche(b, bild[n][1], k["ringe"], 255 if k["art"] == art else 0)
        flaeche(b, za, k["ringe"])
    m["block"] = b.fertig(alle)
    for n in arten:
        m[n] = b.fertig(bild[n][0])
    i, z = b.neu()  # Gaerten statt Hoefe: Villenhuegel ganz, Theaterviertel gemischt
    for k in d["bloecke"]:
        if k["art"] == 0 and k["bezirk"] in (0, 4):
            flaeche(b, z, k["ringe"], 255 if k["bezirk"] == 0 else 130)
    m["garten"] = b.fertig(i)
    i, z = b.neu()
    for w in d["parkwege"]:
        b.zug(z, w["p"], 2 * w["halb"], 255)
    m["weg"] = b.fertig(i)
    i, z = b.neu()
    z.polygon(b.p(d["gleise"]), fill=255)
    m["gleise"] = b.fertig(i)
    i, z = b.neu()  # Schienen laengs der laengsten Seite des Gleisfelds
    g = np.array(d["gleise"])
    lang = np.hypot(*(np.roll(g, -1, 0) - g).T).argmax()
    v = (np.roll(g, -1, 0) - g)[lang]
    v = v / np.hypot(*v)
    mitte = g.mean(0)
    for n in range(-24, 25):
        c = mitte + np.array([-v[1], v[0]]) * n * 4.6
        z.line(b.p([c - v * 900, c + v * 900]), fill=255, width=max(1, round(.7 * b.f)))
    m["schienen"] = b.fertig(i) * m["gleise"]
    m["stadt"] = np.clip(m["block"] + m["gehweg"], 0, 1)
    return m


TOENE = [(142, 92, 70), (96, 108, 126), (158, 138, 108), (164, 98, 70), (96, 84, 84), (176, 156, 114), (104, 112, 104), (140, 132, 112), (150, 74, 56), (112, 66, 60), (172, 162, 140), (112, 126, 146), (70, 78, 96), (74, 100, 112)]


def dach(z, b, t, q, c):
    """Schraegdach, Kuppel und Spitze: jede Flaeche bekommt ihr eigenes Licht (von Nordwesten)."""
    art = t["f"]
    mx, my = sum(x for x, _ in q) / 4, sum(y for _, y in q) / 4

    def ton(ax, ay, bx, by, kraft):
        nx, ny = by - ay, ax - bx
        licht = -(nx * .7 + ny * .7) / (math.hypot(nx, ny) + 1e-6)
        return tuple(int(max(0, min(v * (1.0 + kraft * licht), 255))) for v in c)
    if art == 7:  # Satteldach: First laengs der ersten Kante
        ga, gb = ((q[0][0] + q[3][0]) / 2, (q[0][1] + q[3][1]) / 2), ((q[1][0] + q[2][0]) / 2, (q[1][1] + q[2][1]) / 2)
        z.polygon([q[0], q[1], gb, ga], fill=ton(*q[0], *q[1], .42))
        z.polygon([q[3], q[2], gb, ga], fill=ton(*q[2], *q[3], .42))
        z.line([ga, gb], fill=tuple(int(min(v * 1.35, 255)) for v in c), width=max(1, round(.5 * b.f)))
        return
    innen = {8: .12, 9: .62, 10: .35, 11: 0.0, 12: .3}[art]
    e = [(mx + (x - mx) * innen, my + (y - my) * innen) for x, y in q]
    for n in range(4):
        k = (n + 1) % 4
        z.polygon([q[n], q[k], e[k], e[n]], fill=ton(*q[n], *q[k], .40))
    if art == 12:
        r = math.hypot(q[1][0] - q[0][0], q[1][1] - q[0][1]) / 2
        for n in range(6):
            f = 1 - n / 6
            z.ellipse((mx - r * f - r * n * .04, my - r * f - r * n * .04, mx + r * f - r * n * .04, my + r * f - r * n * .04), fill=tuple(int(min(v * (.72 + n * .13), 255)) for v in c))
    elif innen:
        z.polygon(e, fill=tuple(int(min(v * 1.12, 255)) for v in c))


FUELLUNG = {0: ("b59a5a", None), 1: ("4c8c48", "d8d4c0"), 2: ("3f6a34", "20401e"), 3: ("1f5666", "8c8a78"), 4: ("55555a", "b8b6ac"), 5: ("b5503c", "e8d8b0"), 6: ("d8d2c2", "5f8f78"), 7: ("9a4a58", "8a8a7c"), 8: ("a79f8c", None), 20: ("8c3a30", None), 21: ("355a86", None), 22: ("35684c", None), 25: ("d8d4c8", None)}  # wie EFuellung in CallowayNetz.h, ab 20 Container und Kutter


def fuellung(d, b, bild, land, kraft=1.0):
    """Spielplaetze, Bolzplaetze, Gaerten, Teiche, Parkplaetze, Maerkte, Pools, Container"""
    farben, decke = Image.new("RGB", (b.gross, b.gross)), Image.new("L", (b.gross, b.gross))
    zf, zd = ImageDraw.Draw(farben), ImageDraw.Draw(decke)
    for x, y, dreh, art, lang, breit in d["fuellung"]:
        w, (innen, rand) = np.radians(dreh), FUELLUNG[art]
        c, s = np.cos(w), np.sin(w)
        welt = lambda ecken: b.p([(x + u * c - v * s, y + u * s + v * c) for u, v in ecken])
        eck = lambda l, t, mx=0, my=0: [(mx - l, my - t), (mx + l, my - t), (mx + l, my + t), (mx - l, my + t)]
        rund = lambda l, t: [(l * np.cos(q), t * np.sin(q)) for q in np.linspace(0, 6.283, 28, False)]
        ton = lambda h: tuple(int(v * 255) for v in farbe(h))
        form = rund if art in (3, 6) else eck
        ecken = welt(form(lang / 2, breit / 2))
        zf.polygon(ecken, fill=ton(rand or innen))
        zd.polygon(ecken, fill=255)
        if rand:
            zf.polygon(welt(form(lang / 2 - .8, breit / 2 - .8) if art < 5 else form(lang * .3, breit * .3)), fill=ton(innen))
        if art == 1:
            zf.line(welt([(0, -breit / 2), (0, breit / 2)]), fill=ton(rand), width=max(1, round(.5 * b.f)))
        if art == 8:
            zf.polygon(welt(eck(4.2, 2.1, 0, .7)), fill=ton("3fc4d8"))
    ton_ = np.asarray(farben.resize((b.kante, b.kante), Image.BOX), np.float32) / 255.0
    maske = np.asarray(decke.resize((b.kante, b.kante), Image.BOX), np.float32) / 255.0
    misch(bild, ton_ / np.maximum(maske, 1e-3)[..., None], maske * kraft)


def haeuser(d, b, grund):
    """Daecher von unten nach oben, jedes mit eigenem Schatten, heller Kante nach Nordwesten und eigenem Ton."""
    bild = Image.new("RGB", (b.gross, b.gross))
    ist, zi = b.neu()
    sch, zs = b.neu()
    zb = ImageDraw.Draw(bild)
    teile, wand = [], 0
    for t in d["teile"]:
        if t["f"] == 0:
            wand = t["a"]
        if t["f"] in (0, 2, 6, 7, 8, 9, 10, 11, 12) or (t["f"] == 1 and t["z"] < 10):
            teile.append(dict(t, a=wand))
    for t in teile:
        lang = min((t["z"] + t["h"]) / 100 * .5, 30.0)
        zs.polygon(b.p(huelle(t["p"] + [(x + lang * .72, y + lang * .70) for x, y in t["p"]])), fill=255)
    for t in sorted(teile, key=lambda t: t["z"] + t["h"] * (.5 if t["f"] > 6 else 1)):
        hoch = (t["z"] + t["h"]) / 100
        q = b.p(t["p"])
        if t["z"] > 200 and t["f"] < 7:
            lang = min(t["h"] / 100 * .5, 13.0)
            zb.polygon(b.p(huelle(t["p"] + [(x + lang * .72, y + lang * .70) for x, y in t["p"]])), fill=(14, 16, 24))
        zufall = ((int(t["p"][0][0] * 7) * 73856093) ^ (int(t["p"][0][1] * 7) * 19349663)) % 1000 / 1000
        roh = np.array(TOENE[t["a"] % 14], np.float32)
        if t["f"] in (7, 8, 9):  # Ziegel, Schiefer, Kupfer
            roh = np.array([(168, 82, 54), (86, 100, 124), (150, 92, 66), (84, 138, 116)][int(zufall * 3.99)], np.float32)
        elif t["f"] in (1, 6):  # Kraene, Schiffe und Kisten am Hafen
            roh = np.array((150, 104, 78) if t["f"] == 1 else (118, 128, 140), np.float32)
        elif t["f"] == 12:
            roh = np.array((92, 158, 134), np.float32)
        elif t["f"] in (10, 11):
            roh = np.array((176, 144, 92), np.float32)
        c = roh * (.50 + min(hoch, 90) / 90 * .42) * (.84 + zufall * .32)
        c = c * (1 - grund) + c.mean() * grund
        zi.polygon(q, fill=255)
        if t["f"] >= 7:
            dach(zb, b, t, q, c)
            continue
        if t["f"] == 2:
            xs, ys = [x for x, _ in q], [y for _, y in q]
            zb.ellipse((min(xs), min(ys), max(xs), max(ys)), fill=tuple(int(v) for v in c))
            continue
        zb.polygon(q, fill=tuple(int(min(v, 255)) for v in c))
        w = max(1, round(1.0 * b.f))
        for n in range(4):
            (ax, ay), (bx, by) = q[n], q[(n + 1) % 4]
            nx, ny = by - ay, ax - bx  # nach aussen
            licht = -(nx * .7 + ny * .7) / (math.hypot(nx, ny) + 1e-6)
            zb.line((ax, ay, bx, by), fill=tuple(int(min(v * (1.1 + .6 * licht), 255)) for v in c), width=w)
        if t["h"] > 300 and hoch > 9 and t["z"] < 200:  # Dachaufbauten: Oberlicht, Treppenhaus
            mx, my = sum(x for x, _ in q) / 4, sum(y for _, y in q) / 4
            for f, dx, hell in ((.84, zufall - .5, .62), (.90, .5 - zufall, 1.35)):
                vx, vy = dx * (q[1][0] - q[0][0]) * .5, dx * (q[1][1] - q[0][1]) * .5
                zb.polygon([(x + (mx - x) * f + vx, y + (my - y) * f + vy) for x, y in q], fill=tuple(int(min(v * hell, 255)) for v in c))
    return np.asarray(bild.resize((b.kante, b.kante), Image.BOX), np.float32) / 255.0, b.fertig(ist), b.fertig(sch)


def baeume(d, b):
    bild, z = b.neu()
    sch, zs = b.neu()
    alle = [d["baeume"], d["landbaeume"]]
    for liste in alle:
        for x, y, g in liste:
            r = 2.9 * g
            for zeichner, dx, wert in ((zs, 2.2, 255), (z, 0, 150 + int(x * 13 + y * 7) % 60)):
                (ax, ay), = b.p([(x + dx, y + dx)])
                zeichner.ellipse((ax - r * b.f, ay - r * b.f, ax + r * b.f, ay + r * b.f), fill=wert)
            (ax, ay), = b.p([(x - .8, y - .8)])
            r *= .5
            z.ellipse((ax - r * b.f, ay - r * b.f, ax + r * b.f, ay + r * b.f), fill=240)
    return b.fertig(bild), b.fertig(sch)


def relief(d, b):
    """Licht und Schatten der Berge: 1 ist eben, dazu die Hoehe von 0 bis 1."""
    g = d["gelaende"]
    h = np.array(g["h"], np.float32).reshape(g["ny"], g["nx"])
    y, x = np.gradient(h, g["zelle"])
    licht = np.clip(1 + (x * .7 + y * .7) * 1.9, .30, 2.0)
    x0, y0 = b.ox + (np.arange(b.kante) + .5) * 2 / b.f, b.oy + (np.arange(b.kante) + .5) * 2 / b.f

    def gross(a, fuell):
        fx, fy = np.clip((x0 - g["x"]) / g["zelle"], 0, g["nx"] - 1.001), np.clip((y0 - g["y"]) / g["zelle"], 0, g["ny"] - 1.001)
        ix, iy = fx.astype(int), fy.astype(int)
        tx, ty = (fx - ix)[None, :], (fy - iy)[:, None]
        r = (a[iy][:, ix] * (1 - tx) + a[iy][:, ix + 1] * tx) * (1 - ty) + (a[iy + 1][:, ix] * (1 - tx) + a[iy + 1][:, ix + 1] * tx) * ty
        return r.astype(np.float32)
    return gross(licht, 1.0), np.clip(gross(h, 0.0) / 95.0, 0, 1)


def bahnen(d, b, arten, rand=0.0, dx=0.0, dy=0.0, hoehe=False, haus=None):
    """Fahrbahnen als Maske, Stueck fuer Stueck aus ihren Schnitten. Mit hoehe wandert der Schatten mit der Hoehe der Fahrbahn."""
    i, z = b.neu()
    for w in d["bahnen"]:
        if w["art"] not in arten or haus is not None and w["haus"] not in haus:
            continue
        for a, c in zip(w["p"], w["p"][1:]):
            q = []
            for s, k in ((a, -1), (a, 1), (c, 1), (c, -1)):
                weit = (s[3] if k < 0 else s[4]) + rand
                v = s[2] * .75 if hoehe else 0.0
                q.append((s[0] + s[5] * weit * k + dx * v, s[1] + s[6] * weit * k + dy * v))
            z.polygon(b.p(q), fill=255)
    return b.fertig(i)


def striche(d, b, breite):
    """Mittelwand und Spurlinien des Rings, Lampen darauf."""
    i, z = b.neu()
    l, zl = b.neu()
    for w in d["bahnen"]:
        if w["art"] == 0:
            b.zug(z, [(s[0], s[1]) for s in w["p"]], breite, 255)
        if w["art"] in (0, 1):
            for s in w["p"][::9 if w["art"] == 0 else 14]:
                for k in (-1, 1) if w["art"] != 1 else (1,):
                    weit = (s[3] if k < 0 else s[4]) - .6
                    (x, y), = b.p([(s[0] + s[5] * weit * k, s[1] + s[6] * weit * k)])
                    r = 1.5 * b.f
                    zl.ellipse((x - r, y - r, x + r, y + r), fill=255)
        if w["art"] in (2, 3):
            for s in w["p"][9::18]:
                (x, y), = b.p([(s[0] + s[5] * (s[4] + .8), s[1] + s[6] * (s[4] + .8))])
                r = 1.3 * b.f
                zl.ellipse((x - r, y - r, x + r, y + r), fill=255)
    return b.fertig(i), b.fertig(l)


def laternen(d, b):
    """Alle 26 Meter eine Laterne am Bordstein, abwechselnd links und rechts, auf Boulevards beiderseits."""
    i, z = b.neu()
    for s in d["strassen"]:
        if s["klasse"] == 1:
            continue
        p = np.array(s["p"])
        l = np.hypot(*np.diff(p, axis=0).T)
        weg = np.concatenate(([0], l.cumsum()))
        for n, t in enumerate(np.arange(13, weg[-1] - 5, 26 if s["rang"] > 1 else 34)):
            k = min(np.searchsorted(weg, t) - 1, len(l) - 1)
            v = (p[k + 1] - p[k]) / l[k]
            c = p[k] + v * (t - weg[k])
            for seite in (-1, 1) if s["rang"] == 5 else ((-1, 1)[n % 2],):
                (x, y), = b.p([c + np.array([-v[1], v[0]]) * seite * (s["halb"] + .5)])
                r = (1.2 + .2 * s["rang"]) * b.f
                z.ellipse((x - r, y - r, x + r, y + r), fill=255)
    return b.fertig(i)


def wasser(b, land, tief, flach, ring, saat):
    nah = b.weich(land, 14) * .45 + b.weich(land, 48) * .8 + b.weich(land, 150) * .7
    nah = np.clip(nah, 0, 1)
    bild = tief + (flach - tief) * (nah ** 1.35)[..., None]
    wellen = rauschen(b.kante, 420, saat) * .5 + rauschen(b.kante, 90, saat + 1) * .5
    bild *= (1 + (wellen - .5) * .16)[..., None]
    linien = np.zeros_like(nah)
    for wert, kraft in ((.62, .8), (.42, .6), (.27, .45), (.16, .3), (.085, .2)):
        steil = np.abs(np.gradient(nah)[0]) + np.abs(np.gradient(nah)[1]) + 1e-5
        linien += kraft * np.exp(-((nah - wert) / (steil * .9)) ** 2)
    bild += ring * np.clip(linien, 0, 1)[..., None]
    return bild


def speichern(bild, name, guete):
    os.makedirs(ZIEL, exist_ok=True)
    Image.fromarray((np.clip(bild, 0, 1) * 255 + .5).astype(np.uint8)).save(os.path.join(ZIEL, name), quality=guete, subsampling=0, optimize=True)
    print(name, os.path.getsize(os.path.join(ZIEL, name)) // 1024, "KB")


def oktaven(kante, felder, saat, stufen=4):
    """Rauschen in mehreren Feinheiten, damit nichts wie ein grober Klecks aussieht."""
    a, kraft, summe = 0, 1.0, 0
    for n in range(stufen):
        a, summe, kraft = a + rauschen(kante, int(felder * 2.1 ** n), saat + n) * kraft, summe + kraft, kraft * .62
    return a / summe


def grund_stadt(d, b, m, land):
    """Gepflasterter Boden der Stadt und der Kais, am Rand der Insel weich in die Wiese."""
    return np.clip(np.clip(m["platte"] + m["kai"], 0, 1) * (1 - m["rasen"]), 0, 1) * land


def landschaft(bild, d, b, m, grob, fein, wiese, fels, sand, felder):
    """Wiesen, Felder, Fels in der Hoehe und Strand am Wasser, alles mit dem Licht der Berge."""
    licht, hoch = relief(d, b)
    land = m["land"]
    trocken = np.clip((oktaven(b.kante, 14, 5, 6) - .42) * 3.2, 0, 1)[..., None] * .55
    grund = (wiese * (1 - trocken) + wiese * np.array([1.62, 1.24, .95], np.float32) * trocken) * (.66 + .68 * oktaven(b.kante, 260, 40, 4)[..., None])
    grund = grund * (1 - hoch[..., None] ** .8) + fels * (.8 + .4 * fein[..., None]) * hoch[..., None] ** .8
    # Felder: schiefe Streifen in ein paar Toenen, nur wo es flach ist und keine Stadt in der Naehe
    y, x = np.mgrid[0:b.kante, 0:b.kante].astype(np.float32) * 2 / b.f
    x, y = x + b.ox + 90 * np.sin(y / 700), y + b.oy + 70 * np.sin(x / 800)
    u, v = np.floor((x * .94 + y * .34) / 118), np.floor((y * .94 - x * .34) / 82)
    los = np.abs(np.sin(u * 12.9898 + v * 78.233) * 43758.547) % 1
    furche = .93 + .07 * np.sign(np.sin((x * .94 + y * .34) * (los > .5) * 1.1 + (y * .94 - x * .34) * (los <= .5) * 1.1))
    toene = np.where(los[..., None] < .33, farbe("8a8044"), np.where(los[..., None] < .62, farbe("4c7a3c"), farbe("74603a")))
    kante = np.minimum(np.abs(((x * .94 + y * .34) / 118) % 1 - .5), np.abs(((y * .94 - x * .34) / 82) % 1 - .5)) < .46
    flach = np.clip(1.6 - np.abs(licht - 1) * 14, 0, 1) * (hoch < .11) * np.clip(1 - b.weich(m["stadt"], 70) * 6, 0, 1) * np.clip(b.weich(land, 60) * 3 - 2, 0, 1)
    fleck = np.clip((oktaven(b.kante, 13, 21, 3) - .47) * 12, 0, 1)
    misch(grund, toene * wiese.mean() * 3.1 * furche[..., None], b.weich(flach * kante * fleck, 1.6) * felder * .72)
    innen = np.clip(b.weich(land, 13) * 2 - 1, 0, 1) ** .55
    grund = sand * (.85 + .3 * fein[..., None]) * (1 - innen[..., None]) + grund * innen[..., None]
    misch(bild, grund * licht[..., None], land)


def stadt(d, mx, my, meter):
    """Luftbild bei Nacht: Navi und Nahansicht."""
    b = Blatt(4096, mx, my, meter)
    m = masken(d, b)
    land = m["land"]
    bild = wasser(b, m["insel"], farbe("07131c"), farbe("1d4b57"), farbe("2c5a60") * .35, 5)
    fein = rauschen(b.kante, 1600, 9)
    grob = rauschen(b.kante, 200, 3)
    misch(bild, farbe("f0c987"), np.clip(b.weich(land, 3.0) * 2, 0, 1) * (1 - m["insel"]) * .30)  # Licht der Kaikante auf dem Wasser
    misch(bild, farbe("4a463f") * (.86 + .28 * fein[..., None]), land)
    landschaft(bild, d, b, m, grob, fein, farbe("2c5836"), farbe("877c62"), farbe("a08c66"), .8)
    misch(bild, farbe("4a463f") * (.86 + .28 * fein[..., None]), grund_stadt(d, b, m, land))
    misch(bild, farbe("8a7a58"), bahnen(d, b, (2, 3), 1.0) * .9)
    misch(bild, farbe("5d564a"), bahnen(d, b, (2, 3)) * .8)
    # Bloecke: Hoefe dunkel, Plaetze hell gepflastert, Parks und Raender gruen
    koernig = (.88 + .24 * fein[..., None])
    misch(bild, farbe("343a44") * (.88 + .24 * grob[..., None]), m["bau"] * land)
    misch(bild, farbe("2b5033") * (.66 + .68 * oktaven(b.kante, 340, 71, 3)[..., None]), m["garten"] * land)
    misch(bild, farbe("8d8068") * koernig, m["platz"] * land)
    gruen = farbe("2d5a39") * (.70 + .60 * oktaven(b.kante, 300, 60, 3)[..., None])
    misch(bild, gruen, np.clip(m["park"] + m["rondell"], 0, 1) * land)
    misch(bild, farbe("a08e6a") * koernig, m["weg"] * np.clip(m["park"] + m["platz"], 0, 1) * land * .9)
    misch(bild, farbe("4b4238") * koernig, m["gleise"])
    misch(bild, farbe("9a8f82"), m["schienen"] * .8)
    # Kanaele: dunkles Wasser mit hellem Rand
    misch(bild, farbe("1b4a5a") * (.86 + .28 * grob[..., None]), m["kanal"])
    misch(bild, farbe("c7a469"), np.clip(b.weich(m["kanal"], 1.4) * 2, 0, 1) * (1 - m["kanal"]) * .55)
    misch(bild, farbe("59544d") * koernig, m["gehweg"] * (1 - m["strasse"]))
    for n, ton in enumerate(("8b7a5c", "5a5148", "665a4a", "7b694c", "957b4e", "b48f4e")):
        misch(bild, farbe(ton) * (.94 + .12 * fein[..., None]), m["rang%d" % n])
    fuellung(d, b, bild, land)
    daecher, ist, schatten = haeuser(d, b, .12)
    krone, baumschatten = baeume(d, b)
    misch(bild, farbe("07080c"), np.clip(schatten * .58 + baumschatten * .5, 0, 1) * (1 - ist))
    misch(bild, daecher * (.92 + .16 * fein[..., None]), ist)
    da = np.clip(krone * 4, 0, 1)
    misch(bild, farbe("5fa866") * krone[..., None], da)
    # Hochstrasse: langer Schatten, helle Betonkante, dunkler Asphalt, goldene Mitte
    oben = bahnen(d, b, (0, 1), .5)
    misch(bild, farbe("05070b"), np.clip(b.weich(bahnen(d, b, (0, 1), .5, .72, .70, True), 1.0), 0, 1) * (1 - oben) * .62)
    misch(bild, farbe("f2cf8c"), oben)
    misch(bild, farbe("8a7347") * (.92 + .16 * fein[..., None]), bahnen(d, b, (0, 1), -.7))
    mitte, ringlicht = striche(d, b, 1.8)
    misch(bild, farbe("f0c069"), mitte * .9)
    bild += farbe("ffb45e") * (np.clip(b.weich(ringlicht, 7) * 5.0, 0, .8) * .42 * np.clip(oben + .35, 0, 1))[..., None] + farbe("ffe2b0") * (ringlicht * .7)[..., None]
    l = laternen(d, b)
    schein = b.weich(l, 9) * 5.5 + b.weich(l, 26) * 5.0
    offen = (1 - ist * .72) * (1 - oben)
    bild += farbe("ffb45e") * (schein * offen * m["insel"] * .20)[..., None] + farbe("ffdca8") * (l * m["strasse"] * .55)[..., None]
    rand = np.clip(b.weich(land, 1.3) * 2 - land * 2, 0, 1) + np.clip(land * 2 - b.weich(land, 2.2) * 2, 0, 1) * land
    misch(bild, farbe("d8b36a"), np.clip(rand, 0, 1) * (.22 + .55 * m["kai"]))
    speichern(bild, "Karte_Stadt.jpg", 88)


def zierde(b):
    """Gradnetz, Windrose und Schriftzug auf dem Wasser, wie auf einem alten Seekartenstich."""
    i, z = b.neu()
    for n in range(-2500, 2701, 500):
        for q in ([(n, -2500), (n, 2700)], [(-2600, n), (2600, n)]):
            p = b.p(q)
            z.line(p, fill=22, width=2)
    land, zl = b.neu()
    zl.polygon(b.p(b.ufer), fill=255)
    i.paste(0, mask=land)
    (x, y), = b.p([(2085, 2110)])  # Beides liegt so, dass die Uebersicht im Telefon es ganz zeigt
    r = 235 * b.f
    for f, w in ((1.0, 5), (.93, 2), (.30, 2)):
        z.ellipse((x - r * f, y - r * f, x + r * f, y + r * f), outline=200, width=w)
    for n in range(32):
        a = n * math.pi / 16
        z.line([(x + math.sin(a) * r * .93, y - math.cos(a) * r * .93), (x + math.sin(a) * r * (.84 if n % 2 else .78), y - math.cos(a) * r * (.84 if n % 2 else .78))], fill=170, width=2)
    for laenge, versatz, weite in ((.62, math.pi / 4, .13), (.90, 0, .17)):
        for n in range(4):
            a = versatz + n * math.pi / 2
            spitze = (x + math.sin(a) * r * laenge, y - math.cos(a) * r * laenge)
            for seite, ton in ((-1, 255), (1, 90)):
                w = a + seite * math.pi / 4
                z.polygon([(x, y), (x + math.sin(w) * r * weite, y - math.cos(w) * r * weite), spitze], fill=ton)
    schrift = os.path.join(WURZEL, "Content", "Schriften", "Limelight.ttf")
    z.text((x, y - r * 1.17), "N", font=ImageFont.truetype(schrift, int(88 * b.f)), fill=255, anchor="mm")
    (x, y), = b.p([(-1560, 2130)])
    z.text((x, y), "PORT HALDEN", font=ImageFont.truetype(schrift, int(150 * b.f)), fill=255, anchor="mm")
    for dy, w in ((108, 4), (122, 2)):
        z.line((x - 430 * b.f, y + dy * b.f, x + 430 * b.f, y + dy * b.f), fill=210, width=w)
    z.text((x, y + 188 * b.f), "Stadtplan", font=ImageFont.truetype(schrift, int(78 * b.f)), fill=220, anchor="mm")
    return b.fertig(i)


def plan(d, mx, my, meter):
    """Uebersicht im Telefon: dunkler Stich mit goldenen Strassen."""
    b = Blatt(2048, mx, my, meter)
    m = masken(d, b)
    land = m["land"]
    bild = wasser(b, m["insel"], farbe("060d15"), farbe("133243"), farbe("c79a4b") * .22, 11)
    b.ufer = d["kueste"]
    landschaft(bild, d, b, m, rauschen(b.kante, 200, 3), rauschen(b.kante, 1000, 9), farbe("1c3c2a"), farbe("6a6650"), farbe("75694a"), .55)
    misch(bild, farbe("171b23"), grund_stadt(d, b, m, land))
    misch(bild, farbe("07090d"), b.weich(bahnen(d, b, (2, 3), 3.0), 5) * .45)
    misch(bild, farbe("c39a55"), bahnen(d, b, (2, 3), 2.2) * .92)
    toene = ["2a3a26", "3a2030", "1f3040", "2b2d36", "33301f", "3b2a14", "1c3634", "33261f", "2c2440", "30211d", "3a2418", "20304a"]
    i = Image.new("RGB", (b.gross, b.gross))
    z = ImageDraw.Draw(i)
    for k in d["bloecke"]:
        z.polygon(b.p(k["ringe"][0]), fill=tuple(int(v) for v in farbe(toene[k["bezirk"]]) * 255))
    ton = np.asarray(i.resize((b.kante, b.kante), Image.BOX), np.float32) / 255.0
    misch(bild, ton, np.clip(m["block"] - m["rand"], 0, 1) * land * .92)
    misch(bild, farbe("264d33"), np.clip(m["park"] + m["rondell"], 0, 1) * land * .95)
    misch(bild, farbe("5d5138"), m["platz"] * land * .8)
    misch(bild, farbe("3a3029"), m["gleise"])
    misch(bild, farbe("7c6f60"), m["schienen"] * .7)
    misch(bild, farbe("123647"), m["kanal"])
    misch(bild, farbe("c79a4b"), np.clip(b.weich(m["kanal"], 3) * 2, 0, 1) * (1 - m["kanal"]) * .5)
    fuellung(d, b, bild, land, .55)
    daecher, ist, schatten = haeuser(d, b, .45)
    misch(bild, farbe("05070b"), schatten * land * (1 - ist) * .5)
    misch(bild, daecher * .55 + ton * .50, ist * .92)
    krone, _ = baeume(d, b)
    misch(bild, farbe("4f8a57") * np.clip(krone * 1.2, 0, 1)[..., None], np.clip(krone * 4, 0, 1) * .7)
    # Strassen in Gold, je groesser desto heller; die grossen tragen etwas Schein
    for n, (t, kraft) in enumerate((("6e5a3a", .5), ("6e5a3a", .75), ("8a6d40", .85), ("a88046", .92), ("cc9d50", .95), ("eabb66", 1.0))):
        i, z = b.neu()
        for s in d["strassen"]:
            if s["rang"] == n:
                b.zug(z, s["p"], (3.5, 4.5, 6.5, 8.5, 11.0, 17.0)[n], 255)
        misch(bild, farbe(t), b.fertig(i) * kraft)
    bild += farbe("e8a849") * (b.weich(np.clip(m["rang5"] + m["rang4"], 0, 1), 14) * land * .16)[..., None]
    oben = bahnen(d, b, (0, 1), 4.0)
    misch(bild, farbe("04060a"), b.weich(oben, 7) * .55)
    misch(bild, farbe("f3cd85"), oben)
    misch(bild, farbe("8a5a26"), striche(d, b, 6.0)[0] * .85)
    i, z = b.neu()
    b.zug(z, d["kueste"] + d["kueste"][:1], 5.0, 255)
    b.zug(z, d["see"] + d["see"][:1], 5.0, 255)
    linie = b.fertig(i)
    bild += farbe("e2b661") * (b.weich(linie, 12) * .35)[..., None]
    misch(bild, farbe("f0cc82"), linie * .95)
    misch(bild, farbe("d9b676"), zierde(b) * .62)
    speichern(bild, "Karte_Plan.jpg", 90)



def rahmen(name, breite, hoehe):
    """Messingrahmen mit gestuften Ecken und weichem Schatten nach innen. Liegt im Spiel ueber der Karte."""
    f, g = 2, 8  # Bildpunkte je Einheit im fertigen Bild und beim Zeichnen
    w, h = breite * g, hoehe * g
    y, x = np.mgrid[0:hoehe * f, 0:breite * f].astype(np.float32) / f
    rand = np.minimum(np.minimum(x, breite - x), np.minimum(y, hoehe - y))
    tief = min(breite, hoehe) * .16
    schatten = np.clip(1 - rand / tief, 0, 1) ** 1.7 * .78
    bild = np.zeros((hoehe * f, breite * f, 4), np.float32)
    bild[..., :3], bild[..., 3] = farbe("04060a"), schatten

    def lage_von(malen):
        i = Image.new("L", (w, h), 0)
        malen(ImageDraw.Draw(i))
        return np.asarray(i.resize((breite * f, hoehe * f), Image.LANCZOS), np.float32) / 255.0

    def stufen(abstand, ecke, dick):
        a, b, c, d, e = abstand * g, (breite - abstand) * g, (hoehe - abstand) * g, ecke * g, ecke * g // 2
        punkte = [(a + d, a), (b - d, a), (b - d, a + e), (b - e, a + e), (b - e, a + d), (b, a + d), (b, c - d), (b - e, c - d), (b - e, c - e), (b - d, c - e), (b - d, c), (a + d, c), (a + d, c - e), (a + e, c - e), (a + e, c - d), (a, c - d), (a, a + d), (a + e, a + d), (a + e, a + e), (a + d, a + e)]
        return lambda z: z.line(punkte + punkte[:2], fill=255, width=int(dick * g), joint="curve")

    def faecher(z):
        # Kleine Strahlen in jeder Ecke, wie an alten Kinoportalen
        for mx, my in ((0, 0), (1, 0), (0, 1), (1, 1)):
            cx, cy = (breite - 5) * g if mx else 5 * g, (hoehe - 5) * g if my else 5 * g
            for k in range(5):
                a = math.radians(9 + k * 18)
                r0, r1 = 3.0 * g, (8.5 if k % 2 == 0 else 7.0) * g
                sx, sy = (-1 if mx else 1), (-1 if my else 1)
                z.line([(cx + sx * r0 * math.cos(a), cy + sy * r0 * math.sin(a)), (cx + sx * r1 * math.cos(a), cy + sy * r1 * math.sin(a))], fill=255, width=int(.8 * g))
    dunkel = lage_von(lambda z: z.rectangle([0, 0, w - 1, h - 1], outline=255, width=int(3.4 * g)))
    metall = lage_von(lambda z: z.rectangle([int(1.0 * g), int(1.0 * g), w - 1 - int(1.0 * g), h - 1 - int(1.0 * g)], outline=255, width=int(1.7 * g)))
    fein, ecken = lage_von(stufen(5.5, 12, .8)), lage_von(faecher)
    glanz = .74 + .26 * np.sin((x + y * 1.6) / breite * 7.5) + .22 * np.clip(1 - y / hoehe, 0, 1)
    gold = farbe("d9a24a") * glanz[..., None]
    for maske, ton, k in ((dunkel, np.broadcast_to(farbe("0a0b0f"), gold.shape), 1.0), (metall, gold, 1.0), (fein, gold, .85), (ecken, gold, .8)):
        a = np.clip(maske, 0, 1) * k
        neu = a + bild[..., 3] * (1 - a)
        bild[..., :3] = (ton * a[..., None] + bild[..., :3] * (bild[..., 3] * (1 - a))[..., None]) / np.maximum(neu, 1e-4)[..., None]
        bild[..., 3] = neu
    Image.fromarray((np.clip(bild, 0, 1) * 255 + .5).astype(np.uint8), "RGBA").save(os.path.join(ZIEL, name), optimize=True)
    print(name, breite * f, "x", hoehe * f)


if __name__ == "__main__":
    # Groessen wie in CallowayUi.cpp
    rahmen("Karte_Rahmen_Navi.png", 320, 210)
    rahmen("Karte_Rahmen_Plan.png", 700, 440)
    if "rahmen" in sys.argv:
        sys.exit()
    lage = daten()
    ausschnitt = fenster()
    if "plan" not in sys.argv:
        stadt(lage, *ausschnitt)
    if "stadt" not in sys.argv:
        plan(lage, *ausschnitt)
