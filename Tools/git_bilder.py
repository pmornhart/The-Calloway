"""Malt die Bilder für die GitHub-Seite (README.md) nach Doku/Bilder/Git.

Grundlage sind echte Spielaufnahmen aus Doku/Bilder/Spiel, dazu kommen nur Schrift und Verlauf.
Aufruf: python3 Tools/git_bilder.py   (braucht Pillow)
"""
from pathlib import Path
from PIL import Image, ImageDraw, ImageFilter, ImageFont

WURZEL = Path(__file__).resolve().parent.parent
SPIEL = WURZEL / "Doku/Bilder/Spiel"
ZIEL = WURZEL / "Doku/Bilder/Git"
CREME, GOLD, ROT = (243, 234, 219), (201, 162, 75), (190, 30, 48)

GALERIE = ["04_lucian", "30_navi", "26_abendrot", "65_spielbar", "09_laden", "66_apotheke",
           "27_gewitter", "72_innen_kino", "21_zimmer_salon", "34_ufer", "61_abfahrt", "76_innen_bahnhof"]


def schrift(name, groesse):
    return ImageFont.truetype(str(WURZEL / "Content/Schriften" / name), groesse)


def raute(d, x, y, r, farbe):
    d.polygon([(x, y - r), (x + r, y), (x, y + r), (x - r, y)], fill=farbe)


def banner():
    bild = Image.open(SPIEL / "49_bruecke_nacht.jpg").convert("RGB").crop((0, 90, 1920, 1080))
    b, h = bild.size
    # unten rechts abdunkeln, damit die Schrift ruhig steht
    maske = Image.new("L", (b, h))
    d = ImageDraw.Draw(maske)
    d.rectangle((820, 640, b, h), fill=190)
    bild.paste((8, 9, 16), (0, 0), maske.filter(ImageFilter.GaussianBlur(110)))
    schatten = Image.new("L", (b, h))
    vorn = Image.new("RGBA", (b, h))
    t = schrift("Limelight.ttf", 150)
    k = schrift("Limelight.ttf", 46)
    x, y = 1000, 660
    for ebene, farben in ((ImageDraw.Draw(schatten), (255, 255, 255)), (ImageDraw.Draw(vorn), (GOLD, CREME, CREME))):
        ebene.text((x + 6, y), "T H E", font=k, fill=farben[0])
        ebene.text((x, y + 38), "Calloway", font=t, fill=farben[1])
        ebene.text((x + 6, y + 246), "Zwölf Jahre warst du tot. Jetzt holst du dir Port Halden zurück.",
                   font=schrift("LibreFranklin.ttf", 28), fill=farben[2])
    d = ImageDraw.Draw(vorn)
    d.line((x + 6, y + 222, x + 880, y + 222), fill=GOLD, width=2)
    raute(d, x + 120, y + 222, 9, GOLD)
    bild.paste((0, 0, 0), (0, 0), schatten.filter(ImageFilter.GaussianBlur(9)))
    bild.paste(vorn, (0, 0), vorn)
    bild.save(ZIEL / "banner.jpg", quality=90, optimize=True)


def knopf():
    b, h = 760, 150
    o = Image.new("RGBA", (b, h))
    d = ImageDraw.Draw(o)
    d.rounded_rectangle((0, 0, b - 1, h - 1), 12, fill=ROT)
    d.rounded_rectangle((8, 8, b - 9, h - 9), 7, outline=(238, 150, 150), width=2)
    d.text((b / 2, 62), "Herunterladen", font=schrift("Limelight.ttf", 58), fill=(255, 255, 255), anchor="mm")
    d.text((b / 2, 114), "Setup für Windows", font=schrift("LibreFranklin.ttf", 27), fill=(255, 235, 235), anchor="mm")
    o.save(ZIEL / "knopf.png", optimize=True)


def linie():
    o = Image.new("RGBA", (1600, 28))
    d = ImageDraw.Draw(o)
    for x in range(1600):
        a = int(255 * min(1, (800 - abs(x - 800)) / 600))
        if abs(x - 800) > 34:
            d.line((x, 13, x, 14), fill=GOLD + (a,))
    raute(d, 800, 14, 11, GOLD + (255,))
    raute(d, 775, 14, 5, GOLD + (255,))
    raute(d, 825, 14, 5, GOLD + (255,))
    o.save(ZIEL / "linie.png", optimize=True)


def galerie():
    for name in GALERIE:
        Image.open(SPIEL / f"{name}.jpg").convert("RGB").resize((960, 540), Image.LANCZOS).save(
            ZIEL / f"{name}.jpg", quality=84, optimize=True)


if __name__ == "__main__":
    ZIEL.mkdir(parents=True, exist_ok=True)
    banner(), knopf(), linie(), galerie()
    print("fertig:", ", ".join(p.name for p in sorted(ZIEL.iterdir())))
