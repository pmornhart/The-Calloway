"""Die uebrigen Laeden, jeder in seinem eigenen Haus"""
from gemeinsam import *  # noqa: F401,F403
from gemeinsam import PI, k, kx, z, kugel, drehen, rohr, platte, lage, teil
import random
import orte_teile as T
from orte_teile import flaechen


@ort("reiher", 11, 12, 2, reihe=True, kamera=((-5.0, -11, 1.8), (.3, 0, 4.3), 22), innen=((-4.2, 1.0, 1.75), (2, 8, 1.4), 18, (1.0, 3.6, 130)))
def reiher():
    """Altes Klinkerhaus mit blauer Holzfront, ein grosser blauer Neonreiher steht auf einem Bein ueber der Tuer"""
    b, t, h = 10.6, 11.6, 8.2; W = Wand(-b / 2, b / 2, h, "Klinker_Rot")
    tuer(W, 0, 1.3, 2.6, stil="gitter", s="Lack_Blau", oben=.4); schaufenster(W, -4.7, -1.2, .9, 2.75, "eckig", "Lack_Blau", 4, 2.2, bruest="Lack_Blau"); schaufenster(W, 1.2, 4.7, .9, 2.75, "eckig", "Lack_Blau", 4, 2.2, bruest="Lack_Blau")
    for x in (-3.9, 3.9): fenster(W, x, 4.2, 1.0, 1.7, "korb", sturz="bogen"); fenster(W, x, 6.4, 1.0, 1.2, "korb", sturz="bogen")
    W.bau(); koerper(b, t, h, "Klinker_Rot"); k(-b / 2, b / 2, -.16, 0, 2.85, 3.45, "Lack_Blau", .02); gesims(-b / 2, b / 2, 3.45, "Lack_Blau", "klein", .2); gesims(-b / 2, b / 2, h - .1, "Klinker_Braun", "kehle", .2); schrift("Zum Blauen Reiher", 0, -.20, 3.15, .36, "Gold", "Lobster-Regular", .04)
    for x in (-5.05, -.9, .9, 5.05): pilaster(x, 0, 2.85, .28, "Lack_Blau", .08, True)
    n = "Neon_Blau"; y = -.22  # der Reiher
    neon([(.10, 3.75), (.05, 4.6), (.0, 5.25)], n, .035, y); neon([(.10, 3.75), (.35, 3.72)], n, .03, y); neon([(-.25, 5.3), (-.62, 4.75), (-.18, 4.62), (-.05, 5.1)], n, .025, y)
    neon([(1.35, 4.85), (.75, 5.25), (.1, 5.25), (-.55, 5.55), (-.75, 6.0), (-.4, 6.3), (.2, 6.05), (.75, 5.65), (1.35, 4.85)], n, .04, y, True); neon([(-.70, 5.95), (-1.0, 6.45), (-.70, 6.95), (-.42, 7.35), (-.62, 7.72), (-.95, 7.66)], n, .045, y, True); neon([(-.95, 7.74), (-1.75, 7.48), (-.92, 7.56)], "Neon_Orange", .03, y); neon([(-.60, 7.76), (-.15, 7.72), (.25, 7.50)], n, .03, y, True); kugel(-.80, y - .02, 7.66, .045, "Neon_Gelb", n=8, m=5); neon([(.05, 5.75), (.55, 5.45), (1.05, 5.05)], "Neon_Tuerkis", .025, y, True)
    for i in range(3): neon([(-1.0 + i * .2, 3.66 - i * .03), (-.3, 3.60 - i * .03), (.4, 3.66 - i * .03), (1.1 - i * .2, 3.60 - i * .03)], "Neon_Tuerkis", .015, -.24, True)
    laterne(-2.9 - 2.15, 2.3, -.12); laterne(5.05, 2.3, -.12); aussenlicht(-.6, -1.4, 6.2, "blau", 1.3); moebel("Fass", 4.6, -.5); huelle(-b / 2, b / 2, 0, t, tueren=((0, 1.15),))
    raum(-5.0, 5.0, .3, 9.4, 3.4, "Dielen_Dunkel", "Tapete_Petrol", "Lack_Creme", (1.3, "Nussholz"), W, [("h", 3.5, 4.8, 2.14)]); innentuer(3.5, 4.8, 9.4, 9.55, 2.14, "Lack_Blau"); raum(1.4, 5.0, 9.55, 11.3, 2.7, "Schach_Blau", "Kachel_Weiss", w=None, offen=[("v", 3.5, 4.8, 2.14)], sims=None)
    theke(-4.0, 1.6, 6.6, 7.2, s="Nussholz", felder=6); theke_platz(.9, 5.95, tief=1.9); waren(-3.6, .4, 6.9, 1.1, 6)
    with teil("innen"):
        moebel("Barregal", -2.8, 9.1); moebel("Barregal", -.7, 9.1); moebel("Zapfen", -1.0, 6.9, 0, 1.1); [moebel("Hocker", -3.6 + i * .9, 6.05) for i in range(5)]; moebel("Klavier", 4.55, 3.6, -90); moebel("Hocker_Holz", 3.7, 3.6); moebel("Garderobe", 4.5, 1.6)
        for y_ in (1.75, 4.1): moebel("Sofa", -4.5, y_, 90); moebel("Tisch_Eck", -3.6, y_, 90)
        for i, (x, y_) in enumerate(((-1.5, 9.36), (1.7, 9.36))): moebel("Wandbild", x + .9, y_, 0, 2.5) if i else None
        kx(2.0, 10.6, 0, .9, 1.0, .9, "Edelstahl", .02); stoss(1.55, 2.45, 10.1, 11.1); moebel("Kisten_Stapel", 3.0, 10.9, gross=.7)
        with lage(4.98, 6.6, 1.6, -90): ring_(umriss(-.55, .55, 0, 1.2), .06, -.05, 0, "Gold"); platte([(-.5, .05), (.5, .05), (.5, 1.15), (-.5, 1.15)], -.03, -.02, "Tuch_Petrol"); neon([(-.1, .2), (-.05, .6), (.2, .7), (-.15, .85), (-.1, 1.0), (-.3, .98)], "Lack_Creme", .012, -.04, True)
        for y_, name in ((8.35, "BÜRO"), (5.18, "PRIVAT")):  # die beiden Tueren zu Lucians Zimmern
            with lage(4.93, y_, 0, -90):
                k(-.46, .46, -.055, .06, 0, 2.10, "Nussholz", .008); [k(-.46 + .10 + i * .40, -.46 + .42 + i * .40, -.075, -.05, z0, z1, "Nussholz", .012) for i in (0, 1) for z0, z1 in ((.18, .92), (1.06, 1.94))]
                for v in (-1, 1): k(v * .53 - .065, v * .53 + .065, -.105, .06, 0, 2.16, "Eiche", .012)
                k(-.64, .64, -.125, .06, 2.16, 2.30, "Eiche", .016); k(-.27, .27, -.090, -.07, 1.62, 1.78, "Gold", .005); schrift(name, 0, -.100, 1.70, .10, "Lack_Schwarz", "Cinzel", .012, fett=.004)
                kugel(.36, -.115, 1.02, .030, "Gold", n=12, m=8); k(.325, .395, -.082, -.05, .93, 1.13, "Gold", .004)
    lampen("Lampe_Stoff", ((-3.6, 1.75), (-3.6, 4.1), (.5, 3.2)), 3.4); lampen("Lampe_Emaille", ((-2.4, 6.9), (.4, 6.9)), 3.4, "gold", .8); licht(3.2, 10.4, 2.3, "weiss", .4, 4)
    tisch(1.4, 2.6, wer="gg"); sitz(-4.4, 1.75, 0, .47, "gast"); sitz(-4.4, 4.1, 0); sitz(-2.7, 6.05, 90, .78, "gast"); sitz(-.9, 6.05, 90, .78); mensch(3.75, 3.6, 0, "gast", "spielt"); klang("Bar")
    tun(0, 6.0, 90, "trinken", "Ein Glas trinken", "Der erste schmeckt nach Regen, der zweite nach Zuhause."); tun(3.6, 4.7, -60, "hoeren", "Dem Klavier zuhören", "Eine Taste fehlt. Er spielt um sie herum."); tun(4.45, 8.35, 0, "buero", "In dein Büro"); tun(4.45, 5.18, 0, "schlafzimmer", "In dein Schlafzimmer")


