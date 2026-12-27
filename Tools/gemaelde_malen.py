"""Malt acht Oelbilder in ein Bild (Rohdaten/Texturen/T_Gemaelde.jpg, vier mal zwei Felder je 1024 x 768): Hafen, Bergsee, Leuchtturm, Blumen, Pappeln, Strasse im Regen, Reiher, Mondbucht.
Aufruf: python3 Tools/gemaelde_malen.py (braucht numpy, Pillow und OpenCV). Alles selbst gemalt: erst eine Skizze aus Flaechen, dann viele tausend Pinselstriche von grob nach fein."""
import math, os, random, sys
from concurrent.futures import ProcessPoolExecutor
import cv2
import numpy as np
from PIL import Image, ImageDraw, ImageFilter

W = os.path.dirname(os.path.dirname(os.path.abspath(__file__))); B, H = 1024, 768


def verlauf(*s):
    y = np.linspace(0, 1, H); return Image.fromarray(np.repeat(np.stack([np.interp(y, [a for a, _ in s], [c[k] for _, c in s]) for k in range(3)], -1)[:, None], B, 1).astype(np.uint8))
def rausch(saat, gx, gy, stufen=4):
    r = np.random.default_rng(saat); a = np.zeros((H, B))
    for i in range(stufen): a += cv2.resize(r.random((max(2, gy << i), max(2, gx << i))), (B, H), interpolation=cv2.INTER_CUBIC) * .5 ** i
    return np.clip((a - a.min()) / (a.max() - a.min()), 0, 1)
def misch(i, farbe, m): a = np.asarray(i, float); return Image.fromarray((a + (np.array(farbe, float) - a) * m[..., None]).clip(0, 255).astype(np.uint8))
def wolken(i, saat, hell, dunkel, bis, kraft=.8):
    n = rausch(saat, 3, 7); y = np.linspace(0, 1, H)[:, None]; m = np.clip((n - .48) * 3.2, 0, 1) * np.clip((bis - y) * 7, 0, 1) * kraft; schatten = np.roll(m, 26, 0) * np.clip((bis - y) * 7, 0, 1)
    return misch(misch(i, dunkel, schatten * .75), hell, m)
def kamm(z, saat, h, hub, farbe, rauh=1.):
    r = random.Random(saat); p = [r.uniform(0, 7) for _ in range(6)]; o = [(x, h - hub * (.5 * math.sin(x / 190 + p[0]) + .28 * math.sin(x / 83 + p[1]) + rauh * (.14 * math.sin(x / 31 + p[2]) + .07 * math.sin(x / 13 + p[3])))) for x in range(-4, B + 8, 4)]; z.polygon(o + [(B + 8, H), (-8, H)], fill=farbe); return o
def schein(i, x, y, r, farbe, kraft=1.): yy, xx = np.mgrid[0:H, 0:B]; return misch(i, farbe, np.clip(np.exp(-((xx - x) ** 2 + (yy - y) ** 2) / (2 * r * r)) * kraft, 0, 1))
def spiegel(i, ufer, dunkel=.78, welle=9, saat=1):
    a = np.asarray(i).astype(np.float32); yy, xx = np.mgrid[0:H, 0:B].astype(np.float32); t = np.clip(yy - ufer, 0, None); n = rausch(saat, 6, 60, 3).astype(np.float32) - .5
    b = cv2.remap(a, xx + n * welle * (1 + t / 60), np.clip(ufer - t * 1.05 + n * 14, 0, H - 1), cv2.INTER_LINEAR) * dunkel; m = (yy > ufer)[..., None]; return Image.fromarray(np.where(m, b, a).clip(0, 255).astype(np.uint8))
