"""Baut die Laeden von innen: Raum, Glasfront, Tuer, Regale, Theke und Waren, vollstaendig eigene Modelle, mit Blender (bpy).

Aufruf: python Tools/laeden_bauen.py zielordner [Name ...] [bild]
Masse in Metern, oben +Z. Raum, Front: Ursprung mitten in der Tuer auf dem Boden, das Haus liegt bei -Y (Unreal spiegelt Y).
Regale: Ursprung an der Wand auf dem Boden, vorn ist +X. Waren: Ursprung am Fuss, Kleider am Haken. Masse muessen zu Core/CallowayLaden.h passen.
"""
import math, os, random, sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import bpy
from mathutils import Vector, Matrix
import autos_bauen as A
import requisiten_bauen as Q
from autos_bauen import netz, kasten, drehteil, rohr, zusammen, ausgeben, STOFFE
from requisiten_bauen import stelle, kissen

STOFFE.update({"Schuhleder": ((.085, .030, .012), 0, .28), "Stoff": ((.03, .035, .05), 0, .9), "Porzellan": ((.70, .69, .65), 0, .14), "Teig": ((.42, .20, .065), 0, .7), "Violett": ((.10, .03, .32), 0, .6), "Stahl": ((.55, .56, .58), 1, .22), "Rosa": ((.60, .13, .27), 0, .55), "Blatt": ((.028, .10, .024), 0, .55),
               "Rahmen": ((.012, .022, .018), 0, .28), "Metall": ((.2, .2, .2), 1, .4), "Kachelwand": ((.40, .38, .32), 0, .2), "Taefelholz": ((.095, .042, .018), 0, .38), "Dunkel": ((.01, .01, .012), 0, .4)})
LINKS, RECHTS, VORN, HINTEN, HOCH = -5.0, 3.4, .20, 8.0, 3.30
OBEN = (0, 0, 1)


# ---------------------------------------------------------------- Raum, Front, Tuer
def schale():
    m, b, t = (LINKS + RECHTS) / 2, RECHTS - LINKS, HINTEN - VORN
    kasten("Dielen", (m, -HINTEN / 2, -.036), (b + .12, HINTEN + .12, .08), "Dielen", 0); kasten("Himmel", (m, -HINTEN / 2, HOCH + .03), (b + .12, HINTEN + .12, .06), "Decke", 0)
    for x, w in ((LINKS - .03, .06), (RECHTS + .03, .06)): kasten("Wand", (x, -HINTEN / 2, HOCH / 2), (w, HINTEN + .12, HOCH), "Tapete", 0)
    kasten("Wand", (m, -HINTEN - .03, HOCH / 2), (b, .06, HOCH), "Tapete", 0)
    for x0, x1 in ((LINKS, -3.25), (3.25, RECHTS)): kasten("Wand", ((x0 + x1) / 2, -VORN + .004, HOCH / 2), (x1 - x0, .02, HOCH), "Tapete", 0)
    def sockel(x0, y0, x1, y1, n):
        d = Vector((x1 - x0, y1 - y0, 0)); lang = d.length; w = math.atan2(d.y, d.x); innen = Vector((-d.y, d.x, 0)) / lang; k = Vector((x0 + x1, y0 + y1, 0)) / 2
        for z, dick, hoch in ((.50, .024, 1.0), (.07, .045, .14), (1.02, .05, .045)): kasten("Sockel", k + innen * dick / 2 + Vector((0, 0, z)), (lang, dick, hoch), "Taefelholz", .004 if hoch < .5 else 0, (0, 0, w))
        for i in range(n): kasten("Feld", Vector((x0, y0, .56)) + d * ((i + .5) / n) + innen * .028, (lang / n - .16, .016, .70), "Taefelholz", .010, (0, 0, w))
        kasten("Leiste", k + innen * .05 + Vector((0, 0, HOCH - .06)), (lang, .10, .12), "Decke", .03, (0, 0, w)); kasten("Leiste", k + innen * .012 + Vector((0, 0, HOCH - .30)), (lang, .024, .03), "Decke", .006, (0, 0, w))
    sockel(LINKS, -VORN, LINKS, -HINTEN, 9); sockel(LINKS, -HINTEN, RECHTS, -HINTEN, 9); sockel(RECHTS, -HINTEN, RECHTS, -VORN, 9)
    # Tuer zum Lager links hinten
    y = -HINTEN + .05; kasten("Blatt", (-2.62, y, 1.03), (.88, .05, 2.06), "Holz", .008)
    for z, h in ((.52, .70), (1.48, .86)): kasten("Fuellung", (-2.62, y + .03, z), (.62, .02, h), "Holz", .012)
    for x in (-3.12, -2.12): kasten("Zarge", (x, y + .01, 1.06), (.12, .09, 2.12), "Holz", .012)
    kasten("Sturz", (-2.62, y + .01, 2.17), (1.14, .11, .12), "Holz", .014); drehteil("Knauf", [(0, .06), (.024, .05), (.028, .035), (.012, .015), (.02, 0)], (-2.26, y + .025, 1.02), (0, 1, 0), "Messing", 16)
    # Ein Bild an der rechten Wand
    kasten("Rahmen", (RECHTS - .025, -5.28, 1.90), (.05, .78, .98), "Messing", .012); kasten("Leinwand", (RECHTS - .046, -5.28, 1.90), (.012, .66, .86), "Gemaelde", 0)
    # Lichtschienen mit Strahlern, dazu drei Haengeleuchten ueber der Theke
    for x in (-3.55, 1.95):
        kasten("Schiene", (x, -3.9, HOCH - .035), (.035, 6.2, .03), "Dunkel", .004)
        for i in range(6):
            p = Vector((x, -1.2 - i * 1.08, HOCH - .16)); r = Vector((-.55 if x < 0 else .55, 0, -1)).normalized(); rohr("Stiel", [p + Vector((0, 0, .11)), p], .008, "Dunkel", weich=False)
            drehteil("Strahler", [(0, -.05), (.034, -.045), (.036, .075), (.031, .075), (.030, .060)], p, r, "Dunkel", 16); drehteil("Linse", [(0, .062), (.030, .062)], p, r, "Gluehbirne", 14)
    for x in (-.55, .95, 2.45):
        p = (x, -6.05, 0); rohr("Kabel", [(x, -6.05, HOCH), (x, -6.05, 2.44)], .004, "Dunkel", weich=False); drehteil("Baldachin", [(0, HOCH), (.05, HOCH), (.045, HOCH - .03), (0, HOCH - .035)], p, OBEN, "Messing", 18)
        drehteil("Schirm", [(.02, 2.46), (.035, 2.43), (.045, 2.38), (.135, 2.27), (.150, 2.20), (.145, 2.20), (.130, 2.265), (.040, 2.37)], p, OBEN, "Messing", 28); drehteil("Birne", [(0, 2.36), (.028, 2.32), (.038, 2.27), (.028, 2.235), (0, 2.225)], p, OBEN, "Gluehbirne", 14)


def front():
    y, r = .18, "Rahmen"
    kasten("Schwelle", (0, .16, -.02), (1.84, .44, .048), "Stein", .006); kasten("Matte", (0, -.62, .006), (1.36, .86, .014), "Teppich", .004)
    for s in (-1, 1):
        kasten("Sockel", (s * 2.18, y, .21), (2.52, .34, .42), r, .010); kasten("Bank", (s * 2.18, y + .01, .435), (2.54, .40, .05), "Marmor", .010)
        for i in range(2): kasten("Kassette", (s * (1.56 + i * 1.22), y + .172, .21), (1.02, .02, .26), r, .010)
        kasten("Eckpfeiler", (s * 3.35, y, 1.68), (.20, .36, 3.36), r, .012); kasten("Tuerpfosten", (s * .85, y, 1.68), (.14, .30, 3.36), r, .012); kasten("Kapitell", (s * 3.35, y + .02, 2.84), (.24, .40, .08), r, .012); kasten("Kapitell", (s * .85, y + .02, 2.84), (.18, .34, .08), r, .012)
        for z in (.48, 2.80): kasten("Rahmen", (s * 2.085, y, z), (2.34, .07, .06), r, .010)
        kasten("Rahmen", (s * 2.085, y, 2.30), (2.34, .055, .045), r, .008); kasten("Rahmen", (s * 2.085, y, 2.55), (.04, .05, .5), r, .006)
        kasten("Glas", (s * 2.085, y, 1.64), (2.33, .008, 2.28), "Glas", 0)
        kasten("Podest", (s * 2.085, -.39, .22), (2.33, .78, .44), "Holz", .008); kasten("Podestplatte", (s * 2.085, -.39, .446), (2.35, .80, .03), "Taefelholz", .008)
        rohr("Stange", [(s * .95, -.76, .62), (s * 3.22, -.76, .62)], .010, "Messing", weich=False)
        for x in (.96, 2.085, 3.21): rohr("Pfosten", [(s * x, -.76, .46), (s * x, -.76, .625)], .009, "Messing", weich=False)
        drehteil("Laterne", [(0, .10), (.05, .10), (.075, .06), (.075, -.14), (.05, -.18), (0, -.18)], (s * .85, y + .24, 2.45), OBEN, "Lampenschirm", 16); rohr("Arm", [(s * .85, y + .14, 2.60), (s * .85, y + .24, 2.62), (s * .85, y + .24, 2.54)], .012, "Messing")
    kasten("Oberlicht", (0, y, 2.53), (1.58, .008, .56), "Glas", 0); kasten("Kaempfer", (0, y, 2.255), (1.60, .10, .06), r, .010); kasten("Rahmen", (0, y, 2.80), (1.60, .07, .06), r, .010)
    # Schriftfeld ueber dem Glas, innen verkleidet bis zur Decke
    kasten("Blende", (0, y - .02, 3.09), (6.90, .30, .54), r, .010); kasten("Gesims", (0, y + .04, 3.34), (7.0, .46, .06), r, .016); kasten("Zierleiste", (0, y + .14, 2.86), (6.90, .06, .035), "Messing", .008); kasten("Innenblende", (0, -.09, 3.09), (6.50, .22, .54), "Holz", .008)
    for i in range(6): p = (-2.75 + i * 1.10, -.36, 3.29); drehteil("Spot", [(.055, 0), (.055, -.012), (.042, -.012), (.040, -.004), (0, -.004)], p, OBEN, "Dunkel", 18); drehteil("Linse", [(0, -.006), (.040, -.006)], p, OBEN, "Gluehbirne", 14)


