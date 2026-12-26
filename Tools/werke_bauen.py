"""Wahrzeichen: Hochofen, Kuehlturm, Werft, Bahnhofshalle, Uhrturm, Saeulenfront und so weiter. Wird von requisiten_bauen.py mitgebaut, alles eigene Modelle.

Jedes Modell ist auf 1 x 1 x 1 Meter gestaucht, das Spiel streckt es auf die Masse aus Core/CallowayStadtbild.cpp (Wahrzeichen). Gebaut wird in echten Metern.
Vorn zur Strasse ist hier +Y (in Unreal -Y), unten Mitte ist der Nullpunkt.
"""
import math, random
import bpy
from mathutils import Matrix
from autos_bauen import netz, kasten, drehteil, rohr, STOFFE

STOFFE.update({"Beton": ((.23, .22, .20), 0, .85), "Rost": ((.17, .060, .028), .2, .8), "Kesselblech": ((.075, .095, .105), .4, .55), "Zifferblatt": ((1, .9, .7), 0, .5), "NeonRot": ((1, .03, .1), 0, .4), "NeonBlau": ((.05, .25, 1), 0, .4),
               "Glut": ((1, .25, .03), 0, .8), "Zinkdach": ((.20, .22, .23), .6, .5), "Hellstein": ((.42, .38, .31), 0, .8), "Schiffsrot": ((.26, .035, .022), 0, .5), "Schiffsblau": ((.018, .045, .085), .1, .4)})
PI = math.pi
def kreis(r, z, x=0., y=0., n=24): return [(x + r * math.cos(2 * PI * i / n), y + r * math.sin(2 * PI * i / n), z) for i in range(n + 1)]
def stab(a, b, d, s): rohr("Stab", [a, b], d, s, weich=False, fein=1)
def buehne(r0, r1, z, x=0., y=0., s="Geruest", n=20):
    """Umlauf mit Gelaender und ein paar Lampen"""
    drehteil("Umlauf", [(r0, z), (r1, z), (r1, z + .18), (r0, z + .18)], (x, y, 0), (0, 0, 1), s, n)
    for h in (.65, 1.2): rohr("Gelaender", kreis(r1 - .06, z + h, x, y, n), .045, s, weich=False, fein=0)
    for i in range(0, n, 2): w = 2 * PI * i / n; stab((x + (r1 - .06) * math.cos(w), y + (r1 - .06) * math.sin(w), z), (x + (r1 - .06) * math.cos(w), y + (r1 - .06) * math.sin(w), z + 1.2), .04, s)
    for i in range(4): w = PI / 4 + i * PI / 2; kasten("Licht", (x + r1 * math.cos(w), y + r1 * math.sin(w), z - .12), (.34, .34, .16), "Laternenlicht", 0)
def rahmen(x0, x1, y0, y1, z0, z1, felder, d=.28, s="Geruest"):
    """Stahlgeruest mit Kreuzverband"""
    for x in (x0, x1):
        for y in (y0, y1): kasten("Stiel", (x, y, (z0 + z1) / 2), (d * 1.6, d * 1.6, z1 - z0), s, 0)
    h = (z1 - z0) / felder
    for k in range(felder):
        a, b = z0 + k * h, z0 + (k + 1) * h
        for y in (y0, y1): kasten("Riegel", ((x0 + x1) / 2, y, b), (x1 - x0, d, d), s, 0); stab((x0, y, a), (x1, y, b), d * .3, s); stab((x1, y, a), (x0, y, b), d * .3, s)
        for x in (x0, x1): kasten("Riegel", (x, (y0 + y1) / 2, b), (d, y1 - y0, d), s, 0); stab((x, y0, a), (x, y1, b), d * .3, s); stab((x, y1, a), (x, y0, b), d * .3, s)
def fachwerk(a, b, breit, hoch, n, s="Geruest", d=.14):
    """Gitterbruecke von a nach b, beide in der Ebene y = fest"""
    (x0, y, z0), (x1, _, z1) = a, b
    for q in (-breit / 2, breit / 2):
        for h in (0, hoch): stab((x0, y + q, z0 + h), (x1, y + q, z1 + h), d, s)
        for i in range(n):
            f, g = i / n, (i + 1) / n; p = lambda t, h: (x0 + (x1 - x0) * t, y + q, z0 + (z1 - z0) * t + h)
            stab(p(f, 0), p(f, hoch), d * .6, s); stab(p(f, 0 if i % 2 else hoch), p(g, hoch if i % 2 else 0), d * .6, s)
def schraeg(name, a, b, breit, dick, s, hub=0.):
    """Platte oder Kasten von a nach b, geneigt"""
    (x0, y, z0), (x1, _, z1) = a, b; l = math.hypot(x1 - x0, z1 - z0); w = -math.atan2(z1 - z0, x1 - x0); kasten(name, ((x0 + x1) / 2 + math.sin(w) * hub, y, (z0 + z1) / 2 + math.cos(w) * hub), (l, breit, dick), s, 0, (0, w, 0))


