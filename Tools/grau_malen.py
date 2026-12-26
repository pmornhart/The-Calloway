"""Macht Lucian zwoelf Jahre aelter: Salz und Pfeffer im Haar, silberne Schlaefen, grauer Vollbart, dunkelgraue Brauen, etwas tiefere Falten.

Aufruf: python3 Tools/grau_malen.py [zielordner]     (ohne Ordner: Rohdaten/Modelle)
Liest T_Lucian_HautGlatt.jpg (glatte Haut ohne Bart), T_Lucian_Haar.png und T_Lucian_Haarkarte.png und schreibt daneben
    T_Lucian_HautGrau.jpg       Haut mit grauem Bart, auch unter dem Haar grau   (Faecher Haut und Scheitel)
    T_Lucian_HaarGrau.png       Seiten und Nacken, fast ganz silbern             (Fach Haar, unter der Hutkante)
    T_Lucian_StraehnenGrau.png  Oberkopf, Salz und Pfeffer                       (Fach Straehnen, vom Hut verdeckt)
    T_Lucian_HaarkarteGrau.png  Augenbrauen                                      (Fach Haarkarte)
Die alten Bilder bleiben, wie sie sind. Nach einem neuen Lauf von Tools/menschen_bauen.py fuer Lucian einmal neu aufrufen.
"""
import os
import random
import sys
import numpy as np
from PIL import Image, ImageDraw, ImageFilter
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from bart_malen import G, MITTE, bartmaske, weich  # noqa: E402

QUELLE = os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "Rohdaten", "Modelle")
# Haaransatz im Hautbild: Abstand zur Mitte, bis hierhin (von links) liegt Haar ueber der Haut
ANSATZ = [(0, 742), (40, 746), (75, 756), (100, 782), (112, 820), (118, 850), (128, 852), (134, 820), (150, 790), (175, 850), (200, 868), (330, 868)]