def tuer():
    """Ein Fluegel, Angel im Ursprung, reicht nach +X. Von beiden Seiten gleich, denn der zweite ist derselbe, umgedreht."""
    r = "Rahmen"; h = 2.215
    for x in (.055, .725): kasten("Fries", (x, 0, h / 2 + .006), (.095, .046, h), r, .008)
    for z, g in ((.16, .30), (h - .045, .10), (.98, .085)): kasten("Riegel", (.39, 0, z), (.60, .044, g), r, .008)
    for s in (-1, 1): kasten("Tritt", (.39, s * .0235, .16), (.52, .004, .20), "Messing", .001)
    kasten("Glas", (.39, 0, 1.24), (.58, .007, 1.90), "Glas", 0)
    for s in (-1, 1): rohr("Griff", [(.725, s * .022, .86), (.725, s * .070, .88), (.725, s * .070, 1.32), (.725, s * .022, 1.34)], .012, "Messing"); drehteil("Rosette", [(0, .012), (.022, .010), (.026, 0)], (.725, s * .022, .86), (0, s, 0), "Messing", 16); drehteil("Rosette", [(0, .012), (.022, .010), (.026, 0)], (.725, s * .022, 1.34), (0, s, 0), "Messing", 16)
    for z in (.25, 1.1, 1.95): rohr("Band", [(0, 0, z - .05), (0, 0, z + .05)], .012, "Messing", weich=False)


# ---------------------------------------------------------------- Waren
def lofte(name, ringe, s, mods=(), n=None):
    """Haut ueber Ringe gleicher Punktzahl, vorn und hinten geschlossen"""
    m = n or len(ringe[0]); e = [p for r in ringe for p in r]; k = len(ringe)
    return netz(name, e, [(j * m + i, j * m + (i + 1) % m, j * m + m + (i + 1) % m, j * m + m + i) for j in range(k - 1) for i in range(m)] + [tuple(range(m)), tuple(range((k - 1) * m, k * m))], [s], mods=mods)


SPANNE = [(-.140, .016, .012, .088), (-.134, .026, .008, .098), (-.108, .033, .006, .102), (-.070, .033, .006, .098), (-.035, .031, .006, .098), (.000, .032, .006, .091), (.035, .037, .006, .075), (.070, .043, .006, .060), (.100, .044, .006, .050), (.128, .036, .006, .043), (.147, .023, .007, .034), (.156, .010, .010, .024)]


def schuh(y, links, hoch=False, s="Schuhleder", n=16):
    """Ein Halbschuh oder eine Stiefelette, Spitze nach +X. SPANNE: (x, halbe Breite, unten, oben)"""
    seite = 1 if links else -1; r = []
    for x, b, u, o in SPANNE:
        m = y + seite * .010 * max(0, x) / .15; h = (o - u) / 2; r.append([(x, m + b * math.copysign(abs(math.cos(w)) ** (.42 if math.sin(w) < 0 else .8), math.cos(w)), u + h + h * math.copysign(abs(math.sin(w)) ** (.6 if math.sin(w) < 0 else 1), math.sin(w)) + .010) for w in (math.tau * i / n for i in range(n))])
    lofte("Schaft", r, s); sohle = []
    for x, b, u, o in SPANNE: m = y + seite * .010 * max(0, x) / .15; sohle.append([(x * 1.02, m - b * .98 - .001, .004), (x * 1.02, m + b * .98 + .001, .004), (x * 1.02, m + b * .98 + .001, .017), (x * 1.02, m - b * .98 - .001, .017)])
    lofte("Laufsohle", sohle, "Dunkel"); kasten("Absatz", (-.090, y, .008), (.085, .064, .020), "Dunkel", .006)
    if hoch:
        ring = lambda z, a, b, x: [(x + a * math.cos(w), y + b * math.sin(w), z) for w in (math.tau * i / 18 for i in range(18))]
        lofte("Rohr", [ring(.070, .066, .032, -.066), ring(.105, .056, .034, -.072), ring(.145, .050, .034, -.080), ring(.175, .054, .037, -.082)], s); drehteil("Rand", [(.040, 0), (.043, .004), (.040, .007)], (-.082, y, .172), OBEN, "Dunkel", 18)
        for z in (.110, .150): kasten("Zug", (-.078, y, z), (.050, .072, .026), "Dunkel", .004)
        kissen("Einblick", (-.082, y, .176), (.090, .060, .006), "Dunkel", n=16, m=6)
    else:
        kissen("Einblick", (-.080, y, .1075), (.098, .046, .008), "Dunkel", n=16, m=6); q = [(-.080 + .054 * math.cos(w), y + .0265 * math.sin(w), .1085 - .003 * math.cos(w) - .003 * math.sin(w) ** 2) for w in (math.tau * i / 20 for i in range(21))]; rohr("Kragen", q, .0035, s, fein=1)
        for i in range(4): x = -.012 + i * .016; rohr("Senkel", [(x, y - .019, .0985 - i * .0068), (x + .002, y, .1075 - i * .0070), (x, y + .019, .0985 - i * .0068)], .0026, "Band", fein=1)
    rohr("Kappe", [(.096, y + seite * .006 - .043, .030), (.100, y + seite * .006 - .024, .055), (.102, y + seite * .006, .0615), (.100, y + seite * .006 + .024, .055), (.096, y + seite * .006 + .043, .030)], .0020, s, fein=1)


def schuhe(hoch=False, s="Schuhleder"): schuh(.062, True, hoch, s); schuh(-.062, False, hoch, s)


def karton(p, mass, s="Papier", deckel=None): kasten("Karton", Vector(p) + Vector((0, 0, mass[2] / 2)), mass, s, .003); kasten("Deckel", Vector(p) + Vector((0, 0, mass[2] - .014)), (mass[0] + .008, mass[1] + .008, .030), deckel or s, .003); kasten("Zettel", Vector(p) + Vector((mass[0] / 2 + .003, 0, mass[2] * .42)), (.004, mass[1] * .34, mass[2] * .28), "Weisswand", 0)


SCHNITT = [  # Hoehe unter dem Haken, halbe Breite, halbe Tiefe, Mitte nach vorn
    (-.900, .262, .088, .000), (-.80, .258, .092, .000), (-.68, .246, .094, .004), (-.56, .236, .096, .008), (-.44, .238, .102, .012), (-.33, .246, .108, .012), (-.24, .244, .100, .006), (-.185, .226, .082, .000), (-.155, .185, .062, -.004), (-.130, .110, .050, -.008), (-.115, .062, .046, -.010)]


def sakko(art="Sakko", s="Stoff"):
    """Kleidung auf dem Buegel, Haken im Ursprung, vorn +X"""
    lang = {"Mantel": 1.32, "Weste": .86}.get(art, 1.0); n = 36
    def ring(z, b, t, x): return [(x + t * math.copysign(abs(math.cos(w)) ** .72, math.cos(w)) + (.006 * math.sin(w * 7 + z * 9) if z < -.6 else 0), b * math.copysign(abs(math.sin(w)) ** .82, math.sin(w)), z) for w in (math.tau * i / n for i in range(n))]
    eng = .82 if art == "Weste" else 1; profil = [((z + .12) * lang - .12 if z < -.33 else z, b * (eng if z < -.2 else .9 if art == "Weste" else 1), t, x) for z, b, t, x in SCHNITT]
    lofte("Rumpf", [ring(*p) for p in profil], s)
    def bei(z): return next(((b0 + (b1 - b0) * (z - z0) / (z1 - z0), t0 + (t1 - t0) * (z - z0) / (z1 - z0), x0 + (x1 - x0) * (z - z0) / (z1 - z0)) for (z0, b0, t0, x0), (z1, b1, t1, x1) in zip(profil, profil[1:]) if z0 <= z <= z1), profil[0][1:])
    def vorn(y, z, ab): b, t, x = bei(z); return x + t * (max(0, 1 - (abs(y) / b) ** (2 / .82)) ** .36) + ab
    if art != "Weste":
        for q in (-1, 1):
            r = []
            for z, y, x, b, t in ((-.165, .205, .000, .030, .052), (-.23, .255, .002, .046, .068), (-.34, .284, .010, .050, .066), (-.48, .298, .022, .046, .058), (-.62, .300, .040, .041, .050), (-.745, .294, .058, .036, .044)): r.append([(x + t * math.cos(w), q * (y + b * math.sin(w)), z) for w in (math.tau * i / 18 for i in range(18))])
            lofte("Aermel", r, s); drehteil("Manschette", [(.028, 0), (.034, 0), (.034, .016), (.028, .016)], (.0595, q * .294, -.757), OBEN, "Weisswand", 18)
            for i in range(3): drehteil("Knopf", [(0, .004), (.006, .003), (.007, 0)], (.030, q * .327, -.70 + i * .020), (0, q, 0), "Dunkel", 8)
    def flaeche(name, punkte, ab, stoff, dick=.005):  # Stueck Stoff, das vorn auf dem Rumpf liegt
        k = len(punkte); m = (sum(y for y, _ in punkte) / k, sum(z for _, z in punkte) / k); e, f = [], []; st = 4
        for j in range(st + 1):
            for y, z in punkte: a = m[0] + (y - m[0]) * (j / st) if j else m[0]; c = m[1] + (z - m[1]) * (j / st) if j else m[1]; e.append((vorn(a, c, ab), a, c))
        for j in range(st):
            for i in range(k): f.append((j * k + i, j * k + (i + 1) % k, (j + 1) * k + (i + 1) % k, (j + 1) * k + i))
        o = netz(name, e, f, [stoff], glatt=True, mods=[("SOLIDIFY", dict(thickness=dick, offset=0))]); return o
    unten = {"Mantel": -.42, "Weste": -.36}.get(art, -.47); fein = lambda a, b, k=5: [(a[0] + (b[0] - a[0]) * i / k, a[1] + (b[1] - a[1]) * i / k) for i in range(k)]
    def vieleck(*p): return [q for i in range(len(p)) for q in fein(p[i], p[(i + 1) % len(p)])]
    flaeche("Hemd", vieleck((0, unten), (.070, -.150), (.050, -.128), (-.050, -.128), (-.070, -.150)), .003, "Weisswand")
    spiegel = "Band" if art == "Smoking" else "Leder" if art == "Mantel" else s
    for q in (-1, 1):
        if art == "Mantel": flaeche("Pelz", vieleck((q * .004, unten - .02), (q * .120, -.27), (q * .125, -.165), (q * .060, -.128), (q * .040, -.16)), .020, spiegel, .030)
        else: flaeche("Revers", vieleck((q * .004, unten - .01), (q * .096, -.285), (q * .072, -.262), (q * .094, -.205), (q * .066, -.128), (q * .046, -.155)), .012, spiegel, .007)
        flaeche("Klappe", vieleck((q * .095, -.655 * lang), (q * .195, -.640 * lang), (q * .195, -.685 * lang), (q * .095, -.70 * lang)), .006, s, .006)
    if art == "Smoking": [kissen("Schleife", (vorn(0, -.150, .022), q * .026, -.152), (.016, .048, .034), "Band", n=14, m=8) for q in (-1, 1)]; kissen("Knoten", (vorn(0, -.150, .028), 0, -.152), (.016, .018, .022), "Band", n=12, m=6)
    elif art == "Sakko": flaeche("Schlips", vieleck((-.012, -.150), (.012, -.150), (.022, unten + .03), (0, unten - .005), (-.022, unten + .03)), .011, "Rot", .006); kissen("Knoten", (vorn(0, -.150, .014), 0, -.150), (.020, .032, .030), "Rot", n=12, m=8)
    if art != "Weste": flaeche("Tuch", vieleck((.108, -.300), (.150, -.297), (.146, -.276), (.128, -.268), (.112, -.280)), .008, "Weisswand", .004)
    for i in range({"Mantel": 4, "Weste": 5}.get(art, 2)): z = unten - .025 - i * {"Mantel": .15, "Weste": .075}.get(art, .10); drehteil("Knopf", [(0, .005), (.009, .004), (.010, 0)], (vorn(.012, z, .004), .012, z), (1, 0, 0), "Dunkel", 12)
    z = bei(-.6 * lang); rohr("Kante", [(vorn(-.006, h, .002), -.006, h) for h in (unten - .02, -.60 * lang, -.70 * lang, -.80 * lang, -.895 * lang if art != "Mantel" else -1.12)], .0022, "Dunkel", weich=False, fein=1)
    rohr("Haken", [(0, 0, -.115), (0, 0, -.055), (0, .010, -.042), (0, .026, -.020), (0, .018, .004), (0, 0, .010), (0, -.018, .002)], .0032, "Chrom"); rohr("Buegel", [(-.004, -.15, -.166), (-.004, 0, -.118), (-.004, .15, -.166)], .009, "Holz")