def hochofen():  # 32 x 28 x 46
    drehteil("Ofen", [(0, 0), (5.2, 0), (5.2, 4.6), (4.7, 5.0), (4.7, 7.2), (6.1, 10.2), (6.3, 12.0), (4.3, 27.5), (3.9, 30.0), (2.5, 32.6), (2.5, 35.2), (1.5, 36.4), (0, 36.6)], (0, 0, 0), (0, 0, 1), "Rost", 32)
    for z in (1.5, 3.2, 13.5, 16.0, 18.5, 21.0, 23.5, 26.0): r = 5.25 if z < 5 else 6.3 - (z - 12.0) * 2.0 / 15.5 + .05; drehteil("Kuehlring", [(r - .1, z), (r + .14, z), (r + .14, z + .5), (r - .1, z + .5)], (0, 0, 0), (0, 0, 1), "Kesselblech", 32)
    rohr("Ringleitung", kreis(7.5, 8.6, n=32), .75, "Kesselblech", weich=False, fein=3)  # Heisswind
    for i in range(14): w = 2 * PI * i / 14; stab((7.3 * math.cos(w), 7.3 * math.sin(w), 8.2), (4.7 * math.cos(w), 4.7 * math.sin(w), 6.1), .22, "Kesselblech"); kasten("Schauloch", (5.0 * math.cos(w), 5.0 * math.sin(w), 5.9), (.5, .5, .4), "Glut", 0, (0, 0, w))
    for z, r in ((12.4, 6.2), (18.0, 5.5), (24.0, 4.8), (30.4, 3.8), (35.0, 2.5)): buehne(r, r + 2.3, z)
    rahmen(-8.4, 8.4, -8.4, 8.4, 0, 31, 5, .34)
    # Gichtgas: vier Rohre nach oben, zusammen in ein dickes, das zum Staubsack hinunterfuehrt
    for i in range(4): w = PI / 4 + i * PI / 2; rohr("Steigrohr", [(2.2 * math.cos(w), 2.2 * math.sin(w), 33.5), (3.0 * math.cos(w), 3.0 * math.sin(w), 37), (2.2 * math.cos(w), 2.2 * math.sin(w), 41), (0, 0, 43.5)], .55, "Rost")
    rohr("Fallrohr", [(0, 0, 42.6), (0, 0, 44.6), (-3.5, -1, 45), (-9, -3, 36), (-12.4, -4, 28), (-12.4, -4, 24)], 1.15, "Rost", fein=3)
    drehteil("Staubsack", [(0, 5.0), (.7, 5.0), (3.4, 10), (3.4, 20.5), (1.2, 24.6), (0, 24.6)], (-12.4, -4, 0), (0, 0, 1), "Kesselblech", 24); rahmen(-15.4, -9.4, -7, -1, 0, 11, 2, .3); buehne(3.4, 4.6, 19.5, -12.4, -4)
    # Schraegaufzug mit Kuebel
    a, b = (15.6, -2.2, .4), (1.6, -2.2, 37.6); fachwerk(a, b, 3.0, 1.7, 13); schraeg("Schiene", a, b, 2.6, .16, "Geruest"); schraeg("Kuebel", (8.9, -2.2, 18.2), (7.3, -2.2, 22.5), 2.2, 2.0, "Rost", 1.5)
    for t in (.36, .68): x, z = 15.6 - 14 * t, .4 + 37.2 * t; stab((x, -3.6, 0), (x, -3.6, z), .2, "Geruest"); stab((x, -.8, 0), (x, -.8, z), .2, "Geruest")
    # Giesshalle vorn: aus dem Tor und dem Dachreiter leuchtet es
    kasten("Giesshalle", (0, 9.6, 3.6), (17, 8, 7.2), "Rost", .05); netz("Hallendach", [(-9, 5.4, 7.2), (9, 5.4, 7.2), (9, 9.6, 9.6), (-9, 9.6, 9.6), (9, 13.9, 7.2), (-9, 13.9, 7.2)], [(0, 1, 2, 3), (3, 2, 4, 5), (1, 4, 2), (0, 3, 5)], ["Zinkdach"], glatt=False)
    kasten("Dachreiter", (0, 9.6, 9.9), (13, 1.9, 1.3), "Glut", 0); kasten("Reiterdach", (0, 9.6, 10.7), (13.6, 2.9, .24), "Zinkdach", 0)
    for x in (-5.6, 0, 5.6): kasten("Tor", (x, 13.62, 2.7), (3.8, .1, 4.4), "Glut", 0); kasten("Sturz", (x, 13.72, 5.2), (4.4, .3, .5), "Geruest", 0); [kasten("Sprosse", (x + k, 13.72, 2.7), (.18, .16, 4.4), "Geruest", 0) for k in (-1.9, -.65, .65, 1.9)]
    rohr("Fackel", [(11.5, -9.5, 0), (11.5, -9.5, 38)], .32, "Geruest", weich=False); drehteil("Flamme", [(0, 37.8), (.5, 38.2), (.75, 39.4), (.4, 41.4), (.08, 43.4), (0, 43.6)], (11.5, -9.5, 0), (0, 0, 1), "Glut", 10)


def winderhitzer():  # 28 x 10 x 34
    for x in (-9.2, 0, 9.2):
        drehteil("Erhitzer", [(0, 0), (3.6, 0), (3.6, 25), (3.95, 25.6), (3.95, 27)] + [(3.95 * math.cos(a), 27 + 3.6 * math.sin(a)) for a in [k / 7 * PI / 2 for k in range(1, 7)]] + [(0, 30.6)], (x, -.6, 0), (0, 0, 1), "Kesselblech", 32)
        for z in range(2, 25, 3): drehteil("Naht", [(3.58, z), (3.70, z), (3.70, z + .16), (3.58, z + .16)], (x, -.6, 0), (0, 0, 1), "Geruest", 32)
        buehne(3.6, 5.0, 24.4, x, -.6); drehteil("Stutzen", [(0, 30.4), (.5, 30.4), (.5, 32.6), (0, 32.8)], (x, -.6, 0), (0, 0, 1), "Rost", 12)
        rohr("Abzweig", [(x, 2.6, 7), (x, 4.2, 7)], .7, "Rost", weich=False); drehteil("Schieber", [(0, -.5), (1.1, -.5), (1.1, .5), (0, .5)], (x, 3.7, 7), (0, 1, 0), "Rot", 16)
        for h in range(0, 24, 1): kasten("Sprosse", (x + 1.4, 2.95, h + .6), (.7, .06, .06), "Geruest", 0)
    rohr("Heisswind", [(-13.6, 4.2, 7), (13.6, 4.2, 7)], .95, "Rost", weich=False, fein=3); rohr("Gasleitung", [(-13.6, -4.2, 29), (13.6, -4.2, 29)], .6, "Rost", weich=False)
    for x in (-13, -4.6, 4.6, 13): stab((x, 4.2, 0), (x, 4.2, 6.2), .22, "Geruest"); stab((x, -4.2, 0), (x, -4.2, 28.5), .22, "Geruest")


