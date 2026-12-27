"""Kultur, Post, Geld und Gasthaeuser: Kapelle, Theater, Oper, Museum, Galerie, Auktion, Atelier, Druckerei, Verlag, Hotel, Taxi, Post, Zoll, Bank, Boerse, Casino ..."""
from gemeinsam import *  # noqa: F401,F403
from gemeinsam import PI, k, kx, z, kugel, drehen, rohr, platte, lage, teil
from clubs import buehne, dunkel, nische, weich2
import orte_teile as T


def stufen(x0, x1, n, s="Granit", hoch=.0):
    """Flache Schwellen vor der Tuer, alles bleibt eben begehbar"""
    for i in range(n): k(x0 - i * .35, x1 + i * .35, -.4 - i * .4, 0, 0, .03 - i * .008, s)


def portikus(b, h, tief=3.2, n=6, s="Kalkstein", r=.42, stil="korinth", tuer_=2.2):
    """Saeulenvorbau mit Giebel, zwischen den mittleren Saeulen frei"""
    xs = [-b / 2 + .7 + i * (b - 1.4) / (n - 1) for i in range(n)]
    for x in xs: saeule(x, -tief + .55, 0, h, r, s, stil)
    k(-b / 2, b / 2, -tief, 0, h, h + .95, s, .03); zahnschnitt(-b / 2, b / 2, h + .98, s, .14, .2, .2, y=-tief) if "y" in zahnschnitt.__code__.co_varnames else None; k(-b / 2 - .3, b / 2 + .3, -tief - .3, 0, h + .95, h + 1.25, s, .04); g = b * .19; platte([(-b / 2 - .2, h + 1.25), (b / 2 + .2, h + 1.25), (0, h + 1.25 + g)], -tief + .15, 0, s)
    for v in (-1, 1): platte([(0, h + 1.25 + g + .35), (v * (b / 2 + .45), h + 1.25), (v * (b / 2 + .1), h + 1.2), (0, h + 1.2 + g)][::v], -tief - .3, .3, s)
    return h + 1.25 + g


@ort("kapelle", 13, 24, 4, kamera=((-7.6, -14.4, 1.9), (0, 0, 6.6), 20), innen=((-3.8, 1.4, 1.8), (.6, 18, 3.4), 17, (1.2, 6.0, 120)))
def kapelle():
    """Kleine Kapelle aus Feldstein mit Holzschindeln, Rosettenfenster, Dachreiter mit Glocke"""
    b, t, h = 10.4, 20.0, 5.2; W = Wand(-b / 2, b / 2, h, "Schiefermauer", oben=[(b / 2, h), (0, h + 5.6), (-b / 2, h)], dick=.6); tuer(W, 0, 1.8, 3.0, "spitz", stil="bretter", s="Nussholz", griff="Eisen", fluegel=2); W.bau()
    [fenster(W, 0, 5.3, 2.4, 2.4, "rund", "Sandstein", (1, 1), True, bank=None, vorhang=None)] ; W2 = None
    with lage(0, -.09, 6.5): [platte([(.22 * math.cos(a - .5), .22 * math.sin(a - .5)), (1.05 * math.cos(a - .24), 1.05 * math.sin(a - .24)), (1.05 * math.cos(a + .24), 1.05 * math.sin(a + .24)), (.22 * math.cos(a + .5), .22 * math.sin(a + .5))], -.03, .0, ("Buntglas_Rot", "Buntglas_Blau", "Buntglas_Gelb", "Buntglas_Gruen")[i % 4]) for i, a in enumerate([2 * PI * j / 8 for j in range(8)])]; ring_([(1.2 * math.cos(2 * PI * i / 28), 1.2 * math.sin(2 * PI * i / 28)) for i in range(28)], .18, -.12, .0, "Sandstein"); drehen(0, 0, 0, [(0, .05), (.2, .04), (.22, 0)], "Buntglas_Gelb", 14, (0, -1, 0))
    koerper(b, t, h, "Schiefermauer", dach=None, attika=0); dach_sattel(b, t, h, 5.6, "Holzschindel", laengs=True, giebel="Schiefermauer", ueber=.35); [platte([(-.9, 0), (0, 0), (0, 4.4), (-.35, 4.0)], v * (b / 2 - .4) - .35, v * (b / 2 - .4) + .35, "Schiefermauer", "yz") for v in (-1, 1)]
    ring_(umriss(-.95, .95, 0, 3.1, "spitz"), .30, -.22, 0, "Sandstein"); ring_(umriss(-1.3, 1.3, 0, 3.6, "spitz"), .16, -.12, 0, "Sandstein")
    with lage(0, 2.2, h + 4.7): [kx(x, y, 0, .22, .22, 2.4, "Nussholz") for x in (-.8, .8) for y in (-.8, .8)]; kx(0, 0, 0, 1.9, 1.9, .5, "Holzschindel"); drehen(0, 0, 1.0, [(.42, 0), (.34, .2), (.28, .55), (.14, .75), (0, .78)], "Bronze", 18); turmhelm(0, 0, 2.35, 1.35, 3.6, "Holzschindel", 4, "spitz"); k(-.35, .35, -.04, .04, 6.45, 6.55, "Gold"); k(-.05, .05, -.04, .04, 5.9, 6.95, "Gold")
    T.Z.G.hoch = 16.6; laterne(-1.75, 2.5, -.05); laterne(1.75, 2.5, -.05); aussenlicht(0, -2.0, 4.6, "gold", 1.4); aussenlicht(-4, -1.6, 1.2, "gold", .6); aussenlicht(4, -1.6, 1.2, "gold", .6); [moebel("Kegelbaum", x, -.8) for x in (-3.4, 3.4)]; huelle(-b / 2, b / 2, 0, t, 5, ((0, 1.65),))
    raum(-4.6, 4.6, .6, 19.4, 4.6, "Terrazzo", "Putz_Creme", None, (1.1, "Eiche"), W, sims=None)
    with teil("innen"):
        T.flaechen([(-4.6, y, 4.6) for y in (.6, 19.4)] + [(0, y, 9.0) for y in (.6, 19.4)] + [(4.6, y, 4.6) for y in (.6, 19.4)], [(0, 1, 3, 2), (2, 3, 5, 4)], "Bretter_Natur", 0, (0, 0, -1)); [platte([(-4.6, 4.6), (4.6, 4.6), (0, 9.0)], y - .02, y + .02, "Putz_Creme") for y in (.62, 19.38)]
        for y in (3.4, 6.8, 10.2, 13.6, 17.0): k(-4.6, 4.6, y - .12, y + .12, 4.5, 4.75, "Eiche"); [rohr([(v * 4.5, y, 4.7), (0, y, 8.9)], .11, "Eiche", 4) for v in (-1, 1)]; k(-.1, .1, y - .1, y + .1, 4.7, 8.9, "Eiche")
        for v in (-1, 1):
            for i in range(4):
                with lage(v * 4.58, 4.2 + i * 3.6, 0, 90 * -v): p = umriss(-.55, .55, 1.7, 4.2, "spitz"); ring_(p, .12, -.10, 0, "Sandstein"); platte(p, -.03, -.01, "Milchlicht"); [k(-.5, .5, -.04, -.03, 1.8 + j * .42, 2.16 + j * .42, ("Buntglas_Rot", "Buntglas_Blau", "Buntglas_Gelb", "Buntglas_Gruen")[(i + j) % 4]) for j in range(5)]
            for i in range(6): moebel("Kirchenbank", v * 2.5, 5.0 + i * 1.6, 180)
        k(-1.0, 1.0, 1.4, 14.6, 0, .012, "Laeufer_Rot"); k(-3.6, 3.6, 15.6, 19.4, 0, .03, "Marmor_Weiss"); k(-1.4, 1.4, 17.2, 18.1, 0, 1.0, "Kalkstein", .02); k(-1.6, 1.6, 17.1, 18.2, 1.0, 1.1, "Tuch_Creme", .01); stoss(-1.6, 1.6, 17.1, 18.2); [z(x, 17.6, 1.1, 1.5, .035, "Lack_Creme", n=8) or kugel(x, 17.6, 1.56, .04, "Feuer", sz=1.8, n=6, m=4) for x in (-1.2, -.95, .95, 1.2)]; k(-.12, .12, 19.15, 19.36, 2.2, 5.2, "Eiche"); k(-.9, .9, 19.15, 19.36, 4.0, 4.24, "Eiche"); [moebel("Kerzen", x, 16.6) for x in (-2.6, 2.6)]
        for j in range(3): [z(3.4 + i * .16, 15.0 + j * .16, 0 if False else .8 + j * .08, .98 + j * .08, .03, "Lack_Rot", n=8) or kugel(3.4 + i * .16, 15.0 + j * .16, 1.02 + j * .08, .022, "Feuer", sz=1.8, n=5, m=3) for i in range(6)]
        k(3.3, 4.35, 14.9, 15.5, 0, .8, "Eisen", .01); stoss(3.3, 4.35, 14.9, 15.5); kx(-3.9, 2.0, 0, .9, .6, .85, "Eiche", .02); stoss(-4.35, -3.45, 1.7, 2.3)
    [licht(0, y, 4.0, "warm", 1.0) for y in (4, 9, 14)]; licht(0, 17.4, 2.6, "gold", 1.0); theke_platz(-2.8, 2.0, 180, tief=1.4) if False else None; T.Z.G.theke = None; theke_platz(0, 16.3, 90, tief=2.4); sitz(-2.5, 6.5, 90, .45, "gast"); sitz(2.2, 9.7, 90, .45); sitz(3.0, 5.0, 90, .45, "gast"); klang("Kirche")
    tun(3.8, 14.3, 90, "ansehen", "Eine Kerze anzünden", "Für einen Namen, den du nicht laut sagst.")


@ort("theater", 26, 34, 5, kamera=((-13, -20, 1.9), (0, 0, 7.4), 20), innen=[((-7.2, 1.6, 1.9), (2, 9, 2.0), 18, (.8, 4.6, 130)), ((-4.0, 11.6, 2.2), (.8, 26, 3.4), 18, (3.2, 14.0, 90))])
def theater():
    """Altes Volkstheater: weinrote Front, uebergrosse goldene Masken, Loggia mit Vorhaengen, Gaslaternen"""
    b, t, h = 24.0, 32.6, 12.6; W = Wand(-b / 2, b / 2, h, "Putz_Rot", dick=.5); [tuer(W, x, 1.8, 3.2, "bogen", stil="kassette", s="Mahagoni", griff="Gold", fluegel=2, oben=.9) for x in (-3.2, 0, 3.2)]
    [fenster(W, x, 1.0, 1.3, 2.8, "bogen", "Lack_Creme", (2, 4), sturz="keil", bank="Kalkstein") for x in (-10, -7.2, 7.2, 10)]; loggia = [W.loch_(x - 1.15, x + 1.15, 5.7, 9.4, "bogen") for x in (-3.2, 0, 3.2)]; [fenster(W, x, 6.0, 1.3, 2.7, "bogen", "Lack_Creme", (2, 4), sturz="dach", bank="Kalkstein") for x in (-10, -7.2, 7.2, 10)]; W.bau(); koerper(b, t, h, "Putz_Rot", dach=None, attika=0, hinten="Klinker_Rot"); dach_walm(b, t, h, 3.4, "Kupferdach", oben=(b - 8, t - 8))
    k(-4.6, 4.6, 1.1, 1.2, 5.4, 9.8, "Stubenlicht"); [falten(x + v * .85, .5, 5.7, 9.4, .6, "Samt") for x in (-3.2, 0, 3.2) for v in (-1, 1)]; balkon(0, 5.55, 9.6, 1.1, "Kalkstein"); [saeule(x, -.35, 5.75, 9.9, .28, "Kalkstein", "korinth", stossen=False) for x in (-4.8, -1.6, 1.6, 4.8)]
    gesims(-b / 2, b / 2, 4.9, "Kalkstein", "gross", .4); gesims(-b / 2, b / 2, h - .3, "Kalkstein", "gross", .7, gross=1.3); quadern(-b / 2, b / 2, 0, 4.7, "Kalkstein", .7, .45, .06); platte([(-5.6, h), (5.6, h), (5.6, h + .6), (0, h + 3.2), (-5.6, h + .6)], -.4, .5, "Kalkstein"); schrift("STADTTHEATER", 0, -.50, 10.6, .85, "Gold", "Limelight-Regular", .08, 1.05)
    with lage(-1.5, -.75, 14.35, neig=-10): maske(1.35, 1)
    with lage(1.5, -.95, 14.0, neig=12): maske(1.25, -1)
    [laterne_steh(x, -2.6) for x in (-6.0, 6.0)]; [plakat(x, -.12, 1.0, 1.1, 1.8, i + 1) or ring_(umriss(x - .6, x + .6, .95, 2.85), .07, -.16, 0, "Gold") for i, x in enumerate((-5.4, 5.4))]; stufen(-4.4, 4.4, 3); T.Z.G.hoch = 16.6; [aussenlicht(x, -2.4, 5.0, "gold", 1.5) for x in (-6, 6)]; aussenlicht(0, -3.0, 12.6, "gold", 2.0); aussenlicht(0, -1.6, 3.6, "warm", 1.0); huelle(-b / 2, b / 2, 0, t, 5, ((-3.2, 1.65), (0, 1.65), (3.2, 1.65)))
    raum(-9.0, 9.0, .5, 9.6, 4.8, "Marmor_Creme", "Tapete_Rose", "Lack_Creme", (1.2, "Marmor_Rot"), W, [("h", -6.4, -4.6, 2.8), ("h", 4.6, 6.4, 2.8)], sims="Gold"); raum(-9.0, 9.0, 9.9, 25.4, 8.4, "Laeufer_Rot", "Tuch_Rot", "Lack_Creme", (1.3, "Mahagoni"), None, [("v", -6.4, -4.6, 2.8), ("v", 4.6, 6.4, 2.8)], sims="Gold", waende="lrv")
    with teil("innen"):
        [innentuer(v * 5.5 - .9, v * 5.5 + .9, 9.6, 9.9, 2.8, "Mahagoni", fluegel=2, blatt_hoch=2.158, griff="Gold") for v in (-1, 1)]; k(-9, 9, 25.3, 31.6, 0, 1.0, "Dielen_Dunkel", .01); stoss(-9, 9, 25.3, 31.6); k(-9, 9, 31.4, 31.6, 1, 8.4, "Tuch_Schwarz"); [k(v * 6.0, v * 9.0, 25.3, 25.7, 0, 8.4, "Tuch_Rot") for v in (-1, 1)]; ring_(umriss(-6.0, 6.0, 1.0, 7.4, "korb"), .45, 25.1, 25.5, "Gold"); platte([(-9, 7.3), (9, 7.3), (9, 8.4), (-9, 8.4)], 25.3, 25.6, "Tuch_Rot"); [falten(v * (5.4 - i * .7), 25.9, 1.0, 7.4, .75, "Samt") for v in (-1, 1) for i in range(3)]; falten(0, 25.8, 6.2, 7.5, 12.0, "Samt")
        for i, (x, y, w, hh, s) in enumerate(((-3.6, 30.6, 3.4, 4.6, "Lack_Petrol"), (3.4, 30.2, 3.8, 3.6, "Lack_Blau"), (0, 31.0, 4.0, 5.4, "Putz_Nacht"))): platte([(x - w / 2, 1), (x + w / 2, 1), (x + w / 2, 1 + hh * .8), (x + w * .2, 1 + hh * .8), (x, 1 + hh), (x - w * .2, 1 + hh * .8), (x - w / 2, 1 + hh * .8)], y, y + .06, s); [k(x - w * .32 + j * w * .3, x - w * .18 + j * w * .3, y - .02, y, 1.6 + q * .9, 2.1 + q * .9, "Stubenlicht") for j in range(3) for q in range(3) if (i + j + q) % 2]
        for r in range(7):
            for v in (-1, 1): [moebel("Kinositz", v * (1.0 + i * .62), 13.4 + r * 1.3, 180, fest=False) for i in range(8)]; stoss(min(v * .7, v * 5.65), max(v * .7, v * 5.65), 13.15 + r * 1.3, 13.75 + r * 1.3, 0, 1.)
        for v in (-1, 1):
            for j in range(3):
                with lage(v * 9.0, 13.6 + j * 3.8, 3.6, 90 * -v): platte([(-1.5, 0), (-1.0, -.9), (0, -1.15), (1.0, -.9), (1.5, 0)], -.2, .0, "Gold", "xy"); platte([(-1.45, 0), (-.97, -.86), (0, -1.1), (.97, -.86), (1.45, 0)], .0, .85, "Lack_Creme", "xy"); rohr([(-1.5, 0, .88), (-1.0, -.9, .88), (0, -1.15, .88), (1.0, -.9, .88), (1.5, 0, .88)], .05, "Gold", 6); k(-1.2, 1.2, -.03, 0, .8, 3.0, "Samt"); falten(-1.1, -.12, .85, 3.0, .5, "Samt"); falten(1.1, -.12, .85, 3.0, .5, "Samt"); kugel(0, -1.18, .45, .09, "Gluehbirne", n=8, m=5)
        moebel("Kronleuchter", 0, 17, z_=8.4, gross=2.4); [moebel("Kronleuchter", x, 5, z_=4.8, gross=1.3) for x in (-4.4, 4.4)]; [saeule(x, 5.0, 0, 4.8, .26, "Marmor_Rot", "korinth") for x in (-6.6, 6.6)]; moebel("Garderobe", 7.8, 2.0); [moebel("Garderobe", -8.2, 2.0 + i * .8) for i in range(3)]; [moebel("Sofa", x, 3.2, -90 if x > 0 else 90) for x in (8.4,)]
    theke(-2.2, 2.2, 7.8, 8.4, 1.05, "Mahagoni", "Marmor_Weiss", 6); theke_platz(0, 7.1, tief=1.9); licht(-4.4, 5, 3.3, "gold", 1.6); licht(4.4, 5, 3.3, "gold", 1.6); licht(0, 8.6, 2.7, "warm", .6); licht(0, 17, 5.6, "gold", 2.6, 13); licht(0, 28, 5.6, "warm", 2.4, 11); licht(-7.4, 17, 3, "gold", .8); licht(7.4, 17, 3, "gold", .8)
    for x, r in ((-1.62, 1), (2.24, 2), (-2.86, 3), (3.48, 1)): sitz(x, 13.35 + r * 1.3, 90, .5, "gast", "schaut")
    sitz(-1.0, 13.35 + 4 * 1.3, 90, .5); sitz(-1.62, 13.35 + 4 * 1.3, 90, .5) # hier redet Lucian mit Rocco, Szene "reihe"
    mensch(-3.4, 4.0, 30, "gast", "redet"); mensch(-2.6, 4.4, 210, "gast", "redet"); klang("Theater"); tun(1.62, 13.35 + 4 * 1.3, 90, "sitzen", "Der Probe zusehen", "Der König vergisst seinen Text. Der Narr nicht.", True, .5)