@ort("schneiderei", 10, 12, 2, reihe=True, kamera=((-5.2, -10.8, 1.8), (.2, 0, 4.4), 22), innen=((-3.9, 1.1, 1.75), (1.8, 7, 1.4), 18, (1.0, 3.6, 150)))
def schneiderei():
    """Dunkelgruenes Stadthaus mit Messing: eine riesige Schere und ein Garnknaeuel am Haus, gestreifte Markisen"""
    b, t, h = 9.6, 11.6, 9.2; W = Wand(-b / 2, b / 2, h, "Klinker_Schwarz")
    tuer(W, 0, 1.3, 2.7, stil="kassette", s="Lack_Gruen", oben=.4); schaufenster(W, -4.4, -1.1, .6, 2.85, "eckig", "Lack_Gruen", 1); schaufenster(W, 1.1, 4.4, .6, 2.85, "eckig", "Lack_Gruen", 1)
    for x in (-3.2, 0, 3.2): fenster(W, x, 4.4, 1.2, 1.9, rahmen="Lack_Creme", sturz="dach", bank="Sandstein"); fenster(W, x, 7.1, 1.1, 1.3, rahmen="Lack_Creme", bank="Sandstein")
    W.bau(); koerper(b, t, h, "Klinker_Schwarz"); k(-b / 2, b / 2, -.14, 0, 2.95, 3.55, "Lack_Gruen", .02); gesims(-b / 2, b / 2, 3.55, "Lack_Gruen", "klein", .2); gesims(-b / 2, b / 2, h - .2, "Sandstein", "gross", .3); schrift("HERRENAUSSTATTER FALTER", 0, -.18, 3.25, .27, "Gold", "Cinzel", .03, 1.05, fett=.008)
    for v in (-1, 1): k(v * .75, v * b / 2, -.08, 0, 0, .55, "Marmor_Gruen", .02); markise(min(v * 1.0, v * 4.5), max(v * 1.0, v * 4.5), 2.95, 1.0, "Streif_Gruen", .45, y=-.14)
    with lage(1.62, -.16, 6.55, neig=24):  # Schere und Faden
        for v in (-1, 1):
            with lage(0, .01 * v, 0, neig=v * 13): platte([(-.05, -.1), (.07, -.1), (.10, .9), (.0, 1.75), (-.03, .9)], -.03, .02, "Edelstahl"); rohr([(.02 + .24 * math.sin(a) + v * .10, 0, -.62 + .36 * math.cos(a)) for a in [2 * PI * i / 14 for i in range(14)]], .05, "Gold", 7, zu=True); rohr([(.02, 0, -.08), (v * .06, 0, -.3)], .05, "Gold", 6)
        drehen(0, -.05, 0, [(0, .02), (.07, .015), (.08, 0)], "Gold", 12, (0, -1, 0))
    aussenlicht(0, -1.5, 5.6, "gold", .6); aussenlicht(0, -.9, 2.5, "gold", .6); huelle(-b / 2, b / 2, 0, t, tueren=((0, 1.15),))
    raum(-4.5, 4.5, .3, 9.0, 3.5, "Parkett_Dunkel", "Tapete_Schwarz", "Lack_Creme", (1.2, "Mahagoni"), W, [("h", -3.9, -2.5, 2.4)]); raum(-4.5, .5, 9.15, 11.3, 2.8, "Laeufer_Gruen", "Tapete_Petrol", offen=[("v", -3.9, -2.5, 2.4)])
    with teil("innen"):
        for v in (-1, 1):
            schaukasten(W, v * 1.1, v * 4.4, .8, .35, "Mahagoni"); [bueste(v * (1.7 + i * 1.05), .75, .35, ("Tuch_Blau", "Lack_Grau", "Tuch_Schwarz")[i]) for i in range(3)]
        moebel("Laden_Kleiderwand", 4.45, 3.6, 0) if False else None; stoffwand(4.48, 4.2, 5.2, -90); stoffwand(1.6, 8.98, 5.2); moebel("Laden_Kleiderstaender", -1.3, 7.8); k(-1.2, 1.4, 5.3, 6.3, .0, .92, "Mahagoni", .02); k(-1.3, 1.5, 5.2, 6.4, .92, .97, "Nussholz", .01); stoss(-1.3, 1.5, 5.2, 6.4)
        platte([(-.8, 5.5), (.5, 5.45), (.7, 6.1), (-.6, 6.2)], .97, .985, "Lack_Grau", "xy"); rohr([(.6, 5.6, .985), (.9, 5.9, 1.0), (1.3, 5.6, .985)], .012, "Lack_Gelb", 5, True); moebel("Kasse", 1.2, 6.05, 0, .97); z(-3.2, 3.2, 0, .16, .75, "Mahagoni", n=28); stoss(-3.7, -2.7, 2.7, 3.7, 0, .16); [spiegel(-4.46, y, 90) for y in (2.1, 3.2, 4.3)]; moebel("Sessel", -3.6, 6.4, 90); moebel("Tischlampe", -4.1, 5.4, 0, .5); kx(-4.1, 5.4, 0, .5, .5, .5, "Mahagoni", .02)
        falten(-3.2, 9.07, 0, 2.4, .5, "Tuch_Gruen"); spiegel(-1.8, 11.28, 0); moebel("Hocker_Holz", -3.9, 10.6)
    lampen("Kronleuchter", ((0, 3.4),), 3.5, "warm", 2.6); lampen("Lampe_Emaille", ((0, 5.8),), 3.5, "weiss", 1.8); licht(-3.4, 5.4, 2.7, "warm", 1.4); licht(3.2, 5.6, 2.7, "warm", 1.4); licht(-2.6, 10.2, 2.4, "warm", 1.0, 5); theke_platz(.2, 4.5, tief=2.4); [auslage(4.0, 2.4 + i * .62, 1.35, 180) for i in range(6)]
    mensch(-3.2, 3.2, 180, "gast", "schaut"); sitz(-3.5, 6.4, 0); klang("Laden"); tun(-2.3, 3.2, 180, "ansehen", "Vor dem dreifachen Spiegel stehen", "Drei Lucians. Alle drei brauchen einen kürzeren Ärmel.")


def bueste(x, y, z_, s, hemd="Lack_Weiss"):
    """Schneiderbueste mit Sakko, Blick nach -y"""
    drehen(x, y, z_, [(0, 0), (.16, 0), (.15, .03), (.02, .06), (.018, .75)], "Mahagoni", 12)
    with lage(x, y, z_ + .72): drehen(0, 0, 0, [(0, 0), (.17, .02), (.175, .10), (.155, .28), (.19, .46), (.21, .60), (.16, .70), (.07, .745), (.055, .80), (0, .81)], [s] * 7 + ["Leinen"] * 2, 18) if False else T.flaechen([(r * q * math.cos(a), r * p * math.sin(a), hh) for r, hh, q, p in ((.17, 0, 1, .7), (.175, .12, 1, .7), (.16, .30, 1, .68), (.20, .46, 1.05, .66), (.215, .60, 1.05, .6), (.17, .69, 1.0, .55), (.065, .74, 1, 1), (.055, .82, 1, 1)) for a in [2 * PI * i / 18 for i in range(18)]], [(j * 18 + i, j * 18 + (i + 1) % 18, j * 18 + 18 + (i + 1) % 18, j * 18 + 18 + i) for j in range(7) for i in range(18)] + [tuple(range(126, 144))], [s] * 90 + ["Leinen"] * 37, 60); platte([(-.05, .70), (.05, .70), (.0, .36)], -.150, -.135, hemd); platte([(-.018, .70), (.018, .70), (.022, .50), (0, .44), (-.022, .50)], -.158, -.150, "Tuch_Rot"); [platte([(v * .05, .72), (v * .10, .64), (v * .012, .36)], -.158, -.140, s) for v in (-1, 1)]


def stoffwand(x, y, b, dreh=0, s="Mahagoni"):
    """Regal mit Stoffballen"""
    with lage(x, y, 0, dreh):
        k(-b / 2, b / 2, -.04, 0, 0, 2.7, s); stoss(-b / 2, b / 2, -.45, 0, 0, 2.6); k(-b / 2 - .04, b / 2 + .04, -.48, 0, 2.7, 2.85, s, .02); r = random.Random(7); n = round(b / 1.3); st = ["Tuch_Blau", "Lack_Grau", "Tuch_Schwarz", "Tuch_Petrol", "Tuch_Gruen", "Tuch_Creme", "Tuch_Pflaume", "Lack_Braun"]
        for i in range(n + 1): q = -b / 2 + b * i / n; k(q - .025, q + .025, -.45, 0, 0, 2.7, s)
        for h in (.02, .68, 1.34, 2.0):
            k(-b / 2, b / 2, -.45, 0, h, h + .03, s)
            for i in range(n):
                for j in range(6): q = -b / 2 + b * i / n + .12 + j * (b / n - .2) / 5.6; g = .075 * r.uniform(.8, 1.1); drehen(q, -.42, h + .03 + g, [(0, 0), (g, 0), (g, .38), (0, .38)], r.choice(st), 9, (0, 1, 0)); drehen(q, -.42, h + .03 + g * 2.9, [(0, 0), (g, 0), (g, .38), (0, .38)], r.choice(st), 9, (0, 1, 0)) if r.random() < .8 else None