def schlot():  # 6 x 6 x 56
    r = lambda z: 2.7 - 1.25 * (z / 56) ** .8
    drehteil("Schaft", [(r(z), z) for z in range(0, 36, 5)], (0, 0, 0), (0, 0, 1), "Beton", 24)
    for k in range(5): a, b = 35 + k * 4.1, 35 + (k + 1) * 4.1; drehteil("Band", [(r(a), a), (r(b), b)], (0, 0, 0), (0, 0, 1), "Weisswand" if k % 2 else "Rot", 24)
    drehteil("Kranz", [(r(55.5), 55.3), (1.95, 55.4), (1.95, 56), (1.1, 56), (1.1, 53)], (0, 0, 0), (0, 0, 1), "Dunkel", 24); buehne(r(50), 2.7, 50.2, n=16); buehne(r(30), 3.0, 30, n=16)
    for z in range(1, 54): kasten("Sprosse", (0, r(z) + .16, z), (.6, .05, .05), "Geruest", 0)
    for s in (-.32, .32): stab((s, r(0) + .16, 0), (s, r(54) + .16, 54), .035, "Geruest")


def kuehlturm():  # 32 x 32 x 42
    r = lambda z: 8.9 * math.sqrt(1 + ((z - 32) / 24.5) ** 2)
    p = [(r(z), z) for z in [3.4 + k * (38.6 / 18) for k in range(19)]]; drehteil("Schale", p + [(a - .35, z) for a, z in reversed(p)] + [p[0]], (0, 0, 0), (0, 0, 1), "Beton", 56)
    drehteil("Rand", [(r(42) - .5, 41.3), (r(42) + .35, 41.3), (r(42) + .35, 42), (r(42) - .5, 42), (r(42) - .5, 41.3)], (0, 0, 0), (0, 0, 1), "Beton", 56); drehteil("Fuss", [(r(3.4) - .5, 3.0), (r(3.4) + .3, 3.0), (r(3.4) + .3, 3.7), (r(3.4) - .5, 3.7)], (0, 0, 0), (0, 0, 1), "Beton", 56)
    for i in range(28): w, v = 2 * PI * i / 28, 2 * PI * (i + 1) / 28; a, b = r(3.4), 15.9; stab((b * math.cos(w), b * math.sin(w), 0), (a * math.cos(v), a * math.sin(v), 3.2), .26, "Beton"); stab((b * math.cos(v), b * math.sin(v), 0), (a * math.cos(w), a * math.sin(w), 3.2), .26, "Beton")
    drehteil("Becken", [(0, .2), (15.4, .2), (15.4, 0)], (0, 0, 0), (0, 0, 1), "Dunkel", 40)
    for i in range(56): w = 2 * PI * i / 56; rohr("Rippe", [((r(z) + .03) * math.cos(w), (r(z) + .03) * math.sin(w), z) for z in (3.6, 9, 15, 21, 27, 33, 41)], .085, "Beton", weich=False, fein=0)
    for i in range(8): w = 2 * PI * i / 8; kasten("Licht", ((r(4) + .5) * math.cos(w), (r(4) + .5) * math.sin(w), 4.0), (.4, .4, .3), "Laternenlicht", 0)


def kesselhaus():  # 26 x 20 x 32
    kasten("Kessel", (-3, -1, 13), (17, 15, 26), "Kesselblech", .1); kasten("Bunker", (8.4, -1, 9.5), (6.4, 13, 19), "Kesselblech", .1); kasten("Kopf", (-3, -1, 27.2), (11, 9, 2.6), "Zinkdach", .05)
    for x in (-10.4, -7.6, -4.8, -1.2, 1.6, 4.4):
        kasten("Lisene", (x, 6.6, 13), (.5, .4, 26), "Geruest", 0)
        if x not in (-4.8, 4.4): kasten("Lichtband", (x + 1.4, 6.54, 14), (1.5, .12, 21), "Fensterlicht", 0); [kasten("Sprosse", (x + 1.4, 6.62, 4.5 + k * 2.4), (1.6, .1, .16), "Geruest", 0) for k in range(9)]
    for z in (6, 12, 18): kasten("Laufsteg", (8.4, 6.0, z), (6.6, 1.2, .14), "Geruest", 0); kasten("Handlauf", (8.4, 6.6, z + 1.1), (6.6, .07, .07), "Geruest", 0); kasten("Licht", (8.4, 5.7, z + 2.2), (.5, .3, .25), "Laternenlicht", 0)
    for x, l in ((-8, 4.5), (-4.6, 3.5), (2.2, 5)): drehteil("Abluft", [(0, 26), (.8, 26), (.8, 26 + l), (.55, 26 + l), (.55, 26.5)], (x, -5.5, 0), (0, 0, 1), "Alu", 16)
    rohr("Rauchgas", [(-3, -8.4, 20), (-3, -9.3, 20), (4, -9.3, 20), (11.4, -9.3, 14), (11.4, -9.3, 2)], 1.0, "Alu", fein=3)
    for z in (8, 11): rohr("Dampfleitung", [(-11.6, 4, z), (-12.3, 4, z), (-12.3, -6, z), (-11.6, -6, z)], .35, "Alu", weich=False)


def foerderband():  # 34 x 4 x 22, steigt nach +X
    a, b = (-16.4, 0, 1.4), (14.4, 0, 17.0); schraeg("Gang", a, b, 3.0, 2.6, "Rost", 1.3); schraeg("Dach", a, b, 3.5, .2, "Zinkdach", 2.7); fachwerk((-16.4, 0, .1), (14.4, 0, 15.7), 2.6, 1.3, 12)
    for i in range(9): t = (i + .6) / 9; x, z = -16.4 + 30.8 * t, 1.4 + 15.6 * t + 1.7; [kasten("Fenster", (x, s * 1.52, z), (1.5, .08, .8), "Fensterlicht", 0, (0, -math.atan2(15.6, 30.8), 0)) for s in (-1, 1)]
    for x in (-5, 4): z = 1.4 + 15.6 * (x + 16.4) / 30.8 - 1.2; rahmen(x - .9, x + .9, -1.4, 1.4, 0, z, max(1, round(z / 4)), .22)
    kasten("Uebergabe", (14.6, 0, 11), (4.6, 4, 22), "Rost", .05); kasten("Uebergabedach", (14.6, 0, 22), (5.0, 4.0, .2), "Zinkdach", 0); kasten("Licht", (14.6, 2.02, 18), (2.2, .06, 1.4), "Fensterlicht", 0)