def hutwandstaender(p, h): drehteil("Staender", [(0, 0), (.072, 0), (.076, .006), (.070, .014), (.016, .022), (.012, h - .05), (.030, h - .035), (.062, h - .004), (.060, h), (0, h)], p, OBEN, "Holz", 22)


def munition(s="Papier", n=0):
    z = random.Random(n + 7)
    for i, (x, y, h) in enumerate(((-.02, -.075, 0), (-.02, .035, 0), (-.022, -.030, .058))): kasten("Schachtel", (x, y, h + .029), (.080, .104, .056), ("Rot", "Gruen", "Leder")[(i + n) % 3], .002, (0, 0, z.uniform(-.06, .06))); kasten("Etikett", (x + .0415, y, h + .029), (.002, .070, .030), "Papier", 0); kasten("Streif", (x, y, h + .0575), (.050, .070, .001), "Papier", 0)
    for i in range(5): drehteil("Patrone", [(0, 0), (.0060, 0), (.0060, .003), (.0052, .004), (.0052, .024)], (.050 + .006 * (i % 2), -.05 + i * .024, 0), OBEN, "Messing", 10); drehteil("Kugel", [(.0050, .024), (.0050, .029), (.0032, .036), (0, .038)], (.050 + .006 * (i % 2), -.05 + i * .024, 0), OBEN, "Leder", 10)


def teller(r=.115, y=0, x=0): drehteil("Teller", [(0, .004), (r * .55, .004), (r * .62, .006), (r, .019), (r * .985, .022), (r * .60, .010), (0, .009)], (x, y, 0), OBEN, "Porzellan", 32)


def tasse():
    teller(.078); drehteil("Tasse", [(.020, .010), (.024, .016), (.037, .040), (.041, .070), (.038, .070), (.034, .042), (.021, .018), (0, .017)], (0, 0, 0), OBEN, "Porzellan", 28); drehteil("Kaffee", [(0, .062), (.0375, .062)], (0, 0, 0), OBEN, "Dunkel", 24); drehteil("Crema", [(.026, .0625), (.0370, .0628)], (0, 0, 0), OBEN, "Teig", 24)
    rohr("Henkel", [(0, .037, .060), (0, .060, .058), (0, .060, .036), (0, .034, .032)], .0040, "Porzellan"); rohr("Loeffel", [(.050, -.040, .0215), (.056, .02, .0235)], .0024, "Chrom"); kissen("Laffe", (.049, -.050, .0215), (.018, .028, .005), "Chrom", n=12, m=6); kasten("Keks", (-.052, .012, .020), (.026, .040, .009), "Teig", .003, (0, .2, .3))


def suppe():
    teller(.120); drehteil("Schale", [(.040, .008), (.046, .014), (.085, .042), (.096, .066), (.092, .067), (.080, .044), (.040, .018), (0, .017)], (0, 0, 0), OBEN, "Porzellan", 32); drehteil("Suppe", [(0, .057), (.088, .057)], (0, 0, 0), OBEN, "Bernstein", 28); z = random.Random(3)
    for i in range(9): w, r = z.uniform(0, 6.28), z.uniform(.01, .07); kissen("Einlage", (r * math.cos(w), r * math.sin(w), .057), (.022, .018, .012), ("Rot", "Teig", "Blatt")[i % 3], n=8, m=5)
    for i in range(6): w, r = z.uniform(0, 6.28), z.uniform(.0, .07); kasten("Kraut", (r * math.cos(w), r * math.sin(w), .059), (.007, .004, .001), "Blatt", 0, (0, 0, w))
    kissen("Brot", (.05, .115, .030), (.070, .040, .034), "Teig", (.3, .1, .4), n=14, m=8)


def wurst():
    teller(.125)
    for q in (-1, 1): rohr("Wurst", [(q * .018 - .012, -.090, .030), (q * .018, 0, .026), (q * .018 - .012, .090, .030)], .0145, "Leder", fein=4); [kissen("Zipfel", (q * .018 - .012, k * .092, .030), (.029, .030, .029), "Leder", eck=2, dicke=2, n=14, m=8) for k in (-1, 1)]
    kissen("Senf", (.060, -.030, .020), (.040, .034, .016), "Bernstein", n=12, m=6); kissen("Broetchen", (-.066, .020, .036), (.066, .096, .050), "Teig", n=18, m=10); rohr("Schnitt", [(-.066, -.018, .061), (-.066, .058, .061)], .003, "Papier", weich=False)


def fisch():
    teller(.120); kissen("Broetchen", (0, 0, .024), (.092, .160, .030), "Teig", n=20, m=8); kissen("Salat", (.008, 0, .040), (.112, .172, .010), "Blatt", eck=2.4, n=22, m=6); kissen("Filet", (.012, 0, .050), (.074, .188, .018), "Alu", n=20, m=8); kissen("Broetchen", (-.004, 0, .070), (.090, .156, .044), "Teig", n=20, m=10)
    for y in (-.045, 0, .045): drehteil("Zwiebel", [(.014, 0), (.016, .003), (.014, .005)], (.046, y, .048), (1, 0, .4), "Porzellan", 14)
    kissen("Zitrone", (.070, -.075, .026), (.020, .046, .024), "Bernstein", n=12, m=8)


def torte():
    drehteil("Platte", [(0, 0), (.055, 0), (.050, .006), (.014, .014), (.012, .060), (.030, .070), (.150, .074), (.152, .080), (0, .080)], (0, 0, 0), OBEN, "Porzellan", 36); drehteil("Boden", [(0, .081), (.118, .081), (.121, .086), (.121, .100), (.118, .102)], (0, 0, 0), OBEN, "Teig", 36); drehteil("Sahne", [(.118, .102), (.122, .106), (.122, .150), (.116, .157), (0, .158)], (0, 0, 0), OBEN, "Porzellan", 36)
    drehteil("Fuellung", [(.1222, .122), (.1232, .125), (.1232, .131), (.1222, .134)], (0, 0, 0), OBEN, "Rot", 36)
    for i in range(12): w = math.tau * i / 12; p = (.098 * math.cos(w), .098 * math.sin(w), .156); drehteil("Tuff", [(.017, 0), (.018, .006), (.011, .014), (.004, .021), (0, .023)], p, OBEN, "Porzellan", 10); kissen("Kirsche", (p[0], p[1], .184), (.018, .018, .018), "Rot", eck=2, dicke=2, n=10, m=7)


def gebaeck():
    teller(.120)
    for i, (x, y, z) in enumerate(((-.045, -.045, .012), (-.045, .045, .012), (.045, 0, .012), (-.012, 0, .044))):
        p = [(x + (.008 + .0042 * a) * math.cos(a), y + (.008 + .0042 * a) * math.sin(a), z + .014) for a in (k * .55 for k in range(17))]; rohr("Schnecke", p, .0125, "Teig", fein=3); rohr("Guss", [(q[0], q[1], q[2] + .010) for q in p[::2]], .0045, "Porzellan", fein=1)


def gericht():
    teller(.140); kissen("Fleisch", (.020, .022, .030), (.100, .076, .030), "Leder", eck=2.6, n=20, m=8); drehteil("Sosse", [(0, .0105), (.080, .0105)], (.010, .010, 0), OBEN, "Dunkel", 24)
    for i in range(5): kissen("Kartoffel", (-.050 + .018 * (i % 2), -.055 + i * .022, .026), (.032, .026, .026), "Teig", eck=2, dicke=2, n=12, m=8)
    for i in range(7): rohr("Bohne", [(.040 + .002 * i, -.078 + i * .007, .016 + .004 * (i % 2)), (.075, -.045 + i * .006, .018)], .0036, "Blatt", fein=1)
    rohr("Rosmarin", [(-.01, .03, .046), (.05, .02, .050)], .002, "Blatt", fein=1)


def wein():
    drehteil("Flasche", [(0, 0), (.036, 0), (.0375, .004), (.0375, .185), (.030, .215), (.0145, .245), (.0135, .300), (.0155, .302), (.0155, .310), (.012, .312), (0, .312)], (-.01, -.045, 0), OBEN, "Flaschengruen", 24); drehteil("Etikett", [(.0380, .060), (.0380, .140)], (-.01, -.045, 0), OBEN, "Papier", 24); drehteil("Kapsel", [(.0150, .255), (.0145, .298), (.0165, .300), (.0165, .314), (0, .3145)], (-.01, -.045, 0), OBEN, "Rot", 20)
    drehteil("Glas", [(0, .003), (.032, .003), (.034, .001), (.004, .009), (.0035, .085), (.012, .092), (.034, .118), (.039, .150), (.032, .195), (.0312, .195), (.038, .150), (.033, .119), (.010, .094), (0, .092)], (.03, .055, 0), OBEN, "Glas", 24); drehteil("Wein", [(0, .096), (.012, .098), (.032, .120), (.0370, .142), (0, .142)], (.03, .055, 0), OBEN, "Rot", 22)


def bonbons():
    for i, y in enumerate((-.075, .0, .075)): kasten("Dose", (0, y, .022), (.060, .064, .044), ("Gruen", "Rot", "Gruen")[i], .008); kasten("Deckel", (0, y, .046), (.062, .066, .010), "Messing", .005); kasten("Bild", (.0305, y, .022), (.002, .044, .026), "Papier", 0)
    kasten("Tuete", (-.045, .02, .070), (.040, .120, .140), "Papier", .012, (0, -.1, 0)); kasten("Aufdruck", (-.022, .02, .075), (.003, .080, .060), "Gruen", 0, (0, -.1, 0))