@ort("schuhhaus", 10, 12, 2, reihe=True, kamera=((-5.2, -10.8, 1.8), (.2, 0, 4.0), 23), innen=((-3.8, 1.4, 1.75), (1.8, 7, 1.3), 18, (1.2, 3.8, 150)))
def schuhhaus():
    """Backsteinhaus mit gruenem Vorbau: ein goldener Riesenschuh steht auf dem Vordach, Stufengiebel"""
    b, t, h = 9.6, 11.6, 6.6; W = Wand(-b / 2, b / 2, h, "Klinker_Violett", oben=[(4.8, 6.6), (3.6, 6.6), (3.6, 7.6), (2.4, 7.6), (2.4, 8.6), (1.2, 8.6), (1.2, 9.4), (-1.2, 9.4), (-1.2, 8.6), (-2.4, 8.6), (-2.4, 7.6), (-3.6, 7.6), (-3.6, 6.6), (-4.8, 6.6)])
    tuer(W, 0, 1.3, 2.6, stil="glas", s="Lack_Creme", oben=.4); schaufenster(W, -4.4, -1.1, .45, 2.8, "korb", "Lack_Creme", 3); schaufenster(W, 1.1, 4.4, .45, 2.8, "korb", "Lack_Creme", 3)
    for x in (-3.0, 0, 3.0): fenster(W, x, 4.6 if x else 5.3, 1.0, 1.5, "bogen", "Lack_Creme", sturz="bogen", bank="Kalkstein")
    W.bau(); koerper(b, t, h, "Klinker_Violett", attika=0, dach=None); dach_sattel(b - .1, t - .4, h, 2.5, "Ziegeldach", y=.35, laengs=True, giebel="Klinker_Violett", ueber=.1)
    for x0, x1, q in ((-4.85, -3.55, 6.6), (-3.65, -2.35, 7.6), (-2.45, -1.15, 8.6), (-1.25, 1.25, 9.4), (1.15, 2.45, 8.6), (2.35, 3.65, 7.6), (3.55, 4.85, 6.6)): k(x0, x1, -.08, .36, q, q + .12, "Kalkstein", .02)
    k(-b / 2, b / 2, -.12, 0, 2.9, 3.45, "Lack_Creme", .02); schrift("SCHUHHAUS LEISTEN", 0, -.16, 3.17, .30, "Lack_Rot", "Ewert-Regular", .03, 1.0)
    k(-1.7, 1.7, -1.6, 0, 3.45, 3.62, "Lack_Creme", .04); rohr([(-1.5, 0, 4.4), (-1.5, -1.5, 3.62)], .02, "Eisen", 6); rohr([(1.5, 0, 4.4), (1.5, -1.5, 3.62)], .02, "Eisen", 6)
    with lage(.05, -.8, 3.62): schuh_gross()
    aussenlicht(0, -2.4, 4.6, "gold", .9); aussenlicht(0, -1.2, 2.6, "warm", .5); huelle(-b / 2, b / 2, 0, t, tueren=((0, 1.15),))
    raum(-4.5, 4.5, .3, 8.8, 3.3, "Laeufer_Gruen", "Tapete_Creme", "Lack_Creme", (.9, "Lack_Creme"), W)
    with teil("innen"):
        for v in (-1, 1):
            schaukasten(W, v * 1.1, v * 4.4, .75, .3, "Eiche"); [(z(v * (1.6 + i * .72), .7, .3, .3 + (.15, .4, .25, .55)[i], .16, "Eiche", n=14), moebel("Laden_Schuhe" if i % 2 else "Laden_Stiefel", v * (1.6 + i * .72), .7, 90 + 20 * i, .3 + (.15, .4, .25, .55)[i], 1, False)) for i in range(4)]
        for y in (2.6, 5.0, 7.3): schuhregal(4.48, y, 2.2, -90)
        for x in (-3.1, -.7, 1.7): schuhregal(x, 8.78, 2.3)
        moebel("Sofa", -1.2, 4.3, 0); moebel("Sofa", -1.2, 5.3, 180); [kx(q, 3.3, 0, .34, .5, .32, "Leder", .05) or stoss(q - .17, q + .17, 3.05, 3.55, 0, .32) for q in (-1.7,)]; moebel("Ladentheke", -3.2, 6.9, 0); moebel("Kasse", -2.7, 6.95, 0, .97); spiegel(-4.47, 3.4, 90, .8, 1.5)
        for i in range(5): k(-4.42, -4.0, 8.4 - i * .0, 8.75, i * .16, .15 + i * .16, ("Karton", "Papier")[i % 2], .005)
    lampen("Lampe_Stoff", ((-1.5, 3.4), (2.2, 3.4), (-2.5, 6.8), (2.0, 6.6)), 3.3, "warm", .9); theke_platz(-3.2, 6.0, tief=1.6); [auslage(4.15, y + d, 1.12, 180) for y in (2.6, 5.0) for d in (-.6, 0, .6)]
    sitz(-1.6, 4.25, -90, .47, "gast"); sitz(-.8, 4.25, -90); mensch(3.0, 6.4, 0, "gast", "schaut"); klang("Laden"); tun(-.8, 3.45, 90, "sitzen", "Schuhe anprobieren", "Sie passen. Sie wissen es nur noch nicht.", False)


def schuh_gross():
    """Goldener Herrenschuh, Spitze nach links"""
    q = [(-1.35, .02, .10), (-1.2, .10, .30), (-.8, .16, .36), (-.3, .34, .34), (.1, .62, .30), (.35, .84, .28), (.75, .92, .28), (1.05, .86, .26), (1.18, .5, .20)]; n = 14; e = []
    for x, hh, w in q: e += [(x, w * math.cos(PI * i / (n - 1)), .16 + hh * max(0, math.sin(PI * i / (n - 1))) ** .7) for i in range(n)]
    T.flaechen(e, [(j * n + i, j * n + i + 1, j * n + n + i + 1, j * n + n + i) for j in range(len(q) - 1) for i in range(n - 1)] + [tuple(range(n)), tuple(range((len(q) - 1) * n, len(q) * n))], "Gold", 50); sohle = [(x, w + .05) for x, hh, w in q] + [(x, -w - .05) for x, hh, w in reversed(q)]; platte(sohle, .10, .18, "Lack_Braun", "xy"); platte([p for p in sohle if p[0] > .5], 0, .10, "Lack_Braun", "xy")
    for i in range(4): x = -.32 + i * .17; rohr([(x, -.20, .52 + i * .10), (x + .02, 0, .56 + i * .115), (x, .20, .52 + i * .10)], .022, "Lack_Creme", 5, True)
    rohr([(.0, 0, .92), (-.25, -.25, 1.05), (-.05, -.05, .93), (.2, .28, 1.08), (.0, 0, .92)], .02, "Lack_Creme", 5, True)


def schuhregal(x, y, b, dreh=0):
    with lage(x, y, 0, dreh):
        k(-b / 2, b / 2, -.03, 0, 0, 2.4, "Lack_Creme"); stoss(-b / 2, b / 2, -.35, 0, 0, 2.2); [k(q - .025, q + .025, -.34, 0, 0, 2.4, "Eiche", .008) for q in (-b / 2 + .025, b / 2 - .025)]; k(-b / 2 - .03, b / 2 + .03, -.37, 0, 2.4, 2.5, "Eiche", .015)
        for j, h in enumerate((.10, .62, 1.10, 1.56, 2.0)):
            k(-b / 2, b / 2, -.34, 0, h - .03, h, "Eiche"); k(-b / 2 + .05, b / 2 - .05, -.33, -.315, h - .045, h - .03, "Lampenschirm")
            for i in range(round(b / .42)): moebel(("Laden_Schuhe", "Laden_Stiefel", "Laden_Schuhe")[(i + j) % 3], -b / 2 + .25 + i * .42, -.18, 0, h, 1, False)