def schiff():  # 46 x 16 x 21, Bug nach +X
    n, m = 22, 7; e, f, w = [], [], []
    for i in range(n + 1):
        t = i / n; x = -21 + 42 * t; voll = 1 - max(0., (t - .62) / .38) ** 2.0; heck = min(1., .55 + t * 3.5); sprung = 12.2 + 2.6 * max(0., (t - .6) / .4) ** 2 + .6 * max(0., (.2 - t) / .2)
        for j in range(m + 1):
            h = j / m; rund = (min(1., h / .22) ** .5) * .16 + .84 if h > 0 else .55; b = 6.0 * heck * (voll * rund * (1 - .10 * (1 - h)) if t < 1 else 0) + (.12 if t >= 1 else 0) + .5 * max(0., (t - .7) / .3) * h * voll; vor = 1.9 * h * max(0., (t - .6) / .4)
            e += [(x + vor, b, 1.8 + h * (sprung - 1.8)), (x + vor, -b, 1.8 + h * (sprung - 1.8))]
    k = (m + 1) * 2; q = lambda i, j, s: i * k + j * 2 + s
    for i in range(n):
        for j in range(m):
            for s in (0, 1): f.append((q(i, j, s), q(i + 1, j, s), q(i + 1, j + 1, s), q(i, j + 1, s))); w.append(0 if j < 3 else 1)
        f += [(q(i, m, 0), q(i + 1, m, 0), q(i + 1, m, 1), q(i, m, 1)), (q(i, 0, 0), q(i + 1, 0, 0), q(i + 1, 0, 1), q(i, 0, 1))]; w += [2, 0]
    f.append(tuple([q(0, j, 0) for j in range(m + 1)] + [q(0, j, 1) for j in range(m, -1, -1)])); w.append(1); netz("Rumpf", e, f, ["Schiffsrot", "Schiffsblau", "Holz"], w, glatt=False)
    for s in (-1, 1): rohr("Streifen", [(-21, s * 3.4, 6.4), (-17, s * 5.9, 6.4), (-10, s * 6.0, 6.4), (4, s * 6.0, 6.4), (12, s * 4.7, 6.4), (18.5, s * 1.6, 6.4)], .12, "Weisswand", weich=False)
    kasten("Aufbau", (-12, 0, 14.6), (9, 9, 4), "Weisswand", .08); kasten("Bruecke", (-10.6, 0, 17.8), (5, 10.4, 2.4), "Weisswand", .08); kasten("Fensterband", (-8.06, 0, 18), (.08, 9.4, 1.0), "Fensterlicht", 0); drehteil("Kamin", [(0, 16), (1.4, 16), (1.2, 20.8), (0, 20.8)], (-14.6, 0, 0), (0, 0, 1), "Rot", 18)
    for x in (-15, -13, -11, -9): [kasten("Bullauge", (x, s * 4.52, 14.8), (.8, .06, .8), "Fensterlicht", 0) for s in (-1, 1)]
    for x in range(-18, 17, 4): kasten("Pallung", (x, 0, .9), (1.4, 5, 1.8), "Holz", 0)
    # Geruest zu beiden Seiten, der Bug ist noch nicht fertig gestrichen
    for s in (-1, 1):
        for x in range(-20, 19, 3):
            for y in (6.7, 7.8): stab((x, s * y, 0), (x, s * y, 12.6), .06, "Geruest")
        for z in (3, 6, 9, 12): kasten("Bohlen", (-1, s * 7.25, z), (39, 1.0, .08), "Holz", 0); stab((-20.5, s * 7.8, z + 1.0), (18.5, s * 7.8, z + 1.0), .05, "Geruest")
        for x in range(-18, 17, 6): kasten("Licht", (x, s * 7.7, 11.7), (.4, .3, .25), "Laternenlicht", 0); stab((x, s * 7.8, 0), (x + 3, s * 7.8, 12), .04, "Geruest")


def portalkran():  # 30 x 40 x 36, Traeger laengs Y, faehrt laengs X
    for y in (-16, 16):
        for x in (-5, 5): stab((x, y, 0), (x * .45, y * .97, 27), .62, "Rot"); kasten("Fahrwerk", (x, y, .6), (3.4, 1.3, 1.2), "Dunkel", .05)
        kasten("Riegel", (0, y, 5), (9.4, .7, .8), "Rot", 0); kasten("Riegel", (0, y * .98, 16), (7, .6, .7), "Rot", 0); stab((-4.6, y, 5), (3.3, y, 16), .2, "Rot"); stab((4.6, y, 5), (-3.3, y, 16), .2, "Rot")
    for x in (-2.2, 2.2): kasten("Traeger", (x, 0, 28.4), (1.1, 39.6, 2.8), "Rot", .05); [kasten("Licht", (x * 1.35, y, 26.8), (.5, .7, .25), "Laternenlicht", 0) for y in (-15, -9, -3, 3, 9, 15)]
    for y in range(-18, 19, 4): kasten("Schott", (0, y, 28.4), (4.4, .3, 1.8), "Rot", 0)
    kasten("Katze", (0, 4, 30.8), (6.2, 5, 2), "Weisswand", .08); kasten("Kabine", (4.2, 8, 25.6), (2.4, 2.4, 2.4), "Weisswand", .08); kasten("Kabinenfenster", (4.2, 9.23, 25.8), (2, .06, 1.3), "Fensterlicht", 0)
    for x in (-1, 1): stab((x, 4, 30), (x * .4, 4, 19.5), .06, "Dunkel")
    kasten("Hakenflasche", (0, 4, 19), (1.2, .6, 1.3), "Dunkel", .05); kasten("Sektion", (0, 4, 16.9), (6, 5.4, .5), "Schiffsblau", 0); [stab((x, y, 17.1), (0, 4, 18.5), .05, "Dunkel") for x in (-2.8, 2.8) for y in (1.5, 6.5)]
    fachwerk((-14.4, 0, 33.6), (14.4, 0, 33.6), 1.6, 1.8, 10, "Rot", .16); kasten("Drehturm", (0, 0, 32), (2.2, 2.2, 3.4), "Rot", 0); kasten("Gegengewicht", (-13, 0, 32.4), (2.6, 2.4, 2.6), "Beton", 0)