def popcorn():
    """Gestreifter Becher, randvoll"""
    z = random.Random(5); h = .15
    for i in range(16):
        w0, w1 = math.tau * i / 16, math.tau * (i + 1) / 16; p = lambda w, r, zz: (r * math.cos(w), r * math.sin(w), zz); s = "Rot" if i % 2 else "Papier"
        netz("Streif", [p(w0, .036, 0), p(w1, .036, 0), p(w1, .052, h), p(w0, .052, h)], [(0, 1, 2, 3), (3, 2, 1, 0)], [s])
    drehteil("Boden", [(0, .002), (.036, .002)], (0, 0, 0), OBEN, "Papier", 16)
    for i in range(70): w, r = z.uniform(0, 6.28), .050 * math.sqrt(z.random()); d = .016 * z.uniform(.8, 1.25); kissen("Korn", (r * math.cos(w), r * math.sin(w), h - .004 + .026 * (1 - (r / .05) ** 2) + z.uniform(-.004, .006)), (d, d * .9, d * .8), "Creme" if "Creme" in STOFFE else "Papier", (z.random(), z.random(), 0), n=8, m=5)


def flasche():
    """Glasflasche mit Kronkorken, dunkel gefuellt"""
    drehteil("Flasche", [(0, .002), (.027, 0), (.030, .008), (.029, .085), (.031, .118), (.024, .150), (.0125, .188), (.0125, .220), (.0145, .224), (.0145, .232), (0, .232)], (0, 0, 0), OBEN, "Glas", 28)
    drehteil("Kola", [(0, .008), (.025, .008), (.026, .085), (.028, .118), (.021, .148), (.011, .180), (0, .182)], (0, 0, 0), OBEN, "Leder", 24); drehteil("Banderole", [(.0305, .050), (.0305, .098)], (0, 0, 0), OBEN, "Rot", 28)
    drehteil("Korken", [(0, .240), (.012, .240), (.0165, .234), (.0170, .228)], (0, 0, 0), OBEN, "Chrom", 20)


def glas():
    """Hohes Glas mit Limette"""
    drehteil("Glas", [(0, .004), (.030, .004), (.032, 0), (.037, .150), (.0345, .150), (.030, .012), (0, .010)], (0, 0, 0), OBEN, "Glas", 32); drehteil("Getraenk", [(0, .012), (.029, .012), (.0335, .122), (0, .122)], (0, 0, 0), OBEN, "Bernstein", 28)
    for x, y, zz in ((.010, .006, .112), (-.012, .008, .104), (.002, -.013, .118)): kasten("Eis", (x, y, zz), (.021, .021, .021), "Glas", .003, (.3, .2, zz * 20))
    drehteil("Limette", [(0, -.002), (.018, -.002), (.018, .002), (0, .002)], (.036, 0, .150), (0, 1, .15), "Blatt", 22); rohr("Halm", [(-.006, .004, .02), (.016, -.006, .205)], .0028, "Rot", weich=False)


def tuete():
    """Spitze Papiertuete mit gebrannten Mandeln"""
    z = random.Random(8); drehteil("Tuete", [(.004, 0), (.044, .140), (.046, .152), (.043, .150), (.004, .006)], (0, 0, 0), OBEN, "Papier", 20); drehteil("Staender", [(.030, 0), (.034, 0), (.034, .070), (.030, .070)], (0, 0, 0), OBEN, "Holz", 24)
    for i in range(46): w, r = z.uniform(0, 6.28), .038 * math.sqrt(z.random()); kissen("Mandel", (r * math.cos(w), r * math.sin(w), .144 + .018 * (1 - (r / .038) ** 2) + z.uniform(-.003, .004)), (.019, .012, .010), "Leder" if i % 3 else "Teig", (z.random() * 2, z.random(), z.random() * 3), n=8, m=5)


def zuckerwatte():
    z = random.Random(3); rohr("Stab", [(0, 0, 0), (0, 0, .24)], .0045, "Holz", weich=False); drehteil("Fuss", [(0, 0), (.032, 0), (.030, .010), (.008, .014), (.007, .030), (0, .030)], (0, 0, 0), OBEN, "Holz", 20)
    for i in range(26): w, h = z.uniform(0, 6.28), z.uniform(-1, 1); r = .042 * math.sqrt(1 - h * h * .8); d = z.uniform(.045, .065); kissen("Watte", (r * math.cos(w), r * math.sin(w), .255 + .058 * h), (d, d, d * .9), "Rosa", (z.random(), z.random(), z.random()), n=12, m=8)


def polster(h=.052):
    """Schmales Samtpult, darauf liegt das Schmuckstueck schraeg"""
    netz("Pult", [(-.05, -.045, 0), (.05, -.045, 0), (.05, .045, 0), (-.05, .045, 0), (-.05, -.045, h), (.05, -.045, .012), (.05, .045, .012), (-.05, .045, h)], [(3, 2, 1, 0), (0, 1, 5, 4), (1, 2, 6, 5), (2, 3, 7, 6), (3, 0, 4, 7), (4, 5, 6, 7)], ["Samt"]); n = Vector((h - .012, 0, .10)).normalized()
    return Vector((0, 0, (h + .012) / 2)), n


def uhr():
    """Uhr mit Lederband auf dem Pult. Fach Stahl traegt die Farbe der Ware"""
    p, n = polster(); q = p + n * .006; laengs = Vector((n.z, 0, -n.x)); quer = Vector((0, 1, 0))
    drehteil("Gehaeuse", [(0, 0), (.0195, 0), (.0215, .002), (.0215, .007), (.0190, .0095), (.0180, .0085)], q, n, "Stahl", 36); drehteil("Blatt", [(0, .0078), (.0182, .0078)], q, n, "Porzellan", 32)
    for i in range(12): w = math.tau * i / 12; r = laengs * math.cos(w) + quer * math.sin(w); rohr("Strich", [q + r * .0138 + n * .0082, q + r * .0168 + n * .0082], .0006, "Dunkel", weich=False)
    for w, l in ((-.9, .009), (.95, .0135)): r = -laengs * math.cos(w) + quer * math.sin(w); rohr("Zeiger", [q + n * .0086, q + r * l + n * .0086], .0007, "Dunkel", weich=False)
    drehteil("Krone", [(0, .004), (.0028, .004), (.0028, 0), (0, 0)], q + quer * .0215 + n * .004, quer, "Stahl", 14)
    for s in (-1, 1): a, b = q + laengs * (s * .019) + n * .002, q + laengs * (s * .047) - n * .003; netz("Band", [a - quer * .009, a + quer * .009, b + quer * .008, b - quer * .008, a - quer * .009 + n * .002, a + quer * .009 + n * .002, b + quer * .008 + n * .002, b - quer * .008 + n * .002], [(0, 1, 2, 3), (7, 6, 5, 4), (0, 3, 7, 4), (1, 5, 6, 2), (2, 6, 7, 3), (3, 2, 1, 0), (4, 5, 6, 7), (4, 7, 3, 0), (2, 6, 5, 1)], ["Leder"])


def ring():
    p, n = polster(); q = p + n * .010; rohr("Reif", [q + Vector((0, .0105 * math.cos(math.tau * i / 28), 0)) + n * (.0105 * math.sin(math.tau * i / 28)) for i in range(29)], .0021, "Stahl", weich=False)
    drehteil("Platte", [(0, 0), (.0070, 0), (.0078, .0015), (.0072, .0032), (0, .0036)], q + n * .0095, n, "Stahl", 24); drehteil("Stein", [(0, .0042), (.0052, .0036)], q + n * .0095, n, "Dunkel", 20)


def nadel():
    p, n = polster(); quer = Vector((0, 1, 0)); laengs = Vector((n.z, 0, -n.x))
    for s in (-1, 1): drehteil("Knopf", [(0, 0), (.0075, 0), (.0082, .0015), (.0080, .0045), (.0060, .0055), (0, .0056)], p + quer * (s * .020) - laengs * .014 + n * .001, n, "Stahl", 24); drehteil("Onyx", [(0, .0060), (.0056, .0058)], p + quer * (s * .020) - laengs * .014 + n * .001, n, "Dunkel", 20)
    kasten("Spange", p + laengs * .018 + n * .003, (.005, .055, .003), "Stahl", .001, (0, math.atan2(n.x, n.z), 0))


def schmucktheke():
    """Vitrine wie die Kuchentheke, innen Samt und Uhren"""
    kasten("Rumpf", (.32, 0, .28), (.60, B, .56), "Holz", .010); kasten("Sockel", (.31, 0, .04), (.56, B - .04, .08), "Dunkel", 0)
    for y in reihe(4): kasten("Feld", (.624, y, .31), (.016, .58, .36), "Holz", .012)
    kasten("Rueckwand", (.030, 0, .88), (.04, B, .64), "Holz", .006); kasten("Boden", (.32, 0, .565), (.62, B, .03), "Samt", .006); kasten("Zwischenboden", (.26, 0, .86), (.40, B - .10, .010), "Glas", 0); kasten("Glas", (.625, 0, .87), (.008, B, .58), "Glas", 0)
    for y in (-B / 2 + .02, 0, B / 2 - .02): kasten("Holm", (.625, y, .87), (.030, .030, .60), "Messing", .006)
    for q in (-1, 1): kasten("Glas", (.33, q * (B / 2 - .012), .87), (.56, .008, .58), "Glas", 0)
    kasten("Platte", (.325, 0, 1.18), (.67, B + .02, .055), "Marmor", .012); kasten("Leuchtband", (.58, 0, 1.146), (.014, B - .10, .008), "Lampe", 0)
    for i, y in enumerate(reihe(10)): stelle((uhr, nadel, ring)[i % 3], (.36, y, .58), 0, 1.25)
    for i, y in enumerate(reihe(9)): stelle((ring, uhr, uhr)[i % 3], (.28, y, .866), 0, 1.1)


def verband():
    kasten("Koffer", (0, 0, .085), (.105, .250, .160), "Weisswand", .014); kasten("Fuge", (.0525, 0, .110), (.002, .222, .003), "Dunkel", 0); kasten("Kreuz", (.0535, 0, .070), (.003, .072, .022), "Rot", 0); [kasten("Kreuz", (.0535, 0, .070 + k * .0235), (.003, .022, .025), "Rot", 0) for k in (-1, 1)]; rohr("Griff", [(0, -.045, .162), (0, -.040, .190), (0, .040, .190), (0, .045, .162)], .006, "Dunkel")
    for y in (-.075, .075): kasten("Schloss", (.054, y, .112), (.006, .022, .026), "Chrom", .002)


def blattform(p, richtung, lang, breit, s="Blatt", bieg=.25):
    r = Vector(richtung).normalized(); q = r.cross(Vector(OBEN)); q = q.normalized() if q.length > .05 else Vector((0, 1, 0)); auf = q.cross(r); e = []
    for i in range(5): t = i / 4; b = breit * math.sin(math.pi * min(1, t * .92 + .05)) * .5; m = Vector(p) + r * lang * t - auf * bieg * lang * t * t; e += [m - q * b + auf * b * .35, m, m + q * b + auf * b * .35]
    return e, [(i * 3 + a, i * 3 + a + 1, i * 3 + a + 4, i * 3 + a + 3) for i in range(4) for a in (0, 1)]


def blaetter(name, liste, s, dick=.0012):
    e, f = [], []
    for l in liste: a, b = blattform(*l[:4], **(l[4] if len(l) > 4 else {})); f += [tuple(i + len(e) for i in t) for t in b]; e += a
    netz(name, e, f, [s], mods=[("SOLIDIFY", dict(thickness=dick, offset=0))])