def maske(g, v):
    """Theatermaske: v=1 lacht, v=-1 weint"""
    p = weich2([(0, -1.0), (.55, -.7), (.80, 0), (.78, .7), (.4, .85), (0, .80), (-.4, .85), (-.78, .7), (-.80, 0), (-.55, -.7)]); p = [(a * g, c * g) for a, c in p]; platte(p, -.05 * g, .12 * g, "Gold"); platte([(a * .86, c * .86) for a, c in p], -.16 * g, -.05 * g, "Gold"); drehen(0, -.16 * g, -.02 * g, [(0, .22 * g), (.07 * g, .16 * g), (.10 * g, 0)], "Gold", 10, (0, -1, 0))
    for q in (-1, 1): platte([((q * .36 + .20 * math.cos(a)) * g, (.26 + (.10 * math.sin(a) + v * .07 * math.cos(a) * 0 - v * q * 0 + (.05 * v if abs(math.cos(a)) < .3 else 0))) * g) for a in [2 * PI * i / 12 for i in range(12)]], -.18 * g, -.155 * g, "Lack_Schwarz"); rohr([((q * .12) * g, -.18 * g, (.50 + .05 * -v) * g), ((q * .36) * g, -.19 * g, .56 * g), ((q * .58) * g, -.16 * g, (.46 + .05 * v * 0) * g)], .04 * g, "Gold", 6, True)
    m = [(-.42, -.34 + .14 * v), (0, -.44 - .12 * v), (.42, -.34 + .14 * v), (.28, -.42 + .02 * v), (0, -.46 + .12 * (0 if v > 0 else 1) - (.0 if v > 0 else .02)), (-.28, -.42 + .02 * v)]; m = [(-.45, -.34 + .16 * v), (-.2, -.42 - .06 * v), (0, -.44 - .10 * v), (.2, -.42 - .06 * v), (.45, -.34 + .16 * v), (.2, -.36 + .06 * v), (0, -.36 + .02 * v), (-.2, -.36 + .06 * v)]; platte([(a * g, c * g) for a, c in m], -.18 * g, -.155 * g, "Lack_Schwarz")


def laterne_steh(x, y, h=3.4):
    drehen(x, y, 0, [(.22, 0), (.20, .25), (.09, .4), (.06, 1.0), (.05, h - .5), (.12, h - .4), (.05, h - .3), (.06, h)], "Eisen", 12); drehen(x, y, h, [(.10, 0), (.24, .5), (.26, .55)], "Milchlicht", 6); drehen(x, y, h + .55, [(.32, 0), (.12, .2), (.04, .24), (.05, .34), (0, .4)], "Eisen", 6); stoss(x - .2, x + .2, y - .2, y + .2, 0, 3); aussenlicht(x, y, h + .2, "gold", .5)


@ort("oper", 38, 40, 10, kamera=((-19, -32, 2.0), (0, 0, 10.5), 19), innen=[((-11.4, 1.8, 2.0), (3, 12, 3.4), 17, (1.0, 6.0, 130)), ((-5.0, 15.6, 2.4), (1.0, 32, 5), 17, (3.4, 18.4, 90))])
def oper():
    """Opernhaus: weisser Rundbau mit Kupferkuppel, vergoldete Leier, doppelte Saeulen, Freitreppe aus Licht"""
    b, t, h = 35.0, 37.0, 13.0; W = Wand(-b / 2, b / 2, h, "Putz_Weiss", dick=.6); xs = (-9.6, -4.8, 0, 4.8, 9.6); [tuer(W, x, 2.4, 3.8, "bogen", stil="messing", s="Gold", fluegel=2, oben=1.2) for x in (-4.8, 0, 4.8)]
    [schaufenster(W, x - 1.3, x + 1.3, .6, 4.2, "bogen", "Gold", 2, 2.9) for x in (-14.4, -9.6, 9.6, 14.4)]; [fenster(W, x, 6.4, 2.2, 4.6, "bogen", "Gold", (3, 5), licht=True, sturz="keil", bank="Marmor_Weiss", vorhang="Tuch_Rot") for x in (-14.4, -9.6, -4.8, 0, 4.8, 9.6, 14.4)]; W.bau(); koerper(b, t, h, "Putz_Weiss", dach="Kupferdach", attika=0)
    [(saeule(x + q, -.55, 5.4, 11.4, .28, "Marmor_Weiss", "korinth", stossen=False), saeule(x + q, -.55, 0, 5.0, .32, "Marmor_Weiss", "eckig")) for x in (-12, -7.2, -2.4, 2.4, 7.2, 12) for q in (-.42, .42)]; k(-13.2, 13.2, -1.1, 0, 4.9, 5.4, "Marmor_Weiss", .04); gelaender([(-13, -1.0), (13, -1.0)], 5.4, .95, "Gold"); k(-13.4, 13.4, -1.1, 0, 11.4, 12.4, "Marmor_Weiss", .04); gesims(-b / 2, b / 2, h - .4, "Marmor_Weiss", "gross", .9, gross=1.4); zahnschnitt(-b / 2, b / 2, h - .65, "Marmor_Weiss", .16, .22, .2); schrift("STAATSOPER PORT HALDEN", 0, -1.16, 11.9, .72, "Gold", "Cinzel", .06, 1.15, fett=.012)
    drehen(0, 12, h, [(10.4, 0), (10.4, 2.0), (10.8, 2.1), (10.8, 2.5), (10.0, 2.7), (9.2, 5.6), (7.2, 8.0), (4.2, 9.6), (1.6, 10.2), (1.4, 12.2), (1.8, 12.4), (0, 13.6)], ["Putz_Weiss", "Marmor_Weiss", "Marmor_Weiss", "Marmor_Weiss"] + ["Kupferdach"] * 8, 40, glatt=45); [k(-.4, .4, -.02, 0, 0, 0) if False else None for _ in ()]
    for i in range(15):
        a = PI + PI * (i + .5) / 15
        with lage(10.42 * math.cos(a), 12 + 10.42 * math.sin(a), h, math.degrees(a) + 90): platte(umriss(-.55, .55, .35, 1.75, "bogen"), -.04, 0, "Stubenlicht")
    with lage(0, -.9, h + .3):  # Leier
        kx(0, 0, 0, 1.6, .7, .5, "Marmor_Weiss", .03); [rohr([(v * .25, 0, .55), (v * .95, 0, 1.0), (v * .8, 0, 1.9), (v * .55, 0, 2.5), (v * .85, 0, 3.0)], [.12, .14, .11, .09, .06], "Gold", 8, True) for v in (-1, 1)]; rohr([(-.75, 0, 2.45), (.75, 0, 2.45)], .07, "Gold", 7); [rohr([(q, 0, .6), (q, 0, 2.45)], .015, "Gold", 4) for q in (-.24, -.08, .08, .24)]
    T.Z.G.hoch = 27; stufen(-7, 7, 5, "Marmor_Weiss"); [laterne_steh(x, -4.6, 3.8) for x in (-12, -6.4, 6.4, 12)]; [banner(x, 6.2, 10.8, 1.1, "Tuch_Rot", -1.25) for x in ()]; [aussenlicht(x, -2.6, 5.8, "gold", 2.0) for x in (-12, -4, 4, 12)]; [aussenlicht(x, -2.4, 2.6, "gold", 1.0) for x in (-10, 0, 10)]; k(-1.3, 1.3, -7, .5, 0, .035, "Laeufer_Rot"); huelle(-b / 2, b / 2, 0, t, 5, ((-4.8, 2.2), (0, 2.2), (4.8, 2.2)))
    raum(-13.6, 13.6, .6, 13.6, 6.4, "Marmor_Weiss", "Marmor_Creme", "Lack_Creme", (1.4, "Marmor_Gruen"), W, [("h", -8.6, -6.0, 3.4, "bogen"), ("h", 6.0, 8.6, 3.4, "bogen")], sims="Gold"); raum(-11.0, 11.0, 14.0, 30.0, 11.0, "Laeufer_Rot", "Tuch_Rot", "Lack_Creme", (1.4, "Gold"), None, [("v", -8.6, -6.0, 3.4, "bogen"), ("v", 6.0, 8.6, 3.4, "bogen")], sims="Gold", waende="lrv")
    with teil("innen"):
        [saeule(x, y, 0, 6.4, .36, "Marmor_Gruen", "korinth") for x in (-9, -4.4, 4.4, 9) for y in (4.0, 10.6)]; [moebel("Kronleuchter", x, 7, z_=6.4, gross=1.9) for x in (-8, 0, 8)]; [moebel("Palme", x, 1.6) for x in (-12.8, 12.8)]; [moebel("Sofa", x, y, 90 if x < 0 else -90) for x in (-13.0, 13.0) for y in (5.0, 9.0)]; k(-1.6, 1.6, 1.0, 10.0, 0, .012, "Laeufer_Rot"); [moebel("Tisch_Rund", x, 7.2) for x in (-2.6, 2.6)]
        k(-11, 11, 29.9, 36.0, 0, 1.1, "Dielen_Dunkel", .01); stoss(-11, 11, 29.8, 36); k(-11, 11, 35.8, 36, 1.1, 11, "Tuch_Schwarz"); [k(v * 7.6, v * 11, 29.9, 30.3, 0, 11, "Tuch_Rot") for v in (-1, 1)]; ring_(umriss(-7.6, 7.6, 1.1, 9.6, "korb"), .7, 29.6, 30.2, "Gold"); platte([(-11, 9.4), (11, 9.4), (11, 11), (-11, 11)], 29.9, 30.2, "Tuch_Rot"); [falten(v * (7.0 - i * .8), 30.6, 1.1, 9.6, .85, "Samt") for v in (-1, 1) for i in range(3)]; falten(0, 30.4, 8.2, 9.8, 15.0, "Samt")
        drehen(0, 34.6, 1.1, [(0, 0), (3.2, 0), (3.2, .5), (2.6, .5), (2.6, 1.0), (0, 1.0)], "Marmor_Weiss", 30); [saeule(3.0 * math.cos(a), 34.6 + 3.0 * math.sin(a) * .6 - .4, 2.0, 6.4, .2, "Marmor_Weiss", "rippen", stossen=False) for a in [PI * i / 6 for i in range(7)]]; drehen(0, 35.4, 5.0, [(0, 0), (1.3, 0), (1.3, .05)], "Neon_Weiss", 30, (0, -1, 0)); [k(-3.4, 3.4, 27.6, 27.7, 0, .9, "Mahagoni", .01), stoss(-7, 7, 27.5, 29.8, 0, .9), k(-7, 7, 27.5, 27.62, 0, .95, "Mahagoni", .02)]; [moebel("Notenpult", -5.6 + i * 1.6, 28.4, 0, 0, 1, False) for i in range(8)]
        for r in range(8):
            for v in (-1, 1): [moebel("Kinositz", v * (1.1 + i * .62), 17.2 + r * 1.25, 180, fest=False) for i in range(9)]; stoss(min(v * .8, v * 6.4), max(v * .8, v * 6.4), 16.95 + r * 1.25, 17.55 + r * 1.25, 0, 1.)
        for v in (-1, 1):
            for e_ in (3.6, 6.8): k(v * 11, v * 9.7, 15.6, 28.6, e_ - .25, e_, "Gold", .02); k(v * 9.75, v * 9.6, 15.6, 28.6, e_, e_ + .85, "Lack_Creme", .02); k(v * 9.8, v * 9.55, 15.6, 28.6, e_ + .85, e_ + .93, "Gold", .02); [kugel(v * 9.55, 16.4 + i * 1.65, e_ + .45, .08, "Gluehbirne", n=8, m=5) for i in range(8)]; [k(v * 10.95, v * 11, 16.0 + i * 2.1, 17.6 + i * 2.1, e_ + .1, e_ + 2.5, "Samt") for i in range(6)]
        moebel("Kronleuchter", 0, 22, z_=11, gross=3.6)
    theke(-3.4, 3.4, 11.6, 12.2, 1.05, "Marmor_Weiss", "Marmor_Gruen", 1, fuss="Gold"); theke_platz(0, 10.9, tief=1.95); [licht(x, 7, 4.2, "gold", 2.2, 11) for x in (-8, 0, 8)]; licht(0, 22, 6.4, "gold", 3.2, 15); licht(0, 33, 6.4, "weiss", 2.6, 12); licht(-8, 20, 3, "gold", 1.0); licht(8, 20, 3, "gold", 1.0)
    for x, r in ((-1.72, 1), (2.34, 2), (-2.96, 4), (3.58, 3), (4.82, 1)): sitz(x, 17.15 + r * 1.25, 90, .5, "gast", "schaut")
    mensch(-2.6, 6.4, 90, "gast", "redet"); mensch(-2.4, 8.0, 260, "gast", "redet"); mensch(7.3, 12.6, -90, "personal", "steht"); klang("Theater"); tun(1.1, 17.15 + 5 * 1.25, 90, "sitzen", "Der Oper lauschen", "Jemand stirbt sehr laut und sehr lange. Schön.", True, .5)


