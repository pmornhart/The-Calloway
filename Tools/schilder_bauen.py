"""Zeichnet alle Leuchtschilder der Stadt in ein Bild (Schrift Limelight, OFL) und schreibt die Lage jedes Schilds fuer das Spiel auf.
Aufruf nach jeder Aenderung an Orts-, Laden- oder Clubnamen: python3 Tools/schilder_bauen.py (braucht Pillow)
Rot = Neonroehre, Gruen = Schein auf dem Blech, Blau = Blech und Rahmen."""
import os
import re
from PIL import Image, ImageChops, ImageDraw, ImageFilter, ImageFont

W = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
HAUS = ["HOTEL", "KINO", "JAZZ", "CAFÉ", "PFANDHAUS", "NACHTCLUB", "BILLARD", "APOTHEKE", "BLUMEN", "TANZ", "BÄCKEREI", "RADIO"]
GROESSE, ZEILE, RAND, LUFT = 4096, 160, 34, 6


def spalte(datei, wort, nr):
    for z in open(os.path.join(W, "Story", datei), encoding="utf-8"):
        if z.startswith(wort + " "):
            yield z[len(wort):].split("|")[nr].strip()


def namen():
    alle = list(HAUS)
    for d, w, n in (("welt.txt", "ort", 1), ("stadt.txt", "laden", 2), ("handy.txt", "club", 1)):
        alle += spalte(d, w, n)
    return list(dict.fromkeys(alle))   # Schluessel ist der Name wie in der Story, gezeichnet wird in Grossbuchstaben


def schild(t, schrift):
    b = schrift.getbbox(t); w, h = b[2] - b[0] + 2 * RAND + 12, ZEILE - LUFT
    form = Image.new("L", (w, h)); ImageDraw.Draw(form).text((RAND + 6 - b[0], h // 2), t, 255, schrift, anchor="lm")
    # Roehre: laeuft innen am Rand der Buchstaben entlang, die Flaeche glimmt nur schwach
    kern = ImageChops.subtract(form, form.filter(ImageFilter.MinFilter(9))).filter(ImageFilter.GaussianBlur(.9))
    rahmen = Image.new("L", (w, h)); z = ImageDraw.Draw(rahmen); z.rounded_rectangle((11, 11, w - 12, h - 12), 16, None, 255, 4); rahmen = rahmen.filter(ImageFilter.GaussianBlur(.8))
    roehre = ImageChops.lighter(ImageChops.lighter(kern, form.point(lambda v: int(v * .62))), rahmen.point(lambda v: int(v * .8)))
    schein = ImageChops.lighter(roehre.filter(ImageFilter.GaussianBlur(7)), roehre.filter(ImageFilter.GaussianBlur(22)).point(lambda v: min(255, int(v * 1.3))))
    blech = Image.new("L", (w, h), 70); z = ImageDraw.Draw(blech); z.rectangle((0, 0, w - 1, h - 1), None, 150, 4)
    return Image.merge("RGB", (roehre, schein, blech))


def main():
    schrift = ImageFont.truetype(os.path.join(W, "Launcher/cmd/setup/schriften/zier.ttf"), 92)
    blatt = Image.new("RGB", (GROESSE, GROESSE)); x = y = 0; zeilen = []
    for t, s in sorted(((t, schild(t.upper(), schrift)) for t in namen()), key=lambda p: -p[1].width):
        if x + s.width > GROESSE:
            x, y = 0, y + ZEILE
        assert y + ZEILE <= GROESSE, "Blatt voll"
        blatt.paste(s, (x, y))
        zeilen.append('\t{"%s", %.6ff, %.6ff, %.6ff, %.6ff, %.4ff},' % ("".join(chr(b) if b < 128 else "\\%03o" % b for b in t.encode()), (x + 1) / GROESSE, (y + 1) / GROESSE, (x + s.width - 1) / GROESSE, (y + s.height - 1) / GROESSE, s.width / s.height)); x += s.width + LUFT
    blatt.save(os.path.join(W, "Rohdaten", "Texturen", "T_Schilder.png"), optimize=True)
    with open(os.path.join(W, "Source", "TheCalloway", "SchilderData.inl"), "w", encoding="ascii", newline="\n") as f:
        f.write("// Erzeugt von Tools/schilder_bauen.py, nicht von Hand aendern. Text, Lage im Bild T_Schilder, Seitenverhaeltnis\n" + "\n".join(zeilen) + "\n")
    print("%d Schilder, Hoehe benutzt %d von %d" % (len(zeilen), y + ZEILE, GROESSE)); return blatt


if __name__ == "__main__":
    main()