def lichter(i, punkte, laenge=130):
    """Lampen mit Spiegelung im Wasser oder auf nassem Pflaster"""
    r = random.Random(3)
    for x, y, u, f, g in punkte:
        i = schein(i, x, y, g * 2.6, f, .75); z = ImageDraw.Draw(i); z.ellipse((x - g * .45, y - g * .45, x + g * .45, y + g * .45), fill=(255, 246, 214))
        for k in range(int(laenge / 7)): q = u + k * 7 + r.uniform(-2, 2); w = g * (.7 + k * .03) * r.uniform(.4, 1.3); c = tuple(int(v * (1 - k / (laenge / 7) * .55)) for v in f); v = r.uniform(-6, 6); z.ellipse((x - w + v, q, x + w + v, q + 4), fill=c)
    return i


def hafen():
    i = verlauf((0, (58, 74, 108)), (.28, (142, 112, 118)), (.46, (240, 166, 96)), (.56, (255, 212, 138)), (1, (90, 70, 80))); i = wolken(i, 5, (250, 182, 128), (96, 80, 108), .5); i = schein(i, 690, 408, 70, (255, 238, 186), 1.1); z = ImageDraw.Draw(i)
    r = random.Random(2); x = -10
    while x < 420: b, h = r.randint(28, 62), r.randint(38, 104) * (1.25 - x / 700); z.polygon([(x, 432), (x, 432 - h), (x + b / 2, 432 - h - b * .45), (x + b, 432 - h), (x + b, 432)], fill=(70 + r.randint(-8, 8), 56, 74)); [z.rectangle((x + k * 14 + 8, 432 - h + 14 + j * 22, x + k * 14 + 13, 432 - h + 23 + j * 22), fill=(255, 206, 120)) for k in range(int(b / 16)) for j in range(int(h / 24)) if r.random() < .5]; x += b
    z.polygon([(196, 432), (196, 280), (214, 230), (232, 280), (232, 432)], fill=(62, 50, 70)); i = spiegel(i, 432, .86, 10); z = ImageDraw.Draw(i)
    def schiff(x, y, s, f):
        z.polygon([(x - 92 * s, y - 22 * s), (x + 98 * s, y - 30 * s), (x + 74 * s, y + 10 * s), (x - 74 * s, y + 10 * s)], fill=f)
        for m, h in ((-40, 190), (24, 215)):
            z.line([(x + m * s, y - 20 * s), (x + m * s, y - h * s)], fill=f, width=max(2, int(5 * s)))
            for k, q in enumerate((.36, .62, .84)): w = (52 - k * 11) * s; h1, h2 = y - h * (q - .20) * s, y - h * (q + .02) * s; z.polygon([(x + m * s - w, h1), (x + m * s + w, h1), (x + m * s + w * .84, h2), (x + m * s - w * .84, h2)], fill=(214 - k * 8, 176 - k * 6, 140))
        z.line([(x + 98 * s, y - 30 * s), (x + 150 * s, y - 62 * s), (x + 24 * s, y - 200 * s)], fill=f, width=max(1, int(3 * s))); z.polygon([(x + 142 * s, y - 58 * s), (x + 60 * s, y - 44 * s), (x + 34 * s, y - 160 * s)], fill=(222, 186, 146))
        for k in range(34): w = 86 * s * r.uniform(.3, 1); q = y + 12 * s + k * 5.4 * s; z.line([(x - w + r.uniform(-8, 8), q), (x + w + r.uniform(-8, 8), q)], fill=tuple(int(v + (110 - v) * k / 60) for v in f), width=max(1, int(3 * s)))
    schiff(800, 446, .55, (72, 52, 62)); schiff(500, 512, 1.18, (44, 30, 36)); [z.line([(690 + r.gauss(0, 26 + k * .5), 436 + k * 3.4), (690 + r.gauss(0, 26 + k * .5) + 34, 436 + k * 3.4)], fill=(255, 226, 158), width=3) for k in range(96)]; return i