@ort("museum", 36, 34, 10, kamera=((-18, -29, 2.0), (0, 0, 7.8), 20), innen=((-12.4, 1.8, 2.0), (4, 18, 3.4), 17, (1.4, 6.4, 130)))
def museum():
    """Klassischer Tempel: sechs Saeulen, Bronzetuer, rote Banner; in der Halle haengt ein Walskelett"""
    b, t, h = 33.0, 31.0, 11.4; W = Wand(-b / 2, b / 2, h, "Kalkstein", dick=.6); tuer(W, 0, 3.0, 4.6, stil="bronze", s="Bronze", fluegel=2, oben=.8); [fenster(W, v * x, 1.6, 1.8, 4.6, rahmen="Lack_Schwarz", teile=(3, 5), sturz="dach", bank="Kalkstein", licht=True) for v in (-1, 1) for x in (11.4, 14.4)]; W.bau(); koerper(b, t, h, "Kalkstein", attika=.8); quadern(-b / 2, b / 2, 0, h - 1.2, "Kalkstein", .9, .5, .07)
    T.Z.G.hoch = portikus(18.4, 9.4, 4.2, 6, "Kalkstein", .52); schrift("MUSEUM", 0, -4.26, 9.88, .74, "Bronze", "Cinzel", .06, 1.5, fett=.012); stufen(-8, 8, 6); [banner(x, 3.4, 9.0, 1.7, s, -4.35 if False else -.2) for x, s in ((-6.6, "Tuch_Petrol"), (6.6, "Tuch_Petrol"), (-3.3, "Tuch_Rot"), (3.3, "Tuch_Rot"))]; [loewe(x, -5.2, 1.3, 1.5, 0, "Kalkstein") or kx(x, -5.0, 0, 1.6, 2.4, 1.3, "Granit", .04) or stoss(x - .8, x + .8, -6.2, -3.8, 0, 3) for x in (-10.8, 10.8)]
    [aussenlicht(x, -1.6, .8, "gold", 1.6) for x in (-6.4, -2.4, 2.4, 6.4)]; [aussenlicht(x, -6.4, 3.4, "gold", 1.0) for x in (-10.8, 10.8)]; aussenlicht(0, -6.0, 9.0, "weiss", 2.0); gesims(-b / 2, b / 2, h - .3, "Kalkstein", "gross", .8, gross=1.4); huelle(-b / 2, b / 2, 0, t, 5, ((0, 2.8),))
    raum(-15.4, 15.4, .6, 20.4, 7.6, "Marmor_Creme", "Putz_Petrol", "Lack_Creme", (1.2, "Marmor_Schwarz"), W, [("h", -10, -7, 4.0, "bogen"), ("h", 7, 10, 4.0, "bogen")], sims="Gold"); raum(-15.4, 15.4, 20.8, 29.6, 5.6, "Parkett_Dunkel", "Putz_Rot", "Lack_Creme", (1.0, "Mahagoni"), None, [("v", -10, -7, 4.0, "bogen"), ("v", 7, 10, 4.0, "bogen")], sims="Gold")
    with teil("innen"):
        walskelett(0, 11.4, 5.1); [saeule(x, y, 0, 7.6, .42, "Marmor_Creme", "rippen") for x in (-11.4, 11.4) for y in (4.4, 10.6, 16.8)]
        for x, y, i in ((-7.6, 6.0, 0), (7.6, 6.0, 1), (-7.6, 15.0, 2), (7.6, 15.0, 3)): kx(x, y, 0, 1.0, 1.0, 1.1, "Marmor_Schwarz", .02); stoss(x - .5, x + .5, y - .5, y + .5); [lambda: drehen(x, y, 1.1, [(0, 0), (.16, 0), (.18, .05), (.36, .35), (.34, .55), (.16, .75), (.14, .9), (.22, 1.0)], "Lack_Terra" if False else "Putz_Terra", 22), lambda: kopf(x, y, 1.1, "Marmor_Weiss"), lambda: loewe(x, y - .1, 1.1, .6, 0, "Bronze"), lambda: moebel("Globus", x, y, 0, 1.1, 1.2, False)][i]()
        [moebel("Vitrine_Tief", x, y, d) for x, y, d in ((-14.6, 4.4, 90), (-14.6, 8.0, 90), (-14.6, 14, 90), (14.6, 4.4, -90), (14.6, 8.0, -90), (14.6, 14, -90))]; [moebel("Bank_Holz", x, 10.6, d) for x, d in ((-3.6, 90), (3.6, -90))]; [moebel("Wandbild_Gross", -13.0 + i * 3.7, 29.56, 0, 2.6, 1.3) for i in range(8)]; [moebel("Bank_Holz", x, 25.4) for x in (-6, 6)]; [kopf(x, 25.2, 1.2, "Bronze") or kx(x, 25.2, 0, .6, .6, 1.2, "Marmor_Schwarz", .02) or stoss(x - .3, x + .3, 24.9, 25.5) for x in (-11.6, 0, 11.6)]
    theke(-3.0, 3.0, 17.6, 18.3, 1.05, "Mahagoni", "Marmor_Schwarz", 6); theke_platz(0, 16.9, tief=2.1); [licht(x, y, 5.4, "warm", 2.0, 12) for x in (-7.6, 7.6) for y in (6, 15)]; licht(0, 11, 3.4, "gold", 1.6, 10); [licht(x, 26.6, 4.2, "warm", 1.6, 10) for x in (-9, 0, 9)]
    sitz(-3.4, 10.2, 0, .45); sitz(3.4, 11.0, 180, .45, "gast"); mensch(-6.4, 28.2, 90, "gast", "schaut"); mensch(5.6, 28.0, 90, "gast", "schaut"); mensch(-12.6, 8.0, 180, "gast", "schaut"); mensch(12.0, 19.2, -90, "personal", "steht"); klang("Halle"); tun(0, 5.8, 90, "ansehen", "Unter dem Wal stehen", "Er war älter als die Stadt. Er hat sie nicht kommen sehen.")


def kopf(x, y, z_, s):
    """Bueste auf einem Sockel"""
    drehen(x, y, z_, [(0, 0), (.16, 0), (.16, .05), (.07, .10), (.09, .16)], s, 16); kugel(x, y, z_ + .30, .24, s, sy=.62, sz=.72, n=14, m=8); z(x, y, z_ + .38, z_ + .58, .075, s, n=12); kugel(x, y - .02, z_ + .70, .135, s, sy=1.12, sz=1.3, n=16, m=10); drehen(x, y - .16, z_ + .69, [(.02, 0), (0, .04)], s, 6, (0, -1, -.3)); kugel(x, y + .03, z_ + .77, .145, s, sy=1.1, sz=1.0, n=12, m=8); kugel(x, y - .06, z_ + .60, .08, s, n=8, m=6)


def walskelett(x, y, z_):
    """Zehn Meter Knochen an Seilen, Kopf zur Tuer"""
    s = "Putz_Creme"
    with teil("innen"):
        with lage(x, y, z_):
            r = [(0, -3.0 + i * .33, .1 * math.sin(i * .25)) for i in range(28)]; [z(p[0], p[1], p[2] - .13, p[2] + .13, .13 * (1 - i / 40), s, n=8) for i, p in enumerate(r)]; [k(-.03, .03, p[1] - .08, p[1] + .08, p[2], p[2] + .42 * (1 - i / 34), s) for i, p in enumerate(r)]
            for i in range(13):
                g = 1.25 * math.sin(PI * (i + 2.5) / 17); yy = -2.5 + i * .42
                for v in (-1, 1): rohr([(v * .1, yy, .1), (v * g * .8, yy + .1, -.15), (v * g, yy + .25, -.8), (v * g * .55, yy + .35, -1.45)], [.05, .05, .045, .025], s, 5, True)
            for v in (-1, 1): rohr([(v * .45, -3.0, -.1), (v * .75, -4.0, -.25), (v * .45, -5.4, -.35), (0, -6.0, -.30)], [.16, .14, .10, .06], s, 7, True); rohr([(v * .6, -3.0, -.4), (v * .95, -4.0, -.95), (v * .5, -5.5, -1.0), (0, -6.0, -.9)], [.12, .11, .09, .05], s, 7, True); platte([(v * 1.0, -1.6), (v * 2.4, -.7), (v * 2.5, -.4), (v * 1.0, -1.1)][::v], -.75, -.68, s, "xy"); platte([(0, 5.9), (v * 1.3, 6.7), (v * 1.2, 6.9), (0, 6.3)][::v], -.05, .05, s, "xy")
            kugel(0, -3.2, .05, .5, s, sy=1.3, sz=.7, n=12, m=8); [rohr([(0, q, .2), (0, q, 2.45)], .015, "Eisen", 4) for q in (-4.4, 0, 3.6)]


@ort("galerie", 14, 14, 2, reihe=True, kamera=((-6.4, -11.6, 1.8), (.1, 0, 3.8), 22), innen=((-5.4, 1.1, 1.75), (2.4, 9, 1.8), 17, (1.6, 4.6, 140)))
def galerie():
    """Weisser Betonwuerfel mit schraegem Schnitt und einem einzigen grossen gelben Bilderrahmen, in dem man den Eingang sieht"""
    b, t, h = 13.2, 13.4, 7.6; W = Wand(-b / 2, b / 2, h, "Putz_Weiss", dick=.5, oben=[(b / 2, 8.6), (-b / 2, 6.6)]); tuer(W, 2.3, 1.5, 2.9, stil="glas", s="Lack_Schwarz"); W.loch_(-3.4, 1.2, .12, 3.9, "eckig", True); scheibe(umriss(-3.4, 1.2, .12, 3.9), .12); W.bau(); koerper(b, t, 6.4, "Putz_Weiss", attika=0)
    ring_(umriss(-4.2, 3.9, -.0, 4.9), .42, -.75, .0, "Lack_Gelb"); ring_(umriss(-3.78, 3.48, .0, 4.48), .10, -.55, -.0, "Gold"); neon([(-3.7, 4.42), (3.4, 4.42)], "Neon_Weiss", .02, -.4); schrift("GALERIE NORDLICHT", -1.6, -.06, 5.55, .36, "Lack_Schwarz", "PoiretOne-Regular", .03, 1.15, fett=.012); T.Z.G.hoch = 8.7
    for i, s in enumerate(("Neon_Gruen", "Neon_Tuerkis", "Neon_Lila")): neon([(-6.4, 6.0 - i * .16), (-3.0, 6.35 - i * .1), (.5, 6.25 - i * .14), (3.6, 7.2 - i * .16), (6.4, 7.7 - i * .15)], s, .035, -.06, True)
    aussenlicht(0, -2.0, 6.4, "gruen", .7); aussenlicht(0, -1.4, 3.4, "weiss", 1.2); huelle(-b / 2, b / 2, 0, t, tueren=((2.3, 1.35),))
    raum(-6.1, 6.1, .5, 12.8, 4.4, "Estrich", "Putz_Weiss", "Lack_Weiss", None, W, sims=None, fuss=None)
    with teil("innen"):
        k(-1.0, 1.0, 6.4, 6.7, 0, 3.4, "Putz_Weiss"); stoss(-1.0, 1.0, 6.4, 6.7, 0, 3); [abstrakt(x, y, d, i) for i, (x, y, d) in enumerate(((-6.08, 3.2, 90), (-6.08, 6.6, 90), (-6.08, 10.0, 90), (6.08, 4.2, -90), (6.08, 8.0, -90), (-3.6, 12.78, 0), (0, 12.78, 0), (3.6, 12.78, 0), (0, 6.38, 0)))]
        with lage(-2.6, 4.2, 0): kx(0, 0, 0, 1.1, 1.1, .35, "Putz_Weiss"); rohr([(-.3, 0, .35), (-.5, .1, 1.2), (.2, 0, 1.9), (.5, -.1, 1.3), (-.1, 0, .8), (.3, 0, .35)], [.12, .16, .14, .12, .1, .08], "Lack_Rot", 10, True); stoss(-.55, .55, -.55, .55)
        with lage(3.2, 9.6, 0): kx(0, 0, 0, .8, .8, .9, "Putz_Weiss"); [kugel(0, 0, 1.15 + i * .28, .20 - i * .03, "Gold", n=14, m=8) for i in range(4)]; stoss(-.4, .4, -.4, .4)
        moebel("Bank_Holz", -3.4, 8.6); [k(x - .04, x + .04, 1.5, 12, 4.2, 4.26, "Lack_Schwarz") for x in (-4.4, 0, 4.4)]; [drehen(x, y, 4.0, [(0, .2), (.05, .2), (.07, 0)], "Lack_Schwarz", 8) for x in (-4.4, 4.4) for y in (3, 6, 9)]
    theke(2.4, 4.8, 11.0, 11.5, 1.0, "Putz_Weiss", "Lack_Schwarz", 1, fuss=None); theke_platz(3.6, 10.3 - .05, tief=1.75) if False else theke_platz(2.75, 10.35, tief=1.75); [licht(x, y, 3.7, "weiss", 1.3) for x in (-3.8, 3.4) for y in (3.4, 9)]; mensch(-4.8, 3.2, 180, "gast", "schaut"); mensch(0, 11.2, 90, "gast", "schaut"); mensch(.8, 11.0, 100, "gast", "redet"); sitz(-3.4, 8.4, -90, .45); klang("Laden")
    tun(0, 5.2, 90, "ansehen", "Das große Bild betrachten", "Es heißt „Hafen, nachts“. Du siehst nur eine Rechnung.")


def abstrakt(x, y, dreh, i, b=1.7, h=1.3):
    """Selbst gemalte abstrakte Bilder aus Farbflaechen"""
    r = random.Random(i * 7 + 1); f = ["Lack_Rot", "Lack_Gelb", "Lack_Blau", "Lack_Petrol", "Lack_Schwarz", "Lack_Creme", "Lack_Orange", "Lack_Pflaume", "Lack_Tuerkis"]; r.shuffle(f)
    with lage(x, y, 1.65, dreh):
        k(-b / 2 - .04, b / 2 + .04, -.05, 0, -h / 2 - .04, h / 2 + .04, "Lack_Schwarz"); k(-b / 2, b / 2, -.056, -.05, -h / 2, h / 2, f[0])
        for j in range(5):
            y_ = -.058 - j * .0015
            if (i + j) % 3 == 0: q = r.uniform(.12, .36); kugel(r.uniform(-b * .3, b * .3), y_, r.uniform(-h * .25, h * .25), q, f[j + 1], sy=.004 / q, n=20, m=8)
            elif (i + j) % 3 == 1: a, c = r.uniform(-b * .45, b * .1), r.uniform(-h * .45, h * .1); k(a, min(b / 2, a + r.uniform(.2, .8)), y_ - .001, y_, c, min(h / 2, c + r.uniform(.1, .6)), f[j + 1])
            else: p = [(r.uniform(-b / 2, b / 2), r.uniform(-h / 2, h / 2)) for _ in range(3)]; kr = (p[1][0] - p[0][0]) * (p[2][1] - p[0][1]) - (p[1][1] - p[0][1]) * (p[2][0] - p[0][0]); platte(p if kr > 0 else p[::-1], y_ - .001, y_, f[j + 1])