@ort("barbier", 9, 11, 2, reihe=True, kamera=((-4.6, -10.4, 1.8), (.1, 0, 3.8), 23), innen=((-2.9, 1.0, 1.75), (2, 6, 1.2), 18, (.6, 6.0, -150)))
def barbier():
    """Schmales weiss gekacheltes Haus mit roten und blauen Baendern, zwei uebergrosse Barbierstangen und ein Schnurrbart"""
    b, t, h = 8.0, 10.6, 7.4; W = Wand(-b / 2, b / 2, h, "Kachel_Weiss")
    tuer(W, 0, 1.2, 2.6, stil="glas", s="Lack_Rot", griff="Chrom", oben=.4); schaufenster(W, -3.6, -1.0, .8, 2.8, "fase", "Lack_Rot", 1); schaufenster(W, 1.0, 3.6, .8, 2.8, "fase", "Lack_Rot", 1); fenster(W, -2.1, 4.9, 1.4, 1.4, "rund", "Lack_Blau", (2, 2), sturz=None, bank=None); fenster(W, 2.1, 4.9, 1.4, 1.4, "rund", "Lack_Blau", (2, 2), bank=None)
    W.bau(); koerper(b, t, h, "Klinker_Weiss", kante="Lack_Rot")
    for q, s in ((.35, "Lack_Blau"), (.55, "Lack_Rot"), (3.0, "Lack_Blau"), (6.9, "Lack_Rot"), (7.1, "Lack_Blau")): [k(x0, x1, -.02, 0, q, q + .12, s) for x0, x1 in (((-b / 2, -.65), (.65, b / 2)) if q < 2.6 else ((-b / 2, b / 2),))]
    k(-1.75, 1.75, -.12, 0, 3.24, 3.86, "Lack_Nacht", .03); schrift("BARBIER SCHAUM", 0, -.14, 3.55, .34, "Schrift_Weiss", "BlackOpsOne-Regular", .04)
    with lage(0, -.12, 4.85):  # Schnurrbart in Neon
        for v in (-1, 1): platte([(0, .10), (v * .25, .20), (v * .55, .12), (v * .80, .05), (v * 1.0, .28), (v * .95, -.10), (v * .6, -.20), (v * .25, -.12), (0, -.04)][::v], -.05, 0, "Lack_Schwarz"); neon([(0, .10), (v * .25, .20), (v * .55, .12), (v * .80, .05), (v * 1.0, .28), (v * .95, -.10), (v * .6, -.20), (v * .25, -.12), (0, -.04)], "Neon_Weiss", .02, -.08, True)
    for x in (-3.8, 3.8):
        with lage(x * .98 + .0, -.42, 1.0):
            drehen(0, 0, 0, [(0, -.10), (.20, -.08), (.24, .05), (.20, .16), (.22, .2)], "Chrom", 18); drehen(0, 0, 2.0, [(.22, 0), (.20, .04), (.24, .15), (.20, .25), (0, .42)], "Chrom", 18); kugel(0, 0, 2.55, .19, "Milchlicht", n=14, m=8); m, n = 24, 18; f = lambda i, j: ("Neon_Weiss", "Lack_Rot", "Neon_Weiss", "Lack_Blau")[int((i / n * 4 + j / m * 8)) % 4]
            T.flaechen([(.185 * math.cos(2 * PI * i / n), .185 * math.sin(2 * PI * i / n), .18 + 1.84 * j / m) for j in range(m + 1) for i in range(n)], [(j * n + i, j * n + (i + 1) % n, j * n + n + (i + 1) % n, j * n + n + i) for j in range(m) for i in range(n)], [f(i, j) for j in range(m) for i in range(n)], 60); drehen(0, 0, 0, [(.215, .18), (.215, 2.02)], "Glas", 18); [rohr([(0, .42, q), (0, .15, q)], .03, "Chrom", 6) for q in (.05, 2.15)]
        stoss(x - .2, x + .2, -.6, 0, 0, 2.6)
    aussenlicht(-2.9, -1.4, 2.6, "weiss", .7); aussenlicht(2.9, -1.4, 2.6, "weiss", .7); huelle(-b / 2, b / 2, 0, t, tueren=((0, 1.05),))
    raum(-3.7, 3.7, .3, 8.6, 3.3, "Schach_Rot", "Lack_Creme", "Lack_Creme", (1.3, "Kachel_Weiss"), W, fuss="Lack_Schwarz")
    with teil("innen"):
        for i in range(4):
            y = 2.0 + i * 1.65; moebel("Laden_Friseurplatz", 3.66, y, 180); moebel("Laden_Friseurstuhl", 2.45, y, -90 if False else 180); [kugel(3.62, y + v * .55, q, .05, "Gluehbirne", n=8, m=5) for v in (-1, 1) for q in (1.35, 1.65, 1.95)]
        moebel("Sofa", -3.2, 2.2, 90); moebel("Sofa", -3.2, 4.4, 90); moebel("Tisch_Rund", -2.0, 3.3, gross=.8); moebel("Ladentheke", -1.6, 7.0, 0); moebel("Kasse", -1.0, 7.05, 0, .97); moebel("Wandbild", -3.68, 2.2, 90, 2.1); moebel("Wandbild", -3.68, 4.4, 90, 2.1); moebel("Garderobe", -3.2, 5.7)
        k(-3.2, 0, 8.3, 8.58, 1.2, 1.24, "Glas"); k(-3.2, 0, 8.3, 8.58, 1.7, 1.74, "Glas"); [flasche(-3.05 + i * .24, 8.45, 1.24 + (i % 2) * .5, ("Bernstein", "Flaschengruen", "Lack_Blau", "Lack_Rosa")[i % 4], .8) for i in range(12)]; schrift("RASUR  ·  SCHNITT  ·  SCHWEIGEN", -1.6, 8.54, 2.45, .15, "Lack_Rot", "BungeeInline-Regular", .02)
    lampen("Lampe_Kugel", ((-1.8, 2.8), (1.2, 2.8), (1.2, 5.8), (-1.8, 6.4)), 3.3, "weiss", .8); theke_platz(-1.6, 6.1, tief=1.7); waren(-2.4, -1.3, 6.95, .97, 3); sitz(2.45, 3.65, 0, .55, "gast"); mensch(1.55, 3.65, 0, "personal", "arbeitet"); sitz(-3.1, 2.2, 0, .47, "gast"); sitz(-3.1, 4.4, 0); klang("Laden")
    tun(1.7, 5.3, 0, "sitzen", "Im Stuhl Platz nehmen", "Warmes Tuch, kalte Klinge, keine Fragen.")


