"""Malt Lucian einen kurzen dunklen Bart und leichte Mimikfalten auf die Haut, damit er wie Anfang vierzig aussieht.

Aufruf: python3 Tools/bart_malen.py quelle.jpg ziel.jpg
Quelle ist die Haut frisch aus Tools/menschen_bauen.py (nicht schon bemalt, sonst wird es doppelt). Tools/menschen_bauen.py
ruft es fuer Lucian von selbst auf. Masse gelten fuer das MakeHuman-Hautbild mit 1024 Punkten: Das Gesicht liegt quer, +x zeigt zum Kinn, y = 528 ist die Mitte.
"""
import random
import sys
import numpy as np
from PIL import Image, ImageDraw, ImageFilter

MITTE, G = 528, 2  # G: doppelte Aufloesung fuer feine Haare
OBEN = [(0, 909), (20, 910), (30, 916), (46, 920), (60, 914), (75, 898), (94, 876), (106, 858), (115, 846), (135, 842)]   # Abstand zur Mitte, Beginn des Barts
UNTEN = [(0, 992), (50, 988), (90, 972), (120, 948), (150, 915)]


def weich(a, b, w):
    return np.clip((w - a) / (b - a), 0, 1) ** 2 * (3 - 2 * np.clip((w - a) / (b - a), 0, 1))


def rauschen(xs, ys, weite, samen):
    """Ruhiges Rauschen von -1 bis 1, Flecken etwa so gross wie weite"""
    r = np.random.default_rng(samen).random((1024 // weite + 2, 1024 // weite + 2)).astype(np.float32) * 2 - 1
    x, y = xs / weite, ys / weite
    i, j = x.astype(int), y.astype(int)
    f, g = x - i, y - j
    f, g = f * f * (3 - 2 * f), g * g * (3 - 2 * g)
    return (r[j, i] * (1 - f) + r[j, i + 1] * f) * (1 - g) + (r[j + 1, i] * (1 - f) + r[j + 1, i + 1] * f) * g


def bartmaske(xs, ys):
    """Wo der Bart waechst (0 bis 1). Tools/grau_malen.py benutzt dieselbe Form."""
    ab = np.abs(ys - MITTE)
    oben, unten = np.interp(ab, *zip(*OBEN)), np.interp(ab, *zip(*UNTEN))
    # Kein Strich wie mit der Schablone: Die Kante franst aus, auf der Wange stehen die Haare lichter als an Kinn und Kiefer, am Hals laeuft der Bart aus
    franse = rauschen(xs, ys, 9, 3) * 7 + rauschen(xs, ys, 23, 4) * 6
    wange = weich(30, 60, ab) * (1 - weich(100, 118, ab))
    bart = weich(-8 - 10 * wange, 12 + 18 * wange, xs - oben + franse) * (1 - weich(-30, 12, xs - unten + franse)) * (1 - weich(120, 133, ab + franse * .4))
    bart *= 1 - .22 * (1 - weich(.2, .8, rauschen(xs, ys, 6, 5) * .5 + .5)) - .30 * wange * (1 - weich(18, 60, xs - oben))
    bart *= 1 - .45 * weich(4, 9, ab) * (1 - weich(9, 17, ab)) * weich(948, 953, xs) * (1 - weich(957, 964, xs))  # die lichten Stellen neben dem Fleck unter der Lippe
    lippe = 1 - weich(.85, 1.15, np.sqrt(((xs - 933) / 16) ** 2 + (ab / 25) ** 2))
    return bart * (1 - lippe)


def main(quelle, ziel, glatt=False):
    """glatt: der junge Lucian aus der Vorgeschichte, frisch rasiert und ohne Falten"""
    wahl = random.Random(1931)
    bild = Image.open(quelle).convert("RGB").resize((1024 * G, 1024 * G), Image.LANCZOS)
    xs, ys = np.meshgrid(np.arange(1024 * G) / G, np.arange(1024 * G) / G)
    ab, bart = np.abs(ys - MITTE), bartmaske(xs, ys)
    # Haut des ganzen Koerpers etwas gebraeunter, im Gesicht roetlicher und unruhiger
    p = np.asarray(bild, np.float32) / 255 * np.array([.90, .83, .77], np.float32)
    r = np.random.default_rng(7)
    fleck = np.asarray(Image.fromarray((r.random((128, 128)) * 255).astype(np.uint8)).resize(bild.size, Image.BICUBIC).filter(ImageFilter.GaussianBlur(6)), np.float32) / 255 - .5
    gesicht = (xs > 780) & (ab < 190)
    p *= (1 + fleck * (.0 if glatt else .16) * gesicht)[..., None]
    if glatt:
        p = p * (1 - bart[..., None] * .05) + np.array([.20, .19, .20], np.float32) * bart[..., None] * .05  # nur ein Hauch Bartschatten
        Image.fromarray((np.clip(p, 0, 1) * 255).astype(np.uint8)).save(ziel, quality=88)
        return
    # Falten: Stirn, Augenwinkel, Traenensaecke, Nase zum Mund
    falten = Image.new("L", bild.size, 0)
    d = ImageDraw.Draw(falten)
    strich = lambda punkte, st, b=3: [d.line([(x * G, (MITTE + s * v) * G) for x, v in punkte], fill=st, width=b) for s in (1, -1)]
    for x, st in ((838, 120), (826, 150), (814, 120)):
        strich([(x + 2, 0), (x, 18), (x - 1, 34), (x + 4, 50)], st)
    for w in (-7, 0, 7):
        strich([(857 + w * .4, 56), (856 + w, 70)], 130, 2)
    strich([(870, 24), (875, 36), (871, 48)], 150)
    strich([(898, 17), (908, 25), (921, 31), (934, 33)], 190, 4)
    strich([(848, 5), (838, 6)], 150)
    falten = np.asarray(falten.filter(ImageFilter.GaussianBlur(2.2)), np.float32) / 255
    p *= 1 - falten[..., None] * np.array([.21, .25, .28], np.float32)
    # Bartschatten, darauf einzelne dunkelbraune Haare, am Kinn ganz wenige graue
    schatten = np.array([.190, .150, .130], np.float32)
    p = p * (1 - bart[..., None] * .46) + schatten * bart[..., None] * .46
    bild = Image.fromarray((np.clip(p, 0, 1) * 255).astype(np.uint8))
    d = ImageDraw.Draw(bild, "RGBA")
    haare = 0
    while haare < 21000:
        x, y = wahl.uniform(845, 1000), wahl.uniform(MITTE - 150, MITTE + 150)
        if wahl.random() > bart[int(y * G), int(x * G)] ** 1.25 + (.012 if bart[int(y * G), int(x * G)] > .01 else 0):
            continue
        haare += 1
        v = abs(y - MITTE)
        ton = wahl.choice((24, 30, 36, 44, 54, 66)) if v > 45 or wahl.random() > .05 else 118
        lang = wahl.uniform(1.6, 4.6)
        quer = (.35 if y > MITTE else -.35) * (1 if x < 925 and v < 32 else -.15) + wahl.gauss(0, .22)
        d.line([(x * G, y * G), ((x + lang) * G, (y + lang * quer) * G)], fill=(ton, int(ton * .84), int(ton * .73), wahl.choice((95, 130, 165, 190))), width=1)
    bild.save(ziel, quality=88)


if __name__ == "__main__":
    main(*sys.argv[1:3])
