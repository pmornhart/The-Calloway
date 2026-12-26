"""Malt die acht Plakate fuer Leuchtkaesten, Haltestellen und Litfasssaeulen in ein Bild (Rohdaten/Texturen/T_Plakate.jpg, vier mal zwei Felder).
Aufruf: python3 Tools/plakate_malen.py (braucht Pillow und numpy). Alle Marken sind erfunden."""
import math, os, random
import numpy as np
from PIL import Image, ImageDraw, ImageFilter, ImageFont

W = os.path.dirname(os.path.dirname(os.path.abspath(__file__))); B, H = 512, 768; F = 2  # doppelt gross malen, dann verkleinern
def schrift(name, g): return ImageFont.truetype(os.path.join(W, "Content/Schriften", name + ".ttf"), int(g * F))
def verlauf(*stufen):
    y = np.linspace(0, 1, H * F); a = np.stack([np.interp(y, [s[0] for s in stufen], [s[1][k] for s in stufen]) for k in range(3)], -1); return Image.fromarray(np.repeat(a[:, None], B * F, 1).astype(np.uint8))
def text(z, x, y, t, name, g, farbe, anker="mm"):
    s = schrift(name, g)
    while z.textlength(t, s) > (B - 56) * F: g *= .95; s = schrift(name, g)
    z.text((x * F, y * F), t, farbe, s, anchor=anker)
def schein(i, form, farbe, weich, kraft=1.):
    m = Image.new("L", i.size); form(ImageDraw.Draw(m)); m = m.filter(ImageFilter.GaussianBlur(weich * F)).point(lambda v: int(min(255, v * kraft))); i.paste(Image.new("RGB", i.size, farbe), (0, 0), m)
def k(*w): return [v * F for v in w]
FETT, FEIN, ZIER = "LibreFranklinFett", "LibreFranklin", "Limelight"


def netzwerk():
    i = verlauf((0, (18, 60, 120)), (.55, (20, 150, 170)), (1, (8, 30, 60))); z = ImageDraw.Draw(i); r = random.Random(4)
    for _ in range(46): x, y, g = r.uniform(0, B), r.uniform(300, 610), r.uniform(6, 34); z.ellipse(k(x - g, y - g, x + g, y + g), outline=(120, 220, 225), width=3)
    z.rounded_rectangle(k(146, 236, 366, 600), 34 * F, (10, 14, 22)); z.rounded_rectangle(k(156, 248, 356, 588), 26 * F, (236, 242, 246)); z.rectangle(k(156, 330, 356, 500), (240, 150, 70)); z.ellipse(k(226, 350, 286, 410), (255, 226, 160)); z.polygon(k(156, 500, 216, 420, 266, 470, 316, 410, 356, 460, 356, 500), (30, 70, 100)); z.ellipse(k(170, 276, 206, 312), (190, 40, 60)); z.rectangle(k(218, 286, 320, 300), (150, 160, 170))
    text(z, 256, 90, "Hafenblick", FETT, 66, (255, 255, 255)); text(z, 256, 156, "Wer hat dich gesehen?", FEIN, 34, (220, 245, 248)); text(z, 256, 690, "Jetzt laden", FETT, 34, (255, 255, 255)); return i
def radio():
    i = verlauf((0, (40, 8, 60)), (.6, (190, 30, 90)), (1, (250, 130, 60))); z = ImageDraw.Draw(i)
    for n in range(9): g = 60 + n * 34; z.arc(k(256 - g, 430 - g, 256 + g, 430 + g), 205, 335, (255, 200 - n * 12, 150), 5 * F)
    z.ellipse(k(222, 396, 290, 464), (255, 240, 220)); z.polygon(k(246, 460, 266, 460, 300, 640, 212, 640), (30, 6, 40)); text(z, 256, 92, "Asphalt 98", ZIER, 78, (255, 240, 225)); text(z, 256, 700, "Lauter als dein Motor", FETT, 34, (50, 8, 40)); return i
def fisch():
    i = verlauf((0, (4, 14, 26)), (1, (6, 60, 78))); z = ImageDraw.Draw(i)
    schein(i, lambda m: m.ellipse(k(90, 260, 420, 520), 255), (255, 140, 30), 60, .7); z.ellipse(k(130, 310, 350, 470), (255, 160, 40)); z.polygon(k(330, 390, 440, 300, 420, 390, 440, 480), (255, 120, 20)); z.polygon(k(200, 320, 260, 250, 300, 330), (255, 120, 20)); z.ellipse(k(168, 356, 192, 380), (20, 10, 6))
    for x in range(5): z.arc(k(210 + x * 24, 340, 250 + x * 24, 440), 290, 70, (255, 200, 110), 3 * F)
    text(z, 256, 120, "Goldfisch", ZIER, 86, (255, 190, 80)); text(z, 256, 196, "Club, Bar, Aquarium", FEIN, 32, (170, 220, 225)); text(z, 256, 640, "Freitag bis zum Morgen", FETT, 34, (255, 255, 255)); text(z, 256, 690, "Bitte nicht füttern.", FEIN, 28, (170, 220, 225)); return i