@ort("auktion", 18, 22, 4, reihe=True, kamera=((-8.6, -15.4, 1.9), (.1, 0, 5.6), 21), innen=((-6.6, 1.4, 1.8), (2, 15, 1.9), 18, (1.6, 5.4, 140)))
def auktion():
    """Strenges Klinkerpalais mit Riesenhammer aus Bronze ueber der Tuer und Fahnen in Creme"""
    b, t, h = 17.2, 21.4, 11.0; W = Wand(-b / 2, b / 2, h, "Klinker_Weiss", dick=.45); tuer(W, 0, 2.0, 3.0, stil="kassette", s="Lack_Schwarz", griff="Gold", fluegel=2, oben=.5); [schaufenster(W, *q, 1.0, 3.4, "eckig", "Lack_Schwarz", 3, 2.5) for q in ((-7.6, -5.0), (-4.4, -1.9), (1.9, 4.4), (5.0, 7.6))]; [fenster_reihe(W, (-6.4, -3.2, 0, 3.2, 6.4), zz, 1.2, hh, sturz="keil", bank="Granit", rahmen="Lack_Schwarz") for zz, hh in ((5.6, 2.2), (8.6, 1.5))]; W.bau(); koerper(b, t, h, "Klinker_Weiss", kante="Granit"); gesims(-b / 2, b / 2, 4.6, "Granit", "gross", .3); gesims(-b / 2, b / 2, h - .2, "Granit", "gross", .4)
    k(-b / 2, b / 2, -.10, 0, 3.75, 4.5, "Lack_Schwarz", .02); schrift("AUKTIONSHAUS WEISS", 0, -.14, 4.12, .50, "Gold", "Cinzel", .04, 1.15, fett=.012)
    with lage(0, -1.0, 6.0, neig=-24): drehen(-1.5, 0, 0, [(0, 0), (.72, 0), (.80, .1), (.80, .5), (.70, .6), (.62, .8), (.62, 2.2), (.70, 2.4), (.80, 2.5), (.80, 2.9), (.72, 3.0), (0, 3.0)], ["Mahagoni"] * 3 + ["Gold"] + ["Mahagoni"] * 3 + ["Gold"] + ["Mahagoni"] * 3, 26, (1, 0, 0)); rohr([(0, 0, -.5), (0, 0, -2.6)], [.16, .13], "Mahagoni", 10); kugel(0, 0, -2.7, .19, "Gold")
    [rohr([(x, 0, 6.6), (x, -1.0, 6.1)], .06, "Eisen", 6) for x in (-.9, .9)]; [banner(x, 5.2, 9.8, 1.0, "Tuch_Creme", -.2) for x in (-4.8, 4.8, -8.0, 8.0)]; [moebel("Kegelbaum", x, -.8) for x in (-1.6, 1.6)]; laterne(-1.35, 3.0) or laterne(1.35, 3.0); aussenlicht(0, -3.0, 5.6, "gold", 1.6); [aussenlicht(x, -1.6, 3.2, "gold", 1.0) for x in (-5, 5)]; huelle(-b / 2, b / 2, 0, t, tueren=((0, 1.85),))
    raum(-8.0, 8.0, .45, 19.6, 4.8, "Laeufer_Blau", "Tapete_Creme", "Lack_Creme", (1.2, "Mahagoni"), W, sims="Gold")
    with teil("innen"):
        for r in range(5):
            for v in (-1, 1): [moebel("Stuhl_Gold", v * (1.3 + i * .72), 6.0 + r * 1.35, 180, fest=False) for i in range(6)]; stoss(min(v * 1.0, v * 5.2), max(v * 1.0, v * 5.2), 5.75 + r * 1.35, 6.3 + r * 1.35, 0, 1)
        k(-1.0, 1.0, 14.9, 15.7, 0, 1.25, "Mahagoni", .03); [kassette(-.9 + i * .9, -.1 + i * .9 + .1, .15, 1.1, 14.88, "Mahagoni") for i in range(2)]; platte([(14.8, 1.25), (15.75, 1.45), (15.75, 1.5), (14.8, 1.3)], -1.05, 1.05, "Mahagoni", "yz"); stoss(-1.05, 1.05, 14.8, 15.8); moebel("Staffelei", 2.8, 16.2, -10); moebel("Staffelei", -2.8, 16.2, 10); [moebel("Wandbild_Gross", x, 19.56, 0, 2.6) for x in (-5.4, 0, 5.4)]; [moebel("Wandbild", 7.96, 4 + i * 2.4, -90, 2.2) for i in range(5)]; [moebel("Vitrine_Tief", -7.3, 3.6 + i * 2.6, 90) for i in range(4)]; kopf(6.6, 17.4, 1.2, "Marmor_Weiss"); kx(6.6, 17.4, 0, .7, .7, 1.2, "Marmor_Schwarz", .02); stoss(6.2, 7.0, 17, 17.8); moebel("Wanduhr", 0, 19.5, 0, 4.0) if False else None
    lampen("Kronleuchter", ((-3.4, 8), (3.4, 8)), 4.8, "gold", 1.7, 1.1, 1.2); licht(0, 15.4, 3.6, "warm", 1.6); licht(0, 2.6, 3.4, "gold", 1.0); theke_platz(0, 14.1, tief=2.4); [sitz(x, y, 90, .5, "gast") for x, y in ((-1.3, 7.35), (2.02, 6.0), (3.46, 8.7), (-3.46, 10.05), (-2.02, 6.0))]; mensch(4.6, 15.6, -110, "personal", "schreibt"); klang("Halle")
    tun(1.3, 11.4 - .65, 90, "sitzen", "Mitbieten, nur zum Spaß", "Du hebst die Hand. Zum Glück hebt jemand seine höher.", True, .5)


@ort("atelier", 12, 14, 6, reihe=True, kamera=((-5.6, -12.0, 1.8), (.1, 0, 4.4), 22), innen=((-4.4, 1.1, 1.75), (2, 9, 1.6), 18, (1.2, 4.6, 140)))
def atelier():
    """Kunstatelier: Dachgeschoss aus Glas, Hauswand voller Farbe, ein Pinsel so hoch wie das Haus lehnt am Giebel"""
    b, t, h = 11.4, 13.4, 5.2; W = Wand(-b / 2, b / 2, h, "Putz_Creme"); tuer(W, -.0, 1.4, 2.5, stil="glas", s="Lack_Tuerkis", oben=.4); schaufenster(W, -5.0, -1.4, .5, 2.9, "eckig", "Lack_Schwarz", 4, 1.7); schaufenster(W, 1.4, 5.0, .5, 2.9, "eckig", "Lack_Schwarz", 4, 1.7); W.bau(); koerper(b, t, h, "Putz_Creme", attika=0)
    r = random.Random(12); fr = ["Lack_Rot", "Lack_Gelb", "Lack_Blau", "Lack_Tuerkis", "Lack_Orange", "Lack_Pflaume", "Lack_Rosa", "Lack_Gruen"]
    for i in range(26):  # Farbkleckse
        x, c, q = r.uniform(-5.2, 5.2), r.uniform(3.2, 5.0), r.uniform(.12, .55); x = x if abs(x) > 2.7 else math.copysign(2.7 + abs(x) * .85, x); p = [(x + q * r.uniform(.7, 1.15) * math.cos(a), c + q * r.uniform(.7, 1.15) * math.sin(a) * .8) for a in [2 * PI * j / 12 for j in range(12)]]; p = [(max(-5.65, min(5.65, a)), min(5.15, d)) for a, d in p]; y = -.004 - i * .0012; platte(weich2(p), y, y + .0005 if False else 0, fr[i % 8]); u = r.uniform(.3, 1.0); k(x - .025, x + .025, y - .001, 0, c - u - q * .5, c, fr[i % 8]) if abs(x) < 5.5 else None
    for i in range(9): x = -5.6 + i * 1.4; rohr([(x, 0, h), (x, 0, 8.0), (x, 3.0, 9.4)], .05, "Lack_Schwarz", 5) # Glasaufbau
    [rohr([(-5.6, y, c), (5.6, y, c)], .05, "Lack_Schwarz", 5) for y, c in ((0, h + .05), (0, 6.6), (0, 8.0), (1.5, 8.7), (3.0, 9.4))]; T.flaechen([(-5.6, .02, h), (5.6, .02, h), (5.6, .02, 8.0), (-5.6, .02, 8.0), (5.6, 3.0, 9.4), (-5.6, 3.0, 9.4)], [(0, 1, 2, 3), (3, 2, 4, 5)], "Fensterlicht", 0); [T.flaechen([(v * 5.6, 0, h), (v * 5.6, 0, 8.0), (v * 5.6, 3.0, 9.4), (v * 5.6, t - .3, 8.4), (v * 5.6, t - .3, h)], [(0, 1, 2, 3, 4)], "Putz_Creme", 0) for v in (-1, 1)]; T.flaechen([(-5.7, 3.0, 9.4), (5.7, 3.0, 9.4), (5.7, t - .2, 8.4), (-5.7, t - .2, 8.4)], [(0, 1, 2, 3)], "Dachgrau", 0, (0, 0, 1)); T.flaechen([(-5.6, t - .3, h), (5.6, t - .3, h), (5.6, t - .3, 8.4), (-5.6, t - .3, 8.4)], [(0, 1, 2, 3)], "Putz_Creme", 0, (0, 1, 0))
    with lage(4.3, -1.7, 0, neig=-13): rohr([(0, 0, .0), (0, 0, 5.6)], [.10, .20], "Lack_Rot", 14); drehen(0, 0, 5.6, [(.21, 0), (.26, .1), (.24, .3), (.30, 1.2), (.31, 1.3)], "Edelstahl", 18); drehen(0, 0, 6.9, [(.31, 0), (.38, .5), (.30, 1.2), (.12, 1.8), (0, 2.1)], ["Fell", "Lack_Blau", "Lack_Blau", "Lack_Blau"], 18)
    stoss(4.1, 4.5, -1.9, -1.5, 0, 3); T.Z.G.hoch = 10; schrift("Atelier Lindqvist" if False else "ATELIER", 0, -.08, 3.75, .74, "Lack_Schwarz", "Fascinate-Regular", .05, 1.1); [moebel("Staffelei", x, -1.2, d) for x, d in ((-3.6, 15), (-2.2, -12))]; aussenlicht(0, -1.8, 4.6, "warm", 1.1); aussenlicht(-3, -2.4, 2.6, "warm", .8); aussenlicht(0, 2, 7.4, "warm", .5); huelle(-b / 2, b / 2, 0, t, tueren=((0, 1.25),))
    raum(-5.3, 5.3, .3, 12.6, 5.0, "Dielen_Grau", "Klinker_Weiss", "Lack_Weiss", None, W, sims=None, fuss=None)
    with teil("innen"):
        [moebel("Staffelei", x, y, d) for x, y, d in ((-3.4, 4.2, 130), (3.6, 4.4, -120), (-3.6, 8.4, 60), (.6, 7.4, 10))]; [abstrakt(x, y, d, 20 + i, 1.3, 1.0) for i, (x, y, d) in enumerate(((-5.28, 6.2, 90), (5.28, 3.0, -90), (5.28, 6.6, -90), (-2.6, 12.56, 0), (2.4, 12.56, 0)))]; [platte(weich2([(r.uniform(-4.5, 4.5) * 0 + cx + .3 * r.uniform(.5, 1.2) * math.cos(a), cy + .3 * r.uniform(.5, 1.2) * math.sin(a)) for a in [2 * PI * j / 9 for j in range(9)]]), 0, .003 + i * .0004, fr[i % 8], "xy") for i, (cx, cy) in enumerate([(r.uniform(-4.2, 4.2), r.uniform(2.2, 11)) for _ in range(22)])]
        moebel("Werkbank", 4.8, 9.4, -90); [z(4.7, 8.7 + i * .2, .92, 1.10, .06, "Zinn", n=9) or [rohr([(4.7, 8.7 + i * .2, 1.0), (4.7 + .05 * math.cos(j * 2), 8.7 + i * .2 + .05 * math.sin(j * 2), 1.38)], .008, "Eiche", 4) for j in range(3)] for i in range(5)]; moebel("Sofa", -4.6, 11.0, 90); moebel("Hocker_Holz", -2.4, 4.8); moebel("Leiter", -4.8, 2.0, 90); [k(5.0 - i * .07, 5.05 - i * .07, .6, 1.8, 0, 1.4 - i * .1, ("Leinen", "Lack_Creme")[i % 2]) for i in range(5)]; stoss(4.6, 5.3, .5, 1.9)
    theke(-1.6, 1.0, 10.4, 10.95, .95, "Altholz", "Eiche", 4, fuss=None); theke_platz(-.3, 9.75, tief=1.85); lampen("Lampe_Emaille", ((-2.6, 4.4), (2.6, 4.4), (0, 9.0)), 5.0, "weiss", 1.4, 1.1, 1.8); mensch(1.0, 6.6, 95, "gast", "arbeitet"); sitz(-4.5, 11.0, 0); klang("Laden"); tun(-2.6, 3.5, 140, "ansehen", "Einen Strich auf die Leinwand setzen", "Jetzt ist es Kunst. Oder Sachbeschädigung.")