def eimer(r=.075, h=.17, s="Alu", p=(0, 0, 0)): drehteil("Eimer", [(0, .004), (r * .78, .004), (r * .80, 0), (r, h - .006), (r * 1.05, h), (r * .98, h), (r * .80, .012)], p, OBEN, s, 28); drehteil("Wasser", [(0, h - .03), (r * .94, h - .03)], p, OBEN, "Dunkel", 20)


def rose(p, r=.024, s="Rot"):
    """Bluete aus drei Kraenzen: innen geschlossen, aussen leicht geoeffnet"""
    blatt = []; z = random.Random(int(p[0] * 9999 + p[1] * 777)); P = Vector(p); kissen("Knospe", P + Vector((0, 0, r * .85)), (r * 1.1, r * 1.1, r * 1.7), s, eck=2, dicke=2, n=10, m=7)
    for k, (n, steil, g, bieg) in enumerate(((3, 1.30, .92, -.30), (4, 1.02, 1.0, -.55), (5, .60, 1.05, -.75))):
        for i in range(n): w = math.tau * i / n + k * .7 + z.uniform(-.1, .1); d = Vector((math.cos(w), math.sin(w), math.tan(steil))).normalized(); blatt.append((P + Vector((math.cos(w), math.sin(w), 0)) * r * .22, d, r * 1.75 * g, r * 2.0 * g, dict(bieg=bieg)))
    blaetter("Bluete", blatt, s); kissen("Kelch", P - Vector((0, 0, r * .1)), (r * .9, r * .9, r * .8), "Blatt", eck=2, dicke=2, n=8, m=6)


def strauss(art, s="Rot", n=13, saat=1):
    """Bund im Eimer, Ursprung am Boden"""
    z = random.Random(saat); eimer(); laub = []
    for i in range(n):
        h = 1 - (i + .5) / n * .62; w = i * 2.39996; a = math.sqrt(1 - h * h) * .155; k = Vector((a * math.cos(w), a * math.sin(w), .24 + h * .15 + z.uniform(-.01, .01))); rohr("Stiel", [(k.x * .15, k.y * .15, .03), (k.x * .45, k.y * .45, .18), k], .0024, "Blatt", fein=1)
        rose(k, z.uniform(.027, .033), s if s != "bunt" else ("Rosa", "Violett", "Porzellan", "Rot", "Bernstein")[i % 5])
        for j in range(2): v = w + z.uniform(-1.2, 1.2); laub.append((Vector((k.x * .5, k.y * .5, .17 + .03 * j)), (math.cos(v), math.sin(v), z.uniform(.3, 1.2)), z.uniform(.09, .13), .040))
    blaetter("Laubwerk", laub, "Blatt")


def veilchen():
    z = random.Random(5); drehteil("Topf", [(0, 0), (.048, 0), (.066, .080), (.072, .082), (.072, .100), (.066, .100), (.062, .086)], (0, 0, 0), OBEN, "Teig", 26); drehteil("Erde", [(0, .090), (.064, .090)], (0, 0, 0), OBEN, "Dunkel", 20)
    blaetter("Laubwerk", [((0, 0, .092), (math.cos(w), math.sin(w), z.uniform(.15, .9)), z.uniform(.08, .115), .062) for w in (i * 2.4 for i in range(17))], "Blatt"); blatt = []; mitte = []
    for i in range(15):
        w = i * 2.39996; r = .012 + .066 * math.sqrt(i / 15); p = Vector((r * math.cos(w), r * math.sin(w), .175 + z.uniform(-.015, .02) - r * .25)); rohr("Stiel", [(p.x * .3, p.y * .3, .09), p], .0013, "Blatt", fein=0); n = Vector((math.cos(w) * .6, math.sin(w) * .6, 1)).normalized(); a = n.orthogonal().normalized(); b = n.cross(a)
        for k in range(5): v = math.tau * k / 5; blatt.append((p, a * math.cos(v) + b * math.sin(v) + n * .25, .021, .019)); mitte.append(p)
        kissen("Auge", p + n * .003, (.006, .006, .006), "Bernstein", eck=2, dicke=2, n=6, m=4)
    blaetter("Bluete", blatt, "Violett", .0008)


def orchidee():
    z = random.Random(8); drehteil("Topf", [(0, 0), (.046, 0), (.060, .100), (.066, .118), (.062, .118), (.056, .098)], (0, 0, 0), OBEN, "Porzellan", 28); drehteil("Moos", [(0, .108), (.058, .104)], (0, 0, 0), OBEN, "Blatt", 20)
    blaetter("Laubwerk", [((0, 0, .105), (math.cos(w), math.sin(w), .45), .165, .058, dict(bieg=.35)) for w in (.3, 1.5, 2.7, 3.9, 5.2)], "Blatt", .003); blatt, lippe = [], []
    for q, h in ((-1, .42), (1, .34)):
        bogen = [Vector((.02 * t, q * (.02 + .17 * t * t), .11 + h * math.sin(min(1, t * 1.02) * 1.75) )) for t in (i / 12 for i in range(13))]; rohr("Rispe", bogen, .0024, "Blatt")
        for i in (4, 6, 8, 10, 12):
            p = bogen[i] + Vector((.012, 0, -.004)); n = Vector((1, q * .25 + z.uniform(-.15, .15), .10)).normalized(); a = n.cross(Vector(OBEN)).normalized(); b = a.cross(n); g = .046 - .0022 * (i - 4)
            for v, l, c in ((90, 1, .8), (212, .95, .75), (328, .95, .75), (178, 1.1, 1.35), (2, 1.1, 1.35)): v = math.radians(v); blatt.append((p, a * math.cos(v) + b * math.sin(v) + n * .16, g * l, g * c))
            lippe.append((p + n * .004, n * .8 - b * .7, g * .62, g * .55))
    blaetter("Bluete", blatt, "Rosa", .0010); blaetter("Lippe", lippe, "Violett", .0014)


# ---------------------------------------------------------------- Regale: Ursprung an der Wand, 2,96 m breit
B = 2.96
def gestell(boeden, tief=.42, hoch=2.20, holz="Holz", rueck="Holz", felder=3, breit=B, licht=True):
    kasten("Rueck", (.012, 0, hoch / 2), (.024, breit, hoch), rueck, 0)
    for i in range(felder + 1): y = -breit / 2 + .02 + (breit - .04) * i / felder; kasten("Wange", (tief / 2 - .01, y, hoch / 2), (tief - .02, .04, hoch), holz, .005)
    for z in boeden: kasten("Boden", (tief / 2, 0, z - .015), (tief, breit - .01, .03), holz, .005)
    kasten("Sockel", (tief / 2 - .02, 0, .045), (tief - .04, breit - .02, .09), "Dunkel", 0); kasten("Kranz", (tief / 2 + .015, 0, hoch + .025), (tief + .05, breit, .07), holz, .014); kasten("Kranz", (tief / 2 + .005, 0, hoch - .03), (tief + .02, breit - .01, .05), holz, .008)
    if licht:
        for z in list(boeden)[1:] + [hoch - .04]: kasten("Leuchtband", (tief - .035, 0, z - .034), (.012, breit - .10, .006), "Fensterlicht", 0)


def reihe(n, breit=B): return [((i + .5) / n - .5) * (breit - .20) for i in range(n)]


def schuhregal():
    gestell((.12, .60, 1.06, 1.46, 1.84)); z = random.Random(2)
    for y in reihe(8): karton((.20, y, .12), (.30, .20, .115), z.choice(("Papier", "Leder", "Weisswand")), z.choice(("Papier", "Dunkel"))); karton((.20, y, .236), (.30, .20, .115), z.choice(("Papier", "Dunkel", "Leder")))
    for i, y in enumerate(reihe(7)): stelle(lambda i=i: schuhe(i % 3 == 1, ("Schuhleder", "Dunkel", "Leder")[i % 3]), (.22, y, .60), .35 * (-1) ** i)
    for i, y in enumerate(reihe(6)): stelle(lambda i=i: schuhe(i % 4 == 2, ("Leder", "Schuhleder", "Dunkel")[i % 3]), (.22, y, 1.46), -.3 * (-1) ** i)
    for y in reihe(7): karton((.20, y, 1.84), (.30, .24, .13), z.choice(("Papier", "Leder", "Dunkel")), z.choice(("Papier", "Dunkel")))


def hemdstapel(p, n, saat):
    z = random.Random(saat)
    for i in range(n): kasten("Hemd", Vector(p) + Vector((0, 0, .022 + i * .040)), (.27, .23, .036), z.choice(("Weisswand", "Papier", "Wandblau", "Weisswand", "Stoff")), .014, (0, 0, z.uniform(-.03, .03))); kasten("Kragen", Vector(p) + Vector((.075, 0, .046 + i * .040)), (.07, .12, .016), "Weisswand", .006)


def kleiderwand():
    gestell((.12, .50, 2.10), felder=1, licht=False); rohr("Stange", [(.27, -B / 2 + .04, 1.965), (.27, B / 2 - .04, 1.965)], .014, "Messing", weich=False); kasten("Leuchtband", (.38, 0, 2.066), (.012, B - .1, .006), "Fensterlicht", 0)
    for i, y in enumerate(reihe(8)): hemdstapel((.21, y, .12), 6 + i % 3, i)
    for y in (-1.40, 1.40): rohr("Konsole", [(.02, y, 2.02), (.27, y, 1.98)], .010, "Messing", weich=False)
    for i, y in enumerate(reihe(5)): karton((.20, y, 2.12), (.30, .42, .06), "Papier", "Dunkel")


def hutschachtel(p, r, h, s): drehteil("Schachtel", [(0, 0), (r, 0), (r, h), (r + .006, h), (r + .006, h * .72), (r + .006, h + .003), (r, h + .006), (0, h + .006)], p, OBEN, s, 28); drehteil("Band", [(r + .001, h * .30), (r + .001, h * .44)], p, OBEN, "Band", 28)


def hutwand():
    gestell((.12, .56, .98, 1.60, 1.90))
    for i, y in enumerate(reihe(6)): hutschachtel((.21, y, .12), .165, .20, ("Papier", "Rot", "Gruen", "Leder")[i % 4]); hutschachtel((.21, y + .01, .327), .15, .17, ("Leder", "Papier", "Dunkel", "Gruen")[i % 4])
    for i, y in enumerate(reihe(6)): hutwandstaender((.21, y, .56), .13); stelle(lambda i=i: Q.hut(("Fedora", "Melone", "Stroh")[i % 3]), (.21, y, .69), .4 * (-1) ** i, .98)
    for y in reihe(3): hutwandstaender((.24, y, .98), .262)
    for i, y in enumerate(reihe(7)): stelle(lambda i=i: Q.hut(("Melone", "Fedora", "Fedora", "Stroh")[i % 4]), (.21, y, 1.60), -.5 * (-1) ** i, .98)


