#!/usr/bin/env python3
"""Malt 256 Kennzeichen von Port Halden auf ein Bild (Rohdaten/Texturen/T_Kennzeichen.png), acht nebeneinander.
Feld 0 bis 15: Lucians eigene Wagen, 16 bis 31: Polizei, 32 bis 47: Taxen, ab 48: alle anderen, Initialen und Zahl ausgewuerfelt.
Dieselbe Einteilung steht in Source/TheCalloway/CallowayCar.h (PlateOwn, PlatePolice, PlateTaxi, PlateOther)."""
import os
import random
from PIL import Image, ImageDraw, ImageFont

W = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
B, H, SPALTEN, ZEILEN, F = 512, 128, 8, 32, 3
SCHWARZ, BLAU, GRUEN = (18, 18, 22), (16, 44, 96), (14, 74, 48)
NIE = {"HJ", "KZ", "NS", "SA", "SS", "SD", "HH", "AH", "IS", "LC"}  # LC gehoert Lucian, den Rest gibt es auch in echt nicht


def nummern():
    z = random.Random(2015); aus = [f"LC {n}" for n in (1, 7, 11, 21, 77, 100, 212, 333, 500, 555, 600, 700, 707, 777, 900, 999)]
    aus += [f"3-{n}" for n in z.sample(range(101, 990), 16)] + [f"TX {n}" for n in z.sample(range(100, 990), 16)]
    da = set(aus)
    while len(aus) < SPALTEN * ZEILEN:
        i = "".join(z.choice("ABCDEFGHJKLMNPRSTUVWXYZ") for _ in range(z.choice((1, 2, 2, 2, 2)))); s = f"{i} {z.randint(1, 9) if z.random() < .05 else z.randint(12, 99) if z.random() < .3 else z.randint(100, 9999 if len(i) == 1 else 999)}"
        if i in NIE or s in da or s.endswith((" 18", " 88", " 1488", " 28")): continue
        da.add(s); aus.append(s)
    return aus


def schild(text, art, schrift):
    """Weisses Blech, links die Farbe der Stadt mit Leuchtturm und Welle, in der Mitte das runde Siegel"""
    b, h = int(H * F * 4.55), H * F; m = Image.new("RGB", (b, h), (238, 238, 232)); d = ImageDraw.Draw(m); ton = {1: GRUEN, 2: (150, 104, 10)}.get(art, BLAU)
    d.rounded_rectangle((h * .035, h * .035, b - h * .035, h * .965), h * .12, outline=SCHWARZ, width=int(h * .035))
    x = h * .42; d.rounded_rectangle((h * .07, h * .07, x, h * .93), h * .09, fill=ton); d.rectangle((x - h * .1, h * .07, x, h * .93), fill=ton)
    q = (h * .07 + x) / 2  # Leuchtturm
    d.polygon([(q - h * .055, h * .52), (q + h * .055, h * .52), (q + h * .035, h * .26), (q - h * .035, h * .26)], fill=(236, 236, 232)); d.rectangle((q - h * .045, h * .19, q + h * .045, h * .245), fill=(240, 206, 96)); d.polygon([(q - h * .055, h * .18), (q + h * .055, h * .18), (q, h * .12)], fill=(236, 236, 232))
    for k in (0, 1): d.arc((q - h * .13 + k * h * .13, h * .54, q + k * h * .13, h * .66), 180, 360, fill=(236, 236, 232), width=int(h * .022))
    d.text((q, h * .79), "PH", font=schrift(h * .17), fill=(236, 236, 232), anchor="mm")
    g = schrift(h * .74); a, z = "PH", text; w1, w2 = d.textlength(a, g), d.textlength(z, g); luft = h * .42; frei = b - x - h * .08; k = min(1., (frei - h * .2) / (w1 + luft + w2))
    zeile = Image.new("L", (int(w1 + luft + w2) + 8, h), 0); e = ImageDraw.Draw(zeile); e.text((2, h * .52), a, font=g, fill=255, anchor="lm"); e.text((w1 + luft, h * .52), z, font=g, fill=255, anchor="lm"); zeile = zeile.resize((int(zeile.width * k), h), Image.LANCZOS)
    o = int(x + (frei - zeile.width) / 2); m.paste(SCHWARZ if art != 1 else GRUEN, (o, 0), zeile); s = o + (w1 + luft / 2) * k; r = h * .13 * min(1, k + .1)
    d.ellipse((s - r, h * .5 - r, s + r, h * .5 + r), fill=ton); d.ellipse((s - r * .62, h * .5 - r * .62, s + r * .62, h * .5 + r * .62), outline=(236, 236, 232), width=int(h * .018))
    return m.resize((B, H), Image.LANCZOS)


def main():
    pfad = os.path.join(W, "Content/Schriften/LibreFranklinFett.ttf"); da = {}
    def schrift(g):
        if int(g) not in da: da[int(g)] = ImageFont.truetype(pfad, int(g))
        return da[int(g)]
    alle = nummern(); assert len(alle) == len(set(alle)) == SPALTEN * ZEILEN; m = Image.new("RGB", (SPALTEN * B, ZEILEN * H))
    for i, t in enumerate(alle): m.paste(schild(t, 1 if 16 <= i < 32 else 2 if 32 <= i < 48 else 0, schrift), (i % SPALTEN * B, i // SPALTEN * H))
    m.quantize(200, dither=Image.Dither.NONE).convert("RGB").save(os.path.join(W, "Rohdaten/Texturen/T_Kennzeichen.png"), optimize=True); print("256 Kennzeichen, z. B.", ", ".join("PH " + t for t in alle[48:56]))


if __name__ == "__main__":
    main()