def haut(quelle, ziel):
    wahl = random.Random(1943)
    bild = Image.open(quelle).convert("RGB").resize((1024 * G, 1024 * G), Image.LANCZOS)
    xs, ys = np.meshgrid(np.arange(1024 * G) / G, np.arange(1024 * G) / G)
    ab, bart = np.abs(ys - MITTE), bartmaske(xs, ys)
    p = np.asarray(bild, np.float32) / 255
    kopf = (xs > 640) & (ys > 180) & (ys < 856)
    # Kurzes Haar auf der Kopfhaut: die braunen Stoppeln im Bild werden grau, an den Schlaefen silbern
    hell = p @ np.array([.30, .59, .11], np.float32)
    haar = (1 - weich(-16, 8, xs - np.interp(ab, *zip(*ANSATZ)))) * kopf
    silber = weich(70, 118, ab)[..., None]
    grau = hell[..., None] * (np.array([.80, .79, .78], np.float32) * (1 - silber) + np.array([.94, .94, .95], np.float32) * silber)
    p = p * (1 - haar[..., None] * .86) + grau * haar[..., None] * .86
    # Gesicht: etwas blasser und eine Spur ungleichmaessiger als frueher, ohne Flecken
    r = np.random.default_rng(12)
    fleck = np.asarray(Image.fromarray((r.random((96, 96)) * 255).astype(np.uint8)).resize(bild.size, Image.BICUBIC).filter(ImageFilter.GaussianBlur(9)), np.float32) / 255 - .5
    gesicht = weich(770, 800, xs) * (1 - weich(170, 200, ab))
    p *= (1 + fleck * .07 * gesicht)[..., None]
    p = p * (1 - .10 * gesicht[..., None]) + hell[..., None] * .10 * gesicht[..., None]
    # Falten: dieselben Linien wie in bart_malen, tiefer und laenger, mit heller Kante daneben
    falten, kante = Image.new("L", bild.size, 0), Image.new("L", bild.size, 0)
    d, k = ImageDraw.Draw(falten), ImageDraw.Draw(kante)

    def strich(punkte, st, b=3):
        for s in (1, -1):
            d.line([(x * G, (MITTE + s * v) * G) for x, v in punkte], fill=st, width=b, joint="curve")
            k.line([(x * G - 5, (MITTE + s * v) * G) for x, v in punkte], fill=st // 2, width=b, joint="curve")
    for x, st in ((840, 125), (828, 165), (815, 135)):
        strich([(x + 2, 0), (x, 14), (x - 1.5, 28), (x + .5, 42), (x + 5, 56)], st)
    for w in (-9, -3, 4, 10):
        strich([(857 + w * .35, 55), (856 + w * .7, 64), (856 + w * 1.15, 75)], 135, 2)
    strich([(870, 22), (875.5, 32), (875, 42), (870, 50)], 165)
    strich([(876, 26), (881, 36), (879, 48)], 90)
    strich([(897, 17), (904, 22), (912, 27.5), (922, 31.5), (934, 34)], 205, 4)
    strich([(850, 5), (842, 5.5), (836, 7)], 165)
    tiefe, hoch = (np.asarray(q.filter(ImageFilter.GaussianBlur(w)), np.float32) / 255 for q, w in ((falten, 2.0), (kante, 3.0)))
    p *= 1 - tiefe[..., None] * np.array([.27, .32, .35], np.float32)
    p *= 1 + hoch[..., None] * .10
    # Bart: grauer Grund, darauf erst dunkle, dann helle Haare. Kinn und Schnurrbart sind am hellsten, die Wangen dunkler.
    grund = np.array([.290, .265, .245], np.float32)
    p = p * (1 - bart[..., None] * .62) + grund * bart[..., None] * .62
    bild = Image.fromarray((np.clip(p, 0, 1) * 255).astype(np.uint8))
    d = ImageDraw.Draw(bild, "RGBA")
    for zahl, art in ((7500, "dunkel"), (6500, "mittel"), (5200, "silber")):
        n = 0
        while n < zahl:
            x, y = wahl.uniform(845, 1000), wahl.uniform(MITTE - 150, MITTE + 150)
            v = abs(y - MITTE)
            kinn = max(0, 1 - v / 62)
            if wahl.random() > bart[int(y * G), int(x * G)] ** 1.5 or (art == "silber" and wahl.random() > .50 + .5 * kinn) or (art == "dunkel" and wahl.random() < .55 * kinn):
                continue
            n += 1
            ton = wahl.choice({"dunkel": (46, 56, 66, 78), "mittel": (98, 112, 126, 138), "silber": (148, 162, 176, 190)}[art])
            quer = (.35 if y > MITTE else -.35) * (1 if x < 925 and v < 32 else -.15) + wahl.gauss(0, .20)
            lang = wahl.uniform(2.2, 4.4)
            d.line([(x * G, y * G), ((x + lang) * G, (y + lang * quer) * G)], fill=(ton, int(ton * .975), int(ton * .945), 165), width=1)
    bild.save(ziel, quality=90)


def haar(quelle, ziel, silber):
    """Jede gezeichnete Straehne behaelt ihre Helligkeit: helle werden silbern, dunkle bleiben dunkelgrau. silber: Anteil der silbernen Haare (0 bis 1)"""
    b = np.asarray(Image.open(quelle).convert("RGBA"), np.float32) / 255
    hell, deckt = b[..., :3].max(-1), b[..., 3]
    n = hell.shape[1]
    aus = np.empty_like(b)
    aus[..., 3] = deckt
    # Kappe (linkes Viertel) und Straehnen getrennt einordnen, die Kappe ist im Bild viel dunkler
    for a, e in ((0, n // 4), (n // 4, n)):
        h, m = hell[:, a:e], deckt[:, a:e] > .4
        rang = np.interp(h, np.percentile(h[m], np.linspace(0, 100, 41)), np.linspace(0, 1, 41))
        t = weich(1 - silber - .34, 1 - silber + .34, rang)[..., None]
        dunkel, licht = np.array([.185, .178, .174], np.float32), np.array([.625, .622, .620], np.float32)
        korn = (.86 + .28 * rang)[..., None]
        aus[:, a:e, :3] = np.clip((dunkel * (1 - t) + licht * t) * korn, 0, 1)
    Image.fromarray((aus * 255 + .5).astype(np.uint8), "RGBA").save(ziel, optimize=True)


def brauen(quelle, ziel):
    b = np.asarray(Image.open(quelle).convert("RGBA"), np.float32) / 255
    hell = b[..., :3] @ np.array([.30, .59, .11], np.float32)
    b = b.copy()
    b[..., :3] = np.clip(.135 + hell * .95, 0, .52)[..., None] * np.array([1.0, .985, .97], np.float32)
    Image.fromarray((b * 255 + .5).astype(np.uint8), "RGBA").save(ziel, optimize=True)


def main(ordner=QUELLE):
    q, z = (lambda f: os.path.join(QUELLE, "T_Lucian_" + f)), (lambda f: os.path.join(ordner, "T_Lucian_" + f))
    haut(q("HautGlatt.jpg"), z("HautGrau.jpg"))
    haar(q("Haar.png"), z("HaarGrau.png"), .47)
    haar(q("Haar.png"), z("StraehnenGrau.png"), .36)
    brauen(q("Haarkarte.png"), z("HaarkarteGrau.png"))


if __name__ == "__main__":
    main(*sys.argv[1:2])
