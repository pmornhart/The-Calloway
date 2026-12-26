"""Malt das Blattbueschel fuer die Baeume: Rohdaten/Texturen/T_Laub.png, Farbe mit Durchsicht. Braucht Pillow und numpy.
Aufruf: python3 Tools/laub_malen.py"""
import math
import os
import random

import numpy as np
from PIL import Image, ImageDraw, ImageFilter

ZIEL = os.path.join(os.path.dirname(os.path.dirname(os.path.abspath(__file__))), "Rohdaten", "Texturen", "T_Laub.png")
KANTE, FEIN = 1024, 2


def blatt(z, laenge, ton):
    """Ein Lindenblatt: rund mit Spitze, Mittelrippe, eine Haelfte heller"""
    k = int(laenge * 1.3) * 2
    b = Image.new("RGBA", (k, k), (0, 0, 0, 0))
    d, m = ImageDraw.Draw(b), k / 2
    def seite(v):
        return [(m + v * laenge * .40 * math.sin(math.pi * t) ** .75 * (1.12 - .5 * t), m + laenge * (.5 - t)) for t in [i / 14 for i in range(15)]]
    farbe = lambda q: tuple(int(min(255, c * q)) for c in ton) + (255,)
    links, rechts = seite(-1), seite(1)
    d.polygon(links + rechts[::-1], fill=farbe(1.0))
    d.polygon(rechts, fill=farbe(1.22))
    for t in (.25, .42, .59):
        for v in (-1, 1):
            d.line([(m, m + laenge * (.5 - t)), (m + v * laenge * .26, m + laenge * (.5 - t - .16))], fill=farbe(.82), width=max(1, int(laenge * .018)))
    d.line([(m, m + laenge * .62), (m, m - laenge * .44)], fill=farbe(1.5), width=max(2, int(laenge * .03)))
    return b.rotate(z.uniform(0, 360), Image.BICUBIC)


def main():
    z, n = random.Random(1931), KANTE * FEIN
    bild = Image.new("RGBA", (n, n), (0, 0, 0, 0))
    zweige = ImageDraw.Draw(bild)
    for i in range(9):
        w = i * math.tau / 9 + z.uniform(-.2, .2)
        zweige.line([(n / 2, n / 2), (n / 2 + math.cos(w) * n * .36, n / 2 + math.sin(w) * n * .36)], fill=(52, 42, 30, 255), width=int(n * .006))
    # Von hinten nach vorn: erst dunkle, dann helle Blaetter, jedes mit eigenem Schatten
    for i in range(170):
        vorn = i / 169
        r, w = n * .40 * math.sqrt(z.random()) * (1.02 - .18 * vorn), z.uniform(0, math.tau)
        q = .42 + .62 * vorn + z.uniform(-.09, .09)
        ton = (int((74 + z.uniform(-14, 26)) * q), int((118 + z.uniform(-12, 14)) * q), int((44 + z.uniform(-10, 12)) * q))
        b = blatt(z, n * z.uniform(.075, .115), ton)
        ort = (int(n / 2 + math.cos(w) * r - b.width / 2), int(n / 2 + math.sin(w) * r - b.height / 2))
        s = Image.new("RGBA", b.size, (0, 0, 0, 0)); s.putalpha(b.getchannel("A").filter(ImageFilter.GaussianBlur(n * .004)).point(lambda a: int(a * .5)))
        grund = Image.new("RGBA", (n, n), (0, 0, 0, 0)); grund.paste(s, (ort[0] + int(n * .004), ort[1] + int(n * .007)))
        # Schatten nur auf Blaettern, die schon da sind
        a = np.asarray(grund.getchannel("A"), np.float32) / 255
        p = np.asarray(bild, np.float32).copy(); p[..., :3] *= (1 - a)[..., None]; bild = Image.fromarray(p.astype(np.uint8), "RGBA")
        bild.alpha_composite(b, (max(0, ort[0]), max(0, ort[1])))
    bild = bild.resize((KANTE, KANTE), Image.LANCZOS)
    p = np.asarray(bild, np.float32).copy(); a = p[..., 3:] / 255
    # Rand mit Laubfarbe fuellen, sonst saeumt Schwarz die Blaetter in den Fernstufen
    w = np.asarray(Image.fromarray((p[..., :3] * a).astype(np.uint8)).filter(ImageFilter.GaussianBlur(24)), np.float32) / np.maximum(np.asarray(Image.fromarray((a[..., 0] * 255).astype(np.uint8)).filter(ImageFilter.GaussianBlur(24)), np.float32)[..., None] / 255, .02)
    p[..., :3] = np.where(a > .5, p[..., :3], np.clip(w, 0, 255))
    Image.fromarray(p.astype(np.uint8), "RGBA").save(ZIEL, optimize=True)
    print(ZIEL, os.path.getsize(ZIEL) // 1024, "KB, bedeckt", round(float((a > .4).mean()), 2))


if __name__ == "__main__":
    main()