def bahnhalle():  # 40 x 42 x 20, Tonnendach, vorn die grosse Fensterrose
    b, h, l = 19.4, 18.6, 20.4; bogen_ = lambda y, q=1., n=24: [(b * q * math.cos(PI * i / n), y, .6 + (h * q) * math.sin(PI * i / n)) for i in range(n + 1)]
    for k in range(8): y = -l + k * 2 * l / 7; rohr("Binder", bogen_(y, 1.012), .34 if 0 < k < 7 else .75, "Geruest" if 0 < k < 7 else "Hellstein", weich=False, fein=1)
    n = 24; e, f, w = [], [], []
    for i in range(n + 1): x, _, z = bogen_(0)[i]; e += [(x, -l, z), (x, l, z)]
    for i in range(n): f.append((2 * i, 2 * i + 2, 2 * i + 3, 2 * i + 1)); w.append(0 if 7 <= i < 17 else 1)
    netz("Dach", e, f, ["Fensterlicht", "Zinkdach"], w, glatt=False)
    for i in range(2, n - 1): x, _, z = bogen_(0, 1.006)[i]; stab((x, -l, z), (x, l, z), .09, "Geruest")
    for s in (-1, 1):
        y = s * l; netz("Lunette", [(0, y, .6)] + bogen_(y, .97), [(0, i + 1, i + 2) for i in range(n)], ["Fensterlicht"], glatt=False); o = s * .16
        for i in range(1, 12): w_ = PI * i / 12; stab((5 * math.cos(w_), y + o, .6 + 5 * math.sin(w_)), (b * .97 * math.cos(w_), y + o, .6 + h * .97 * math.sin(w_)), .14, "Geruest")
        for q in (.26, .52, .76): rohr("Ring", bogen_(y + o, q), .13, "Geruest", weich=False, fein=1)
        kasten("Schwelle", (0, y, .5), (41, 1.6, 1.0), "Hellstein", .05)
        for x in (-19.2, 19.2): kasten("Pylon", (x, y, 7), (3.0, 2.4, 14), "Hellstein", .06); kasten("Pylonkopf", (x, y, 14.3), (3.6, 3.0, .7), "Hellstein", .06); drehteil("Kugel", [(.9 * math.sin(a), 15.6 - .9 * math.cos(a)) for a in [k / 8 * PI for k in range(9)]], (x, y, 0), (0, 0, 1), "Laternenlicht", 14)


def uhrturm():  # 10 x 10 x 34
    kasten("Schaft", (0, 0, 10), (7.4, 7.4, 20), "Hellstein", .06)
    for x in (-3.4, 3.4):
        for y in (-3.4, 3.4): kasten("Ecke", (x, y, 10.4), (1.3, 1.3, 20.8), "Hellstein", .05)
    for z, q in ((.4, 8.8), (12.2, 8.5), (20.6, 9.4), (21.2, 9.9)): kasten("Gesims", (0, 0, z), (q, q, .7), "Hellstein", .08)
    for i in range(4):
        w = i * PI / 2; M = Matrix.Rotation(w, 4, 'Z'); da = set(bpy.data.objects)
        for x in (-1.5, 1.5): kasten("Fenster", (x, 3.72, 6), (.9, .12, 5.4), "Fensterlicht" if (i + (x > 0)) % 2 else "Dunkel", 0)
        drehteil("Rand", [(0, 0), (2.75, 0), (2.75, .34), (2.4, .4), (2.4, .1), (0, .1)], (0, 3.66, 16.4), (0, 1, 0), "Messing", 36); drehteil("Blatt", [(0, .16), (2.42, .16)], (0, 3.66, 16.4), (0, 1, 0), "Zifferblatt", 36)
        for k in range(12): v = k * PI / 6; kasten("Strich", (2.05 * math.sin(v), 3.88, 16.4 + 2.05 * math.cos(v)), (.14 if k % 3 else .24, .06, .5), "Dunkel", 0, (0, v, 0))
        for v, l, d in ((math.radians(305), 1.25, .22), (math.radians(60), 1.9, .15)): kasten("Zeiger", (math.sin(v) * l * .45, 3.92, 16.4 + math.cos(v) * l * .45), (d, .05, l), "Dunkel", 0, (0, v, 0))
        for x in (-2.0, 0, 2.0): kasten("Schallbogen", (x, 3.3, 24), (1.25, .1, 3.4), "Kronenlicht", 0)
        for x in (-3.1, -1.0, 1.0, 3.1): kasten("Pfeiler", (x, 3.4, 24), (.6, .7, 4.6), "Hellstein", .03)
        for o in set(bpy.data.objects) - da: o.matrix_world = M @ o.matrix_world
    kasten("Stube", (0, 0, 24), (6.4, 6.4, 4.6), "Hellstein", 0); kasten("Traufe", (0, 0, 26.6), (8.4, 8.4, .7), "Hellstein", .08)
    netz("Helm", [(-4, -4, 26.9), (4, -4, 26.9), (4, 4, 26.9), (-4, 4, 26.9), (-2.4, -2.4, 28.6), (2.4, -2.4, 28.6), (2.4, 2.4, 28.6), (-2.4, 2.4, 28.6), (0, 0, 32.6)], [(i, (i + 1) % 4, 4 + (i + 1) % 4, 4 + i) for i in range(4)] + [(4 + i, 4 + (i + 1) % 4, 8) for i in range(4)], ["Kupfer"], glatt=False)
    drehteil("Spitze", [(0, 32), (.4, 32.2), (.35, 32.8), (.06, 33), (.05, 34), (0, 34)], (0, 0, 0), (0, 0, 1), "Messing", 10)