@ort("druckerei", 15, 20, 3, reihe=True, kamera=((-7.0, -13.6, 1.8), (.1, 0, 4.6), 21), innen=((-5.8, 1.2, 1.8), (2, 13, 1.5), 18, (1.4, 5.0, 140)))
def druckerei():
    """Hausfront als Setzkasten: Reihen uebergrosser Bleilettern, dazwischen Fenster, ueber dem Tor ein grosses B"""
    b, t, h = 14.4, 19.4, 8.4; W = Wand(-b / 2, b / 2, h, "Klinker_Braun", dick=.4); tuer(W, 0, 2.2, 2.9, stil="stahl", s="Lack_Schwarz", fluegel=2); schaufenster(W, -6.6, -1.8, .9, 3.0, "eckig", "Lack_Schwarz", 6, 2.0); schaufenster(W, 1.8, 6.6, .9, 3.0, "eckig", "Lack_Schwarz", 6, 2.0); W.bau(); koerper(b, t, h, "Klinker_Braun"); r = random.Random(5); a = "ABCDEFGHKLMNOPRSTUVWXYZ&?!"
    k(-6.9, 6.9, -.12, 0, 3.4, 8.1, "Lack_Schwarz", .02)
    for i in range(12):
        for j in range(4):
            x, c = -6.27 + i * 1.14, 3.98 + j * 1.14
            if 4 <= i <= 7 and 1 <= j <= 3: continue
            kx(x, -.20, c - .5, 1.0, .5, 1.0, "Holz" if False else ("Altholz", "Eiche", "Nussholz")[(i * 3 + j) % 3], .03); schrift(r.choice(a), x, -.46, c, .72, "Zinn" if (i + j) % 5 else "Neon_Orange", ("Rye-Regular", "PlayfairDisplaySC-Bold", "BlackOpsOne-Regular", "UnifrakturCook-Bold", "Anton-Regular")[(i * 2 + j) % 5], .06)
    kx(0, -.35, 4.62, 4.3, .8, 3.3, "Zinn", .06); schrift("B", -1.0, -.79, 6.25, 2.6, "Lack_Rot", "PlayfairDisplaySC-Bold", .10); schrift("LEI", .95, -.79, 6.25, .8, "Lack_Schwarz", "PlayfairDisplaySC-Bold", .05, .9); schrift("DRUCKEREI", 0, -.5, 3.95, .0001 or .5, "Zinn", tief=.01) if False else None; schrift("DRUCKEREI", .0, -.80, 4.95, .34, "Lack_Schwarz", "PlayfairDisplaySC-Bold", .04, 1.1)
    [moebel("Kisten_Stapel", 5.6, -.8, 10) for _ in (0,)]; aussenlicht(0, -2.4, 7.6, "gold", 1.5); aussenlicht(-4.6, -2.0, 6.0, "gold", 1.0); aussenlicht(4.6, -2.0, 6.0, "gold", 1.0); aussenlicht(0, -1.4, 2.9, "gold", .6); huelle(-b / 2, b / 2, 0, t, tueren=((0, 2.0),))
    raum(-6.7, 6.7, .4, 17.6, 4.4, "Dielen_Grau", "Klinker_Braun", "Lack_Creme", None, W, sims=None, fuss=None)
    with teil("innen"):
        druckpresse(-3.4, 6.4); druckpresse(-3.4, 11.4); [setzkasten(6.68, 3.0 + i * 1.9, -90) for i in range(4)]; moebel("Werkbank", 2.4, 5.6); moebel("Werkbank", 2.4, 8.4); [k(2.0 + i * .3, 2.2 + i * .3, 5.4, 5.7, .92, .93, "Papier") for i in range(3)]; [rohr([(-6.4, y, 3.4), (6.4, y, 3.4)], .008, "Leinen", 4) for y in (9.8, 14.4)]; [k(-5.8 + i * .62, -5.35 + i * .62, y - .003, y + .003, 2.72, 3.39, "Papier" if i % 3 else "Lack_Creme") for i in range(19) for y in (9.8, 14.4)]; moebel("Palette_Voll", -5.4, 15.6); [k(-6.2 + (i % 3) * .75, -5.6 + (i % 3) * .75, 2.0 + (i // 3) * .6, 2.5 + (i // 3) * .6, 0, .5 + (i % 2) * .3, "Papier") for i in range(6)]; stoss(-6.3, -4.0, 1.9, 3.2)
    theke(-1.6, 3.4, 13.0, 13.6, 1.0, "Altholz", "Eiche", 6, fuss=None); theke_platz(.9, 12.3, tief=1.95); lampen("Lampe_Emaille", ((-3.4, 6.4), (2.4, 5.6), (2.4, 8.6), (-3.4, 11.6), (.9, 13.2)), 4.4, "gold", 1.1, 1.1, 1.4); mensch(-1.5, 6.4, 180, "personal", "arbeitet"); mensch(5.4, 4.9, 0, "personal", "arbeitet"); klang("Werkstatt"); tun(2.4, 4.8, 90, "ansehen", "Den eigenen Namen setzen", "YAWOLLAC. Im Spiegel stimmt es.")


def druckpresse(x, y):
    """Alte Zylinderpresse"""
    s = "Lack_Schwarz"; [k(x + v * 1.0 - .08, x + v * 1.0 + .08, y - 1.3, y + 1.3, 0, 1.15, s, .03) for v in (-1, 1)]; k(x - .95, x + .95, y - 1.5, y + 1.5, .72, .82, "Eisen", .01); [drehen(x - .92, y + q, c, [(0, 0), (r, 0), (r, 1.84), (0, 1.84)], [s, "Edelstahl", s], 24, (1, 0, 0)) for q, c, r in ((0, 1.28, .42), (-.62, 1.10, .16), (.62, 1.10, .16))]; [zahnrad_seite(x + v * 1.12, y + q, c, r) for v in (1,) for q, c, r in ((0, 1.2, .55), (.75, .8, .3))]; platte([(y - 1.5, 1.4), (y - .4, 1.75), (y - .4, 1.78), (y - 1.5, 1.44)], x - .8, x + .8, "Eiche", "yz"); [k(x - .7, x + .7, y + 1.0, y + 1.45, .82 + i * .012, .83 + i * .012, "Papier") for i in range(6)]; stoss(x - 1.15, x + 1.25, y - 1.55, y + 1.55, 0, 1.6)


def zahnrad_seite(x, y, c, r):
    with lage(x, y, c, 90): zahnrad(0, 0, 0, r, 20, "Eisen", 3)


def setzkasten(x, y, dreh):
    with lage(x, y, 0, dreh): k(-.85, .85, -.6, 0, 0, .9, "Altholz", .02); [k(-.80, .80, -.62, -.6, .06 + i * .14, .17 + i * .14, "Eiche", .004) for i in range(6)]; platte([(-.62, .92), (0, 1.32), (0, 1.38), (-.62, .97)], -.85, .85, "Altholz", "yz"); [kx(-.72 + i * .18, -.52 + j * .115, .985 + j * .075, .15, .09, .025, "Zinn" if (i + j) % 3 else "Lack_Schwarz") for i in range(9) for j in range(4)]; stoss(-.85, .85, -.62, 0, 0, 1.3)


@ort("verlag", 24, 24, 4, kamera=((-11.6, -18.4, 1.9), (0, 0, 7.4), 20), innen=((-8.8, 1.4, 1.8), (2, 15, 2.0), 18, (1.6, 5.8, 140)))
def verlag():
    """Zeitungshaus der Dreissiger: schwarze senkrechte Rippen, umlaufende Leuchtschrift mit Schlagzeile, Erdkugel auf dem Dach"""
    b, t, h = 23.0, 23.0, 14.0; W = Wand(-b / 2, b / 2, h, "Basalt", dick=.4); tuer(W, 0, 2.4, 3.1, art="schiebe", stil="messing", s="Messing", fluegel=2, oben=.6); [schaufenster(W, *q, .5, 3.7, "eckig", "Messing", 3) for q in ((-10.6, -6.6), (-6.0, -2.0), (2.0, 6.0), (6.6, 10.6))]; [fenster(W, x, zz, 1.25, 2.3, rahmen="Messing", teile=(2, 4), bank=None, sturz=None) for zz in (6.2, 9.0, 11.4) for x in [-10.2 + i * 2.04 for i in range(11)]]; W.bau(); koerper(b, t, h, "Basalt", kante="Messing"); [k(-11.25 + i * 2.04 - .16, -11.25 + i * 2.04 + .16, -.35, 0, 5.8, h + .5, "Kalkstein", .02) for i in range(12)]
    k(-b / 2 - .2, b / 2 + .2, -.7, 0, 4.2, 5.7, "Lack_Schwarz", .04); [k(-b / 2 - .22, b / 2 + .22, -.74, 0, q, q + .08, "Messing") for q in (4.2, 5.62)]; schrift("+++ HAFENSTREIK BEENDET +++ REGEN BIS MONTAG +++", 0, -.72, 4.92, .46, "Neon_Orange", "PressStart2P-Regular", .02, .95)
    with lage(0, 3.4, h + .4): z(0, 0, 0, .9, 1.4, "Kalkstein", 1.0, 20); kugel(0, 0, 3.4, 2.3, "Lack_Blau", n=30, m=18); [rohr([(2.34 * math.cos(a) * math.cos(q), 2.34 * math.sin(a) * math.cos(q), 3.4 + 2.34 * math.sin(q)) for q in [PI * (i / 12 - .5) for i in range(13)]], .035, "Neon_Blau", 5) for a in [PI / 4 * i for i in range(8)]]; [rohr([(2.34 * math.cos(q) * math.cos(a), 2.34 * math.cos(q) * math.sin(a), 3.4 + 2.34 * math.sin(q)) for a in [2 * PI * i / 32 for i in range(32)]], .035, "Neon_Blau", 5, zu=True) for q in (-.7, 0, .7)]; drehen(0, 0, 2.75, [(2.9, 0), (3.0, .1), (3.0, .9), (2.9, 1.0)], "Messing", 40); [schrift_rund("ABENDBLATT", 3.02, 3.25, .8, "Neon_Weiss")]
    T.Z.G.hoch = 20.5; [moebel("Kegelbaum", x, -.9) for x in (-1.8, 1.8)]; aussenlicht(0, -2.6, 4.0, "gold", 1.4); [aussenlicht(x, -2.0, 3.8, "gold", 1.1) for x in (-7, 7)]; [aussenlicht(x, -2.4, 7.0, "gold", 1.0) for x in (-6, 6)]; aussenlicht(0, -1.0, h + 2.5, "blau", 1.4); huelle(-b / 2, b / 2, 0, t, 5, ((0, 2.25),))
    raum(-10.6, 10.6, .4, 20.0, 5.0, "Terrazzo_Dunkel", "Putz_Creme", "Lack_Creme", (1.4, "Marmor_Schwarz"), W, sims="Messing", fuss=None)
    with teil("innen"):
        for i, (x, y) in enumerate([(-7.4 + c * 3.4, 9.6 + r * 2.9) for r in range(3) for c in range(5) if not (r == 0 and c == 2)]): moebel("Schreibtisch", x, y); moebel("Stuhl", x, y + .85, 0, fest=False); schreibmaschine(x - .3, y + .1, .78)
        [saeule(x, y, 0, 5.0, .32, "Marmor_Schwarz", "glatt") for x in (-5.0, 5.0) for y in (4.0,)]; [k(x - 1.0, x + 1.0, 19.9, 19.98, 1.5, 3.9, "Papier") or schrift(q, x, 19.88, 3.6, .22, "Lack_Schwarz", "UnifrakturCook-Bold", .01) or [k(x - .85, x + .85, 19.88, 19.9, 1.7 + j * .16, 1.76 + j * .16, "Lack_Grau") for j in range(10)] for x, q in ((-6.4, "Abendblatt"), (0, "Extrablatt"), (6.4, "Abendblatt"))]; [moebel("Aktenschrank", 10.25, 8 + i * .7, -90) for i in range(8)]; drehen(-3.0 + 3, 2.8, 0, [(0, .004), (1.6, .004)], "Messing", 36) if False else None; moebel("Sofa", -9.8, 3.2, 90); moebel("Sofa", 9.8, 3.2, -90); [uhr(-2.2 + i * 1.1, .72, 4.0, .3, "Messing", (3 + i * 4, 10)) for i in ()]
    theke(-2.4, 2.4, 6.4, 7.0, 1.08, "Marmor_Schwarz", "Messing", 1, fuss="Messing"); theke_platz(0, 5.7, tief=1.95); lampen("Lampe_Kugel", ((-6, 3.6), (6, 3.6), (-6, 9.6), (0, 11.6), (6, 9.6), (-6, 15), (6, 15)), 5.0, "warm", 1.5, 1.1, 1.8); [sitz(-7.4 + c * 3.4, 10.45 + r * 2.9, -90, .47, "gast", "tippt") for r, c in ((0, 0), (0, 3), (1, 1), (1, 4), (2, 2))]; mensch(-3.4, 11.0, 30, "personal", "redet"); sitz(-9.7, 3.2, 0); klang("Buero")
    tun(6.4, 18.8, 90, "ansehen", "Die alten Titelseiten lesen", "Drei Schlagzeilen, ein Name. Nie deiner. Bisher.")


def schreibmaschine(x, y, z_): k(x - .18, x + .18, y - .15, y + .15, z_, z_ + .10, "Lack_Schwarz", .02); platte([(y - .02, z_ + .08), (y + .18, z_ + .08), (y + .16, z_ + .22), (y + .06, z_ + .22)], x - .16, x + .16, "Lack_Schwarz", "yz"); rohr([(x - .22, y + .10, z_ + .24), (x + .22, y + .10, z_ + .24)], .025, "Eisen", 8); k(x - .12, x + .12, y + .10, y + .105, z_ + .22, z_ + .42, "Papier")


def schrift_rund(t, r, c, h, s, von=-90):
    """Buchstaben auf einem Zylinder"""
    n = len(t); w = h * .78 / r
    for i, q in enumerate(t):
        a = math.radians(von) + (i - (n - 1) / 2) * w
        with lage(r * math.cos(a), r * math.sin(a), c, math.degrees(a) + 90): schrift(q, 0, 0, 0, h, s, "UnifrakturCook-Bold", .05)


@ort("hotel", 18, 18, 3, reihe=True, kamera=((-8.4, -14.6, 1.8), (.1, 0, 6.6), 20), innen=((-6.4, 1.1, 1.75), (2, 11, 1.5), 18, (1.2, 4.6, 140)))
def hotel():
    """Hotel Terminus: abgewetzter Bahnhofsblock mit senkrechtem Leuchtschild, dem ein Buchstabe fehlt, Feuerleiter, Tauben"""
    b, t, h = 17.2, 17.4, 14.6; W = Wand(-b / 2, b / 2, h, "Klinker_Gelb"); tuer(W, 0, 1.9, 2.7, "korb", stil="glas", s="Lack_Braun", fluegel=2, oben=.5); schaufenster(W, -7.8, -1.9, 1.0, 3.0, "korb", "Lack_Braun", 5); schaufenster(W, 1.9, 7.8, 1.0, 3.0, "korb", "Lack_Braun", 5); [fenster(W, x, 4.6 + j * 3.2, 1.15, 1.9, rahmen="Lack_Creme", sturz="keil") for j in range(3) for x in (-7.0, -4.2, -1.4, 1.4, 4.2, 7.0)]; W.bau(); koerper(b, t, h, "Klinker_Gelb"); gesims(-b / 2, b / 2, h - .3, "Sandstein", "gross", .5, gross=1.4); gesims(-b / 2, b / 2, 4.0, "Sandstein", "band", .2)
    k(-8.5, -7.6, -2.2, -.2, 5.0, 14.4, "Lack_Petrol", .06) if False else None
    with lage(5.6 - .0, 0, 0):
        k(-.14, .14, -2.1, -.4, 4.6, 14.6, "Lack_Petrol", .05); [rohr([(0, 0, q), (0, -.5, q)], .05, "Eisen", 6) for q in (5.4, 9.6, 13.8)]
        for v in (-1, 1):
            with lage(0, -1.25, 0, 90 * v): [schrift(c, 0, -.17, 13.7 - i * 1.18, .95, "Neon_Rot" if c != "M" else "Lack_Grau", "Anton-Regular", .06) for i, c in enumerate("TERMINUS")]
            neon([(v * .16, 4.75), (v * .16, 14.45)], "Neon_Gelb", .03, -2.12); neon([(v * .16, 4.75), (v * .16, 14.45)], "Neon_Gelb", .03, -.38)
    markise(-2.0, 2.0, 3.6, 1.8, "Streif_Rot", .5, y=-.05); schrift("HOTEL", 0, -.10, 4.32, .5, "Neon_Weiss", "Audiowide-Regular", .05, 1.3)
    for j in range(3):  # Feuerleiter
        c = 4.4 + j * 3.2; k(-8.0, -3.2, -1.1, -.1, c - .06, c, "Eisen"); gelaender([(-8.0, -.1), (-8.0, -1.1), (-3.2, -1.1), (-3.2, -.1)], c, .95, "Eisen", abstand=.3); [rohr([(-7.4 + q, -.9, c), (-4.2 + q * .0, -.9 - .0, c + 3.2)], .04, "Eisen", 5) for q in (0,)] if j < 2 else None; [k(-7.4 + i * .32 - .12, -7.4 + i * .32 + .12, -.95, -.45, c + i * .32 - .02, c + i * .32, "Eisen") for i in range(1, 10)] if j < 2 else None
    T.Z.G.hoch = 15.2; [(kugel(x, -.45, h + .16, .10, "Lack_Grau", sy=1.5, n=8, m=5), kugel(x, -.62, h + .27, .055, "Lack_Grau", n=6, m=4)) for x in (-6.4, -5.9, 2.2)]; moebel("Telefon", -6.4, -.8) if False else moebel("Automat", 7.4, -.6); aussenlicht(5.0, -3.0, 8, "rot", 1.8); aussenlicht(0, -1.6, 3.0, "gold", .9); aussenlicht(-4.5, -1.2, 3.2, "gold", .8); huelle(-b / 2, b / 2, 0, t, tueren=((0, 1.75),))
    raum(-7.8, 7.8, .3, 13.6, 3.7, "Schach_Gelb", "Tapete_Mint", "Lack_Creme", (1.1, "Nussholz"), W)
    with teil("innen"):
        k(-3.4, .9, 9.6, 10.3, 0, 1.12, "Nussholz", .02); k(-3.5, 1.0, 9.5, 10.4, 1.12, 1.17, "Eiche", .01); [kassette(-3.3 + i * .84, -2.56 + i * .84, .15, .98, 9.58, "Nussholz") for i in range(5)]; stoss(-3.5, 1.0, 9.5, 10.4); stoss(-3.3, .8, 13.05, 13.6, 0, 3); k(-3.2, .7, 13.2, 13.56, .9, 2.9, "Nussholz", .01); [k(-3.05 + i * .37, -2.76 + i * .37, 13.16, 13.2, 1.0 + j * .37, 1.29 + j * .37, "Eiche") or kugel(-2.9 + i * .37, 13.13, 1.1 + j * .37, .022, "Messing", n=5, m=3) for i in range(10) for j in range(5)]; uhr(-1.3, 13.56, 3.25, .26, "Messing", (3, 25)); moebel("Tischlampe", -3.0, 9.95, 0, 1.17); [kugel(.2, 9.8, 1.2, .05, "Messing")]
        [k(3.4, 7.8, 12.9 - i * .3, 13.6 if i == 0 else 13.2 - i * .3, 0, 2.4 - i * .3 if False else (8 - i) * .19, "Nussholz") for i in range(8)]; stoss(3.4, 7.8, 10.6, 13.6); gelaender([(3.4, 10.8), (3.4, 13.4)], .9, .9, "Messing"); [moebel("Sofa", x, y, d) for x, y, d in ((-7.0, 3.4, 90), (-7.0, 5.8, 90), (4.6, 5.2, 180))]; moebel("Tisch_Eck", -5.4, 4.6, 90); moebel("Palme", -7.2, 1.2); moebel("Palme", 7.2, 1.2); moebel("Teppich_Gross", 4.4, 3.8, fest=False); moebel("Stehlampe", 6.2, 5.4); [k(6.7, 7.2, 7.0 + i * .7, 7.5 + i * .7, 0, .6, ("Leder", "Lack_Petrol")[i], .05) for i in range(2)]; stoss(6.6, 7.3, 6.9, 8.4)
    lampen("Lampe_Kugel", ((-4.6, 4.4), (0, 4.4), (4.6, 4.4), (-1.2, 9.4)), 3.7, "gold", 1.0); theke_platz(-1.2, 8.8, tief=2.3); sitz(-6.9, 3.4, 0, .47, "gast"); sitz(-6.9, 5.8, 0); sitz(4.6, 5.3, 90, .47, "gast"); klang("Hotel"); tun(-1.6 + 1.9, 8.8, 90, "ansehen", "Auf die Klingel hauen", "Ping. Irgendwo dreht sich jemand noch einmal um.")


@ort("taxi", 22, 16, 10, kamera=((-10.4, -17.4, 1.9), (0, -1, 3.4), 21), innen=((-4.6, 1.2, 1.75), (2, 8, 1.4), 18, (1.0, 3.6, 140)))
def taxi():
    """Taxizentrale: gelb-schwarzes Schachbrett um das ganze Haus, riesige Taxilampe auf dem Dach, Funkmast, Wagen davor"""
    b, t, h = 14.0, 13.6, 4.2; W = Wand(-b / 2, b / 2, h, "Lack_Gelb"); tuer(W, 0, 1.6, 2.5, stil="glas", s="Lack_Schwarz", oben=.4); schaufenster(W, -6.4, -1.4, .9, 2.8, "eckig", "Lack_Schwarz", 4); schaufenster(W, 1.4, 6.4, .9, 2.8, "eckig", "Lack_Schwarz", 4); W.bau(); koerper(b, t, h, "Lack_Gelb", kante="Lack_Schwarz")
    [k(-7 + (i * 2 + j % 2) * .5, -7 + (i * 2 + j % 2) * .5 + .5, -.03, 0, 3.05 + j * .32, 3.37 + j * .32, "Lack_Schwarz") for i in range(14) for j in range(3)]; [k(-7 + (i * 2 + j % 2) * .5, -6.5 + (i * 2 + j % 2) * .5, -.02, 0, .1 + j * .3, .4 + j * .3, "Lack_Schwarz") for i in range(14) for j in range(2) if abs(-6.75 + (i * 2 + j % 2) * .5) > 1.05]
    with lage(0, 2.6, h + .5): platte([(-3.6, 0), (3.6, 0), (3.2, 2.0), (-3.2, 2.0)], -.9, .9, "Milchlicht"); [k(x0, x1, -.98, .98, a, c, "Lack_Schwarz", .03) for x0, x1, a, c in ((-3.75, 3.75, -.12, .06), (-3.35, 3.35, 1.95, 2.1))]; schrift("TAXI", 0, -.98, 1.0, 1.5, "Lack_Schwarz", "BlackOpsOne-Regular", .06, 1.1); [rohr([(x, 0, -.5), (x, 0, 0)], .1, "Eisen", 6) for x in (-2, 2)]
    with lage(5.4, 8.0, h): [rohr([(dx * .6, dy * .6, 0), (dx * .06, dy * .06, 8.6)], .05, "Eisen", 5) for dx in (-1, 1) for dy in (-1, 1)]; [rohr([(dx * .6 * (1 - i / 9), -.6 * (1 - i / 9), i), (-dx * .6 * (1 - (i + 1) / 9), -.6 * (1 - (i + 1) / 9), i + 1)], .025, "Eisen", 4) for i in range(8) for dx in (-1, 1)]; kugel(0, 0, 8.8, .16, "Neon_Rot", n=10, m=6); [rohr([(.9 * math.cos(a), -.1, 7.6 + .9 * math.sin(a)) for a in [PI * (.25 + j * .05) for j in range(11)]], .03, "Neon_Gelb", 5) for _ in (0,)]
    with lage(-9.0, 1.0, 0): [k(v * 1.6 - .08, v * 1.6 + .08, -.8, 8, 0, 3.0, "Lack_Schwarz") for v in (-1, 1)]; k(-1.9, 1.9, -1.0, 8, 3.0, 3.2, "Lack_Gelb", .03); stoss(-1.7, 1.7, -.4, 5.0, 0, 3); moebel("Taxi", 0, 2.2, 0, 0, 1, False)
    [auto(x, -4.6, 0, "Taxi") for x in (-4.2, 4.6, 8.0)]; T.Z.G.hoch = 13.2; aussenlicht(0, -1.4, 4.0, "gold", 1.4); aussenlicht(-5, -1.6, 3.8, "gold", 1.0); aussenlicht(5, -1.6, 3.8, "gold", 1.0); aussenlicht(0, .2, h + 1.6, "warm", 1.0); huelle(-b / 2, b / 2, 0, t, tueren=((0, 1.45),))
    raum(-6.6, 6.6, .3, 10.8, 3.2, "Schach_Gelb", "Lack_Creme", "Lack_Weiss", (1.1, "Lack_Gelb"), W, sims=None, fuss="Lack_Schwarz")
    with teil("innen"):
        funktafel(0, 10.76); moebel("Schreibtisch", -3.8, 9.0); moebel("Mikrofon", 1.6, 8.0, 0, .0, .55) if False else None; moebel("Sofa", -6.0, 3.0, 90); moebel("Sofa", -6.0, 5.2, 90); moebel("Tisch_Eck", -4.6, 4.1, 90); moebel("Automat", 6.0, 2.0); [k(5.9, 6.5, 4.6 + i * .5, 5.0 + i * .5, .0, 1.9, "Lack_Grau", .01) for i in range(6)]; stoss(5.9, 6.6, 4.5, 7.6); [k(-6.58, -6.5, 7.0 + i * .22, 7.12 + i * .22, 1.5 + j * .3, 1.7 + j * .3, "Messing") for i in range(9) for j in range(3)]; k(-6.6, -6.56, 6.8, 9.2, 1.35, 2.5, "Nussholz"); moebel("Kaffeemaschine", 5.6, 9.4, -90, .95); kx(5.8, 9.4, 0, .9, 1.4, .95, "Lack_Schwarz", .02); stoss(5.3, 6.3, 8.7, 10.1)
    theke(-1.8, 1.8, 7.4, 8.0, 1.05, "Lack_Gelb", "Lack_Schwarz", 1, fuss="Chrom"); theke_platz(0, 6.7, tief=1.9); lampen("Lampe_Emaille", ((-4, 4), (3.6, 3.6), (0, 7.6)), 3.2, "gold", 1.2); sitz(-5.9, 3.0, 0, .47, "gast"); sitz(-5.9, 5.2, 0); mensch(3.6, 4.4, 200, "personal", "redet"); mensch(2.8, 3.8, 30, "gast", "redet"); klang("Buero"); tun(2.8, 9.6, 90, "hoeren", "Dem Funk zuhören", "„Wagen neun, Fahrgast will zum Meer. Welches Ende?“")


def funktafel(x, y): k(x - 1.9, x + 1.9, y - .06, y, 1.2, 2.9, "Lack_Schwarz", .02); [k(x - 1.7 + i * .44, x - 1.4 + i * .44, y - .08, y - .06, 1.4 + j * .36, 1.62 + j * .36, ("Neon_Gelb", "Lack_Grau", "Neon_Gruen", "Lack_Grau", "Neon_Rot")[(i * 2 + j) % 5]) for i in range(8) for j in range(4)]


@ort("postamt", 24, 20, 4, kamera=((-11.6, -17.4, 1.9), (0, 0, 5.4), 21), innen=((-8.8, 1.3, 1.8), (2, 12, 1.8), 18, (1.4, 5.2, 140)))
def postamt():
    """Gelber Klinkerbau mit Posthorn aus Messing, Bogenhalle und einer Reihe uebergrosser Briefkaesten"""
    b, t, h = 23.0, 19.0, 9.6; W = Wand(-b / 2, b / 2, h, "Klinker_Gelb", dick=.45); tuer(W, 0, 2.2, 3.4, "bogen", stil="glas", s="Lack_Gelb", fluegel=2, oben=1.0); [schaufenster(W, x - 1.35, x + 1.35, .9, 3.9, "bogen", "Lack_Gelb", 3, 2.5) for x in (-9.0, -5.6, 5.6, 9.0)]; [schaufenster(W, v * 2.6 - .8, v * 2.6 + .8, .9, 3.4, "bogen", "Lack_Gelb", 2, 2.5) for v in (-1, 1)]; fenster_reihe(W, (-9.0, -6.7, -4.4, 4.4, 6.7, 9.0), 6.0, 1.3, 2.2, sturz="bogen", bank="Granit"); W.bau(); koerper(b, t, h, "Klinker_Gelb", dach=None, attika=0, hinten="Klinker_Rot"); dach_walm(b, t, h, 3.8, "Schieferdach"); gesims(-b / 2, b / 2, 4.9, "Granit", "gross", .3); gesims(-b / 2, b / 2, h - .3, "Granit", "gross", .5)
    k(-3.4, 3.4, -.5, .1, 5.3, 10.6, "Granit", .05); platte([(-3.4, 10.6), (3.4, 10.6), (2.4, 11.4), (0, 12.2), (-2.4, 11.4)], -.5, .2, "Granit")
    with lage(0, -.72, 8.3):  # Posthorn
        rohr([(1.35 * math.cos(a), -.05 * i / 24, 1.15 * math.sin(a)) for i, a in enumerate([PI * .85 - 2 * PI * 1.3 * j / 40 for j in range(41)])], .12, "Gold", 9); drehen(1.0, 0, -.95, [(.12, -.4), (.16, .2), (.30, .6), (.75, .95), (.80, .97), (.70, .94)], "Gold", 22, (1, 0, -.35)); rohr([(-1.2, 0, .5), (-1.75, 0, .95)], [.10, .06], "Gold", 8); [rohr([(v * .25, -.1, -1.1), (v * .55, -.2, -1.9), (v * .35, -.1, -2.4)], [.08, .07, .03], "Tuch_Rot", 6, True) for v in (-1, 1)]
    schrift("POSTAMT", 0, -.56, 5.75, .62, "Gold", "Cinzel", .05, 1.3, fett=.014)
    for i, x in enumerate((-3.9, -7.3, 3.9, 7.3)): drehen(x, -.75, 0, [(0, 0), (.42, 0), (.42, .12), (.34, .16), (.34, 1.55), (.40, 1.6), (.40, 1.7), (.25, 1.88), (0, 1.94)], "Lack_Gelb", 22); k(x - .2, x + .2, -1.13, -1.06, 1.34, 1.42, "Lack_Schwarz", .01); k(x - .15, x + .15, -1.12, -1.08, .85, 1.15, "Lack_Weiss"); stoss(x - .4, x + .4, -1.15, -.35, 0, 1.9)
    auto(9.6, -2.6, 90, "Lieferwagen") if False else None; T.Z.G.hoch = 13.6; aussenlicht(0, -2.8, 7.6, "gold", 1.8); [aussenlicht(x, -1.8, 3.2, "gold", 1.0) for x in (-7.3, -2.6, 2.6, 7.3)]; huelle(-b / 2, b / 2, 0, t, 5, ((0, 2.0),))
    raum(-10.4, 10.4, .45, 16.4, 5.6, "Terrazzo", "Putz_Creme", "Lack_Creme", (1.3, "Kachel_Gelb"), W, sims="Messing", fuss=None)
    with teil("innen"):
        stoss(-10.4, 10.4, 15.4, 16.4, 0, 2.2); k(-8.6, 8.6, 11.4, 12.1, 0, 1.1, "Nussholz", .02); k(-8.7, 8.7, 11.3, 12.2, 1.1, 1.15, "Marmor_Gruen", .01); stoss(-8.7, 8.7, 11.3, 12.2)
        for i in range(6): x = -7.2 + i * 2.88; [k(x + v * 1.38 - .05, x + v * 1.38 + .05, 11.7, 11.85, 1.15, 2.6, "Messing") for v in (-1, 1)]; gitterband(x - 1.3, x - .5, 11.78, 1.15, 2.5, "Messing", .12, False); gitterband(x + .5, x + 1.3, 11.78, 1.15, 2.5, "Messing", .12, False); k(x - .6, x + .6, 11.62, 11.7, 2.6, 2.95, "Lack_Schwarz", .01); schrift(("BRIEFE", "PAKETE", "TELEGRAMM", "POSTLAGERND", "SPARKASSE", "AUSKUNFT")[i], x, 11.60, 2.77, .15, "Gold", "Cinzel", .01, fett=.004)
        k(-8.7, 8.7, 11.68, 11.88, 2.55, 2.62, "Messing"); postfaecher(-10.38, 6.0, 90, 7.0); postfaecher(10.38, 6.0, -90, 7.0); [(kx(x, 5.4, .95, 1.8, .7, .06, "Marmor_Gruen", .01), kx(x, 5.4, 0, .3, .4, .95, "Nussholz"), stoss(x - .9, x + .9, 5.05, 5.75)) for x in (-4.6, 4.6)]; [k(-9.8 + i * 1.7, -8.5 + i * 1.7, 15.6, 16.35, 0, 2.2, "Eiche", .01) or [k(-9.7 + i * 1.7 + q * .38, -9.4 + i * 1.7 + q * .38, 15.5, 15.6, .3 + j * .45, .6 + j * .45, ("Kistenholz", "Papier")[(i + j + q) % 2]) for q in range(3) for j in range(4)] for i in range(12)]; uhr(0, 16.38, 4.4, .55, "Messing", (7, 50))
    lampen("Lampe_Kugel", ((-6, 5), (0, 5), (6, 5), (-4, 11), (4, 11)), 5.6, "warm", 1.6, 1.1, 2.0); theke_platz(1.45, 10.6, tief=2.3); mensch(-4.4, 10.7, 90, "gast", "steht"); mensch(-4.6, 4.6, 90, "gast", "schreibt"); mensch(-7.2, 12.9, -90, "personal", "schreibt"); mensch(-4.3, 12.9, -90, "personal", "arbeitet"); klang("Halle"); tun(8.9, 5.0, 0, "ansehen", "Das Schließfach mit deiner Nummer suchen", "Leer. Das ist die gute Nachricht.")


def postfaecher(x, y, dreh, b):
    with lage(x, y, 0, dreh): k(-b / 2, b / 2, -.30, 0, .5, 2.5, "Messing", .02); k(-b / 2 - .1, b / 2 + .1, -.36, 0, 0, .5, "Marmor_Schwarz", .02); stoss(-b / 2, b / 2, -.36, 0, 0, 2.5); n = round(b / .3); [k(-b / 2 + i * b / n + .02, -b / 2 + (i + 1) * b / n - .02, -.315, -.30, .54 + j * .24, .75 + j * .24, "Bronze" if (i + j) % 7 else "Gold", .004) for i in range(n) for j in range(8)]


@ort("zollamt", 20, 18, 4, kamera=((-9.6, -15.6, 1.9), (0, 0, 5.4), 21), innen=((-7.6, 1.2, 1.8), (2, 11, 1.6), 18, (1.2, 4.8, 140)))
def zollamt():
    """Graue Zollburg: Granit, vergitterte Fenster, Schlagbaum rot-weiss, Ankerwappen, Scheinwerfer"""
    b, t, h = 19.0, 17.0, 9.0; W = Wand(-b / 2, b / 2, h, "Granit", dick=.6); tuer(W, 0, 1.9, 2.9, "bogen", stil="stahl", s="Lack_Gruen", fluegel=2, griff="Eisen"); [fenster(W, x, 1.3, 1.2, 1.9, rahmen="Lack_Schwarz", sturz="keil", bank="Granit", durch=True) for x in (-7.6, -5.2, -2.8, 2.8, 5.2, 7.6)]; fenster_reihe(W, (-7.6, -5.2, -2.8, 0, 2.8, 5.2, 7.6), 5.4, 1.1, 1.8, rahmen="Lack_Schwarz", sturz="keil", bank="Granit"); W.bau(); koerper(b, t, h, "Granit", kante="Granit"); [gitterband(x - .65, x + .65, -.14, 1.2, 3.3, "Eisen", .16, False) for x in (-7.6, -5.2, -2.8, 2.8, 5.2, 7.6)]
    [k(-9.6 + i * 1.2, -9.0 + i * 1.2, -.1, .5, h + .3, h + 1.0, "Granit", .03) for i in range(17) if -9.6 + i * 1.2 < 9.2]; [(z(v * 9.0, .3, 0, h + 2.4, 1.0, "Granit", 1.0, 18), drehen(v * 9.0, .3, h + 2.4, [(1.25, 0), (1.25, .7), (1.0, .7)], "Granit", 18), turmhelm(v * 9.0, .3, h + 3.0, 1.0, 1.8, "Schieferdach", 18, "spitz")) for v in (-1, 1)]; k(-3.6, 3.6, -.2, 0, 3.5, 4.4, "Lack_Gruen", .03); schrift("ZOLLAMT", 0, -.24, 3.95, .6, "Gold", "Cinzel", .04, 1.4, fett=.014)
    with lage(0, -.3, 6.5 + 1.6): p = umriss(-.95, .95, -1.1, .9); platte(weich2([(-.95, .9), (.95, .9), (1.0, 0), (.6, -.8), (0, -1.25), (-.6, -.8), (-1.0, 0)][::-1]), -.08, .1, "Lack_Gruen"); rohr([(0, -.14, .65), (0, -.14, -.75)], .07, "Gold", 7); rohr([(-.6, -.14, -.25), (-.45, -.14, -.65), (0, -.14, -.85), (.45, -.14, -.65), (.6, -.14, -.25)], .08, "Gold", 7, True); rohr([(-.35, -.14, .35), (.35, -.14, .35)], .05, "Gold", 6)
    with lage(5.6, -2.6, 0): kx(-3.0, 0, 0, .35, .45, 1.05, "Lack_Gruen", .03); [k(-3.0 + i * .5, -2.5 + i * .5, -.06, .06, .95, 1.07, ("Lack_Rot", "Lack_Weiss")[i % 2]) for i in range(13)]; stoss(-3.2, -2.8, -.3, .3)
    with lage(-6.2, -2.4, 0): kx(0, 0, 0, 1.5, 1.5, 2.4, "Lack_Gruen", .03); k(-.5, .5, -.78, -.74, 1.1, 2.0, "Fensterlicht"); drehen(0, 0, 2.4, [(1.25, 0), (0, .7)], "Lack_Weiss", 4); stoss(-.8, .8, -.8, .8, 0, 2.6)
    T.Z.G.hoch = 13.6; aussenlicht(0, -1.8, 3.2, "kalt", 1.4); [aussenlicht(x, -1.8, 4.6, "kalt", 1.2) for x in (-6, 6)]; huelle(-b / 2, b / 2, 0, t, 5, ((0, 1.75),))
    raum(-8.6, 8.6, .6, 14.6, 4.2, "Estrich_Gruen", "Putz_Grau", "Lack_Creme", (1.3, "Lack_Gruen"), W, sims=None, fuss="Lack_Schwarz")
    with teil("innen"):
        k(-7.6, 7.6, 9.2, 10.0, 0, .95, "Lack_Gruen", .02); k(-7.7, 7.7, 9.1, 10.1, .95, 1.0, "Edelstahl", .01); stoss(-7.7, 7.7, 9.1, 10.1); [moebel(q, x, y, d) for q, x, y, d in (("Kisten_Stapel", -7.4, 4.0, 0), ("Kiste", -6.2, 3.4, 20), ("Fass", 7.6, 4.2, 0), ("Fass", 7.0, 4.8, 0), ("Palette_Voll", 6.6, 2.4, 0), ("Aktenschrank", -7.9, 13.9, 0), ("Aktenschrank", -7.3, 13.9, 0), ("Aktenschrank", -6.7, 13.9, 0), ("Schreibtisch", 3.8, 12.6, 0), ("Schreibtisch", -2.0, 12.6, 0), ("Stuhl", 3.8, 13.5, 0))]; moebel("Waage", -4.4, 9.6, 0, 1.0, 1.6); [k(x - .35, x + .35, 9.35, 9.8, 1.0, 1.35, "Leder", .04) for x in (5.2, 6.2)]; [k(-2.5 + v * .06, 0, 0, 0, 0, 0, "Eisen") for v in ()]; k(-2.4, 2.4, 14.5, 14.58, 1.4, 3.2, "Papier"); platte(weich2([(-2.0, 1.7), (-.8, 1.6), (.4, 2.0), (1.8, 1.7), (2.0, 2.6), (.6, 2.9), (-1.2, 2.8)]), 14.48, 14.5, "Lack_Tuerkis"); [moebel("Absperrung", -1.2 + i * 1.6 if False else x, 7.4, 0) for x in (-3.6, 3.6)]
    lampen("Lampe_Emaille", ((-5, 4.6), (0, 4.6), (5, 4.6), (-3, 9.8), (3, 9.8)), 4.2, "kalt", 1.4, 1.1, 1.3); theke_platz(0, 8.4, tief=2.4); mensch(4.6, 8.4, 90, "gast", "steht"); mensch(5.8, 10.8, -90, "personal", "schreibt"); klang("Halle"); tun(-6.2, 4.6, -90, "ansehen", "Durch die Ritzen einer Kiste sehen", "Deklariert als Orangen. Orangen ticken nicht.")


@ort("bank", 32, 30, 8, kamera=((-15.6, -24.6, 2.0), (0, 0, 7.6), 20), innen=((-10.8, 1.6, 1.9), (3, 18, 3.2), 17, (1.6, 6.4, 130)))
def bank():
    """Bank wie ein Tresor: schwere Rustika, acht Saeulen und statt eines Fensters eine runde Tresortuer ueber der Bronzetuer"""
    b, t, h = 29.0, 27.0, 13.0; W = Wand(-b / 2, b / 2, h, "Kalkstein", dick=.7); tuer(W, 0, 2.6, 4.0, stil="bronze", s="Bronze", fluegel=2, griff="Gold"); [fenster(W, x, 1.8, 1.6, 3.4, "bogen", "Bronze", (3, 5), True, bank="Kalkstein", sturz="bogen", vorhang=None) for x in (-12.4, -9.6, -6.8, 6.8, 9.6, 12.4)]; W.bau(); koerper(b, t, h, "Kalkstein", attika=1.0); quadern(-b / 2, b / 2, 0, 5.6, "Kalkstein", 1.0, .56, .12); [saeule(x, -.9, 0, 11.0, .62, "Kalkstein", "rippen") for x in (-13.2, -11.0, -8.2, -4.2, 4.2, 8.2, 11.0, 13.2)]
    k(-b / 2 - .2, b / 2 + .2, -1.7, 0, 11.0, 12.6, "Kalkstein", .05); k(-b / 2 - .5, b / 2 + .5, -2.0, 0, 12.6, 13.1, "Kalkstein", .05); zahnschnitt(-b / 2, b / 2, 12.6, "Kalkstein", .18, .26, .24) if False else None; schrift("HALDEN-BANK", 0, -1.76, 11.8, .95, "Bronze", "Cinzel", .08, 1.3, fett=.016)
    with lage(0, -.35, 7.7): tresor(2.4)
    stufen(-5, 5, 4); [(drehen(x, -4.4, 0, [(.6, 0), (.6, .2), (.3, .4), (.2, 1.3), (.7, 1.8), (.75, 1.95), (.6, 1.9)], "Bronze", 20), [kugel(x + .3 * math.cos(i * 1.6), -4.4 + .3 * math.sin(i * 1.6), 2.05, .22, "Feuer", sz=2.0, n=8, m=5) for i in range(5)], stoss(x - .6, x + .6, -5, -3.8), aussenlicht(x, -4.8, 2.9, "gold", 1.2)) for x in (-6.4, 6.4)]
    T.Z.G.hoch = 14.6; [aussenlicht(x, -2.6, 1.2, "gold", 1.4) for x in (-10, -3, 3, 10)]; aussenlicht(0, -3.8, 8.0, "gold", 1.8); huelle(-b / 2, b / 2, 0, t, 5, ((0, 2.4),))
    raum(-13.4, 13.4, .7, 19.6, 7.4, "Marmor_Weiss", "Marmor_Creme", "Lack_Creme", (1.5, "Marmor_Gruen"), W, [("h", -1.6, 1.6, 3.4)], sims="Gold", fuss=None); raum(-5.0, 5.0, 19.9, 25.8, 4.0, "Marmor_Schwarz", "Edelstahl", "Lack_Schwarz", None, None, [("v", -1.6, 1.6, 3.4)], sims=None, fuss=None)
    with teil("innen"):
        [saeule(x, y, 0, 7.4, .45, "Marmor_Gruen", "korinth") for x in (-9.4, 9.4) for y in (4.6, 9.6, 14.6)]; [k(-1.7, 1.7, 19.55, 19.95, 3.4, 3.5, "Gold")]
        for v in (-1, 1):  # Schalter links und rechts
            x = v * 6.4; k(x - .4, x + .4, 5.0, 16.4, 0, 1.1, "Marmor_Gruen", .02); k(x - .5, x + .5, 4.9, 16.5, 1.1, 1.17, "Marmor_Schwarz", .01); stoss(x - .5, x + .5, 4.9, 16.5); [k(x - .04, x + .04, 5.0 + i * 1.9 - .05, 5.05 + i * 1.9, 1.17, 2.5, "Gold") for i in range(7)]
            with lage(x, 10.7, 0, 90): [gitterband(-5.7 + i * 1.9 + .1, -5.7 + i * 1.9 + .65, 0, 1.17, 2.4, "Gold", .1, False) or gitterband(-5.7 + i * 1.9 + 1.25, -5.7 + i * 1.9 + 1.8, 0, 1.17, 2.4, "Gold", .1, False) for i in range(6)]; k(-5.7, 5.7, -.05, .05, 2.45, 2.55, "Gold")
        [(kx(0, y, .9, 2.0, .8, .07, "Marmor_Schwarz", .01), kx(0, y, 0, .4, .5, .9, "Bronze"), stoss(-1, 1, y - .4, y + .4), moebel("Tischlampe", 0, y, 0, .97)) for y in (6.4, 11.4)]; moebel("Kronleuchter", 0, 9, z_=7.4, gross=2.8); [moebel("Sessel", x, 2.0, 180) for x in (-11.6, -10.2, 10.2, 11.6)]
        with lage(2.9, 18.9, 1.8, -62): tresor(1.55, .5)
        for v in (-1, 1):
            with lage(v * 4.98, 22.8, 0, 90 * -v): [k(-2.6 + i * .52 + .02, -2.1 + i * .52, -.05, 0, .3 + j * .4, .68 + j * .4, "Edelstahl", .01) or kugel(-2.35 + i * .52, -.07, .49 + j * .4, .035, "Gold", n=6, m=4) for i in range(10) for j in range(8)]
        stoss(1.8, 3.9, 17.4, 19.6, 0, 3.4); kx(0, 23.4, 0, 1.8, 1.0, .85, "Edelstahl", .02); stoss(-.9, .9, 22.9, 23.9); [kx(-.6 + i * .24, 23.4 + (j - 1) * .26, .85 + q * .06, .2, .1, .055, "Gold", .01) for i in range(6) for j in range(3) for q in range(3 - abs(j - 1))]
    theke_platz(5.55, 9.75 + .0, 0, tief=1.9); [licht(x, y, 5.0, "gold", 2.0, 12) for x in (-7, 7) for y in (6, 14)]; licht(0, 9.4, 4.4, "gold", 2.2, 11); licht(0, 23, 3.2, "kalt", 1.4); [mensch(7.5, 5.95 + i * 1.9, 180, "personal", "schreibt") for i in (0, 4)]; [mensch(-7.5, 5.95 + i * 1.9, 0, "personal", "schreibt") for i in (1, 3)]; mensch(-5.4, 11.6, 180, "gast", "steht"); mensch(-2.6, 18.4, -90, "personal", "steht"); sitz(-10.2, 2.1, 90); klang("Halle")
    tun(0, 22.2, 90, "ansehen", "Die Goldbarren zählen", "Der Wachmann zählt mit. Und zwar dich.")


def tresor(r, dick=.35):
    """Runde Tresortuer mit Rad und Bolzen, Blick nach -y"""
    drehen(0, .1, 0, [(0, 0), (r * 1.18, 0), (r * 1.22, dick * .3), (r * 1.18, dick * .7), (r, dick * .8), (r, dick * 1.15), (r * .92, dick * 1.4), (r * .55, dick * 1.45), (r * .5, dick * 1.25), (0, dick * 1.25)], ["Bronze"] * 4 + ["Edelstahl"] * 3 + ["Gold"] + ["Edelstahl"], 44, (0, -1, 0)); y = .1 - dick * 1.45
    for i in range(16): a = 2 * PI * i / 16; drehen(r * 1.08 * math.cos(a), .1 - dick * .7, r * 1.08 * math.sin(a), [(0, .09), (.06 * r, .08), (.07 * r, 0)], "Gold", 8, (0, -1, 0))
    rohr([(r * .42 * math.cos(a), y - .22, r * .42 * math.sin(a)) for a in [2 * PI * i / 24 for i in range(24)]], .045 * r, "Gold", 7, zu=True); [rohr([(0, y - .2, 0), (r * .56 * math.cos(a), y - .22, r * .56 * math.sin(a))], .035 * r, "Gold", 6) for a in [2 * PI * i / 5 + .3 for i in range(5)]]; drehen(0, y + .1, 0, [(.10 * r, 0), (.10 * r, .34), (0, .4)], "Gold", 14, (0, -1, 0))


@ort("boerse", 34, 36, 8, kamera=((-16.6, -26, 2.0), (0, 0, 9.0), 20), innen=((-11.4, 1.8, 2.0), (3, 20, 4.0), 17, (1.6, 7.0, 130)))
def boerse():
    """Boerse: Glaskuppel ueber dunklem Sandstein, laufende Kurse als Leuchtband, Bulle und Baer aus Bronze vor dem Portal"""
    b, t, h = 31.0, 33.0, 12.0; W = Wand(-b / 2, b / 2, h, "Rotsandstein", dick=.6); [tuer(W, x, 2.2, 4.0, "bogen", stil="messing", s="Messing", fluegel=2, oben=1.1) for x in (-4.0, 0, 4.0)]; [schaufenster(W, x - 1.1, x + 1.1, 1.2, 4.6, "bogen", "Messing", 3, 3.0) for x in (-13, -10, -7.2, 7.2, 10, 13)]; fenster_reihe(W, (-13, -10, -7.2, -4, 0, 4, 7.2, 10, 13), 7.4, 1.6, 2.8, form="bogen", rahmen="Messing", sturz="bogen", bank="Rotsandstein"); W.bau(); koerper(b, t, h, "Rotsandstein"); quadern(-b / 2, b / 2, 0, 5.4, "Rotsandstein", .9, .5, .08); gesims(-b / 2, b / 2, h - .4, "Rotsandstein", "gross", .8, gross=1.4)
    k(-b / 2 - .1, b / 2 + .1, -.5, 0, 5.6, 6.7, "Lack_Schwarz", .03); schrift("WERFT 41 +2   KOHLE 18 -1   STAHL 77 +5   ZUCKER 9 -3", 0, -.52, 6.15, .52, "Neon_Gruen", "PressStart2P-Regular", .02, .9); schrift("BÖRSE", 0, -.5, 10.7, 1.0, "Gold", "Cinzel", .10, 1.5, fett=.016)
    n = 28; [rohr([(8.4 * math.cos(a) * math.cos(q), 13 + 8.4 * math.sin(a) * math.cos(q), h + .6 + 6.4 * math.sin(q)) for q in [PI / 2 * i / 8 for i in range(9)]], .07, "Messing", 5) for a in [2 * PI * i / 16 for i in range(16)]]; drehen(0, 13, h, [(8.7, 0), (8.7, .6), (8.3, .7), (7.8, 2.9), (6.0, 5.1), (3.2, 6.5), (0, 7.0)], ["Rotsandstein"] * 2 + ["Fensterlicht"] * 4, n); drehen(0, 13, h + 7.0, [(1.0, 0), (.9, .8), (1.1, .9), (0, 2.0)], "Kupferdach", 16); T.Z.G.hoch = 21.2
    [kx(x, -4.0, 0, 1.6, 3.2, .9, "Granit", .04) or stoss(x - .8, x + .8, -5.6, -2.4, 0, 2.5) for x in (-7.6, 7.6)]
    with lage(-7.6, -4.0, .9): bulle()
    with lage(7.6, -4.0, .9): baer()
    stufen(-6, 6, 4); [aussenlicht(x, -6.0, 3.2, "gold", 1.2) for x in (-7.6, 7.6)]; [aussenlicht(x, -2.2, 4.6, "gold", 1.5) for x in (-10, -3, 3, 10)]; aussenlicht(0, -2.4, 9.4, "gold", 1.6); huelle(-b / 2, b / 2, 0, t, 5, ((-4, 2.0), (0, 2.0), (4, 2.0)))
    raum(-14.4, 14.4, .6, 27.0, 9.0, "Parkett", "Putz_Creme", "Lack_Creme", (1.6, "Mahagoni"), W, sims="Gold")
    with teil("innen"):
        for cx, cy in ((-6.4, 10.4), (6.4, 10.4), (0, 16.0)):  # achteckige Haendlerstaende
            drehen(cx, cy, 0, [(1.7, 0), (1.7, 1.05), (1.8, 1.1), (1.8, 1.16), (1.35, 1.16), (1.35, 0)], ["Mahagoni"] * 2 + ["Messing"] * 2 + ["Mahagoni"], 8, glatt=20); rohr([(cx, cy, 0), (cx, cy, 3.6)], .07, "Messing", 8); [k(cx - .9, cx + .9, cy + v * .1 - .06, cy + v * .1 + .06, 2.5, 3.5, "Lack_Schwarz", .02) for v in (-1, 1)]; [schrift(q, cx, cy - .18, 3.2 - i * .3, .17, "Neon_Gruen" if i % 2 else "Neon_Orange", "PressStart2P-Regular", .01) for i, q in enumerate(("STAHL 77", "KOHLE 18", "WERFT 41"))]; stoss(cx - 1.75, cx + 1.75, cy - 1.75, cy + 1.75)
        k(-9.0, 9.0, 26.8, 26.95, 3.0, 7.4, "Lack_Schwarz", .03); [schrift(q, -4.4 + (i % 2) * 8.8, 26.76, 6.8 - (i // 2) * .75, .36, ("Neon_Gruen", "Neon_Rot")[i % 3 == 1], "PressStart2P-Regular", .01) for i, q in enumerate(("WERFT  41 +2", "KOHLE  18 -1", "STAHL  77 +5", "ZUCKER  9 -3", "BANK   63 +1", "GUMMI  12 -4", "TEE    30 +2", "FISCH  21 +0", "GAS    55 +6", "BIER   44 +1"))]; [saeule(x, y, 0, 9.0, .42, "Marmor_Rot", "korinth") for x in (-11.4, 11.4) for y in (5, 11.5, 18, 24)]; r = random.Random(8); [kx(r.uniform(-10, 10), r.uniform(3, 24), .001, .12, .18, .003, "Papier", 0, r.uniform(0, 180)) for _ in range(140)]; moebel("Kronleuchter", 0, 10.6, z_=9.0, gross=3.0); [moebel("Bank_Holz", x, y, d) for x, y, d in ((-13.6, 8, 90), (13.6, 8, -90), (-13.6, 15, 90), (13.6, 15, -90))]; uhr(0, 26.72, 8.2, .6, "Gold", (4, 28))
    theke(-4.2, 4.2, 22.6, 23.3, 1.1, "Mahagoni", "Marmor_Schwarz", 9); theke_platz(0, 21.9, tief=2.1); [licht(x, y, 5.6, "gold", 2.0, 13) for x in (-7, 7) for y in (6, 17)]; licht(0, 11, 5.4, "gold", 2.2, 12); licht(0, 24.6, 5.0, "gruen", .8); [mensch(x, y, a, "gast", w) for x, y, a, w in ((-6.6, 8.0, 90, "redet"), (-4.0, 10.0, 180, "redet"), (4.0, 10.8, 0, "schaut"), (6.8, 12.8, -90, "redet"), (1.0, 13.6, 90, "schaut"), (-2.6, 5.6, 40, "tippt"))]; klang("Boerse"); sitz(-13.4, 7.6, 0, .45)
    tun(0, 20.0, 90, "ansehen", "Die Kurse beobachten", "Fisch bleibt gleich. Auf Fisch ist Verlass.")


def bulle():
    s = "Bronze"; kugel(0, .3, .95, .48, s, sx=.85, sy=2.0, sz=1.0, n=16, m=10); kugel(0, -.55, 1.1, .46, s, sx=.95, sz=1.1, n=14, m=8); rohr([(0, -.7, 1.1), (0, -1.15, .85)], [.34, .24], s, 10); kugel(0, -1.3, .75, .24, s, sy=1.4, n=12, m=8); [rohr([(v * .15, -1.2, .92), (v * .45, -1.35, 1.0), (v * .5, -1.6, 1.25)], [.06, .05, .01], "Gold", 7, True) for v in (-1, 1)]; [rohr([(v * .26, y, .8), (v * .28, y + d, .4), (v * .28, y + d * .5, .03)], [.17, .10, .09], s, 8, True) for v, y, d in ((-1, -.6, -.25), (1, -.6, .1), (-1, 1.0, .2), (1, 1.0, -.1))]; rohr([(0, 1.2, 1.2), (0, 1.5, 1.5), (.2, 1.4, 1.8)], [.05, .035, .05], s, 6, True)


def baer():
    s = "Bronze"; kugel(0, .3, .85, .52, s, sx=.9, sy=1.7, sz=1.0, n=16, m=10); kugel(0, -.4, 1.05, .45, s, n=14, m=8); kugel(0, -.95, 1.25, .30, s, n=14, m=8); kugel(0, -1.22, 1.17, .15, s, sy=1.3, n=10, m=6); [kugel(v * .22, -.85, 1.50, .09, s, n=8, m=5) for v in (-1, 1)]; [rohr([(v * .30, y, .8), (v * .33, y + d, .4), (v * .33, y + d * .6 - .05, .05)], [.20, .15, .13], s, 8, True) for v, y, d in ((-1, -.5, -.2), (1, -.5, .1), (-1, .9, .1), (1, .9, -.1))]


@ort("casino", 30, 30, 8, kamera=((-14.6, -23.4, 2.0), (0, 0, 8.0), 20), innen=((-10.0, 1.6, 1.9), (3, 17, 2.4), 17, (1.6, 6.4, 130)))
def casino():
    """Casino Meridian: ein riesiges leuchtendes Rouletterad als Front, Gold und Rot, Vordach aus Licht, Karten-Neon"""
    b, t, h = 27.0, 27.0, 12.0; W = Wand(-b / 2, b / 2, h, "Lack_Pflaume", dick=.5); [tuer(W, x, 2.2, 3.0, art="schiebe", stil="messing", s="Gold", fluegel=2, oben=.6) for x in (-2.6, 2.6)]; W.bau(); koerper(b, t, h, "Putz_Schwarz", kante="Gold"); R = 5.0
    with lage(0, -.2, 9.6):
        m = 74; f = [("Lack_Gruen" if i % 37 == 0 else ("Lack_Rot" if i % 2 else "Lack_Schwarz")) for i in range(37)]; e = [(r * math.cos(2 * PI * i / 37), 0, r * math.sin(2 * PI * i / 37)) for r in (R * .62, R * .92) for i in range(37)]; drehen(0, .2, 0, [(0, .3), (R * .62, .42), (R * .62, .5), (R * .93, .5), (R * .93, .7), (R * 1.04, .74), (R * 1.08, .5), (R * 1.04, 0)], ["Mahagoni", "Gold", "Lack_Schwarz", "Gold", "Gold", "Gold", "Gold"], 74, (0, -1, 0))
        [platte([(r * math.cos(a), r * math.sin(a)) for a, r in ((a0, R * .63), (a0 + d, R * .63), (a0 + d, R * .92), (a0, R * .92))][::-1], -.36, -.30, f[i]) for i, a0, d in [(i, 2 * PI * i / 37 + .01, 2 * PI / 37 - .02) for i in range(37)]]; [kugel(R * 1.05 * math.cos(2 * PI * i / 48), -.62, R * 1.05 * math.sin(2 * PI * i / 48), .085, "Gluehbirne", n=8, m=5) for i in range(48)]; [rohr([(0, -.45, 0), (R * .5 * math.cos(a), -.5, R * .5 * math.sin(a))], [.12, .07], "Gold", 8) or kugel(R * .5 * math.cos(a), -.5, R * .5 * math.sin(a), .2, "Gold", n=12, m=8) for a in [PI / 4 + PI / 2 * i for i in range(4)]]; drehen(0, 0, 0, [(.8, .2), (.6, .7), (.3, .95), (.36, 1.1), (0, 1.25)], "Gold", 24, (0, -1, 0)); kugel(R * .77 * math.cos(1.1), -.5, R * .77 * math.sin(1.1), .16, "Milchlicht")
    v = [(-7.4, 0), (-7.4, -2.6), (-5.6, -4.4), (5.6, -4.4), (7.4, -2.6), (7.4, 0)]; platte(v, 3.55, 3.7, "Gold", "xy"); platte(v, 3.7, 4.75, "Lack_Rot", "xy"); platte(einzug(v, -.12), 4.75, 4.9, "Gold", "xy"); [birnen([(a, c, q) for a, c in einzug(v, -.10)], abstand=.28) for q in (3.62, 4.82)]; [birnen([(-6.4, -.6 - j * .6, 3.52), (6.4, -.6 - j * .6, 3.52)], abstand=.6) for j in range(6)]; schrift("CASINO MERIDIAN", 0, -4.48, 4.22, .78, "Neon_Gelb", "Limelight-Regular", .06, 1.05); [saeule(x, -3.9, 0, 3.55, .16, "Gold", "gedreht") for x in (-5.4, 5.4)]
    for i, (x, s) in enumerate(((-11.4, "Neon_Rot"), (-9.0, "Neon_Weiss"), (9.0, "Neon_Weiss"), (11.4, "Neon_Rot"))):  # Kartenfarben
        with lage(x, -.12, 4.0): farbe_neon(i, s, .8)
    [neon([(x, 6.0), (x, 11.6)], "Neon_Gelb", .04, -.1) for x in (-12.9, -12.6, 12.6, 12.9)]; k(-1.4, 1.4, -7.4, 0, 0, .015, "Laeufer_Rot"); [moebel("Absperrung", x, y, 90) for x in (-1.9, 1.9) for y in (-6.6, -5.0)]; T.Z.G.hoch = 15; aussenlicht(0, -5.6, 8.6, "gold", 2.4); aussenlicht(0, -2.4, 3.2, "gold", 1.8); [aussenlicht(x, -2.4, 4.4, "rot", 1.2) for x in (-10, 10)]; huelle(-b / 2, b / 2, 0, t, 5, ((-2.6, 2.0), (2.6, 2.0)))
    raum(-12.4, 12.4, .5, 22.6, 5.6, "Laeufer_Rot", "Tapete_Schwarz", "Lack_Creme", (1.2, "Mahagoni"), W, sims="Gold", fuss="Gold")
    with teil("innen"):
        [moebel("Roulette", x, 9.4, 90) for x in (-4.6, 4.6)]; [moebel("Kartentisch", x, y) for x, y in ((-5.2, 14.2), (0, 14.0), (5.2, 14.2), (0, 7.6))]; [moebel("Einarmiger", -12.0, 3.4 + i * .9, 90) for i in range(14)]; [moebel("Einarmiger", -8.6 + i * .9, 22.2, 0) for i in range(5)]; [moebel("Barregal", 12.15, 6.4 + i * 2.1, -90) for i in range(4)]; [moebel("Hocker", 9.5, 6.0 + i * 1.0, -90) for i in range(8)]; [saeule(x, y, 0, 5.6, .30, "Marmor_Rot", "korinth") for x in (-8.4, 8.4) for y in (4.0, 17.6)]; [moebel("Palme", x, 1.4) for x in (-8, 8)]
    theke(10.1, 10.7, 5.6, 13.8, 1.08, "Mahagoni", "Marmor_Schwarz", 9, "x-", "Gold"); theke_platz(9.35, 14.0 - .6 + .0, 0, tief=1.85) if False else theke_platz(9.4, 13.7, 0, tief=1.75); lampen("Kronleuchter", ((-4.6, 9.4), (4.6, 9.4), (0, 15)), 5.6, "gold", 2.2, 1.1, 1.7); licht(-10.4, 8, 3, "gold", 1.4); licht(10.4, 9, 3, "gold", 1.2); licht(0, 3.4, 3.8, "gold", 1.4)
    [mensch(x, y, a, "personal", "bedient") for x, y, a in ((-3.2, 9.4, 180), (6.0, 9.4, 180), (0, 15.0, -90))]; [mensch(x, y, a, "gast", "spielt") for x, y, a in ((-6.0, 8.8, 0), (-6.0, 10.0, 0), (3.2, 9.0, 0), (-11.2, 5.2, 180), (-11.2, 8.8, 180), (-.9, 12.9, 80), (.9, 12.9, 100))]; sitz(9.5, 7.0, 0, .78, "gast"); sitz(9.5, 9.0, 0, .78); klang("Casino")
    tun(3.2, 10.2, 0, "ansehen", "Der Kugel zusehen", "Siebzehn. Du hättest siebzehn gesagt. Alle hätten."); tun(9.3, 11.0, 0, "trinken", "Einen Drink nehmen", "Das Haus spendiert. Das Haus verliert nie.")


def farbe_neon(i, s, g):
    p = [[(0, .9), (.75, 0), (0, -.9), (-.75, 0)], [(0, -.9), (.35, -.3), (.8, .15), (.6, .75), (.15, .7), (0, .4), (-.15, .7), (-.6, .75), (-.8, .15), (-.35, -.3)], [(0, .95), (.45, .35), (.8, -.15), (.55, -.6), (.12, -.4), (.3, -.95), (-.3, -.95), (-.12, -.4), (-.55, -.6), (-.8, -.15), (-.45, .35)], [(-.25, -.95), (.25, -.95), (.1, -.4), (.45, -.55), (.8, -.2), (.65, .2), (.25, .15), (.45, .5), (.25, .9), (-.25, .9), (-.45, .5), (-.25, .15), (-.65, .2), (-.8, -.2), (-.45, -.55), (-.1, -.4)]][i]; p = [(a * g, 2.2 + c * g) for a, c in p]; neon(p, s, .04, -.05, zu=True); platte(p if i == 0 or True else p, -.02, 0, "Lack_Rot" if s == "Neon_Rot" else "Lack_Schwarz") if i == 99 else None; ring_(umriss(-1.0, 1.0, .9, 3.5), .05, -.06, 0, "Gold")


@ort("botschaft", 26, 22, 8, kamera=((-12.8, -21, 2.0), (0, 0, 5.6), 21), begehbar=False, grund="Residenz mit Wache, kein Publikumsverkehr")
def botschaft():
    """Weisse Residenz hinter hohem Eisenzaun, blaue Laeden, zwei Wachhaeuschen, Fahne auf dem Balkon"""
    b, t, h = 21.0, 14.0, 9.4
    with lage(0, 5.0, 0):
        W = Wand(-b / 2, b / 2, h, "Putz_Weiss"); tuer(W, 0, 1.9, 2.8, "bogen", stil="kassette", s="Lack_Blau", griff="Gold", fluegel=2, oben=.8); xs = (-9, -6.4, -3.8, 3.8, 6.4, 9); [fenster(W, x, zz, 1.2, 2.3, rahmen="Lack_Weiss", teile=(2, 4), sturz="dach" if zz < 4 else "keil", bank="Sandstein") for x in xs for zz in (1.0, 5.8)]; fenster(W, 0, 5.6, 1.7, 2.7, "bogen", "Lack_Weiss", (2, 4), True, bank=None, sturz="bogen"); W.bau(); koerper(b, t, h, "Putz_Weiss", dach=None, attika=0); dach_walm(b, t, h, 3.4, "Schieferdach"); [k(x + v * .95 - .28, x + v * .95 + .28, -.07, 0, zz, zz + 2.3, "Lack_Blau", .01) for x in xs for zz in (1.0, 5.8) for v in (-1, 1)]; balkon(0, 5.3, 4.2, 1.6, "Sandstein"); [saeule(x, -1.5, 0, 5.1, .22, "Sandstein", "korinth") for x in (-1.9, 1.9)]; fahne(0, 7.2, "Tuch_Blau", "Tuch_Gold", 2.6, 2.4, "Gold"); gesims(-b / 2, b / 2, h - .2, "Sandstein", "gross", .5); [gaube(x, h + .4, .3, 1.1, 1.3) for x in (-6, 0, 6)]; [laterne(x, 2.6, -.05) for x in (-1.5, 1.5)]; aussenlicht(0, -2.4, 4.4, "gold", 1.6); [aussenlicht(x, -2.0, 1.0, "gold", 1.2) for x in (-7, 7)]; stoss(-b / 2, b / 2, 0, t, 0, 5)
    for v in (-1, 1): k(v * 2.4, v * 12.6, -.18, .18, 0, .7, "Sandstein", .03); gitterband(min(v * 2.6, v * 12.4), max(v * 2.6, v * 12.4), 0, .7, 2.9, "Eisen", .18); [kx(v * q, 0, 0, .6, .6, 3.2, "Sandstein", .03) or kugel(v * q, 0, 3.4, .28, "Gold" if q < 3 else "Sandstein", n=14, m=8) for q in (2.4, 7.4, 12.4)]; stoss(min(v * 2.1, v * 12.7), max(v * 2.1, v * 12.7), -.3, .3, 0, 3); wachhaus(v * 3.6, -1.2); buesche(min(v * 3.4, v * 11.4), max(v * 3.4, v * 11.4), 3.6, 4.6, 0, 1.1, saat=v + 4)
    [gitterband(-2.0 + i * 2.0 + .02, -.0 + i * 2.0 - .02, 0, .05, 2.9, "Eisen", .16) for i in range(2)]; schrift("BOTSCHAFT", 0, 4.62, 5.16, .0001 or .3, "Gold", tief=.02) if False else None; k(-7.0, -5.0, -.24, -.18, 1.3, 2.2, "Gold", .02); schrift("BOTSCHAFT", -6.0, -.27, 1.75, .24, "Lack_Schwarz", "Cinzel", .02, fett=.006); stoss(-2.1, 2.1, -.1, .1, 0, 3); T.Z.G.hoch = 14; [mensch(v * 3.6, -1.75 - .4, -90, "personal", "steht") for v in (-1, 1)]; aussenlicht(0, -1.6, 3.4, "gold", .8)


def wachhaus(x, y):
    with lage(x, y, 0): [k(v * .55 - .05, v * .55 + .05, -.5, .5, 0, 2.3, "Streif_Blau") for v in (-1, 1)]; k(-.6, .6, .42, .5, 0, 2.3, "Streif_Blau"); drehen(0, 0, 2.3, [(.92, 0), (.86, .08), (0, .75)], "Lack_Blau", 4); kugel(0, 0, 3.05, .08, "Gold", n=8, m=5); stoss(-.6, -.5, -.5, .5); stoss(.5, .6, -.5, .5); stoss(-.6, .6, .4, .5)