@ort("wurstkessel", 10, 9, 5, kamera=((-6.4, -10.5, 1.8), (0, 1.5, 2.6), 24), innen=((-3.0, 1.0, 1.75), (2, 5, 1.3), 18, (.6, 2.6, 120)))
def wurstkessel():
    """Rundes Imbisshaus wie ein kupferner Kessel mit Deckel, Dampfrohr und einer Riesenwurst auf dem Dach"""
    b, t, h = 8.0, 6.4, 3.4; W = Wand(-b / 2, b / 2, h, "Kupfer_Blank", dick=.2); n = 24
    tuer(W, 0, 1.3, 2.5, "eckig", stil="bullauge", s="Lack_Rot", griff="Messing", oben=0); schaufenster(W, -3.5, -.95, 1.05, 2.6, "korb", "Messing", 2); schaufenster(W, .95, 3.5, 1.05, 2.6, "korb", "Messing", 2); W.bau()
    for v in (-1, 1):  # runde Seiten
        w = [(v * (4.0 + .9 * math.sin(PI * i / 12)), 3.2 - 3.2 * math.cos(PI * i / 12)) for i in range(13)]; T.flaechen([(x, y, q) for q in (0, h) for x, y in w], [(i, i + 1, 14 + i, 13 + i) for i in range(12)], "Kupfer_Blank", 60, (v, 0, 0)); [rohr([(x * 1.004, y, q) for x, y in w], .03, "Messing", 6) for q in (.25, 1.0, 2.85)]; [kugel(x, y, q, .035, "Messing", n=6, m=4) for x, y in w[1:-1] for q in (.6, 3.15)]
    T.flaechen([(-4, t, 0), (4, t, 0), (4, t, h), (-4, t, h)], [(0, 1, 2, 3)], "Klinker_Rot", 0, (0, 1, 0)); p = [(4.0 * math.copysign(1, math.cos(a)) + .9 * math.cos(a) * 1.0, 3.2 + 3.2 * math.sin(a)) for a in [2 * PI * (i + .5) / n for i in range(n)]]; T.Z.G.hoch = 7.5
    e = []; ringe = ((1.05, 0), (1.09, .10), (1.0, .22), (.82, .75), (.5, 1.15), (.2, 1.32), (0.02, 1.35)); [e.extend((x * f, 3.2 + (y - 3.2) * f, h + q) for x, y in p) for f, q in ringe]; T.flaechen(e, [(j * n + i, j * n + (i + 1) % n, j * n + n + (i + 1) % n, j * n + n + i) for j in range(len(ringe) - 1) for i in range(n)], ["Messing"] * n * 2 + ["Kupfer_Blank"] * n * 4, 40, (0, 0, 1)); drehen(0, 3.2, h + 1.35, [(.12, 0), (.12, .2), (.3, .28), (.32, .4), (.2, .5), (0, .52)], "Lack_Schwarz", 16)
    w = weich([(-2.6, 0, .35), (-1.6, 0, -.05), (0, 0, -.18), (1.6, 0, -.05), (2.6, 0, .35)], 5)
    with lage(0, 1.2, 5.7): rohr([tuple(q) for q in w], [.02, .22, .34] + [.38] * (len(w) - 6) + [.34, .22, .02], "Rot", 14); rohr([(q[0], q[1] - .36 + .05 * math.sin(i * 1.7), q[2] + .12 + .10 * math.sin(i * 1.7)) for i, q in enumerate(w[2:-2])], .06, "Lack_Gelb", 6, True); [rohr([(x, .15, -1.6), (x, 0, -.3)], .05, "Eisen", 6) for x in (-1.3, 1.3)]
    schrift("ELSAS WURSTKESSEL", 0, -.10, 2.98, .30, "Neon_Gelb", "Rye-Regular", .05); markise(-3.7, -.8, 2.8, 1.1, "Streif_Rot", .4, y=-.03) if False else None; rohr([(3.2, 5.2, 3.4), (3.2, 5.2, 6.4)], .16, "Eisen", 12); drehen(3.2, 5.2, 6.4, [(.16, 0), (.26, .05), (0, .28)], "Eisen", 12); birnen([(-4, -.06, 2.72), (4, -.06, 2.72)], abstand=.3)
    for x, y in ((-3.0, -2.2), (3.0, -2.2)): z(x, y, 0, 1.08, .05, "Eisen"); z(x, y, 1.08, 1.12, .38, "Lack_Rot", n=20); z(x, y, 0, .04, .26, "Eisen", n=16); stoss(x - .35, x + .35, y - .35, y + .35, 0, 1.1); rohr([(x, y, 1.1), (x, y, 2.3)], .02, "Eisen", 6); drehen(x, y, 2.05, [(1.1, 0), (.55, .32), (0, .5)], "Streif_Rot", 16)
    aussenlicht(-2.4, -1.4, 2.5, "gold", .9); aussenlicht(2.4, -1.4, 2.5, "gold", .9); aussenlicht(0, -1.6, 5.2, "gold", .8); huelle(-4.3, 4.3, 0, t, tueren=((0, 1.2),), dick=.2); mensch(-3.0, -1.7, -90, "gast", "steht"); mensch(-3.5, -2.4, 0, "gast", "redet")
    raum(-3.9, 3.9, .2, 6.2, 3.2, "Schach_Rot", "Kachel_Weiss", "Lack_Creme", (1.1, "Kachel_Rot"), W, sims=None, fuss="Lack_Schwarz")
    theke(-2.6, 2.6, 3.4, 4.0, 1.05, "Lack_Rot", "Edelstahl", 5, fuss="Chrom"); theke_platz(0, 2.75, tief=1.95); waren(-2.2, 2.2, 3.7, 1.1, 5)
    with teil("innen"):
        for x in (-1.2, 1.2): drehen(x, 5.5, 0, [(0, 0), (.42, 0), (.42, .7), (.46, .75), (.46, 1.0), (.40, 1.0), (.38, .9), (0, .9)], ["Eisen"] * 3 + ["Kupfer_Blank"] * 3 + ["Rot"], 22); stoss(x - .45, x + .45, 5.05, 5.95); kugel(x, 5.12, .25, .05, "Glut", n=6, m=4)
        k(-3.8, 3.8, 5.95, 6.15, 1.9, 1.95, "Eiche"); [flasche(-3.4 + i * .4, 6.05, 1.95, ("Lack_Gelb", "Lack_Rot", "Bernstein")[i % 3], .9) for i in range(18)]; [k(v * 3.85, v * 3.5, .9, 3.2, 1.02, 1.06, "Eiche", .01) for v in (-1, 1)]; [moebel("Hocker", v * 3.2, y, 90 * v) for v in (-1, 1) for y in (1.2, 2.2, 3.1)]; schrift("SENF ODER KEIN SENF, DAS IST HIER DIE FRAGE", 0, 6.16, 2.6, .17, "Lack_Rot", "Rye-Regular", .02)
        [rohr([(-2.0 + i * .5, 4.6, 2.55), (-2.0 + i * .5 + .1, 4.6, 2.3), (-2.0 + i * .5 + .25, 4.6, 2.25), (-2.0 + i * .5 + .4, 4.6, 2.3), (-2.0 + i * .5 + .5, 4.6, 2.55)], .035, "Rot", 6, True) for i in range(8)]; rohr([(-2.4, 4.6, 2.6), (2.4, 4.6, 2.6)], .02, "Chrom", 6)
    lampen("Lampe_Emaille", ((-1.8, 3.6), (1.8, 3.6), (0, 1.6)), 3.2, "gold", 1.); sitz(-3.2, 1.2, 180, .78, "gast"); sitz(3.2, 2.2, 0, .78); klang("Bar"); tun(1.6, 2.75, 90, "trinken", "Eine Wurst auf die Hand", "Zu heiß. Zu gut. Zu spät.")


@ort("kiosk", 6, 6, 4, kamera=((-4.6, -7.4, 1.8), (0, 1.5, 2.2), 26), begehbar=False, grund="Verkauf durchs Fenster, innen ist nur Platz fuer den Verkaeufer")
def kiosk():
    """Achteckiger Pavillon mit Kupferhaube, rundum Zeitungen und Magazine, Klappladen als Vordach"""
    n, R, m = 8, 2.1, 2.2; h = 2.7; P = [(R * math.cos(2 * PI * (i + .5) / n), m + R * math.sin(2 * PI * (i + .5) / n)) for i in range(n)]; platte(P, 0, .12, "Granit", "xy")
    for i in range(n):
        (a, b), (c, d) = P[i], P[(i + 1) % n]; l = math.hypot(c - a, d - b); w = math.degrees(math.atan2(d - b, c - a))
        with lage((a + c) / 2, (b + d) / 2, 0, w):
            vorn = i == 5; W = Wand(-l / 2, l / 2, h, "Lack_Gruen", dick=.12); (W.loch_(-.68, .68, 1.0, 2.25, "korb") if vorn else W.loch_(-.6, .6, 1.25, 2.3, "korb") if i in (4, 6) else None); W.bau(); [k(v * l / 2 - .06, v * l / 2 + .06, -.06, .06, .1, h, "Messing", .01) for v in (-1, 1)]
            if vorn: k(-.75, .75, -.42, .12, .94, 1.0, "Nussholz", .01); platte([(-.72, 2.3), (-1.25, 2.55), (-1.25, 2.58), (-.72, 2.33)], -.72, .72, "Lack_Gruen", "yz") if False else k(-.72, .72, -.95, 0, 2.34, 2.38, "Lack_Gruen", .01)
            elif i in (4, 6): platte([(-.55, 1.28), (.55, 1.28), (.55, 2.26), (-.55, 2.26)], .06, .07, "Plakatlicht")
            if not vorn:
                r = random.Random(i)
                for u in range(3 if i not in (4, 6) else 1): 
                    for q in range(5): x = -.56 + q * .28; hh = .36 + u * .62; k(x - .12, x + .12, -.05, -.02, hh, hh + .34, r.choice(["Lack_Rot", "Lack_Creme", "Lack_Blau", "Lack_Gelb", "Papier", "Lack_Tuerkis"])); k(x - .10, x + .10, -.055, -.05, hh + .26, hh + .31, "Lack_Schwarz")
            kassette(-.65, .65, .16, .30, -.02, "Lack_Gruen") if not vorn else kassette(-.65, .65, .2, .88, -.02, "Lack_Gruen"); k(-l / 2 - .03, l / 2 + .03, -.12, .1, h, h + .34, "Lack_Gruen", .02); schrift(("KIOSK", "TABAK", "PRESSE")[i % 3] if i != 5 else "KIOSK", 0, -.14, h + .17, .20, "Gold", "PoiretOne-Regular", .02, 1.2, fett=.01)
    drehen(0, m, h + .34, [(0, 0), (2.7, 0), (2.62, .10), (1.7, .55), (.8, 1.15), (.35, 1.8), (.30, 2.0), (.36, 2.08), (.10, 2.4), (0, 2.9)], ["Lack_Gruen", "Messing"] + ["Kupferdach"] * 7, 8, glatt=20); birnen([(2.66 * math.cos(2 * PI * i / 8), m + 2.66 * math.sin(2 * PI * i / 8), h + .36) for i in range(9)], abstand=.32); T.Z.G.hoch = 6
    kugel(0, m - 1.0, 2.3, .10, "Gluehbirne"); platte([(-1.2, m - .7), (1.2, m - .7), (1.2, m - .6), (-1.2, m - .6)], .2, 2.5, "Nussholz", "xy"); [k(-1.0 + i * .3, -.78 + i * .3, m - .76, m - .70, 1.1 + j * .3, 1.32 + j * .3, ("Lack_Rot", "Lack_Gelb", "Lack_Creme", "Lack_Petrol")[(i + j) % 4]) for i in range(7) for j in range(4)]
    for x in (-1.9, 1.9):  # Zeitungsstaender
        with lage(x, -.55, 0, x * 8): [k(-.32, .32, -.10 + j * .12, -.06 + j * .12, .25 + j * .28, .55 + j * .28, ("Papier", "Weisslack", "Papier")[j]) for j in range(3)]; rohr([(-.36, -.15, 0), (-.36, .25, 1.2)], .014, "Eisen", 5); rohr([(.36, -.15, 0), (.36, .25, 1.2)], .014, "Eisen", 5)
        stoss(x - .4, x + .4, -.8, -.25)
    aussenlicht(0, .1, 2.2, "gold", .7); aussenlicht(-1.5, -1, 2.6, "warm", .5); stoss(-2.0, 2.0, .25, 4.2, 0, 4); T.Z.G.theke = (0, -.5, 90); mensch(0, 1.05, -90, "personal", "bedient")