def portikus():  # 28 x 5 x 17, sechs Saeulen und ein Giebel, steht vor der Hauswand
    kasten("Balkon", (0, 0, .4), (28, 5, .8), "Hellstein", .06); kasten("Rueckwand", (0, -2.2, 6.4), (25, .5, 11.2), "Hellstein", 0)
    for k in range(6):
        x = -11.5 + k * 4.6; p = [(1.05, .8), (1.05, 1.15), (.92, 1.3), (.82, 1.5)] + [(.82 - .16 * (t / 6) ** 1.6, 1.5 + 8.6 * t / 6) for t in range(1, 7)] + [(.74, 10.2), (.95, 10.5), (1.05, 10.9), (0, 10.9)]; drehteil("Saeule", p, (x, 1.3, 0), (0, 0, 1), "Hellstein", 20); kasten("Deckplatte", (x, 1.3, 11.1), (2.3, 2.3, .4), "Hellstein", .03)
        if k < 5: kasten("Tuerlicht", (x + 2.3, -1.9, 4.6), (2.0, .1, 7), "Fensterlicht", 0); kasten("Tuerrahmen", (x + 2.3, -1.86, 8.3), (2.7, .3, .5), "Hellstein", 0); [kasten("Sprosse", (x + 2.3 + a, -1.82, 4.6), (.1, .1, 7), "Dunkel", 0) for a in (-.5, 0, .5)]; [kasten("Sprosse", (x + 2.3, -1.82, z), (2, .1, .12), "Dunkel", 0) for z in (3, 5.5)]
        kasten("Strahler", (x, 2.35, .95), (.5, .3, .3), "Laternenlicht", 0)
    kasten("Architrav", (0, 0, 11.9), (27, 4.8, 1.2), "Hellstein", .05); kasten("Gesims", (0, 0, 12.7), (28, 5, .4), "Hellstein", .05)
    for i in range(24): kasten("Zahn", (-12.6 + i * 1.095, 2.42, 12.35), (.5, .14, .3), "Hellstein", 0)
    netz("Giebel", [(-13.4, 2.2, 12.9), (13.4, 2.2, 12.9), (0, 2.2, 16.6), (-13.4, -2.4, 12.9), (13.4, -2.4, 12.9), (0, -2.4, 16.6)], [(0, 1, 2), (3, 5, 4), (0, 2, 5, 3), (1, 4, 5, 2), (0, 3, 4, 1)], ["Hellstein"], glatt=False)
    for s in (-1, 1): w = math.atan2(3.7, 13.4); kasten("Schraege", (s * 6.8, .1, 15.0), (14.4, 4.8, .5), "Hellstein", .04, (0, s * w, 0))
    drehteil("Wappen", [(0, 0), (1.25, 0), (1.25, .25), (.9, .3), (0, .22)], (0, 2.2, 14.4), (0, 1, 0), "Messing", 28)
    for s in (-1, 1): [kasten("Relief", (s * (2.2 + k * 1.5), 2.3, 13.9 - k * .16), (.8, .3, 1.7 - k * .34), "Hellstein", .12) for k in range(4)]


def buehnenhaus():  # 30 x 22 x 20, hoher Buehnenturm hinter dem Zuschauerhaus
    kasten("Turm", (0, -3, 8), (26, 15, 16), "Hellstein", .08); netz("Dach", [(-13.6, -11, 16), (13.6, -11, 16), (13.6, 5, 16), (-13.6, 5, 16), (-9.5, -7, 19.4), (9.5, -7, 19.4), (9.5, 1, 19.4), (-9.5, 1, 19.4)], [(i, (i + 1) % 4, 4 + (i + 1) % 4, 4 + i) for i in range(4)] + [(4, 5, 6, 7)], ["Kupfer"], glatt=False)
    for z, q in ((15.9, 1.4), (5.2, .8)): kasten("Gesims", (0, -3, z), (26 + q, 15 + q, .5), "Hellstein", .06)
    for k in range(7):
        x = -10.8 + k * 3.6; kasten("Lisene", (x + (1.8 if k < 6 else 0), 4.65, 10.6), (.7 if k < 6 else 0.01, .5, 10.2), "Hellstein", 0); kasten("Bogenfenster", (x, 4.55, 9.6), (1.7, .16, 5.4), "Kronenlicht" if k in (2, 3, 4) else "Fensterlicht", 0); drehteil("Bogen", [(0, 0), (.85, 0), (.85, .1), (0, .1)], (x, 4.53, 12.3), (0, 1, 0), "Kronenlicht" if k in (2, 3, 4) else "Fensterlicht", 16)
        for a in (-.42, .42): kasten("Sprosse", (x + a, 4.68, 9.9), (.09, .08, 6), "Dunkel", 0)
    kasten("Foyer", (0, 7.5, 2), (30, 7, 4), "Hellstein", .08); kasten("Brüstung", (0, 10.8, 4.4), (30, .4, .9), "Hellstein", 0)
    for x in (-13.5, -4.6, 4.6, 13.5): kasten("Postament", (x, 10, 4.6), (1.5, 1.5, 1.2), "Hellstein", .04); drehteil("Figur", [(0, 5.2), (.62, 5.2), (.5, 6.2), (.34, 7.0), (.52, 7.7), (.2, 8.2), (.24, 8.5), (.18, 8.8), (0, 8.9)], (x, 10, 0), (0, 0, 1), "Kupfer", 12)
    drehteil("Lyra", [(0, 19.2), (.8, 19.3), (.5, 19.6), (.3, 20), (0, 20)], (0, -3, 0), (0, 0, 1), "Messing", 12)