def bergsee():
    i = verlauf((0, (92, 140, 190)), (.5, (206, 214, 214)), (1, (80, 110, 110))); i = wolken(i, 8, (250, 246, 236), (150, 168, 190), .46); z = ImageDraw.Draw(i); r = random.Random(5)
    for saat, h, gip, f, s in ((1, 420, 330, (134, 150, 178), (232, 236, 242)), (4, 430, 250, (96, 112, 134), (214, 222, 230))):
        for k in range(3):
            x = r.randint(60, 960); b = gip * r.uniform(.8, 1.1); g = h - gip * r.uniform(.72, 1.02); z.polygon([(x - b, h + 6), (x, g), (x + b, h + 6)], fill=f); z.polygon([(x, g), (x + b, h + 6), (x + b * .12, h + 6)], fill=tuple(int(v * .78) for v in f)); l = [(x, g)] + [(x + b * q * v + r.uniform(-6, 6), g + (h - g) * q * (1 if j % 2 else .78)) for v in (1,) for j, q in enumerate((.16, .22, .30, .36))] + [(x + 10, g + (h - g) * .2)] + [(x - b * q + r.uniform(-6, 6), g + (h - g) * q * (1 if j % 2 else .8)) for j, q in enumerate((.42, .34, .24, .15))]; z.polygon(l, fill=s)
    kamm(z, 3, 418, 26, (62, 88, 74)); kamm(z, 9, 446, 20, (44, 70, 54)); i = spiegel(i, 462, .88, 6); z = ImageDraw.Draw(i); ufer = kamm(z, 12, 676, 40, (70, 92, 44))
    for k in range(900): x, y = r.uniform(0, B), r.uniform(668, H); z.line([(x, y), (x + r.uniform(-7, 7), y - r.uniform(8, 26))], fill=r.choice(((104, 128, 56), (56, 80, 38), (150, 150, 74), (206, 120, 70), (228, 208, 120))), width=2)
    for x, y, h in ((70, 700, 470), (150, 716, 400), (232, 690, 280), (930, 706, 360), (990, 720, 500)):
        z.rectangle((x - 5, y - h * .4, x + 5, y), fill=(52, 38, 30))
        for k in range(16): q = k / 15; w = h * .19 * (.12 + q); u = y - h * (1 - q * .86); z.polygon([(x, u - h * .07), (x + w, u + h * .045 + r.uniform(-5, 5)), (x - w, u + h * .045 + r.uniform(-5, 5))], fill=r.choice(((28, 54, 40), (36, 66, 46), (22, 44, 36))))
    return i