def waffenwand():
    gestell((), felder=1, licht=False); kasten("Unterschrank", (.21, 0, .30), (.42, B - .02, .60), "Holz", .008); kasten("Platte", (.215, 0, .612), (.44, B, .03), "Taefelholz", .008); kasten("Filz", (.027, 0, 1.40), (.010, B - .10, 1.52), "Samt", 0)
    for y in reihe(5):
        for z in (.18, .42): kasten("Lade", (.424, y, z), (.016, .50, .20), "Holz", .008); kissen("Griff", (.440, y, z), (.018, .080, .016), "Messing", n=12, m=6); kasten("Schloss", (.434, y, z + .055), (.006, .018, .022), "Messing", .003)
    for z in (.86, 1.52): kasten("Rechen", (.060, 0, z), (.056, B - .10, .045), "Holz", .008); rohr("Buegel", [(.105, -1.40, z), (.105, 1.40, z)], .005, "Messing", weich=False)
    for y in (-1.40, 1.40):
        for z in (.86, 1.52): rohr("Halter", [(.06, y, z), (.105, y, z)], .007, "Messing", weich=False)
    stelle(lambda: Q.waffe("Karabiner"), (.10, .12, 1.94), 0); o = [q for q in bpy.data.objects if q.name.split(".")[0] in ("Schaft",)]
    for q in list(bpy.data.objects):  # die Flinte ueber dem Rechen haengt quer
        if q.matrix_world.translation.z > 1.8 and q.name.split(".")[0] in WAFFENTEILE: q.matrix_world = Matrix.Translation((.10, -.10, 1.93)) @ Matrix.Rotation(math.pi / 2, 4, "Z") @ Matrix.Translation((-.10, -.12, -1.94)) @ q.matrix_world
    for y in (-.32, .30): rohr("Haken", [(.03, y, 1.90), (.13, y, 1.895), (.135, y, 1.93)], .008, "Messing")
    kasten("Leuchtband", (.38, 0, 2.15), (.012, B - .1, .006), "Fensterlicht", 0)
WAFFENTEILE = ("Schaft", "Kolbenplatte", "Kasten", "Buegel", "Abzug", "Lauf", "Vorderschaft", "Kammergriff", "Magazin", "Korn")


def munitionsregal():
    gestell((.12, .60, 1.06, 1.46, 1.84), rueck="Dunkel")
    for i, y in enumerate(reihe(6)): kasten("Kiste", (.21, y, .23), (.30, .34, .20), "Holz", .006); kasten("Latte", (.363, y, .23), (.010, .30, .04), "Leder", 0); rohr("Seil", [(.365, y - .06, .27), (.385, y, .25), (.365, y + .06, .27)], .006, "Papier")
    for i, y in enumerate(reihe(9)): stelle(lambda i=i: munition(n=i), (.24, y, .60)); stelle(lambda i=i: munition(n=i + 1), (.13, y, .60))
    for i, y in enumerate(reihe(9)): stelle(lambda i=i: munition(n=i + 2), (.22, y, 1.46))
    for i, y in enumerate(reihe(7)): karton((.20, y, 1.84), (.26, .22, .16), ("Gruen", "Papier", "Dunkel")[i % 3])


def apothekenregal():
    gestell((.60, 1.06, 1.42, 1.80), holz="Weisswand", rueck="Weisswand", felder=4); z = random.Random(4)
    for y in reihe(8):
        for h in (.20, .44): kasten("Lade", (.424, y, h), (.014, .325, .21), "Weisswand", .006); drehteil("Knopf", [(0, .018), (.011, .014), (.007, 0)], (.431, y, h), (1, 0, 0), "Messing", 12); kasten("Schild", (.4315, y, h + .06), (.002, .09, .026), "Papier", 0)
    kasten("Ladenrumpf", (.20, 0, .34), (.40, B - .02, .50), "Weisswand", 0)
    for h, art in ((.60, 0), (1.42, 1), (1.80, 2)):
        for x in (.30, .16):
            y = -B / 2 + .10
            while y < B / 2 - .10:
                if min(abs(y - (-B / 2 + .02 + (B - .04) * i / 4)) for i in range(5)) < .055: y += .03; continue
                w = z.uniform(.05, .085); g = z.uniform(.10, .19)
                if (art + int(y * 3)) % 3 == 0: drehteil("Flasche", [(0, 0), (w * .45, 0), (w * .45, g * .66), (w * .20, g * .80), (w * .20, g * .90)], (x, y, h), OBEN, z.choice(("Bernstein", "Bernstein", "Flaschengruen")), 12); drehteil("Kappe", [(w * .23, g * .88), (w * .23, g), (0, g)], (x, y, h), OBEN, "Dunkel", 10); drehteil("Etikett", [(w * .455, g * .15), (w * .455, g * .52)], (x, y, h), OBEN, "Papier", 12)
                else: kasten("Packung", (x, y, h + g / 2), (.05, w * .92, g), z.choice(("Weisswand", "Papier", "Gruen", "Rot", "Wandblau", "Weisswand")), .002); kasten("Aufdruck", (x + .0255, y, h + g * .62), (.001, w * .6, g * .25), z.choice(("Rot", "Gruen", "Weisswand", "Dunkel")), 0)
                y += w + .012