def lichtfront():  # 38 x 4 x 26, Lichtfaecher, Gluehbirnen und ein Stern
    for k in range(-4, 5):
        h = 20 - abs(k) * 2.6; x = k * 3.9; kasten("Finne", (x, -.6, h / 2), (2.6, 1.6, h), "Dunkel", .05); s = ("Kronenlicht", "NeonRot", "NeonBlau")[abs(k) % 3]
        for a in (-1.0, 1.0): rohr("Roehre", [(x + a, .35, .6), (x + a, .35, h - 1.2), (x + a * .5, .35, h - .3)], .12, s)
        for z in range(1, int(h), 1): drehteil("Birne", [(0, 0), (.13, 0), (.16, .12), (.1, .24), (0, .26)], (x, .2, z + .4), (0, 1, 0), "Laternenlicht", 6)
        kasten("Kappe", (x, -.6, h + .1), (2.9, 1.9, .3), "Messing", 0)
    kasten("Mast", (0, -.6, 21.4), (.5, .5, 3.4), "Messing", 0)
    e = [(math.sin(i * PI / 8) * (2.5 if i % 2 == 0 and i % 4 == 0 else 1.7 if i % 2 == 0 else .75), 0, 23.4 + math.cos(i * PI / 8) * (2.5 if i % 4 == 0 else 1.7 if i % 2 == 0 else .75)) for i in range(16)]
    netz("Stern", [(0, .5, 23.4)] + e + [(0, -1.4, 23.4)], [(0, 1 + i, 1 + (i + 1) % 16) for i in range(16)] + [(17, 1 + (i + 1) % 16, 1 + i) for i in range(16)], ["Kronenlicht"], glatt=False)
    for s in (-1, 1): [rohr("Strahl", [(s * 1.6, .5, 1.0 + i * .5), (s * 9, .6, 6 + i * 2.4), (s * 18.2, .6, 5 + i * 2.6)], .09, ("NeonRot", "Kronenlicht", "NeonBlau")[i % 3]) for i in range(3)]
    kasten("Blende", (0, .9, .5), (38, 1.6, 1.0), "Messing", .05); [drehteil("Birne", [(0, 0), (.16, 0), (.18, .14), (.1, .28), (0, .3)], (-18.5 + i * .95, 1.7, .5), (0, 1, 0), "Laternenlicht", 6) for i in range(40)]


def sternwarte():  # 22 x 22 x 18, offener Spalt mit Fernrohr
    drehteil("Trommel", [(0, 0), (10.6, 0), (10.6, .8), (9.8, 1.0), (9.8, 5.6), (10.4, 5.8), (10.4, 6.5), (0, 6.5)], (0, 0, 0), (0, 0, 1), "Hellstein", 48)
    n, m = 48, 9; e, f = [], []; spalt = lambda i: 10 <= i % n < 14  # Richtung +Y
    for i in range(n):
        for j in range(m + 1): a = j / m * PI / 2 * .985; w = 2 * PI * i / n; e.append((9.7 * math.cos(a) * math.cos(w), 9.7 * math.cos(a) * math.sin(w), 6.5 + 10.8 * math.sin(a)))
    for i in range(n): f += [(i * (m + 1) + j, ((i + 1) % n) * (m + 1) + j, ((i + 1) % n) * (m + 1) + j + 1, i * (m + 1) + j + 1) for j in range(m) if not (spalt(i) and j < 8)]
    netz("Kuppel", e, f, ["Alu"], glatt=True); netz("Innen", [(x * .985, y * .985, z - .1) for x, y, z in e], [q[::-1] for q in f], ["Dunkel"], glatt=True)
    for i in range(0, n, 4):
        if not spalt(i): w = 2 * PI * i / n; rohr("Naht", [(9.76 * math.cos(a) * math.cos(w), 9.76 * math.cos(a) * math.sin(w), 6.5 + 10.86 * math.sin(a)) for a in [k / 7 * PI / 2 * .97 for k in range(8)]], .08, "Geruest", weich=False, fein=0)
    r = math.radians(48); g = lambda l, d=0: (0, math.cos(r) * l, 8.4 + math.sin(r) * l + d); rohr("Fernrohr", [g(-2), g(9.6)], .95, "Weisswand", weich=False, fein=4); rohr("Tubus", [g(9.4), g(10.6)], 1.15, "Messing", weich=False, fein=4); kasten("Schimmer", (0, 0, 6.7), (9, 9, .1), "Fensterlicht", 0); kasten("Saeule", (0, 0, 7.4), (1.6, 1.6, 2.4), "Dunkel", 0)
    for i in range(12): w = 2 * PI * (i + .5) / 12; kasten("Fenster", (9.82 * math.cos(w), 9.82 * math.sin(w), 3.2), (.1, 1.3, 2.8), "Fensterlicht" if i % 3 else "Dunkel", 0, (0, 0, w))