def leuchtturm():
    i = verlauf((0, (30, 44, 60)), (.42, (104, 122, 128)), (.55, (190, 184, 152)), (1, (24, 50, 60))); i = wolken(i, 21, (196, 194, 180), (26, 36, 50), .56, .95); z = ImageDraw.Draw(i); r = random.Random(7)
    for k in range(15):
        y = 420 + k * k * 1.7; f = (int(74 - k * 2.6), int(110 - k * 3), int(116 - k * 2.6)); o = [(x, y - (6 + k * 3.4) * (math.sin(x / (34 + k * 9) + k * 1.9) + .5 * math.sin(x / (15 + k * 4) + k))) for x in range(-6, B + 8, 6)]; z.polygon(o + [(B, H), (0, H)], fill=f)
        for a, b in zip(o, o[1:]):
            if r.random() < .30 + .02 * k and a[1] < y: z.line([a, b], fill=(222, 230, 222), width=2 + k // 3)
    z.polygon([(610, 500), (650, 440), (730, 392), (840, 372), (940, 392), (1030, 420), (1030, 640), (820, 610), (700, 580)], fill=(50, 46, 46)); [z.polygon([(x, y), (x + r.uniform(20, 60), y + r.uniform(-6, 20)), (x + r.uniform(4, 34), y + r.uniform(24, 60))], fill=r.choice(((74, 68, 64), (36, 34, 38), (96, 88, 78)))) for x, y in ((r.uniform(660, 1000), r.uniform(410, 560)) for _ in range(46))]
    i = schein(i, 840, 134, 90, (255, 232, 160), .8); z = ImageDraw.Draw(i); z.polygon([(840, 134), (0, 40), (0, 176)], fill=(198, 190, 152)); i = Image.blend(i, wolken(i, 21, (196, 194, 180), (26, 36, 50), .5, .8), .55); z = ImageDraw.Draw(i)
    z.polygon([(806, 384), (816, 160), (864, 160), (876, 384)], fill=(226, 220, 204)); [z.polygon([(806 + (384 - y) * .045, y), (876 - (384 - y) * .054, y), (876 - (424 - y) * .054, y - 40), (806 + (424 - y) * .045, y - 40)], fill=(170, 44, 36)) for y in (356, 276, 212)]; z.polygon([(846, 160), (864, 160), (876, 384), (850, 384)], fill=(150, 120, 112)); z.rectangle((808, 152, 872, 162), fill=(40, 40, 44)); z.rectangle((822, 116, 858, 152), fill=(255, 236, 168)); z.polygon([(816, 116), (864, 116), (840, 90)], fill=(140, 34, 30))
    for _ in range(420): x = r.gauss(690, 90); y = 590 - abs(r.gauss(0, 60)); z.ellipse((x, y, x + r.uniform(3, 13), y + r.uniform(3, 9)), fill=(228, 234, 228))
    return i
def blumen():
    i = verlauf((0, (52, 38, 28)), (.62, (92, 66, 42)), (.64, (112, 70, 38)), (1, (62, 34, 20))); i = schein(i, 380, 260, 260, (150, 112, 66), .7); z = ImageDraw.Draw(i); r = random.Random(11)
    z.ellipse((330, 646, 760, 712), fill=(44, 24, 16)); z.polygon([(438, 420), (590, 420), (620, 500), (616, 610), (570, 674), (458, 674), (412, 610), (408, 500)], fill=(38, 74, 112)); z.polygon([(540, 420), (590, 420), (620, 500), (616, 610), (570, 674), (530, 674), (566, 560)], fill=(20, 40, 70)); z.ellipse((436, 404, 592, 438), fill=(60, 100, 140)); z.line([(442, 470), (430, 560), (452, 640)], fill=(150, 190, 212), width=8)
    for _ in range(90): a = r.uniform(math.pi * 1.02, math.pi * 1.98); l = r.uniform(120, 330); x, y = 514 + math.cos(a) * l * 1.15, 420 + math.sin(a) * l; z.line([(514 + r.uniform(-50, 50), 420), (x, y)], fill=(44, 70, 34), width=4); z.ellipse((x - 26, y - 9, x + 26, y + 9), fill=r.choice(((54, 86, 40), (84, 110, 52), (32, 56, 32))))
    for x, y, g, f in sorted(((514 + math.cos(a) * l * 1.15, 400 + math.sin(a) * l, r.uniform(34, 62), r.choice(((206, 50, 44), (238, 200, 190), (244, 178, 62), (240, 232, 214), (176, 60, 96), (222, 110, 60)))) for a, l in ((r.uniform(math.pi * 1.0, math.pi * 2.0), r.uniform(20, 300)) for _ in range(44))), key=lambda q: q[2]):
        for ring in range(4):
            for k in range(9 - ring): a = k * math.tau / (9 - ring) + ring; q = g * (1 - ring * .24); u, v = x + math.cos(a) * q * .55, y + math.sin(a) * q * .5; c = tuple(int(min(255, w * (.62 + .16 * ring + r.uniform(-.06, .10)))) for w in f); z.ellipse((u - q * .42, v - q * .36, u + q * .42, v + q * .36), fill=c)
        z.ellipse((x - g * .16, y - g * .16, x + g * .16, y + g * .16), fill=(120, 74, 24))
    for x, y, f in ((250, 690, (206, 112, 40)), (318, 706, (190, 60, 40)), (790, 700, (214, 170, 70))): z.ellipse((x - 44, y - 40, x + 44, y + 40), fill=f); z.ellipse((x - 26, y - 28, x + 2, y - 6), fill=tuple(min(255, v + 46) for v in f)); z.ellipse((x - 60, y + 30, x + 60, y + 48), outline=None, fill=(46, 24, 14)); z.ellipse((x - 42, y - 38, x + 42, y + 36), fill=f); z.ellipse((x - 26, y - 28, x + 2, y - 6), fill=tuple(min(255, v + 46) for v in f))
    [z.ellipse((x, y, x + 34, y + 14), fill=(214, 70, 60)) for x, y in ((640, 690), (690, 716), (150, 722))]; return i
def pappeln():
    i = verlauf((0, (66, 92, 142)), (.3, (190, 150, 142)), (.48, (252, 196, 112)), (1, (150, 110, 50))); i = wolken(i, 30, (255, 206, 150), (110, 100, 140), .48, .9); i = schein(i, 330, 372, 60, (255, 244, 200), 1.1); z = ImageDraw.Draw(i); r = random.Random(13)
    kamm(z, 2, 392, 26, (112, 104, 130)); kamm(z, 6, 408, 14, (96, 100, 92))
    for k in range(26): y = 412 + k * k * .56; f = r.choice(((214, 164, 62), (198, 140, 50), (228, 184, 84), (160, 128, 52), (122, 122, 54))); z.polygon([(0, y + r.uniform(-4, 4)), (B, y + r.uniform(-8, 8)), (B, H), (0, H)], fill=f)
    z.polygon([(470, 412), (486, 412), (720, H), (330, H)], fill=(206, 178, 138)); z.polygon([(476, 412), (480, 412), (560, H), (500, H)], fill=(170, 160, 86))
    for k in range(7):
        s = 1.55 ** k * .16
        for v in (-1, 1): x = 478 + v * (30 + 400 * s * .5); y = 414 + 210 * s * .62; h = 330 * s; z.polygon([(x, y), (x + v * -300 * s, y + 24 * s), (x + v * -300 * s, y + 34 * s), (x, y + 14 * s)], fill=(140, 104, 46)); [z.ellipse((x + w - 14 * s, y - h * q - 16 * s, x + w + 14 * s, y - h * q + 22 * s), fill=r.choice(((46, 60, 34), (66, 78, 38), (110, 104, 44), (34, 46, 32)))) for q in [j / 60 for j in range(5, 61)] for w in (r.gauss(0, 13 * s), r.gauss(0, 13 * s))]
    for _ in range(900): x, y = r.uniform(0, B), H - abs(r.gauss(0, 90)); z.line([(x, y), (x + r.uniform(-5, 5), y - r.uniform(10, 34))], fill=r.choice(((240, 200, 100), (150, 104, 40), (196, 60, 40), (250, 226, 150))), width=2)
    return i
def regenstrasse():
    i = verlauf((0, (26, 34, 58)), (.4, (74, 78, 104)), (.52, (176, 140, 112)), (1, (24, 28, 44))); z = ImageDraw.Draw(i); r = random.Random(17)
    for v in (-1, 1):
        for k in range(6, -1, -1):
            s = 1.42 ** (6 - k) * .125; x0, x1 = 512 + v * (40 + 620 * s * .62), 512 + v * (40 + 620 * s * 1.42 * .62); h0 = 430 - 520 * s * (.9 + .3 * r.random()); c = 30 + k * 9; z.polygon([(x0, 440 + 60 * s), (x0, h0), (x1, h0 - 60 * s), (x1, 440 + 100 * s)], fill=(c, c + 4, c + 20))
            for a in range(4):
                for b in range(9):
                    if r.random() < .5: q = x0 + (x1 - x0) * (a + .3) / 4; w = (x1 - x0) * .10; y = h0 + 26 * s + b * 74 * s; (y < 380) and z.rectangle((min(q, q + w), y, max(q, q + w), y + 40 * s), fill=r.choice(((250, 196, 104), (238, 164, 84), (150, 170, 190))))
            z.polygon([(x0, 392), (x1, 380), (x1, 440 + 80 * s), (x0, 440 + 40 * s)], fill=r.choice(((250, 186, 96), (232, 120, 74), (110, 176, 190), (244, 208, 140))))
    i = spiegel(i, 470, .72, 22, 4); i = lichter(i, [(512 + v * x, y, y + u, (255, 206, 128), g) for v in (-1, 1) for x, y, u, g in ((60, 372, 112, 7), (118, 340, 170, 11), (236, 268, 290, 18), (420, 130, 520, 30))], 190); z = ImageDraw.Draw(i)
    [z.line([(512 + v * x, y + g * .5), (512 + v * x, u)], fill=(18, 20, 30), width=max(2, int(g * .3))) for v in (-1, 1) for x, y, u, g in ((60, 372, 474, 7), (118, 340, 500, 11), (236, 268, 556, 18), (420, 130, 690, 30))]
    def mensch(x, y, s, schirm, mantel):
        z.polygon([(x - 26 * s, y - 118 * s), (x + 26 * s, y - 118 * s), (x + 36 * s, y - 30 * s), (x - 36 * s, y - 30 * s)], fill=mantel); [z.line([(x + v * 12 * s, y - 32 * s), (x + v * 15 * s, y)], fill=(18, 18, 24), width=int(11 * s)) for v in (-1, 1)]; z.ellipse((x - 13 * s, y - 148 * s, x + 13 * s, y - 114 * s), fill=(140, 100, 80)); z.line([(x + 20 * s, y - 90 * s), (x + 8 * s, y - 210 * s)], fill=(20, 20, 24), width=max(2, int(4 * s))); z.pieslice((x - 74 * s, y - 214 * s, x + 90 * s, y - 86 * s), 180, 360, fill=schirm); z.pieslice((x - 40 * s, y - 214 * s, x + 30 * s, y - 86 * s), 180, 360, fill=tuple(min(255, int(v * 1.35 + 10)) for v in schirm))
        for k in range(18): w = 40 * s * r.uniform(.4, 1); z.line([(x - w, y + k * 6 * s), (x + w, y + k * 6 * s)], fill=tuple(int(v * .7 + 14) for v in (schirm if k > 9 else mantel)), width=max(1, int(2 * s)))
    mensch(566, 520, .52, (30, 34, 48), (40, 40, 52)); mensch(466, 548, .66, (126, 34, 36), (54, 44, 46)); mensch(604, 640, 1.22, (178, 34, 34), (34, 38, 60)); mensch(690, 644, 1.18, (24, 28, 40), (58, 48, 44)); return i
def reiher():
    i = verlauf((0, (166, 186, 184)), (.35, (222, 212, 178)), (.55, (150, 170, 158)), (1, (44, 78, 82))); i = schein(i, 700, 180, 80, (255, 240, 200), .9); z = ImageDraw.Draw(i); r = random.Random(23); kamm(z, 3, 330, 22, (140, 158, 150)); kamm(z, 8, 352, 20, (112, 136, 122)); i = spiegel(i, 372, .92, 8, 6); z = ImageDraw.Draw(i)
    f, d, h = (92, 116, 140), (52, 66, 88), (206, 212, 208)
    def vogel(z):
        z.polygon([(410, 420), (470, 372), (560, 372), (640, 420), (700, 482), (640, 470), (560, 484), (470, 478), (420, 456)], fill=f); [z.polygon([(500 + k * 26, 396 + k * 8), (610 + k * 18, 428 + k * 13), (590 + k * 16, 452 + k * 10), (490 + k * 24, 430 + k * 8)], fill=c) for k, c in enumerate((d, (118, 142, 164), d, (70, 88, 110)))]
        hals = [(436, 420), (404, 372), (408, 320), (444, 282), (452, 240), (428, 206), (398, 200)]; [z.line(hals, fill=c, width=w, joint="curve") for c, w in ((d, 34), (h, 26), ((166, 178, 182), 10))]; z.ellipse((362, 178, 424, 222), fill=h); z.polygon([(380, 184), (420, 186), (500, 214), (470, 214), (416, 202)], fill=(24, 28, 40)); z.polygon([(372, 192), (250, 218), (372, 212)], fill=(218, 160, 60)); z.ellipse((376, 192, 386, 202), fill=(20, 20, 20)); [z.line([(424 + k * 6, 430), (416 + k * 8, 478 + k * 5)], fill=h, width=5) for k in range(5)]
        z.line([(536, 480), (540, 560), (532, 668)], fill=(70, 60, 48), width=9); z.line([(566, 480), (600, 540), (562, 590)], fill=(80, 68, 52), width=8)
    vogel(z); [z.line([(540 + r.gauss(0, 40 + k), 660 + k * 5), (540 + r.gauss(0, 40 + k) + 40, 660 + k * 5)], fill=r.choice(((84, 108, 124), (54, 74, 88), (190, 200, 186))), width=3) for k in range(22)]
    for _ in range(260): x = r.choice((r.gauss(90, 90), r.gauss(930, 90))); y = r.uniform(620, H + 30); q = r.uniform(180, 420); v = r.uniform(-40, 40); z.line([(x, y), (x + v * .4, y - q * .6), (x + v, y - q)], fill=r.choice(((86, 104, 50), (50, 72, 42), (150, 146, 74), (112, 122, 60))), width=r.choice((3, 4, 5))); r.random() < .2 and z.ellipse((x + v - 6, y - q - 26, x + v + 6, y - q + 26), fill=(96, 60, 34))
    return i
def mondbucht():
    i = verlauf((0, (12, 22, 52)), (.42, (40, 74, 118)), (.52, (96, 128, 152)), (1, (10, 26, 48))); i = wolken(i, 44, (120, 144, 172), (14, 24, 50), .5, .85); i = schein(i, 610, 150, 110, (180, 200, 206), .8); z = ImageDraw.Draw(i); r = random.Random(29); z.ellipse((574, 114, 646, 186), fill=(250, 246, 222)); kamm(z, 5, 388, 40, (30, 48, 78)); z.polygon([(0, 260), (120, 250), (220, 320), (330, 380), (420, 404), (0, 420)], fill=(18, 28, 50))
    i = spiegel(i, 404, .8, 12, 9); i = lichter(i, [(x, y, 410 + r.uniform(0, 10), (255, 196, 110), g) for x, y, g in ((60, 330, 9), (112, 352, 8), (168, 372, 9), (214, 366, 7), (268, 392, 8), (318, 398, 7))], 150); z = ImageDraw.Draw(i)
    [z.line([(610 + r.gauss(0, 14 + k * .8) - 22, 408 + k * 3.6), (610 + r.gauss(0, 14 + k * .8) + 22, 408 + k * 3.6)], fill=r.choice(((236, 238, 216), (190, 206, 208), (140, 170, 190))), width=3) for k in range(98)]
    z.polygon([(430, 566), (470, 596), (700, 600), (770, 552), (700, 570), (500, 574)], fill=(16, 18, 30)); z.line([(590, 572), (596, 330)], fill=(20, 22, 32), width=6); z.polygon([(602, 340), (602, 550), (740, 544)], fill=(196, 196, 184)); z.polygon([(588, 360), (586, 552), (484, 558)], fill=(150, 156, 160)); z.ellipse((536, 536, 552, 556), fill=(120, 90, 74)); z.polygon([(530, 574), (532, 552), (558, 552), (562, 574)], fill=(26, 30, 44)); i = schein(i, 505, 556, 20, (255, 200, 110), .9); z = ImageDraw.Draw(i)
    [z.line([(600 + r.gauss(0, 70), 604 + k * 5), (600 + r.gauss(0, 70) + 60, 604 + k * 5)], fill=r.choice(((22, 30, 48), (30, 44, 66), (170, 176, 172))), width=3) for k in range(20)]; return i


def pinsel(bild, saat):
    """Oelfarbe: Striche folgen den Kanten, erst breit, dann schmal, wo die Skizze feiner ist. Dazu ein Relief der Borsten."""
    quelle = np.asarray(bild.filter(ImageFilter.GaussianBlur(1))).astype(np.float32); r = np.random.default_rng(saat); aus = cv2.GaussianBlur(quelle, (0, 0), 14) * .9; hoehe = np.zeros((H, B), np.float32)
    for dick, laenge, anzahl, grenze in ((22, 74, 3600, 0), (12, 46, 9000, 7), (6, 27, 24000, 8), (3, 15, 42000, 10)):
        vor = cv2.GaussianBlur(quelle, (0, 0), dick * .42); grau = cv2.GaussianBlur(cv2.cvtColor(vor, cv2.COLOR_RGB2GRAY), (0, 0), dick * .5); gx, gy = cv2.Sobel(grau, cv2.CV_32F, 1, 0, ksize=3), cv2.Sobel(grau, cv2.CV_32F, 0, 1, ksize=3)
        jxx, jyy, jxy = (cv2.GaussianBlur(q, (0, 0), dick) for q in (gx * gx, gy * gy, gx * gy)); winkel = .5 * np.arctan2(2 * jxy, jxx - jyy) + math.pi / 2; fehlt = np.abs(vor - aus).mean(-1)
        for x, y, t, u in zip(r.integers(0, B, anzahl), r.integers(0, H, anzahl), r.random(anzahl), r.normal(0, 1, (anzahl, 4))):
            if fehlt[y, x] < grenze: continue
            w = winkel[y, x] + u[0] * .16; l = laenge * (.55 + .8 * t) / 2; c = np.clip(vor[y, x] * (1 + u[1] * .055) + u[2] * 4 + np.array((1, 0, -1)) * u[3] * 4, 0, 255); d = (math.cos(w) * l, math.sin(w) * l); a, b = (int(x - d[0]), int(y - d[1])), (int(x + d[0]), int(y + d[1])); s = max(1, int(dick * (.7 + .5 * t)))
            cv2.line(aus, a, b, tuple(float(q) for q in c), s, cv2.LINE_AA); cv2.line(hoehe, a, b, float(t * .8 + .2), s, cv2.LINE_AA)
            if s > 3: n = (-d[1] / l * s * .3, d[0] / l * s * .3); cv2.line(hoehe, (int(a[0] + n[0]), int(a[1] + n[1])), (int(b[0] + n[0]), int(b[1] + n[1])), float(t), max(1, s // 4), cv2.LINE_AA)
    hoehe = cv2.GaussianBlur(hoehe, (0, 0), .8); licht = (np.roll(hoehe, 1, 0) - np.roll(hoehe, -1, 0)) + (np.roll(hoehe, 1, 1) - np.roll(hoehe, -1, 1)) * .6; tuch = np.sin(np.arange(B) * 2.1)[None] * np.sin(np.arange(H) * 2.1)[:, None]
    yy, xx = np.mgrid[-1:1:H * 1j, -1:1:B * 1j]; aus = aus * (1 + np.clip(licht, -.6, .6) * .20 + tuch * .012)[..., None] * (1 - .16 * np.clip(xx ** 2 + yy ** 2 - .5, 0, 1))[..., None]; firnis = np.array((1.02, .985, .90)); return Image.fromarray((aus * firnis).clip(0, 255).astype(np.uint8))


BILDER = (hafen, bergsee, leuchtturm, blumen, pappeln, regenstrasse, reiher, mondbucht)
def male(k): cv2.setNumThreads(1); return pinsel(BILDER[k](), k + 1)


if __name__ == "__main__":
    with ProcessPoolExecutor(4) as p: fertig = list(p.map(male, range(8)))
    alles = Image.new("RGB", (4 * B, 2 * H)); [alles.paste(q, (k % 4 * B, k // 4 * H)) for k, q in enumerate(fertig)]; ziel = os.path.join(W, "Rohdaten", "Texturen", "T_Gemaelde.jpg"); alles.save(ziel, quality=88); print(ziel, os.path.getsize(ziel) // 1024, "KB")