def tiegelregal():
    gestell((.60, .98, 1.40, 1.80), felder=3, breit=4.80); z = random.Random(6)
    kasten("Rumpf", (.20, 0, .34), (.40, 4.76, .50), "Holz", 0)
    for y in reihe(8, 4.9): kasten("Tuer", (.412, y, .34), (.020, .54, .46), "Holz", .010); drehteil("Knopf", [(0, .020), (.012, .015), (.007, 0)], (.422, y + .20, .40), (1, 0, 0), "Messing", 12)
    kasten("Spiegel", (.030, 0, 1.19), (.008, 4.60, .38), "Spiegel", 0)
    for h in (.98, 1.40, 1.80):
        for i, y in enumerate(reihe(34, 4.75)):
            if min(abs(y + 2.38 - 4.76 * k / 3) for k in range(4)) < .06: continue
            g, r = z.uniform(.08, .20), z.uniform(.020, .034); s = z.choice(("Bernstein", "Glas", "Porzellan", "Flaschengruen", "Messing")); p = (.20 + z.uniform(-.03, .08), y, h); drehteil("Tiegel", [(0, 0), (r, 0), (r, g * .7), (r * .5, g * .82), (r * .5, g), (0, g)], p, OBEN, s, 12); drehteil("Etikett", [(r * 1.02, g * .2), (r * 1.02, g * .5)], p, OBEN, "Papier", 12)
    for i, y in enumerate(reihe(9, 4.7)):
        for k in range(4): drehteil("Handtuch", [(0, -.10), (.034, -.10), (.036, -.09), (.036, .09), (.034, .10), (0, .10)], (.20 + (k // 2) * 0 , y - .038 + (k % 2) * .076, .637 + (k // 2) * .068), (1, 0, 0), "Weisswand", 14)


def lagerregal():
    gestell((.12, .56, .98, 1.40, 1.80), felder=4, breit=4.80); z = random.Random(9)
    for h, hoch in ((.12, .36), (.56, .34), (.98, .34), (1.40, .32), (1.80, .30)):
        y = -2.30
        while y < 2.22:
            w = z.uniform(.18, .40)
            if min(abs(y + w / 2 + 2.38 - 4.76 * k / 4) for k in range(5)) < w / 2 + .03: y += .03; continue
            if z.random() < .8:
                g = z.uniform(.09, .15)
                for k in range(int((hoch - .02) / g)): karton((.20 + z.uniform(-.015, .015), y + w / 2, h + k * g), (.30, w * .94, g - .004), z.choice(("Papier", "Leder", "Dunkel", "Gruen", "Papier")), z.choice(("Papier", "Dunkel", "Papier")))
            y += w + .02


def flaschenregal():
    gestell((.60, 1.02, 1.42, 1.82), felder=3, breit=4.80, rueck="Holz"); kasten("Rumpf", (.20, 0, .34), (.40, 4.76, .50), "Holz", 0); kasten("Spiegel", (.030, 0, 1.42), (.008, 4.70, .78), "Spiegel", 0)
    for y in reihe(8, 4.9): kasten("Tuer", (.412, y, .34), (.020, .54, .46), "Holz", .010); drehteil("Knopf", [(0, .020), (.012, .015), (.007, 0)], (.422, y + .20, .40), (1, 0, 0), "Messing", 12)
    z = random.Random(5)
    for h in (1.02, 1.42, 1.82):
        for y in reihe(38, 4.85):
            if min(abs(y + 2.38 - 4.76 * k / 3) for k in range(4)) < .06: continue
            r = z.uniform(.030, .038); g = z.uniform(.24, .31); p = (.22 + z.uniform(-.03, .06), y, h); drehteil("Flasche", [(0, 0), (r, 0), (r, g * .60), (r * .4, g * .76), (r * .36, g), (0, g)], p, OBEN, z.choice(("Bernstein", "Flaschengruen", "Glas", "Flaschengruen", "Rot")), 12); drehteil("Etikett", [(r * 1.02, g * .16), (r * 1.02, g * .44)], p, OBEN, "Papier", 12)
    # Kaffeemaschine und umgedrehte Glaeser auf der Ablage
    kasten("Maschine", (.22, -1.45, .82), (.34, .62, .36), "Chrom", .03); kasten("Blende", (.395, -1.45, .90), (.012, .54, .12), "Dunkel", .006); kasten("Rost", (.40, -1.45, .635), (.10, .54, .025), "Stahl", .004)
    for y in (-1.60, -1.30): rohr("Sieb", [(.36, y, .80), (.50, y, .79)], .012, "Dunkel", weich=False); drehteil("Bruehkopf", [(0, 0), (.034, 0), (.034, .045), (0, .045)], (.385, y, .795), OBEN, "Chrom", 18)
    for i in range(16): drehteil("Becher", [(0, .075), (.022, .075), (.034, 0), (.031, 0)], (.18 + .085 * (i % 2), .35 + (i // 2) * .088, .60), OBEN, "Glas" if i % 4 else "Porzellan", 14)


def kuchentheke():
    """Glasvitrine, obendrauf stehen die Tagesangebote (1,20 m hoch)"""
    kasten("Rumpf", (.32, 0, .28), (.60, B, .56), "Holz", .010); kasten("Sockel", (.31, 0, .04), (.56, B - .04, .08), "Dunkel", 0)
    for y in reihe(4): kasten("Feld", (.624, y, .31), (.016, .58, .36), "Holz", .012)
    kasten("Rueckwand", (.030, 0, .88), (.04, B, .64), "Holz", .006); kasten("Boden", (.32, 0, .565), (.62, B, .03), "Marmor", .006); kasten("Zwischenboden", (.26, 0, .86), (.40, B - .10, .010), "Glas", 0); kasten("Glas", (.625, 0, .87), (.008, B - .06, .58), "Glas", 0)
    for y in (-B / 2 + .02, 0, B / 2 - .02): kasten("Holm", (.625, y, .87), (.030, .030, .60), "Messing", .006)
    for q in (-1, 1): kasten("Glas", (.33, q * (B / 2 - .012), .87), (.56, .008, .58), "Glas", 0)
    kasten("Platte", (.325, 0, 1.18), (.67, B + .02, .055), "Marmor", .012); kasten("Leuchtband", (.58, 0, 1.146), (.014, B - .10, .008), "Lampe", 0)
    for i, y in enumerate(reihe(8)): stelle((torte, gebaeck, gebaeck)[i % 3], (.36, y, .58), 0, .95)
    for i, y in enumerate(reihe(9)): stelle((gebaeck, fisch, tasse)[i % 3], (.28, y, .866), 0, .85)


def blumenstand():
    """Drei Stufen: vorn niedriges Gruen, in der Mitte die Ware auf 62 cm, hinten hohe Eimer"""
    for x0, x1, h in ((0, .18, .95), (.18, .52, .62), (.52, .74, .30)): kasten("Stufe", ((x0 + x1) / 2, 0, h - .02), (x1 - x0, B, .04), "Holz", .006); kasten("Blende", (x1 - .012, 0, h / 2), (.024, B - .02, h), "Holz", .004)
    for q in (-1, 1):
        for x0, x1, h in ((0, .18, .95), (.18, .52, .62), (.52, .74, .30)): kasten("Seite", ((x0 + x1) / 2, q * (B / 2 - .012), h / 2), (x1 - x0, .024, h), "Holz", .004)
    for i, y in enumerate(reihe(8)): stelle(lambda i=i: strauss("", ("bunt", "Rosa", "Porzellan", "Violett")[i % 4], 9, i), (.10, y, .95), 0, .95)
    z = random.Random(12)
    for i, y in enumerate((-1.38, -.60, -.33, .33, .60, 1.38)): 
        drehteil("Topf", [(0, 0), (.055, 0), (.075, .10), (.080, .115), (.074, .115), (.068, .10)], (.33, y, .62), OBEN, "Teig", 20); blaetter("Laubwerk", [((.33, y, .71), (math.cos(w), math.sin(w), z.uniform(.4, 2.2)), z.uniform(.14, .24), .045) for w in (k * 2.4 for k in range(16))], "Blatt")
    for i, y in enumerate(reihe(11)):
        drehteil("Topf", [(0, 0), (.045, 0), (.058, .075), (.063, .085), (.055, .085)], (.62, y, .30), OBEN, "Teig", 18); blaetter("Laubwerk", [((.62, y, .37), (math.cos(w), math.sin(w), z.uniform(.3, 1.5)), z.uniform(.06, .10), .035) for w in (k * 2.4 for k in range(12))], "Blatt")
        for k in range(5): w = k * 2.4; kissen("Bluete", (.62 + .035 * math.cos(w), y + .035 * math.sin(w), .445 + .01 * (k % 2)), (.026, .026, .018), ("Rosa", "Bernstein", "Violett", "Porzellan")[i % 4], eck=2, dicke=2, n=8, m=5)


def friseurplatz():
    kasten("Ablage", (.17, 0, .855), (.34, B - .10, .05), "Marmor", .010); kasten("Unterbau", (.15, 0, .70), (.28, B - .30, .26), "Holz", .010)
    for y in reihe(4): kasten("Lade", (.294, y * .92, .70), (.014, .56, .20), "Holz", .010); drehteil("Knopf", [(0, .020), (.012, .015), (.007, 0)], (.301, y * .92, .70), (1, 0, 0), "Messing", 12)
    kasten("Spiegelrahmen", (.018, 0, 1.52), (.036, 1.30, 1.06), "Holz", .012); kasten("Spiegel", (.039, 0, 1.52), (.006, 1.16, .92), "Spiegel", 0)
    for q in (-1, 1):
        for i in range(5): drehteil("Birne", [(0, .055), (.022, .042), (.026, .022), (.014, 0)], (.045, q * .70, 1.12 + i * .20), (1, 0, 0), "Gluehbirne", 12)
        kasten("Lampenleiste", (.022, q * .70, 1.52), (.044, .08, 1.02), "Messing", .010)
    z = random.Random(3)
    for i, y in enumerate((-1.30, -1.18, -1.06, -.92, .86, 1.00, 1.12, 1.24, 1.34)): g, r = z.uniform(.10, .22), z.uniform(.022, .034); drehteil("Tiegel", [(0, 0), (r, 0), (r, g * .7), (r * .5, g * .82), (r * .5, g), (0, g)], (.13, y, .88), OBEN, z.choice(("Bernstein", "Flaschengruen", "Porzellan", "Glas")), 14)
    # Rasierzeug: Schale mit Pinsel, Messer auf dem Tuch
    drehteil("Schale", [(0, .004), (.036, .004), (.052, .046), (.049, .046), (.034, .010), (0, .009)], (.24, -.36, .88), OBEN, "Porzellan", 22); drehteil("Pinsel", [(0, 0), (.014, 0), (.010, .030), (.013, .050), (.020, .090), (0, .10)], (.24, -.24, .88), OBEN, "Holz", 14); kasten("Tuch", (.23, .16, .885), (.16, .30, .010), "Weisswand", .004); kasten("Klinge", (.23, .10, .894), (.018, .11, .004), "Chrom", .001); kasten("Heft", (.23, .22, .895), (.014, .12, .010), "Dunkel", .004); kasten("Kamm", (.27, .16, .893), (.022, .15, .004), "Dunkel", .001)


# ---------------------------------------------------------------- Moebel
def teppich(): kasten("Teppich", (0, 0, .010), (2.5, 3.3, .014), "Teppich", .004); kasten("Borte", (0, 0, .0125), (2.2, 3.0, .014), "Samt", 0); kasten("Feld", (0, 0, .0135), (2.08, 2.88, .014), "Teppich", 0)


def theke():
    """4,90 m breit, 65 cm tief, 1,04 m hoch, Mitte im Ursprung, Kunde steht bei +X. Bei +Y die Halbtuer zur Rueckwand"""
    b = 4.90; kasten("Rumpf", (0, 0, .49), (.57, b - .04, .98), "Holz", .010); kasten("Sockel", (-.01, 0, .05), (.54, b - .06, .10), "Dunkel", 0); kasten("Platte", (0, 0, 1.012), (.65, b, .055), "Marmor", .014); kasten("Kehle", (.29, 0, .965), (.03, b - .02, .035), "Messing", .008)
    for i in range(7): y = (i - 3) * .685; kasten("Feld", (.290, y, .54), (.020, .56, .66), "Holz", .014); kasten("Spiegelfeld", (.300, y, .54), (.012, .42, .52), "Holz", .012)
    rohr("Lauf", [(.36, -b / 2 + .10, .16), (.36, b / 2 - .10, .16)], .016, "Messing", weich=False)
    for i in range(5): rohr("Stuetze", [(.28, (i - 2) * 1.10, .16), (.36, (i - 2) * 1.10, .16)], .010, "Messing", weich=False)
    # Kasse mit Schirm zum Inhaber, Kartengeraet, Klingel, Tueten
    y = -.95; kasten("Geldlade", (-.06, y, 1.085), (.40, .40, .09), "Dunkel", .010); kasten("Ladenfront", (-.264, y, 1.085), (.008, .36, .06), "Stahl", .003); kasten("Fuss", (-.02, y, 1.145), (.14, .16, .03), "Dunkel", .008); kasten("Hals", (.0, y, 1.21), (.03, .05, .13), "Stahl", .006); kasten("Geraet", (-.01, y, 1.335), (.024, .36, .24), "Dunkel", .008, (0, .30, 0)); kasten("Anzeige", (-.024, y, 1.333), (.004, .33, .21), "Schirm", 0, (0, .30, 0)); kasten("Kundenanzeige", (.055, y, 1.24), (.022, .16, .06), "Dunkel", .006); kasten("Zahlen", (.067, y, 1.24), (.002, .13, .036), "Schirm", 0)
    kasten("Bondrucker", (-.06, y - .34, 1.095), (.17, .13, .11), "Dunkel", .010); kasten("Bon", (-.05, y - .34, 1.175), (.004, .075, .06), "Papier", 0, (0, .2, 0))
    kasten("Kartenleser", (.16, y + .36, 1.065), (.17, .080, .030), "Dunkel", .010, (0, .18, 0)); kasten("Leseranzeige", (.115, y + .36, 1.090), (.045, .058, .003), "Schirm", 0, (0, .18, 0))
    for i in range(12): kasten("Taste", (.160 + (i // 3) * .019, y + .342 + (i % 3) * .018, 1.082 - (i // 3) * .0035), (.013, .013, .005), "Alu", .001, (0, .18, 0))
    drehteil("Klingel", [(0, .052), (.006, .050), (.007, .044), (.030, .036), (.040, .018), (.041, .010), (.046, .006), (.046, 0), (0, 0)], (.17, .42, 1.04), OBEN, "Messing", 26)
    for i in range(3): kasten("Tuete", (-.12 + i * .012, 1.10 + i * .02, 1.17), (.010, .24, .26), "Papier", .002, (0, -.05 * i, 0))
    drehteil("Vase", [(0, .002), (.040, .002), (.050, .060), (.032, .130), (.036, .150), (.030, .150)], (.10, 1.85, 1.04), OBEN, "Porzellan", 22)
    for i in range(5): w = i * 1.3; k = Vector((.10 + .06 * math.cos(w), 1.85 + .06 * math.sin(w), 1.33 + .03 * (i % 2))); rohr("Stiel", [(.10, 1.85, 1.10), k], .0022, "Blatt", fein=1); rose(k, .026, ("Rosa", "Porzellan")[i % 2])
    # Halbtuer und Klappe
    kasten("Halbtuer", (-1.115, 2.41, .53), (1.56, .045, .84), "Holz", .008)
    for x in (-.74, -1.49): kasten("Feld", (x, 2.436, .53), (.58, .014, .62), "Holz", .012); kasten("Feld", (x, 2.384, .53), (.58, .014, .62), "Holz", .012)
    kasten("Handlauf", (-1.115, 2.41, .975), (1.58, .09, .05), "Marmor", .010); rohr("Riegel", [(-.40, 2.445, .84), (-.52, 2.445, .84)], .009, "Messing", weich=False)


def standspiegel():
    kasten("Rahmen", (.10, 0, 1.00), (.05, .76, 1.86), "Holz", .018, (0, -.05, 0)); kasten("Spiegel", (.129, 0, 1.00), (.006, .62, 1.70), "Spiegel", 0, (0, -.05, 0)); kasten("Fuss", (.20, 0, .03), (.38, .80, .06), "Holz", .014); kasten("Krone", (.056, 0, 1.955), (.06, .50, .09), "Holz", .020)


def sitzbank():
    """Gepolsterte Bank an der Wand, 1,70 m"""
    kasten("Gestell", (.31, 0, .20), (.56, 1.66, .10), "Holz", .010)
    for x in (.08, .54):
        for y in (-.78, .78): drehteil("Bein", [(0, 0), (.020, 0), (.028, .15), (0, .15)], (x, y, 0), OBEN, "Messing", 14)
    for i in range(3): kissen("Polster", (.32, (i - 1) * .555, .345), (.60, .555, .23), "Samt", eck=7, dicke=5, n=28, m=12); kissen("Rueckenpolster", (.080, (i - 1) * .555, .62), (.16, .555, .46), "Samt", eck=7, dicke=4, n=28, m=12)
    for x in (.24, .42):
        for i in range(3):
            for q in (-.14, .14): drehteil("Heftknopf", [(0, .006), (.009, .003), (.010, 0)], (x, (i - 1) * .555 + q, .458), OBEN, "Samt", 8)


def kleiderstaender():
    """Rollstange laengs der Wand, voll mit Sakkos auf Buegeln"""
    for q in (-1, 1): rohr("Holm", [(.33, q * .84, .10), (.33, q * .84, 1.44)], .014, "Messing", weich=False); rohr("Fuss", [(.06, q * .84, .10), (.60, q * .84, .10)], .014, "Messing", weich=False); [drehteil("Rolle", [(0, -.014), (.034, -.014), (.038, 0), (.034, .014), (0, .014)], (x, q * .84, .038), (0, 1, 0), "Dunkel", 16) for x in (.09, .57)]
    rohr("Stange", [(.33, -.86, 1.44), (.33, .86, 1.44)], .014, "Messing", weich=False); z = random.Random(4)
    # Von der Seite sieht man nur schmale Ruecken, deshalb einfache Koerper
    for i in range(15):
        y = -.72 + i * .103; s = ("Stoff", "Wandblau", "Leder", "Stoff", "Filz", "Innen")[i % 6]; s = "Filz" if s == "Innen" else s; r = []
        for h, b, t in ((-.88, .23, .030), (-.6, .225, .036), (-.36, .235, .040), (-.22, .225, .036), (-.16, .17, .026), (-.125, .06, .020)): r.append([(.33 + b * math.copysign(abs(math.cos(w)) ** .8, math.cos(w)), y + t * math.sin(w) + .004 * math.sin(5 * w + i), 1.43 + h) for w in (math.tau * k / 16 for k in range(16))])
        lofte("Jacke", r, s); rohr("Aermel", [(.33 + .215, y, 1.23), (.33 + .255, y + .01, 1.02), (.33 + .245, y + .012, .74)], .040, s, fein=2); rohr("Haken", [(.33, y, 1.31), (.33, y, 1.40), (.345, y, 1.455), (.325, y, 1.462)], .003, "Chrom", fein=1)


def huttisch():
    kasten("Platte", (.40, 0, .76), (.78, 1.68, .05), "Holz", .016); kasten("Laeufer", (.40, 0, .787), (.40, 1.70, .006), "Samt", 0); kasten("Zarge", (.40, 0, .70), (.66, 1.56, .09), "Holz", .008)
    for x in (.12, .68):
        for y in (-.74, .74): rohr("Bein", [(x, y, .68), (x, y, .35), (x, y, 0)], .028, "Holz", weich=False); drehteil("Knauf", [(.028, .10), (.040, .12), (.040, .15), (.028, .17)], (x, y, 0), OBEN, "Messing", 16)
    for i, (x, y, h, f) in enumerate(((.42, -.58, .22, "Fedora"), (.28, -.20, .32, "Zylinder"), (.50, .16, .18, "Melone"), (.34, .56, .27, "Fedora"))): hutwandstaender((x, y, .79), h); stelle(lambda f=f: Q.hut(f), (x, y, .79 + h - .003), .5 * (-1) ** i)


def friseurstuhl():
    """Alter Barbierstuhl: Fuss mit Pumpe, Fussstuetze vorn (+X), Mitte im Ursprung"""
    drehteil("Fuss", [(0, 0), (.27, 0), (.28, .015), (.26, .035), (.12, .060), (.070, .090), (.060, .34), (.10, .37), (0, .37)], (0, 0, 0), OBEN, "Chrom", 40); kasten("Traeger", (0, 0, .39), (.44, .42, .05), "Chrom", .014); kissen("Sitz", (.01, 0, .485), (.52, .50, .16), "Leder", eck=6, dicke=4)
    kissen("Lehne", (-.285, 0, .82), (.13, .48, .60), "Leder", (0, -.16, 0), eck=6, dicke=6); kissen("Kopfstuetze", (-.360, 0, 1.19), (.11, .28, .16), "Leder", (0, -.16, 0), eck=4, dicke=3); rohr("Halter", [(-.335, 0, 1.0), (-.365, 0, 1.18)], .014, "Chrom", weich=False)
    for q in (-1, 1): rohr("Armstuetze", [(-.24, q * .285, .48), (-.22, q * .29, .66), (.16, q * .29, .69), (.24, q * .285, .62), (.22, q * .27, .46)], .016, "Chrom"); kissen("Armpolster", (-.02, q * .29, .705), (.34, .075, .050), "Leder", eck=6)
    for q in (-1, 1): rohr("Strebe", [(.22, q * .15, .40), (.40, q * .15, .26), (.46, q * .15, .13)], .012, "Chrom")
    kasten("Fussbrett", (.48, 0, .12), (.20, .38, .022), "Chrom", .008, (0, -.35, 0)); rohr("Hebel", [(.0, .10, .22), (.02, .30, .20), (.03, .40, .26)], .010, "Chrom"); drehteil("Kugel", [(0, -.018), (.018, 0), (0, .018)], (.03, .405, .268), OBEN, "Dunkel", 12)


def waffenvitrine():
    b = 2.40; kasten("Rumpf", (.31, 0, .34), (.58, b, .68), "Holz", .010); kasten("Sockel", (.30, 0, .04), (.54, b - .04, .08), "Dunkel", 0); kasten("Filz", (.31, 0, .69), (.56, b - .04, .014), "Samt", 0)
    for i in range(4): kasten("Feld", (.606, (i - 1.5) * .585, .36), (.016, .50, .46), "Holz", .012)
    for x in (.02, .60):
        for y in (-b / 2 + .012, b / 2 - .012): kasten("Holm", (x, y, .84), (.024, .024, .32), "Messing", .004)
    for x, y, m in ((.605, 0, (.006, b - .03, .28)), (.31, b / 2 - .008, (.57, .006, .28)), (.31, -b / 2 + .008, (.57, .006, .28)), (.31, 0, (.60, b - .01, .008))): kasten("Glas", (x, y, .99 if m[2] < .02 else .84), m, "Glas", 0)
    for y in (-b / 2 + .012, b / 2 - .012): kasten("Rahmen", (.31, y, .995), (.60, .024, .018), "Messing", .004)
    for x in (.02, .60): kasten("Rahmen", (x, 0, .995), (.024, b, .018), "Messing", .004)
    for i, f in enumerate(("Revolver", "Pistole", "Revolver", "Pistole", "Fluester")):  # liegend, der Lauf zeigt zur Seite
        vorher = set(bpy.data.objects); Q.waffe(f); M = Matrix.Translation((.34, -.96 + i * .46, .712)) @ Matrix.Rotation(math.pi / 2 + .25, 4, "Z") @ Matrix.Rotation(math.pi / 2, 4, "X")
        for o in set(bpy.data.objects) - vorher: o.matrix_world = M @ o.matrix_world
        kasten("Schild", (.52, -.92 + i * .46, .706), (.040, .085, .003), "Papier", 0)


def esstisch():
    drehteil("Platte", [(0, .755), (.352, .755), (.360, .748), (.360, .735), (.350, .728), (0, .728)], (0, 0, 0), OBEN, "Marmor", 44); drehteil("Reif", [(.360, .730), (.364, .734), (.364, .750), (.360, .753)], (0, 0, 0), OBEN, "Messing", 44); drehteil("Saeule", [(.10, .728), (.035, .70), (.030, .12), (.06, .06), (.24, .025), (.25, 0), (0, 0)], (0, 0, 0), OBEN, "Geruest", 32)
    drehteil("Teelicht", [(0, .004), (.026, .004), (.032, .055), (.029, .055), (.024, .008)], (-.02, .10, .755), OBEN, "Lampenschirm", 18); kasten("Karte", (-.10, -.10, .835), (.012, .11, .16), "Leder", .002, (0, -.12, 0)); drehteil("Streuer", [(0, 0), (.016, 0), (.018, .05), (.012, .064), (0, .068)], (.05, .15, .755), OBEN, "Chrom", 14)
    kasten("Serviette", (.16, -.03, .758), (.13, .13, .005), "Weisswand", 0, (0, 0, .3)); stelle(tasse, (.17, -.02, .760), .8)


FEST = {"Schmucktheke": schmucktheke, "Schale": schale, "Front": front, "Tuer": tuer, "Theke": theke, "Teppich": teppich, "Schuhregal": schuhregal, "Kleiderwand": kleiderwand, "Hutwand": hutwand, "Waffenwand": waffenwand, "Munitionsregal": munitionsregal, "Apothekenregal": apothekenregal, "Tiegelregal": tiegelregal, "Lagerregal": lagerregal, "Flaschenregal": flaschenregal, "Kuchentheke": kuchentheke,
        "Blumenstand": blumenstand, "Friseurplatz": friseurplatz, "Friseurstuhl": friseurstuhl, "Standspiegel": standspiegel, "Sitzbank": sitzbank, "Kleiderstaender": kleiderstaender, "Huttisch": huttisch, "Waffenvitrine": waffenvitrine, "Esstisch": esstisch, "Esstuhl": Q.stuhl}
WAREN = {"Schuhe": schuhe, "Stiefel": lambda: schuhe(True), "Sakko": sakko, "Mantel": lambda: sakko("Mantel"), "Smoking": lambda: sakko("Smoking"), "Weste": lambda: sakko("Weste"), "Munition": munition, "Tasse": tasse, "Suppe": suppe, "Wurst": wurst, "Fisch": fisch, "Torte": torte, "Gebaeck": gebaeck, "Gericht": gericht, "Wein": wein, "Bonbons": bonbons, "Verband": verband,
         "Veilchen": veilchen, "Rosen": lambda: strauss("Rosen"), "Orchidee": orchidee,
         "Popcorn": popcorn, "Flasche": flasche, "Glas": glas, "Tuete": tuete, "Zuckerwatte": zuckerwatte, "Uhr": uhr, "Ring": ring, "Nadel": nadel}
TEILE = {**FEST, **WAREN}

if __name__ == "__main__":
    bpy.ops.wm.read_factory_settings(use_empty=True); ordner = os.path.abspath(sys.argv[1]); nur = [a for a in sys.argv[2:] if a in TEILE]
    for name in nur or TEILE:
        A.MAT.clear(); TEILE[name](); o = zusammen("SM_Laden_" + name, blech=False); print("##", name, len(o.data.polygons), [round(x, 2) for x in o.dimensions], [m.name for m in o.data.materials], flush=True)
        if "bild" in sys.argv: Q.schnappschuss(o, f"{ordner}/{name}.png")
        ausgeben(o, ordner); bpy.context.scene.unit_settings.scale_length = 1
        for x in list(bpy.data.objects): bpy.data.objects.remove(x)
        for x in list(bpy.data.materials): bpy.data.materials.remove(x)