def schrott():  # 40 x 30 x 18, Haufen aus gepressten Wagen und ein Magnetkran
    z = random.Random(7); farbe = ("Rost", "Rot", "Kesselblech", "Weisswand", "Schiffsblau", "Rost", "Alu", "Gruen")
    for hx, hy, gross in ((-12, 6, 5), (-4, -8, 6), (12, -7, 5), (13, 8, 4), (-14, -8, 4)):
        for lage in range(gross):
            for _ in range(max(1, (gross - lage) ** 2 // 2 + 1)): r = (gross - lage) * 1.15; kasten("Presse", (hx + z.uniform(-r, r), hy + z.uniform(-r, r), .75 + lage * 1.35 + z.uniform(-.2, .3)), (z.uniform(1.8, 3.4), z.uniform(1.4, 2.0), z.uniform(1.0, 1.6)), z.choice(farbe), .12, (z.uniform(-.2, .2), z.uniform(-.2, .2), z.uniform(0, 3)))
    for k in range(5): drehteil("Reifen", [(.5, 0), (.85, 0), (.95, .15), (.85, .32), (.5, .32), (.5, 0)], (3 + (k % 2) * .2, 11.5, k * .32), (0, 0, 1), "Dunkel", 14)
    kasten("Raupe", (3, 1, 1), (6, 1.2, 1.8), "Dunkel", .3); kasten("Raupe", (3, 5, 1), (6, 1.2, 1.8), "Dunkel", .3); kasten("Haus", (2.4, 3, 3.6), (6, 4, 3), "Stroh", .1); kasten("Kabine", (4.6, 4.6, 4.6), (2, 1.6, 2.6), "Stroh", .06); kasten("Scheibe", (5.63, 4.6, 5), (.06, 1.3, 1.5), "Fensterlicht", 0)
    a, b = (4.6, 2.6, 4), (-5.8, 2.6, 17); fachwerk(a, b, 1.3, 1.1, 11, "Rost", .13); stab((-5.8, 2.6, 17), (-5.8, 2.6, 9.4), .06, "Dunkel"); drehteil("Magnet", [(0, 8.4), (1.5, 8.4), (1.5, 9.0), (.5, 9.5), (0, 9.5)], (-5.8, 2.6, 0), (0, 0, 1), "Dunkel", 20); kasten("Beute", (-5.8, 2.6, 7.7), (3.6, 1.7, 1.2), "Rot", .15, (.1, .15, .4))
    for x in (-19, 19):
        stab((x, 13.5, 0), (x, 13.5, 12), .16, "Geruest"); kasten("Fluter", (x, 13.2, 12), (2, .4, .8), "Laternenlicht", 0, (.5, 0, 0))


def zelt():  # 46 x 40 x 24, Winterzirkus: gestreiftes Dach mit zwei Masten
    n = 48; rand = lambda i, q, z: (q * 22.4 * math.cos(2 * PI * i / n), q * 19.4 * math.sin(2 * PI * i / n), z); ringe = ((1.0, 5.2), (.98, 6.0), (.74, 8.4), (.50, 11.6), (.30, 15.2)); e, f, w = [], [], []
    for q, z in ringe: e += [rand(i, q, z + (.0 if i % 2 else -.22)) for i in range(n)]
    e += [((8.0 if math.cos(2 * PI * (i + .0) / n) >= 0 else -8.0), 0, 19.4) for i in range(n)]
    for k in range(5): f += [(k * n + i, k * n + (i + 1) % n, (k + 1) * n + (i + 1) % n, (k + 1) * n + i) for i in range(n)]; w += [(i // 2) % 2 for i in range(n)]
    netz("Dach", e, f, ["Rot", "Weisswand"], w, glatt=False)
    u = [rand(i, .97, z) for z in (0, 5.4) for i in range(n)]; netz("Wand", u, [(i, (i + 1) % n, n + (i + 1) % n, n + i) for i in range(n)], ["Rot", "Weisswand"], [1 - (i // 2) % 2 for i in range(n)], glatt=False)
    for i in range(0, n, 2): x, y, z = rand(i, 1.0, 5.3); drehteil("Birne", [(0, -.2), (.2, -.12), (.2, .1), (0, .2)], (x, y, z - .5), (0, 0, 1), "Laternenlicht", 8); stab((x, y, 5.2), (rand(i, 1.02, 0)), .06, "Weisswand")
    for x in (-8, 8):
        stab((x, 0, 0), (x, 0, 23), .2, "Messing"); netz("Fahne", [(x, 0, 21.2), (x, 0, 23), (x + 3.2, .3, 22.4), (x + 3.0, .2, 21.2)], [(0, 1, 2, 3)], ["Rot"], glatt=False); netz("Fahne", [(x, -.04, 21.2), (x, -.04, 23), (x + 3.2, .26, 22.4), (x + 3.0, .16, 21.2)], [(3, 2, 1, 0)], ["Rot"], glatt=False)
        for i in range(0, n, 6):
            if math.cos(2 * PI * i / n) * x > 0: a = rand(i, 1.0, 5.6); [drehteil("Birne", [(0, -.16), (.16, -.1), (.16, .1), (0, .16)], tuple(a[c] + ((x, 0, 20.6)[c] - a[c]) * t - (3.0 * t * (1 - t) if c == 2 else 0) + (1.0 if c == 2 else 0) for c in range(3)), (0, 0, 1), "Laternenlicht", 6) for t in (.15, .3, .45, .6, .75, .9)]


def tribuene():  # 48 x 22 x 24, Rennbahn: Stufen, Kragdach, Flutlicht
    for k in range(9): kasten("Stufe", (0, 9 - k * 1.7, .6 + k * .55), (44, 1.75, 1.2 + k * 1.1), "Beton", 0); [kasten("Sitze", (x, 9.1 - k * 1.7, 1.45 + k * 1.1), (13, .5, .5), ("Rot", "Weisswand", "Schiffsblau")[(k // 3)], 0) for x in (-14.6, 0, 14.6)]
    kasten("Logen", (0, -8, 11), (44, 5, 5), "Weisswand", .06); kasten("Glasfront", (0, -5.45, 11.4), (42, .1, 3), "Fensterlicht", 0); [kasten("Sprosse", (-21 + i * 3, -5.38, 11.4), (.16, .14, 3), "Geruest", 0) for i in range(15)]
    for i in range(8): x = -21 + i * 6; stab((x, -9.6, 0), (x, -9.6, 19), .3, "Geruest"); stab((x, -9.6, 19), (x, 8, 17.2), .22, "Geruest"); stab((x, -9.6, 14), (x, 0, 18), .16, "Geruest")
    kasten("Dach", (0, -.8, 18.5), (46, 19.5, .3), "Zinkdach", 0, (-math.atan2(1.8, 17.6), 0, 0)); [kasten("Licht", (-20 + i * 4, 7.6, 17.0), (1.4, .4, .3), "Laternenlicht", 0) for i in range(11)]
    for x in (-22.6, 22.6):
        rahmen(x - .8, x + .8, -10, -8.4, 0, 21, 5, .16); [kasten("Fluter", (x - .9 + a * .9, -8.0, 21.2 + b * .8), (.7, .3, .6), "Laternenlicht", 0, (.4, 0, 0)) for a in range(3) for b in range(3)]


MASSE = {"Hochofen": (hochofen, 34, 28, 46), "Winderhitzer": (winderhitzer, 28, 11, 34), "Schlot": (schlot, 6, 6, 56), "Kuehlturm": (kuehlturm, 32, 32, 42), "Kesselhaus": (kesselhaus, 26, 20, 32), "Foerderband": (foerderband, 34, 4, 22), "Schiff": (schiff, 46, 16, 21),
         "Portalkran": (portalkran, 30, 40, 36), "Bahnhalle": (bahnhalle, 42, 43, 20), "Uhrturm": (uhrturm, 10, 10, 34), "Portikus": (portikus, 28, 5, 17), "Buehnenhaus": (buehnenhaus, 30, 22, 20), "Lichtfront": (lichtfront, 38, 4, 26), "Sternwarte": (sternwarte, 22, 22, 18),
         "Schrott": (schrott, 40, 30, 18), "Zelt": (zelt, 46, 40, 24), "Tribuene": (tribuene, 48, 22, 24)}
def einheit(f, b, t, h):
    def baue():
        f(); bpy.context.view_layer.update(); M = Matrix.Diagonal((1 / b, 1 / t, 1 / h, 1))
        for o in list(bpy.data.objects): o.matrix_world = M @ o.matrix_world
        bpy.context.view_layer.update()
    return baue
TEILE = {"Ort_" + n: einheit(*m) for n, m in MASSE.items()}
