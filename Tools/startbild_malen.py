"""Malt das Bild, das Windows zeigt, waehrend das Spiel laedt, und das Programmsymbol.

Aufruf: python3 Tools/startbild_malen.py      (braucht Pillow)
Schreibt Content/Splash/Splash.bmp und Build/Windows/Application.ico. Grundlage ist eine echte Aufnahme aus dem Spiel und das Symbol des Launchers.
"""
import os

from PIL import Image, ImageDraw, ImageEnhance, ImageFont

WURZEL = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
GOLD, HELL = (201, 162, 75), (214, 214, 224)
BREIT, HOCH = 960, 440


def schrift(datei, groesse): return ImageFont.truetype(os.path.join(WURZEL, "Content/Schriften", datei), groesse)


def gesperrt(malen, mitte, y, text, font, farbe, luft):
    """Schreibt Buchstaben mit Abstand, mittig."""
    weit = [font.getlength(b) for b in text]
    x = mitte - (sum(weit) + luft * (len(text) - 1)) / 2
    for b, w in zip(text, weit): malen.text((x, y), b, font=font, fill=farbe); x += w + luft


def startbild():
    foto = Image.open(os.path.join(WURZEL, "Doku/Bilder/Spiel/35_stadt_bei_nacht.jpg")).convert("RGB")
    bild = foto.crop((0, 0, 1090, 500)).resize((BREIT, HOCH), Image.LANCZOS)
    bild = ImageEnhance.Brightness(bild).enhance(1.25)
    dunkel = Image.new("L", (1, HOCH))
    for y in range(HOCH): dunkel.putpixel((0, y), int(255 * min(.92, max(0, (y - 215) / 85))))
    bild.paste(Image.new("RGB", bild.size, (7, 8, 18)), (0, 0), dunkel.resize(bild.size))
    malen = ImageDraw.Draw(bild)
    gesperrt(malen, BREIT / 2, 306, "THE CALLOWAY", schrift("Limelight.ttf", 62), GOLD, 5)
    gesperrt(malen, BREIT / 2, 388, "PORT HALDEN WIRD GELADEN", schrift("LibreFranklin.ttf", 15), HELL, 4)
    malen.rectangle((0, 0, BREIT - 1, HOCH - 1), outline=GOLD, width=2)
    ziel = os.path.join(WURZEL, "Content/Splash/Splash.bmp"); os.makedirs(os.path.dirname(ziel), exist_ok=True); bild.save(ziel)


def symbol():
    ziel = os.path.join(WURZEL, "Build/Windows/Application.ico"); os.makedirs(os.path.dirname(ziel), exist_ok=True)
    Image.open(os.path.join(WURZEL, "Launcher/winres/icon.png")).convert("RGBA").save(ziel, sizes=[(g, g) for g in (16, 24, 32, 48, 64, 128, 256)], bitmap_format="bmp")  # als Bitmap, das liest jedes Windows in jeder Groesse


if __name__ == "__main__":
    startbild(); symbol(); print("Startbild und Symbol geschrieben")