@ort("kaffee", 14, 16, 4, reihe=True, kamera=((-7.2, -12.6, 1.8), (.2, 0, 4.4), 22), innen=((-5.6, 1.2, 1.75), (2.4, 9, 1.6), 18, (.4, 4.6, 130)))
def kaffee():
    """Roesterei im alten Speicher: gusseiserne Halle, riesige dampfende Tasse ueber der Tuer, Saecke vor dem Haus"""
    b, t, h = 13.6, 15.6, 7.6; W = Wand(-b / 2, b / 2, h, "Klinker_Braun", oben=[(b / 2, h), (b / 2 - .01, h)] + [(b / 2 * math.cos(PI * i / 16), h + 2.4 * math.sin(PI * i / 16)) for i in range(1, 16)] + [(-b / 2, h)])
    tuer(W, 0, 2.0, 3.0, "bogen", stil="glas", s="Lack_Petrol", fluegel=2, oben=.95); [schaufenster(W, *q, .5, 3.6, "bogen", "Lack_Petrol", 3, 2.5) for q in ((-6.2, -3.8), (-3.4, -1.3), (1.3, 3.4), (3.8, 6.2))]
    for x in (-5.0, 5.0): fenster(W, x, 5.2, 1.5, 1.9, "bogen", "Lack_Petrol", (3, 4), sturz="bogen", bank="Sandstein")
    W.bau(); koerper(b, t, h, "Klinker_Braun", attika=0, dach=None); p = [(b / 2 * math.cos(PI * i / 16), h + 2.4 * math.sin(PI * i / 16)) for i in range(17)]; T.flaechen([(x * 1.02, y, q + .06) for y in (-.25, t + .1) for x, q in p], [(i, i + 1, 18 + i, 17 + i) for i in range(16)], "Kupferdach", 50, (0, 0, 1)); platte([(x * 1.02, q + .08) for x, q in p] + [(x * .96, q - .24 if 0 < i < 16 else q) for i, (x, q) in reversed(list(enumerate(p)))], -.25, .0, "Sandstein"); T.Z.G.hoch = 10.4; [k(v * 1.05, v * b / 2, -.08, 0, 0, .45, "Granit", .02) for v in (-1, 1)]
    schrift("KAFFEERÖSTEREI", 0, -.14, 4.2, .52, "Gold", "Limelight-Regular", .06, 1.05); schrift("MATTEO", 0, -.12, 9.1, .42, "Gold", "Limelight-Regular", .05, 1.2)
    with lage(0, -.5, 5.0):  # Tasse mit Dampf
        drehen(0, 0, 0, [(0, 0), (1.35, .10), (1.42, .20), (1.3, .20), (.6, .12)], "Porzellan", 32); drehen(0, 0, .12, [(.45, 0), (.62, .10), (.90, .55), (1.0, 1.15), (.95, 1.17), (.85, .95), (0, .95)], ["Porzellan"] * 5 + ["Kaffeebohne"], 32); rohr([(.95, 0, 1.05), (1.45, 0, 1.0), (1.45, 0, .55), (.80, 0, .45)], .09, "Porzellan", 8, True); drehen(0, 0, .55, [(.905, 0), (.965, .22)], "Lack_Petrol", 32)
        for x, s in ((-.45, .9), (0, 1.1), (.45, .9)): neon([(x, -.1, 1.45), (x + .22, -.1, 1.45 + .4 * s), (x - .22, -.1, 1.45 + .8 * s), (x + .1, -.1, 1.45 + 1.2 * s)], "Neon_Weiss", .035, rund=True)
        k(-.6, .6, 0, .5, -.12, 0, "Eisen", .02)
    for x, y in ((-1.9, -.7), (-2.4, -.55), (5.7, -.7)): moebel("Sack", x, y)
    moebel("Fass", 5.1, -.6); aussenlicht(0, -2.4, 6.2, "gold", 1.4); laterne(-3.6, 3.1); laterne(3.6, 3.1); [tisch_draussen(x, -2.4) for x in (-4.4, 4.0)]; huelle(-b / 2, b / 2, 0, t, tueren=((0, 1.85),))
    raum(-6.4, 6.4, .3, 12.4, 5.6, "Dielen_Hell", "Klinker_Rot", "Lack_Creme", None, W, sims=None)
    theke(-5.4, .6, 8.6, 9.3, 1.05, "Lack_Petrol", "Marmor_Weiss", 7); theke_platz(-.6, 7.9, tief=1.95); waren(-4.9, -1.6, 8.95, 1.1, 5)
    with teil("innen"):
        for x in (-3.2, 3.2):
            for y in (4.2, 8.0 if x > 0 else 4.2): saeule(x, y, 0, 5.6, .11, "Lack_Schwarz", "eisen")
        for y in (4.2, 8.0): k(-6.4, 6.4, y - .1, y + .1, 5.2, 5.6, "Eisen")
        roester(4.2, 10.2); moebel("Kaffeemaschine", -2.6 + .4, 9.0, 180, 1.1); moebel("Kasse", -.0, 8.95, 0, 1.1); k(-6.2, .6, 12.1, 12.38, 1.5, 1.55, "Eiche"); k(-6.2, .6, 12.1, 12.38, 2.1, 2.15, "Eiche"); [drehen(-6.0 + i * .36, 12.24, 1.55 + (i % 2) * .6, [(0, 0), (.12, 0), (.12, .32), (.09, .36), (.09, .40), (0, .42)], ("Lack_Rot", "Messing", "Lack_Petrol", "Lack_Creme")[i % 4], 12) for i in range(18)]
        for x, y in ((6.0, 7.0), (5.5, 7.3), (6.0, 7.6), (1.6, 12.0), (2.2, 12.0)): moebel("Sack", x, y)
        moebel("Buecherregal", -6.1, 3.4, 90); moebel("Sofa", -5.6, 5.8, 90)
    tisch(-3.6, 2.4, wer="gf"); tisch(3.6, 2.2, wer="gg", dreh=90); tisch(-1.2, 4.6, wer="fg"); tisch(2.2, 5.6, wer="--", dreh=40); lampen("Lampe_Emaille", ((-3.6, 2.6), (3.0, 2.8), (-1.0, 5.4), (4.2, 8.6), (-2.6, 8.9)), 5.6, "gold", 1.2, 1.1, 2.2); sitz(-5.5, 5.8, 0); mensch(4.2, 8.7, 90, "personal", "arbeitet"); klang("Cafe")
    tun(-3.4, 7.9, 90, "trinken", "Einen Espresso trinken", "Schwarz wie der Kanal, nur wärmer."); tun(2.7, 9.6, 0, "ansehen", "Der Trommel beim Rösten zusehen", "Bei elf Minuten knackt es. Matteo nickt.")


def tisch_draussen(x, y):
    moebel("Tisch_Rund", x, y, gross=.9); [moebel("Stuhl_Eisen", x + v * .62, y, 90 * -v if False else (90 if v > 0 else -90)) for v in (-1, 1)]


def roester(x, y):
    """Trommelroester"""
    drehen(x, y - .6, 1.35, [(0, 0), (.70, 0), (.74, .06), (.74, 1.5), (.70, 1.56), (0, 1.56)], ["Messing", "Messing", "Lack_Rot", "Messing", "Messing"], 28, (0, 1, 0)); drehen(x, y - .62, 1.35, [(0, .06), (.30, .05), (.34, 0)], "Glut", 20, (0, -1, 0)); [k(x + v * .55 - .08, x + v * .55 + .08, y - .4, y + .8, 0, .9, "Eisen", .02) for v in (-1, 1)]; drehen(x, y + .2, 2.05, [(.12, 0), (.14, .3), (.55, .9), (.58, .9), (.58, .95)], "Messing", 20); drehen(x, y - 1.35, 0, [(0, .55), (.62, .55), (.70, .62), (.70, .80), (.64, .80), (.62, .66), (0, .66)], ["Eisen"] * 3 + ["Messing"] * 2 + ["Kaffeebohne"], 28); [z(x + math.cos(a) * .45, y - 1.35 + math.sin(a) * .45, 0, .56, .03, "Eisen", n=6) for a in (0, 1.6, 3.1, 4.7)]; rohr([(x + .5, y + .7, 1.5), (x + 1.0, y + 1.0, 2.2), (x + 1.0, y + 1.0, 5.6)], .12, "Messing", 10, True); stoss(x - .85, x + 1.15, y - 2.0, y + 1.1, 0, 2.6)