def oper():
    i = verlauf((0, (236, 226, 204)), (1, (214, 196, 160))); z = ImageDraw.Draw(i)
    for n in range(13): x = 20 + n * 40; z.polygon(k(x, 180, x + 22, 180, x + 34, 600, x - 8, 600), (150, 20, 34) if n % 2 else (120, 12, 26))
    z.ellipse(k(176, 330, 336, 520), (20, 12, 12)); z.ellipse(k(186, 340, 326, 506), (236, 226, 204)); z.polygon(k(206, 400, 246, 392, 240, 420, 212, 424), (20, 12, 12)); z.polygon(k(306, 400, 266, 392, 272, 420, 300, 424), (20, 12, 12)); z.arc(k(214, 400, 298, 480), 30, 150, (20, 12, 12), 7 * F)
    text(z, 256, 74, "Opernhaus", ZIER, 70, (30, 14, 14)); text(z, 256, 134, "Port Halden", FEIN, 36, (90, 40, 30)); text(z, 256, 652, "Spielzeit 2015", FETT, 46, (120, 12, 26)); text(z, 256, 706, "Karten an der Abendkasse", FEIN, 28, (70, 36, 28)); return i
def mobil():
    i = verlauf((0, (245, 247, 250)), (1, (205, 222, 236))); z = ImageDraw.Draw(i)
    for n in range(5): h = 60 + n * 62; z.rounded_rectangle(k(96 + n * 68, 560 - h, 146 + n * 68, 560), 10 * F, (20 + n * 8, 90 + n * 14, 200))
    text(z, 256, 86, "Halden Mobil", FETT, 62, (12, 40, 96)); text(z, 256, 628, "Netz bis in den", FEIN, 38, (30, 50, 80)); text(z, 256, 676, "letzten Hinterhof.", FETT, 38, (12, 40, 96)); return i
def faehre():
    i = verlauf((0, (255, 190, 110)), (.5, (240, 110, 90)), (.52, (40, 70, 110)), (1, (10, 26, 50))); z = ImageDraw.Draw(i); schein(i, lambda m: m.ellipse(k(186, 296, 326, 436), 255), (255, 236, 180), 26, .8); z.ellipse(k(206, 316, 306, 416), (255, 244, 208)); z.rectangle(k(0, 392, 512, 420), (40, 70, 110))
    z.polygon(k(60, 440, 452, 440, 410, 512, 104, 512), (240, 240, 240)); z.rectangle(k(130, 396, 372, 440), (250, 250, 250)); z.rectangle(k(170, 360, 320, 396), (240, 240, 240)); z.rectangle(k(262, 316, 296, 360), (190, 30, 40))
    for n in range(8): z.rectangle(k(146 + n * 28, 408, 162 + n * 28, 424), (40, 70, 110))
    for n in range(6): z.line(k(40 + n * 30, 550 + n * 22, 470 - n * 30, 550 + n * 22), (90, 130, 170), 4 * F)
    text(z, 256, 90, "Nordlicht Fähren", ZIER, 60, (60, 14, 30)); text(z, 256, 150, "Einfach mal weg.", FEIN, 36, (90, 24, 34)); text(z, 256, 716, "Täglich ab Kai 7", FETT, 34, (255, 255, 255)); return i
def kaffee():
    i = verlauf((0, (30, 16, 10)), (1, (78, 40, 20))); z = ImageDraw.Draw(i); z.ellipse(k(96, 520, 416, 590), (232, 224, 212)); z.pieslice(k(136, 330, 376, 640), 0, 180, (246, 240, 230)); z.rectangle(k(136, 440, 376, 486), (246, 240, 230)); z.arc(k(346, 440, 430, 540), 260, 100, (246, 240, 230), 16 * F); z.ellipse(k(136, 414, 376, 466), (236, 226, 212)); z.ellipse(k(150, 422, 362, 460), (60, 28, 12))
    for x in (200, 256, 312): schein(i, lambda m, x=x: m.line([(int((x + 14 * math.sin(t / 9)) * F), (220 + t) * F) for t in range(0, 180, 6)], 255, 12 * F), (240, 230, 220), 7, .8)
    text(z, 256, 90, "Rösterei am Kai", ZIER, 58, (246, 226, 190)); text(z, 256, 150, "Schwarz wie die Nacht", FEIN, 34, (214, 186, 150)); text(z, 256, 690, "Ab fünf Uhr früh", FETT, 38, (246, 226, 190)); return i
def boxen():
    i = verlauf((0, (12, 12, 16)), (1, (40, 8, 12))); z = ImageDraw.Draw(i); schein(i, lambda m: m.polygon(k(200, 0, 312, 0, 470, 560, 42, 560), 255), (250, 240, 210), 40, .35)
    for s in (-1, 1):
        x = 256 + s * 82; z.ellipse(k(x - 74, 300, x + 74, 450), (190, 20, 30)); z.ellipse(k(x - s * 74 - 30, 340, x - s * 74 + 30, 420), (150, 12, 22)); z.rounded_rectangle(k(x - 46, 430, x + 46, 512), 12 * F, (170, 16, 26)); z.rectangle(k(x - 48, 486, x + 48, 512), (240, 236, 226))
    for n in range(3): z.line(k(0, 550 + n * 22, 512, 550 + n * 22), ((230, 230, 230), (200, 30, 40), (230, 230, 230))[n], 5 * F)
    text(z, 256, 90, "Boxen am Kai", FETT, 66, (255, 255, 255)); text(z, 256, 156, "Zwölf Runden, keine Ausreden", FEIN, 32, (230, 210, 180)); text(z, 256, 660, "Samstag, 20 Uhr", FETT, 46, (240, 60, 60)); text(z, 256, 712, "Eintritt für Mutige", FEIN, 28, (230, 210, 180)); return i


if __name__ == "__main__":
    blatt = Image.new("RGB", (4 * B, 2 * H))
    for n, f in enumerate((netzwerk, radio, fisch, oper, mobil, faehre, kaffee, boxen)): blatt.paste(f().resize((B, H), Image.LANCZOS), (n % 4 * B, n // 4 * H))
    blatt.save(os.path.join(W, "Rohdaten", "Texturen", "T_Plakate.jpg"), quality=90); print("8 Plakate", blatt.size)
