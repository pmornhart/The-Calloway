"""Kurzformen fuer die Hausbeschreibungen"""
from orte_teile import *  # noqa: F401,F403
from orte_teile import PI, k, kx, z, kugel, drehen, rohr, platte, lage, teil  # noqa: F401
from orte_bauen import ort  # noqa: F401
from erste import apothekerschrank, balken, falten, loewe, plakat, spiegel, stern, uhr, zahnrad  # noqa: F401
import orte_teile as T


def klang(n): T.Z.G.klang = n


def lampen(stueck, punkte, hoch, farbe="warm", kraft=1., ab=1.1, gross=1.):
    """Lampen an der Decke mit echtem Licht darunter"""
    with teil("innen"):
        for p in punkte: moebel(stueck, *p, z_=hoch, gross=gross)
    for p in punkte: licht(*p, hoch - ab * gross, farbe, kraft)


def tisch(x, y, art="Tisch_Rund", stuhl="Stuhl", n=2, wer="", r=.66, dreh=0):
    """Tisch mit Stuehlen drumherum. wer: je Stuhl g (Gast), f (frei) oder - (leer)"""
    with teil("innen"):
        moebel(art, x, y)
        for i in range(n):
            a = math.radians(dreh + 360 / n * i); q, w = x + math.cos(a) * r, y + math.sin(a) * r; g = math.degrees(a) - 90; moebel(stuhl, q, w, g, fest=False); stoss(q - .18, q + .18, w - .18, w + .18, 0, .9)
            if i < len(wer) and wer[i] in "gf": sitz(q, w, math.degrees(a) + 180, .47, "gast" if wer[i] == "g" else "frei")


def theke(x0, x1, y0, y1, h=1.05, s="Mahagoni", platte_="Marmor_Schwarz", felder=0, vorn="y-", fuss="Messing"):
    """Theke mit Kassetten an der Seite, wo die Kunden stehen (y-, y+, x-, x+)"""
    with teil("innen"):
        k(x0, x1, y0, y1, .06, h, s, .02); k(x0 + .06, x1 - .06, y0 + .06, y1 - .06, 0, .06, "Ebenholz"); k(x0 - .06, x1 + .06, y0 - .06, y1 + .06, h, h + .05, platte_, .012); stoss(x0 - .06, x1 + .06, y0 - .06, y1 + .06, 0, h)
        quer = vorn[0] == "x"; l = (y1 - y0) if quer else (x1 - x0); n = felder or max(1, round(l / .8)); w = {"y-": ((x0 + x1) / 2, y0, 0), "y+": ((x0 + x1) / 2, y1, 180), "x-": (x0, (y0 + y1) / 2, -90), "x+": (x1, (y0 + y1) / 2, 90)}[vorn]
        with lage(w[0], w[1], 0, w[2]):
            for i in range(n): kassette(-l / 2 + l * i / n + .06, -l / 2 + l * (i + 1) / n - .06, .14, h - .08, -.02, s)
            if fuss: rohr([(-l / 2 + .05, -.14, .16), (l / 2 - .05, -.14, .16)], .02, fuss, 7)


def waren(x0, x1, y, z_, n, blick=-90):
    for i in range(n): auslage(x0 + (x1 - x0) * (i + .5) / n, y, z_, blick)


def flasche(x, y, z_, s="Flaschengruen", g=1.): drehen(x, y, z_, [(0, 0), (.036 * g, 0), (.038 * g, .17 * g), (.013, .23 * g), (.012, .31 * g), (0, .315 * g)], s, 8)


def schaukasten(W, x0, x1, tief=.7, hoch=.5, s="Nussholz", v0=.33):
    """Podest im Schaufenster (innen)"""
    with teil("innen"): k(x0, x1, v0, v0 + tief, 0, hoch, s, .015); stoss(min(x0, x1), max(x0, x1), v0, v0 + tief)


def leiste_neon(x0, x1, z_, y, s): neon([(x0, z_), (x1, z_)], s, .02, y)


def auto(x, y, dreh, form="Limousine", z_=0.):
    """Ein Wagen als Ausstellungsstueck"""
    moebel(form, x, y, dreh, z_)