@ort("konditorei", 12, 13, 4, reihe=True, kamera=((-6.0, -11.4, 1.8), (.1, 0, 4.4), 22), innen=((-4.6, 1.2, 1.75), (2, 8, 1.3), 18, (.6, 4.0, 130)))
def konditorei():
    """Ein Haus wie eine Torte: rosa und creme Schichten, tropfende Glasur als Gesims, Kirsche auf dem Dach"""
    b, t, h = 11.2, 12.4, 8.2; W = Wand(-b / 2, b / 2, h, "Lack_Rosa")
    tuer(W, 0, 1.5, 2.8, "bogen", stil="glas", s="Lack_Weiss", griff="Gold", oben=.7); schaufenster(W, -5.0, -1.2, .55, 3.0, "korb", "Lack_Weiss", 3); schaufenster(W, 1.2, 5.0, .55, 3.0, "korb", "Lack_Weiss", 3)
    for x in (-3.8, -1.3, 1.3, 3.8): fenster(W, x, 4.7, 1.1, 1.7, "bogen", "Lack_Weiss", sturz="bogen", bank="Lack_Creme", vorhang="Tuch_Rosa")
    W.bau(); koerper(b, t, h, "Putz_Rose", kante="Lack_Creme"); [k(v * .8, v * b / 2, -.12, 0, 0, .42, "Lack_Braun", .05) for v in (-1, 1)]
    for q, d, s in ((3.45, .30, "Lack_Creme"), (h + .1, .36, "Lack_Creme")):  # Glasur
        r = random.Random(int(q * 10)); p = [(-b / 2 - .1, q + .28), (-b / 2 - .1, q)]; x = -b / 2 - .1
        while x < b / 2 - .05: w = .42; tief = r.uniform(.15, .75); p += [(x + w * .15, q - tief * .7), (x + w * .3, q - tief), (x + w * .5, q - tief * .85), (x + w * .62, q - .04), (x + w * .85, q)]; x += w
        platte([(min(a, b / 2 + .1), c) for a, c in p] + [(b / 2 + .1, q + .28)], -.14, .02, s); rohr([(-b / 2 - .1, -.12, q + .28), (b / 2 + .1, -.12, q + .28)], .13, s, 8)
        for i in range(19): kugel(-b / 2 + .1 + i * .61, -.18, q + .45, .14, "Lack_Weiss", sz=1.1, n=10, m=6)
    with lage(0, 3.0, h + .5):
        drehen(0, 0, 0, [(0, 0), (2.6, 0), (2.6, 1.1), (2.45, 1.2), (0, 1.2)], ["Lack_Creme", "Lack_Rosa", "Lack_Creme", "Lack_Creme"], 32); drehen(0, 0, 1.2, [(1.7, 0), (1.7, .9), (1.6, 1.0), (0, 1.0)], ["Lack_Braun", "Lack_Creme", "Lack_Creme"], 32); [kugel(2.35 * math.cos(a), 2.35 * math.sin(a), 1.32, .22, "Lack_Weiss", n=10, m=6) for a in [2 * PI * i / 16 for i in range(16)]]; kugel(0, 0, 2.85, .72, "Lack_Rot", n=22, m=14); rohr([(0, 0, 3.4), (.12, 0, 4.0), (.55, 0, 4.5)], .05, "Lack_Gruen", 6, True); birnen([(2.62 * math.cos(2 * PI * i / 16), 2.62 * math.sin(2 * PI * i / 16), .3) for i in range(17)], abstand=.4); aussenlicht(-1.5, -5.0, 2.5, "warm", 1.5)
    T.Z.G.hoch = 13; k(-2.0, 2.0, -.34, -.02, 4.12, 4.86, "Lack_Braun", .05); schrift("Konditorei Amsel", 0, -.36, 4.49, .46, "Schrift_Weiss", "Pacifico-Regular", .04) ; kugel(3.35, -.3, 4.3, .13, "Lack_Schwarz", sx=1.5, n=10, m=6); kugel(3.55, -.3, 4.42, .08, "Lack_Schwarz", n=8, m=5); drehen(3.62, -.3, 4.42, [(.02, 0), (0, .09)], "Lack_Orange", 6, (1, 0, 0)); platte([(3.2, 4.3), (2.85, 4.2), (2.9, 4.35)], -.32, -.28, "Lack_Schwarz")
    for v in (-1, 1): tisch_draussen(v * 3.4, -2.3); moebel("Buchs", v * 1.15, -.6)
    aussenlicht(0, -1.8, 4.6, "pink", .7); aussenlicht(0, -1.0, 2.8, "warm", .6); huelle(-b / 2, b / 2, 0, t, tueren=((0, 1.35),))
    raum(-5.2, 5.2, .3, 10.0, 3.6, "Schach_Rosa", "Tapete_Mint", "Lack_Creme", (.95, "Lack_Creme"), W, fuss="Lack_Weiss", sims="Gold")
    with teil("innen"):
        for i in range(5): kuchen(-2.2 + i * 1.1, 6.8, i)
        stoss(-2.8, 2.8, 6.45, 7.2, 0, 1.3); k(-4.6, 4.6, 9.7, 9.98, 1.3, 1.34, "Lack_Weiss"); k(-4.6, 4.6, 9.7, 9.98, 1.85, 1.89, "Lack_Weiss"); [bonbonglas(-4.3 + i * .36, 9.84, 1.34 + (i % 2) * .55, ("Lack_Rot", "Lack_Gelb", "Lack_Tuerkis", "Lack_Rosa", "Lack_Orange")[i % 5]) for i in range(25)]; k(-4.8, 4.8, 9.5, 9.98, 0, .95, "Lack_Creme", .02); stoss(-4.8, 4.8, 9.5, 10, 0, 1.2); moebel("Kasse", 2.45, 6.85, 0, 1.24); moebel("Kaffeemaschine", -3.6, 9.72, 0, .95)
        for v in (-1, 1): schaukasten(W, v * 1.2, v * 5.0, .7, .55, "Lack_Creme"); [torte_gross(v * (1.8 + i * 1.0), .68, .55, i) for i in range(4)]
    tisch(-3.6, 3.2, stuhl="Stuhl_Gold", wer="gg"); tisch(3.6, 3.2, stuhl="Stuhl_Gold", wer="fg", dreh=20); tisch(-3.8, 5.6, stuhl="Stuhl_Gold", wer="f-", dreh=70); tisch(4.0, 5.6, stuhl="Stuhl_Gold", n=2); lampen("Kronleuchter", ((0, 3.4),), 3.6, "warm", 1.4); lampen("Lampe_Kugel", ((-3.4, 5.4), (3.4, 5.4), (0, 7.6)), 3.6, "warm", .7); theke_platz(0, 5.8, tief=2.2); waren(-2.6, 2.6, 6.72, 1.222, 6); klang("Cafe")
    tun(-1.6, 5.8, 90, "trinken", "Ein Stück Kirschtorte probieren", "Zwei Bissen lang hast du keine Feinde.")


def kuchen(x, y, nr=0):
    """Ein Meter Kuchentheke: Kassetten mit Goldleiste, Glas mit Messingkante, warmes Licht ueber jedem Boden"""
    k(x - .55, x + .55, y - .27, y + .35, 0, .10, "Lack_Braun"); k(x - .55, x + .55, y - .3, y + .35, .10, .53, "Lack_Creme", .012)
    for v in (-1, 1): k(x + v * .265 - .225, x + v * .265 + .225, y - .312, y - .29, .15, .48, "Lack_Rosa", .010); k(x + v * .265 - .180, x + v * .265 + .180, y - .318, y - .30, .195, .435, "Lack_Creme", .008)
    k(x - .55, x + .55, y - .31, y + .35, .53, .555, "Gold", .006); k(x - .55, x + .55, y - .28, y + .32, .555, .558, "Lack_Weiss"); k(x - .55, x + .55, y - .32, y + .35, 1.18, 1.22, "Marmor_Weiss", .012); k(x - .55, x + .55, y - .306, y - .294, 1.158, 1.18, "Gold"); k(x - .55, x + .55, y + .32, y + .35, .555, 1.18, "Lack_Creme")
    scheibe([(x - .55, .555), (x - .55, 1.16), (x + .55, 1.16), (x + .55, .555)], y - .29); k(x - .55, x + .55, y - .26, y + .3, .862, .872, "Glas"); k(x - .55, x + .55, y - .266, y - .256, .858, .876, "Gold")
    for h in (1.172, .853): k(x - .5, x + .5, y + .285, y + .305, h - .012, h, "Milchlicht")
    [feine_torte(x + q, y + .02, hh, (nr * 5 + i * 2 + nr // 2) % 7, .155) for i, (q, hh) in enumerate(((-.265, .558), (.265, .558), (-.265, .873), (.265, .873)))]


def ringsum(n, r, dreh=0.): return [(2 * PI * i / n + dreh, r * math.cos(2 * PI * i / n + dreh), r * math.sin(2 * PI * i / n + dreh)) for i in range(n)]


def tuff(x, y, z_, r, s="Gips"):
    """Sahnetuff: gedrehte Haube mit Rippen"""
    drehen(x, y, z_, [(r, 0), (r * 1.05, r * .35), (r * .72, r * .85), (r * .34, r * 1.25), (0, r * 1.55)], s, 12, riefen=True)


def schichten(x, y, z_, r, lagen, oben, von=0., bis=360., n=36):
    """Torte aus Schichten [(Dicke, Stoff, wie weit heraus)]. von, bis: angeschnitten, dann sieht man innen dieselben Schichten"""
    h, p, s = 0., [(0, 0)], []
    for d, stoff, w in lagen: p += [(r * (1 + w), h + d * .12), (r * (1 + w), h + d * .88)]; s += [stoff, stoff]; h += d
    p += [(r * .965, h + .003), (0, h + .003)]; s += [oben, oben]; drehen(x, y, z_, p, s, n, von=von, bis=bis)
    if bis - von < 359:
        for w in (von, bis):
            c, d_ = math.cos(math.radians(w)), math.sin(math.radians(w)); q = 0.; nach = (d_, -c, 0) if w == von else (-d_, c, 0)
            for d, stoff, _ in lagen: flaechen([(x, y, z_ + q), (x + c * r, y + d_ * r, z_ + q), (x + c * r, y + d_ * r, z_ + q + d), (x, y, z_ + q + d)], [(0, 1, 2, 3)], stoff, 0, nach); q += d
    return z_ + h + .003


def feine_torte(x, y, z_, i, r=.155):
    """Sieben Torten, jede anders: Schwarzwaelder, Erdbeer, Schokolade, Baiser, Himbeer, Heidelbeer, Pistazie"""
    los = random.Random(i * 97 + int(x * 100)); drehen(x, y, z_, [(0, 0), (r * .5, 0), (r * 1.17, .010), (r * 1.18, .014), (0, .012)], "Porzellan", 32); z_ += .013
    for w, a, b in ringsum(26, r * 1.05): kugel(x + a, y + b, z_, .011, "Gips", sz=.12, n=8, m=4)  # Papierspitze
    drehen(x, y, z_, [(0, .0012), (r * 1.06, .0012), (r * 1.06, 0)], "Gips", 32); z_ += .0015
    if i == 0:
        o = schichten(x, y, z_, r, [(.020, "Kaffeebohne", 0), (.012, "Gips", 0), (.007, "Gewuerz_Rot", 0), (.020, "Kaffeebohne", 0), (.014, "Gips", 0), (.018, "Kaffeebohne", 0), (.007, "Gips", 0)], "Gips", -62, 262); drehen(x, y, z_, [(r * 1.004, 0), (r * 1.018, .004), (r * 1.018, .096), (r * .97, .101)], "Gips", 40, von=-61, bis=261)
        for j in range(90): w = math.radians(los.uniform(-58, 258)); h = los.uniform(.002, .034) if j < 60 else 0; q = r * 1.022 if h else r * los.uniform(0, .42); kx_ = x + q * math.cos(w); ky_ = y + q * math.sin(w); kugel(kx_, ky_, z_ + h if h else o + .003, .006, "Kaffeebohne", sx=los.uniform(.4, 1.3), sy=los.uniform(.3, 1.2), sz=los.uniform(.25, .8), n=5, m=3)
        for w, a, b in ringsum(12, r * .76):
            if -1.02 < (w + PI / 2) % (2 * PI) - PI / 2 < 4.5: tuff(x + a, y + b, o, .017); kugel(x + a, y + b, o + .030, .0105, "Lack_Rot", n=10, m=7); rohr([(x + a, y + b, o + .038), (x + a + .004, y + b, o + .054), (x + a + .012, y + b, o + .064)], .0011, "Lack_Gruen", 4)
    elif i == 1:
        o = schichten(x, y, z_, r * .94, [(.022, "Heu", 0), (.022, "Gips", 0), (.018, "Heu", 0), (.012, "Gips", 0)], "Gips")
        for w, a, b in ringsum(30, r * .965): kugel(x + a, y + b, z_ + .044, .0148, "Heu", sz=3.0, n=8, m=8)
        for ring, m in ((.74, 13), (.47, 8), (.21, 4)):
            for w, a, b in ringsum(m, r * ring, ring * 3): q = los.uniform(.0125, .0155); drehen(x + a, y + b, o, [(q * .75, 0), (q, q * .5), (q * .86, q * 1.1), (q * .45, q * 1.75), (0, q * 2.0)], "Lack_Rot", 10, (los.uniform(-.25, .25), los.uniform(-.25, .25), 1))
        for w, a, b in ringsum(5, r * .60, .4): kugel(x + a, y + b, o + .012, .013, "Lack_Gruen", sx=.5, sz=.3, n=8, m=5)
    elif i == 2:
        drehen(x, y, z_, [(0, 0), (r, 0), (r * 1.005, .070), (r * .985, .081), (r * .94, .086), (0, .086)], "Lack_Braun", 40, glatt=60); o = z_ + .086
        for w, a, b in ringsum(40, r * 1.005): kugel(x + a, y + b, z_ + .006, .0075, "Kaffeebohne", n=7, m=5)
        for w, a, b in ringsum(10, r * .76): kugel(x + a, y + b, o + .010, .0150, "Kaffeebohne", n=10, m=7); kugel(x + a, y + b, o + .0255, .0036, "Gold", n=6, m=4)
        for j in range(7): rohr([(x - r * .42 + j * r * .14, y - r * .40, o + .001), (x - r * .36 + j * r * .14, y + r * .40, o + .001)], .0016, "Lack_Creme", 4)
        kugel(x, y, o + .006, .012, "Gold", sz=.5, n=10, m=6)
    elif i == 3:
        drehen(x, y, z_, [(0, 0), (r * .88, 0), (r * 1.03, .040), (r * 1.0, .044), (r * .95, .040), (0, .038)], "Heu", 44, riefen=True); drehen(x, y, z_ + .038, [(r * .95, 0), (r * .8, .005), (0, .006)], "Gewuerz_Gelb", 32); o = z_ + .042
        for ring, m, q in ((.78, 15, .022), (.50, 10, .025), (.22, 5, .027), (0, 1, .030)):
            for w, a, b in ringsum(m, r * ring, ring * 2): tuff(x + a, y + b, o, q); kugel(x + a, y + b, o + q * 1.42, q * .20, "Heu", sz=1.2, n=6, m=4)
    elif i == 4:
        o = schichten(x, y, z_, r * .95, [(.021, "Heu", 0), (.013, "Gips", .03), (.021, "Heu", 0), (.013, "Tuch_Rosa", .03), (.021, "Heu", 0), (.010, "Gips", .02)], "Gips")
        for j in range(34): w = los.uniform(0, 2 * PI); q = r * .80 * math.sqrt(los.random()); a, b = q * math.cos(w), q * math.sin(w); h = .008 + (.012 if q < r * .4 else 0); kugel(x + a, y + b, o + h, .0125, "Gewuerz_Rot" if j % 4 else "Lack_Nacht", sz=.95, n=9, m=6)
        for w, a, b in ringsum(6, r * .55): kugel(x + a, y + b, o + .024, .014, "Lack_Gruen", sx=.55, sz=.25, n=8, m=4)
    elif i == 5:
        drehen(x, y, z_, [(0, 0), (r * .98, 0), (r * 1.0, .030), (r * .985, .034), (0, .034)], "Heu", 40); drehen(x, y, z_, [(r * .975, .032), (r * .975, .072), (r * .955, .078), (0, .079)], "Lack_Creme", 40); o = z_ + .079; drehen(x, y, o, [(r * .74, 0), (r * .73, .004), (0, .005)], "Lack_Nacht", 32)
        for j in range(46): w = j * 2.39996; q = r * .68 * math.sqrt((j + .5) / 46); kugel(x + q * math.cos(w), y + q * math.sin(w), o + .010, .0105, "Lack_Nacht", n=8, m=6)
        for w, a, b in ringsum(18, r * .86): tuff(x + a, y + b, o - .001, .0115)
    else:
        o = schichten(x, y, z_, r * .97, [(.020, "Kaffeebohne", 0), (.012, "Gewuerz_Gruen", 0), (.020, "Kaffeebohne", 0), (.012, "Gewuerz_Gruen", 0), (.020, "Kaffeebohne", 0)], "Lack_Creme", -48, 270); drehen(x, y, z_, [(r * .974, 0), (r * .985, .004), (r * .985, .086), (r * .95, .0895)], "Lack_Creme", 40, von=-47, bis=269)
        for w, a, b in ringsum(12, r * .74):
            if -.80 < (w + PI / 2) % (2 * PI) - PI / 2 < 4.6: tuff(x + a, y + b, o, .0155, "Lack_Creme"); kugel(x + a, y + b, o + .026, .0075, "Gewuerz_Gruen", sx=1.4, n=7, m=5)
        for j in range(26): w = math.radians(los.uniform(-40, 262)); q = r * los.uniform(.05, .45); kugel(x + q * math.cos(w), y + q * math.sin(w), o + .002, .004, "Gewuerz_Gruen", sx=los.uniform(.6, 1.6), n=5, m=3)


def torte_gross(x, y, z_, i, r=.24): feine_torte(x, y, z_, i % 7, r * .82)


def bonbonglas(x, y, z_, s): drehen(x, y, z_, [(0, 0), (.11, 0), (.13, .05), (.13, .24), (.08, .30), (.08, .33), (0, .37)], [s, s, s, "Glas", "Messing", "Messing"], 10)
