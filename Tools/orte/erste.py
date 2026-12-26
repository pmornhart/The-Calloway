"""Uhrmacher, Kino, Apotheke, Hutsalon, Grandhotel, Spielhalle"""
from orte_teile import *  # noqa: F401,F403
from orte_teile import PI, k, kx, z, kugel, drehen, rohr, platte, lage, teil
from orte_bauen import ort
import orte_teile as T


def uhr(x, y, z_, r, s="Gold", zeit=(10, 9), pendel=False):
    """Wanduhr, Blick nach -y"""
    drehen(x, y, z_, [(0, 0), (r * 1.1, 0), (r * 1.14, .03), (r * 1.02, .07), (r * .98, .05)], s, 24, (0, -1, 0)); drehen(x, y, z_, [(0, .052), (r * .98, .052), (r * .98, .04)], "Zifferblatt", 24, (0, -1, 0))
    for i in range(12):
        with lage(x, y - .055, z_, neig=30 * i): k(-r * .03, r * .03, -.004, 0, r * (.74 if i % 3 else .66), r * .9, "Lack_Schwarz")
    for w, l, b in ((zeit[0] % 12 * 30 + zeit[1] / 2, .5, .05), (zeit[1] * 6, .78, .035)):
        with lage(x, y - .062, z_, neig=w): platte([(-r * b, -r * .12), (r * b, -r * .12), (r * b * .4, r * l), (-r * b * .4, r * l)], -.006, 0, "Lack_Schwarz")
    if pendel: k(x - r * .6, x + r * .6, y - .10, y, z_ - r * 3.2, z_ - r * .9, "Nussholz", .01); rohr([(x, y - .11, z_ - r), (x + r * .2, y - .11, z_ - r * 2.6)], .008, "Messing", 5); drehen(x + r * .2, y - .11, z_ - r * 2.7, [(0, .02), (r * .3, .01), (r * .3, 0), (0, 0)], "Messing", 14, (0, -1, 0))


def standuhr(x, y, dreh=0, s="Nussholz"):
    with lage(x, y, 0, dreh):
        k(-.26, .26, -.16, .16, 0, .35, s, .015); k(-.20, .20, -.12, .14, .35, 1.55, s, .015); k(-.27, .27, -.17, .16, 1.55, 2.05, s, .02); giebel(0, 2.05, .56, .16, s, vor=.18, tief=.16)
        uhr(0, -.17, 1.80, .19, "Messing"); rohr([(0, -.13, 1.5), (.04, -.13, .75)], .007, "Messing", 5); drehen(.04, -.135, .70, [(0, .02), (.07, .01), (.07, 0), (0, 0)], "Messing", 14, (0, -1, 0)); stoss(-.25, .25, -.15, .15, 0, 2)


def zahnrad(x, y, z_, r, n, s, speichen=3):
    a = [((r + (r * .1 if i % 4 < 2 else 0)) * math.cos(2 * PI * i / (n * 4)), (r + (r * .1 if i % 4 < 2 else 0)) * math.sin(2 * PI * i / (n * 4))) for i in range(n * 4)]; q = [(r * .78 * math.cos(2 * PI * i / 24), r * .78 * math.sin(2 * PI * i / 24)) for i in range(24)]
    platte([(x + c, z_ + d) for c, d in a], y - .06, y, s, loecher=[[(x + c, z_ + d) for c, d in reversed(q)]])
    for i in range(speichen):
        with lage(x, y - .03, z_, neig=180 / speichen * i): k(-.03, .03, -.02, .02, -r * .8, r * .8, s)


@ort("uhrmacher", 9, 11, 2, reihe=True, kamera=((-4.2, -9.6, 1.9), (.2, 0, 4.4), 23), innen=((-1.9, .75, 1.75), (1.5, 7, 1.45), 19, (2.0, 3.6, 150)))
def uhrmacher():
    """Schmales Haus in Petrol, ganz Uhr: riesige Taschenuhr am Ausleger, Vogelhaus im Giebel, Zahnraeder um das runde Fenster"""
    b, t, h = 8.6, 10.6, 6.6; W = Wand(-b / 2, b / 2, h, "Putz_Petrol", oben=[(b / 2, h), (0, h + 3.4), (-b / 2, h)])
    tuer(W, 0, 1.24, 2.75, "bogen", stil="glas", s="Nussholz", oben=.55); [schaufenster(W, *q, .62, 3.0, "korb", "Nussholz", 3, 2.3, bruest="Nussholz") for q in ((-3.9, -1.0), (1.0, 3.9))]
    for x in (-2.7, 2.7): fenster(W, x, 4.2, 1.15, 1.65, "korb", "Lack_Creme", (2, 3), sturz="bogen", bank="Kalkstein")
    fenster(W, 0, 7.15, .9, .9, "rund", "Messing", (2, 2), True, vorhang=None, bank=None)
    W.bau(); koerper(b, t, h, "Putz_Petrol", dach=None, attika=0); dach_sattel(b, t, h, 3.4, "Schieferdach", laengs=True, ueber=.28); platte([(-b / 2, h), (b / 2, h), (0, h + 3.4)], t - .02, t, "Putz_Petrol")
    k(-b / 2, b / 2, -.13, 0, 3.14, 3.62, "Nussholz", .02); gesims(-b / 2, b / 2, 3.62, "Nussholz", "klein", .2); schrift("UHRMACHEREI ZEISIG", 0, -.16, 3.39, .30, "Gold", "PlayfairDisplaySC-Bold", .03, 1.05)
    for x in (-4.05, -.82, .82, 4.05): pilaster(x, 0, 3.14, .26, "Nussholz", .07, True)
    zahnrad(0, -.03, 7.6, .72, 28, "Messing", 0) if False else platte([(.72 * (1.08 if i % 4 < 2 else 1) * math.cos(2 * PI * i / 112), 7.6 + .72 * (1.08 if i % 4 < 2 else 1) * math.sin(2 * PI * i / 112)) for i in range(112)], -.09, 0, "Messing", loecher=[[(.52 * math.cos(-2 * PI * i / 24), 7.6 + .52 * math.sin(-2 * PI * i / 24)) for i in range(24)]])
    zahnrad(1.16, -.03, 7.1, .36, 14, "Kupfer_Blank"); zahnrad(-1.05, -.03, 7.15, .27, 11, "Messing")
    k(-.36, .36, -.42, 0, 8.72, 9.12, "Nussholz", .02)  # Vogelhaus: der Zeisig schaut aus der Klappe
    with lage(0, -.42, 9.12): dach_sattel(.72, .5, 0, .3, "Holzschindel", ueber=.14, laengs=True, giebel="Nussholz", dick=.05)
    k(-.13, .13, -.43, -.42, 8.78, 9.05, "Lack_Schwarz"); kugel(0, -.55, 8.92, .085, "Lack_Gelb", sy=1.5, n=12, m=8); kugel(0, -.66, 9.0, .055, "Lack_Gruen", n=10, m=6); drehen(0, -.71, 9.0, [(.018, 0), (0, .05)], "Lack_Orange", 6, (0, -1, 0)); k(-.02, .02, -.62, -.38, 8.80, 8.83, "Nussholz")
    rohr([(-3.85, 0, 5.75), (-3.85, -1.0, 6.1), (-3.85, -1.5, 5.87)], .035, "Eisen", 7, True); rohr([(-3.85, 0, 5.5), (-3.85, -.7, 5.75), (-3.85, -1.1, 6.07)], .02, "Eisen", 6, True)
    with lage(-3.85, -1.45, 1.75):  # Taschenuhr am Ausleger
        for d in (90, -90):
            with lage(0, 0, 3.15, d): uhr(0, -.07, 0, .60, "Gold")
        drehen(0, 0, 3.15, [(0, -.07), (.68, -.07), (.72, 0), (.68, .07), (0, .07)], "Gold", 28, (1, 0, 0)); z(0, 0, 3.82, 3.98, .07, "Gold", n=12); rohr([(0, .13 * math.sin(a), 4.08 + .13 * math.cos(a)) for a in [2 * PI * i / 12 for i in range(12)]], .02, "Gold", 6, zu=True)
    aussenlicht(-3.0, -2.0, 3.3, "gold", .5); aussenlicht(0, -1.3, 7.0, "gold", .5); huelle(-b / 2, b / 2, 0, t, tueren=((0, 1.1),))
    raum(-4.0, 4.0, .3, 8.4, 3.35, "Dielen_Dunkel", "Tapete_Gold", "Lack_Creme", (1.05, "Nussholz"), W)
    with teil("innen"):
        for i, (x, zz, r, p) in enumerate(((-3.3, 2.5, .24, 0), (-2.6, 2.05, .16, 1), (-2.0, 2.75, .20, 0), (-1.35, 2.15, .27, 0), (-.7, 2.8, .17, 0), (0, 2.35, .32, 0), (.75, 2.8, .18, 0), (1.35, 2.1, .16, 1), (2.0, 2.65, .25, 0), (2.7, 2.2, .18, 1), (3.35, 2.7, .22, 0), (-3.4, 1.75, .14, 0), (3.4, 1.7, .15, 0), (-.72, 1.8, .13, 0), (.68, 1.85, .14, 0))): uhr(x, 8.4, zz, r, ("Messing", "Nussholz", "Gold", "Bronze")[i % 4], (i * 5 % 12, i * 13 % 60), p)
        with lage(-4.0, 5.4, 0, 90):
            for i, (x, zz, r) in enumerate(((-1.6, 2.5, .2), (-.9, 2.0, .24), (-.2, 2.6, .18), (.5, 2.15, .2), (1.2, 2.6, .24), (1.9, 2.05, .15))): uhr(x, 0, zz, r, ("Gold", "Nussholz", "Messing")[i % 3], (i * 7 % 12, i * 17 % 60), i % 3 == 1)
        standuhr(-3.7, 7.5, 90); standuhr(-3.7, 2.3, 90, "Mahagoni"); standuhr(3.7, 3.1, -90); standuhr(3.7, 1.8, -90, "Kirschholz"); moebel("Ladentheke", -1.0, 5.6); moebel("Ladentheke", 1.0, 5.6)
        moebel("Werkbank", 1.4, 8.0, 0); moebel("Hocker_Holz", 1.4, 7.3); moebel("Tischlampe", 2.0, 8.05, z_=.9); moebel("Kasse", -1.6, 5.65, z_=.97); moebel("Vitrine_Hoch", 3.7, 5.0, -90); moebel("Sessel", -2.9, 3.9, 60); moebel("Teppich_Rund", 0, 3.2, fest=False)
        for i in range(4): drehen(-.6 + i * .42, 5.6, .97, [(0, 0), (.05, 0), (.05, .02), (.008, .03), (.008, .10)], "Messing", 10); uhr(-.6 + i * .42, 5.58, 1.14, .055, "Gold", (i * 3, i * 20))
        for v in (-1, 1):  # Fensterbank mit Uhren
            k(v * 1.0, v * 3.9, .34, .95, 0, .62, "Nussholz", .015); stoss(min(v * 1.0, v * 3.9), max(v * 1.0, v * 3.9), .34, .95)
            for i in range(5): r = (.14, .2, .16, .22, .13)[i]; x = v * (1.4 + i * .55); k(x - r * .5, x + r * .5, .55, .75, .62, .70, "Nussholz", .01); z(x, .65, .70, .70 + r, .02, "Messing", n=6); uhr(x, .66, .74 + r * 2, r, ("Gold", "Messing", "Bronze")[i % 3], (i * 4 % 12, i * 11))
        moebel("Lampe_Kugel", -1.6, 3.2, z_=3.35); moebel("Lampe_Kugel", 1.6, 3.2, z_=3.35); moebel("Lampe_Emaille", 0, 5.8, z_=3.35)
    licht(-1.6, 3.2, 2.2); licht(1.6, 3.2, 2.2); licht(0, 5.8, 2.1, "gold", .8); licht(1.4, 7.4, 1.7, "gold", .4, 4)
    T.Z.G.theke = (0, 4.7, 90); mensch(0, 6.5, -90, "personal", "arbeitet"); mensch(-1.5, 2.6, 135, "gast", "schaut"); sitz(-2.9, 3.9, -30); T.Z.G.klang = "Uhren"
    tun(-3.0, 6.2, 180, "ansehen", "Die Uhren vergleichen", "Vierundzwanzig Uhren. Keine zwei sind sich einig."); tun(2.7, 5.0, 0, "hoeren", "Die Spieluhr aufziehen", "Ein Zeisig aus Messing singt acht Takte, dann klemmt er.")


@ort("kino", 18, 30, 4, reihe=True, kamera=((-9.5, -15, 1.9), (0, 0, 6.4), 21), innen=[((-3.0, .8, 1.75), (2.0, 9, 1.9), 18, (1.2, 4.6, 120)), ((-3.6, 11.4, 2.0), (1, 28, 2.9), 20, (3.6, 13.0, 90))])
def kino():
    """Lichtspielhaus der Dreissiger: gestufte Front in Creme, senkrechter Leuchtturm ASTORIA, Vordach voller Birnen, Plakatkaesten"""
    b, t, h = 17.6, 29.6, 11.5; stufe = [(b / 2, 8.6), (6.2, 8.6), (6.2, 9.9), (4.4, 9.9), (4.4, h), (-4.4, h), (-4.4, 9.9), (-6.2, 9.9), (-6.2, 8.6), (-b / 2, 8.6)]; W = Wand(-b / 2, b / 2, h, "Putz_Creme", oben=stufe, dick=.35)
    for x in (-2.75, 0, 2.75): tuer(W, x, 2.2, 2.7, stil="messing", s="Mahagoni", fluegel=2)
    W.bau(); koerper(b, t, 8.2, "Klinker_Braun", attika=.4); k(-4.4, 4.4, .02, 3.4, 8.2, h, "Putz_Creme"); [k(v * 4.4, v * 6.2, .02, 2.0, 8.2, 9.9, "Putz_Creme") for v in (-1, 1)]; k(-b / 2, b / 2, -.05, 0, 0, .9, "Marmor_Schwarz", .02) if False else [k(v * 3.9, v * b / 2, -.05, 0, 0, .9, "Marmor_Schwarz", .02) for v in (-1, 1)]
    for x in (-8.0, -6.9, -5.8, 5.8, 6.9, 8.0): k(x - .28, x + .28, -.32, 0, 4.4, 8.6, "Lack_Creme", .12); k(x - .05, x + .05, -.36, -.30, 4.6, 8.4, "Neon_Orange", .02)
    for q in (4.9, 5.25, 5.6): k(-4.4, -1.3, -.12, 0, q, q + .14, "Lack_Rot", .05); k(1.3, 4.4, -.12, 0, q, q + .14, "Lack_Rot", .05)
    k(-1.15, 1.15, -1.5, .3, 4.3, 13.4, "Lack_Rot", .12); k(-.8, .8, -1.42, .1, 13.4, 14.2, "Lack_Creme", .1); k(-.45, .45, -1.3, -.1, 14.2, 14.9, "Lack_Rot", .1); T.Z.G.hoch = 15.4  # Leuchtturm
    for i, c in enumerate("ASTORIA"): schrift(c, 0, -1.58, 12.6 - i * 1.18, .86, "Neon_Weiss", "Limelight-Regular", .08, fett=.012)
    for x in (-1.0, 1.0): birnen([(x, -1.53, 4.6), (x, -1.53, 13.2)], abstand=.32); neon([(x * .82, 4.7), (x * .82, 13.1)], "Neon_Gelb", .03, -1.55)
    for v in (-1, 1):
        for i, c in enumerate("ASTORIA"):
            with lage(v * 1.15, -.6, 0, v * 90): schrift(c, 0, -.08, 12.6 - i * 1.18, .74, "Neon_Weiss", "Limelight-Regular", .08)
    v = [(-6.0, 0), (-6.0, -2.2), (-5.0, -3.3), (5.0, -3.3), (6.0, -2.2), (6.0, 0)]; platte(v, 3.25, 3.35, "Lack_Creme", "xy"); platte(v, 3.35, 4.25, "Lack_Rot", "xy"); [platte(einzug(v, -.10), a, c, "Messing", "xy") for a, c in ((4.25, 4.38), (3.18, 3.27))]  # Vordach
    birnen([(a, c, 4.31) for a, c in einzug(v, -.14)], abstand=.26); birnen([(a, c, 3.22) for a, c in einzug(v, -.14)], abstand=.26)
    for i in range(9):
        for j in range(5): kugel(-4.8 + i * 1.2, -.5 - j * .62, 3.17, .045, "Gluehbirne", n=6, m=4)
    k(-4.7, 4.7, -3.36, -3.32, 3.44, 4.16, "Milchlicht"); schrift("HEUTE: DAS LETZTE BOOT", 0, -3.39, 3.96, .24, "Lack_Schwarz", "Anton-Regular", .02, 1.15); schrift("MIT VERA LINDT  ·  20 UND 23 UHR", 0, -3.39, 3.62, .20, "Lack_Rot", "Anton-Regular", .02, 1.12)
    for i, x in enumerate((-7.2, -5.6, 5.6, 7.2)): k(x - .62, x + .62, -.14, 0, 1.0, 2.95, "Messing", .03); k(x - .54, x + .54, -.16, -.14, 1.08, 2.87, "Plakatlicht"); plakat(x, -.17, 1.10, 1.06, 1.75, i)
    for x in (-4.45, 4.45): drehen(x, -.9, 0, [(0, 0), (.52, 0), (.52, 1.0), (.56, 1.0), (.56, 1.08), (0, 1.08)], ["Marmor_Schwarz"] * 2 + ["Messing"] * 3, 20); drehen(x, -.9, 1.08, [(.48, 0), (.48, 1.35)], "Glas", 20); drehen(x, -.9, 2.43, [(0, 0), (.58, 0), (.60, .12), (.4, .3), (0, .34)], "Messing", 20); stoss(x - .5, x + .5, -1.4, -.4, 0, 2.6); kugel(x, -.9, 2.25, .09, "Gluehbirne", n=8, m=6)
    for x in (-3.6, 0, 3.6): aussenlicht(x, -2.0, 2.9, "gold", 1.4)
    aussenlicht(-3, -4.0, 9, "gold", 1.6); aussenlicht(3, -4.0, 9, "gold", 1.6); huelle(-b / 2, b / 2, 0, t, 5, ((-2.75, 2.1), (0, 2.1), (2.75, 2.1)))
    raum(-8.3, 8.3, .35, 9.6, 4.6, "Laeufer_Rot", "Tapete_Rose", "Lack_Creme", (1.2, "Mahagoni"), W, [("h", -7.3, -5.3, 2.6), ("h", 5.3, 7.3, 2.6)], sims="Gold")
    raum(-8.3, 8.3, 9.9, 29.0, 7.6, "Laeufer_Pflaume", "Tuch_Pflaume", "Lack_Schwarz", (1.3, "Mahagoni"), None, [("v", -7.3, -5.3, 2.6), ("v", 5.3, 7.3, 2.6)], sims="Gold")
    with teil("innen"):
        for x in (-6.3, 6.3):
            for q in (-1.0, 1.0): k(x + q - .06, x + q + .06, 9.55, 9.95, 0, 2.6, "Mahagoni", .01)
            k(x - 1.1, x + 1.1, 9.55, 9.95, 2.6, 2.75, "Mahagoni", .02); schrift("SAAL", x, 9.5, 3.02, .26, "Neon_Gelb", tief=.05); [falten(x + v_ * .78, 9.75, 0, 2.6, .42, "Samt") for v_ in (-1, 1)]
        k(-3.0, 3.0, 7.0, 7.7, 0, 1.0, "Mahagoni", .02); k(-3.1, 3.1, 6.9, 7.8, 1.0, 1.05, "Marmor_Schwarz", .01); [kassette(-3 + i, -2 + i, .12, .9, 6.98, "Mahagoni") for i in range(6)]; stoss(-3.1, 3.1, 6.9, 7.8); stoss(-3.1, 3.1, 9.0, 9.6, 0, 2.5)
        with lage(-2.1, 7.4, 1.05): popcorn()
        moebel("Kasse", 0, 7.35, z_=1.05); moebel("Zapfen", 1.6, 7.35, z_=1.05); moebel("Barregal", -1.5, 9.25, fest=False); moebel("Barregal", 1.5, 9.25, fest=False)
        for i, x in enumerate((-2, 0, 2)): k(x - .85, x + .85, 9.4, 9.5, 3.0, 3.7, "Lack_Nacht", .02); k(x - .89, x + .89, 9.44, 9.52, 2.96, 3.74, "Gold", .01); schrift(("POPCORN", "ASTORIA", "GETRÄNKE")[i], x, 9.38, 3.35, .20, "Schrift_Gold", "Limelight-Regular", .03)
        for x in (-7.6, 7.6): moebel("Sofa", x, 4.6, 90 if x < 0 else -90); moebel("Palme", x, 6.6)
        for x, y in ((-4.2, 3.6), (4.2, 3.6)): saeule(x, y, 0, 4.6, .24, "Marmor_Rot", "glatt")
        for v_ in (-1, 1):
            with lage(v_ * 8.3, 3.0, 0, 90 * -v_): k(-.62, .62, -.08, 0, 1.4, 3.3, "Gold", .02); k(-.54, .54, -.09, -.08, 1.48, 3.22, "Plakatlicht"); plakat(0, -.10, 1.5, 1.06, 1.7, 1 if v_ < 0 else 2)
        moebel("Kronleuchter", 0, 4.4, z_=4.6, gross=1.5); moebel("Kronleuchter", -5.8, 4.4, z_=4.6); moebel("Kronleuchter", 5.8, 4.4, z_=4.6); moebel("Absperrung", -4.7, 8.6, 90); moebel("Absperrung", 4.7, 8.6, 90)
        for r in range(8):
            for v_ in (-1, 1):
                for i in range(6): moebel("Kinositz", v_ * (1.0 + i * .62), 14.0 + r * 1.25, 180, fest=False)
                stoss(min(v_ * .7, v_ * 4.4), max(v_ * .7, v_ * 4.4), 13.75 + r * 1.25, 14.35 + r * 1.25, 0, 1.)
        k(-6.6, 6.6, 27.4, 28.6, 0, .55, "Mahagoni", .03); stoss(-6.6, 6.6, 27.4, 29.0); k(-5.2, 5.2, 28.5, 28.55, 1.2, 6.3, "Leinwand"); film(0, 28.49, 3.75, 10.2, 4.9)
        for v_ in (-1, 1):
            for i in range(3): falten(v_ * (5.6 + i * .75), 28.3 - i * .12, .55, 6.9, .80, "Samt")
            for i in range(5):
                with lage(v_ * 8.3, 12.5 + i * 3.3, 0, 90 * -v_): k(-.3, .3, -.12, 0, 2.2, 4.8, "Gold", .05); k(-.18, .18, -.15, -.10, 2.4, 4.6, "Lampenschirm", .03)
        falten(0, 28.2, 6.4, 7.5, 13.2, "Samt")
    for x in (-5.8, 0, 5.8): licht(x, 4.4, 3.0, "gold", 2.2)
    licht(0, 24, 4.0, "kalt", 1.8, 14); licht(0, 14, 5.0, "rot", 2.2, 12); licht(-6.5, 20, 3.6, "gold", 1.6); licht(6.5, 20, 3.6, "gold", 1.6)
    theke_platz(0, 6.3, tief=1.95); mensch(-6.3, 8.6, 180, "personal", "steht"); mensch(3.2, 4.8, 200, "gast", "redet"); mensch(2.3, 4.5, 20, "gast", "redet")
    for x, r in ((-1.62, 2), (-2.24, 2), (2.24, 4), (3.48, 5), (1.0, 1)): sitz(x, 13.95 + r * 1.25, 90, .5, "gast", "schaut")
    sitz(-7.5, 4.6, 0); T.Z.G.klang = "Kino"; T.Z.G.dunkel = True
    tun(1.0, 13.35 + 3 * 1.25, 90, "sitzen", "Den Film ansehen", "Ein Boot, ein Mann, eine Rechnung. Du kennst das Ende schon.", True, .5); tun(-2.1, 6.4, 90, "trinken", "Popcorn nehmen", "Süß oder salzig? Die Kasse sagt: beides.")


def plakat(x, y, z0, b, h, nr):
    """Selbst gemaltes Filmplakat aus Formen"""
    f = [("Lack_Petrol", "Lack_Gelb", "Lack_Schwarz", "DAS LETZTE BOOT"), ("Lack_Rot", "Lack_Creme", "Lack_Schwarz", "ROTE RITA"), ("Lack_Schwarz", "Lack_Rosa", "Lack_Rot", "DER KUSS IM NEBEL"), ("Lack_Orange", "Lack_Creme", "Lack_Blau", "FLUG NACH OSTEN")][nr % 4]
    k(x - b / 2, x + b / 2, y, y + .004, z0, z0 + h, f[0]); m = z0 + h * .58; drehen(x + b * .12, y, m, [(0, .003), (b * .30, .003), (b * .30, 0)], f[1], 24, (0, -1, 0))
    if nr % 4 == 0: platte([(x - b * .36, m - .20), (x + b * .36, m - .20), (x + b * .24, m - .36), (x - b * .26, m - .36)], y - .008, y, f[2]); platte([(x - .05, m - .18), (x + b * .28, m - .18), (x - .02, m + .34)], y - .008, y, "Lack_Creme")
    elif nr % 4 == 1: kugel(x, y, m + .10, .15, f[2], sy=.05, n=14, m=8); platte([(x - .28, m - .42), (x + .28, m - .42), (x + .10, m - .02), (x - .10, m - .02)], y - .008, y, f[2]); platte([(x - .24, m + .20), (x + .24, m + .16), (x + .13, m + .34), (x - .10, m + .36)], y - .012, y, f[2])
    elif nr % 4 == 2: [kugel(x + v * .11, y, m, .17, f[1 if v < 0 else 2], sx=.8, sy=.05, sz=1.2, n=14, m=8) for v in (-1, 1)]
    else: platte([(x - .38, m), (x + .42, m + .10), (x + .10, m + .02), (x + .02, m - .26), (x - .06, m), (x - .30, m - .10)], y - .008, y, f[2])
    schrift(f[3], x, y - .010, z0 + h * .18, min(.15, b * 1.05 / len(f[3])), f[1], "Anton-Regular", .008); k(x - b * .4, x + b * .4, y - .003, y, z0 + h * .08, z0 + h * .085, f[1])


def falten(x, y, z0, z1, b, s, tief=.05):
    """Vorhangbahn mit Falten"""
    n = max(5, round(b / .09)); e = [(x - b / 2 + b * i / n, y + (tief if i % 2 else -tief), q) for q in (z0, z1) for i in range(n + 1)]; f = [(i, i + 1, n + 2 + i, n + 1 + i) for i in range(n)]
    T.flaechen(e, f, s, 75, (0, -1, 0)); T.flaechen([(a, c + .01, d) for a, c, d in e], f, s, 75, (0, 1, 0))


def popcorn():
    k(-.4, .4, -.25, .25, 0, .2, "Lack_Rot", .02); k(-.4, .4, -.25, .25, .95, 1.15, "Lack_Rot", .03); [k(x - .015, x + .015, y - .015, y + .015, .2, .95, "Messing") for x in (-.38, .38) for y in (-.23, .23)]
    r = random.Random(2); [kugel(r.uniform(-.34, .34), r.uniform(-.2, .2), .22 + r.random() * .22, .045, "Weisslack" if r.random() < .5 else "Kornblond", n=5, m=3) for _ in range(90)]; [scheibe([(-.38, .2), (-.38, .95), (.38, .95), (.38, .2)], y) for y in (-.24, .24)]; schrift("POPCORN", 0, -.27, 1.05, .10, "Gold", tief=.02); kugel(0, 0, .9, .05, "Gluehbirne", n=8, m=5)


def film(x, y, z_, b, h):
    """Standbild auf der Leinwand: Boot im Nebel"""
    platte([(x - b * .5, z_ - h * .5), (x + b * .5, z_ - h * .5), (x + b * .5, z_ - h * .12), (x - b * .5, z_ - h * .18)], y - .006, y, "Lack_Grau"); platte([(x - b * .2, z_ - h * .14), (x + b * .22, z_ - h * .12), (x + b * .14, z_ - h * .25), (x - b * .14, z_ - h * .26)], y - .012, y, "Lack_Schwarz"); platte([(x - b * .02, z_ - h * .12), (x + b * .14, z_ - h * .10), (x, z_ + h * .28)], y - .012, y, "Lack_Grau"); kugel(x - b * .06, y - .01, z_ - h * .05, h * .035, "Lack_Schwarz", sy=.1); platte([(x - b * .085, z_ - h * .14), (x - b * .035, z_ - h * .14), (x - b * .045, z_ - h * .07), (x - b * .075, z_ - h * .07)], y - .012, y, "Lack_Schwarz")


def loewe(x, y, z_, gross=1., dreh=0, s="Gold"):
    """Sitzender Loewe, schaut nach -y"""
    with lage(x, y, z_, dreh, gross):
        kugel(0, .30, .30, .30, s, sx=.85, sy=1.1); kugel(0, .02, .52, .24, s, sx=.85, sz=1.5); [rohr([(v * .12, -.08, .60), (v * .13, -.16, .30), (v * .13, -.18, .05)], [.10, .075, .065], s, 8) for v in (-1, 1)]; [kugel(v * .13, -.24, .05, .075, s, sy=1.4, sz=.75, n=10, m=6) for v in (-1, 1)]; [kugel(v * .24, .22, .16, .17, s, sx=.7, sy=1.5, n=10, m=6) for v in (-1, 1)]; [kugel(v * .26, -.06, .05, .07, s, sy=1.5, sz=.7, n=8, m=5) for v in (-1, 1)]
        kugel(0, .06, .98, .27, s, sy=.75, sz=1.08)
        for n, r0, r1, q in ((15, .16, .40, .02), (13, .14, .33, -.06), (11, .12, .26, -.12)):  # Maehne aus drei Lagen Locken
            for i in range(n): a = 2 * PI * (i + n % 2 * .5) / n; c, d = math.sin(a), math.cos(a); rohr([(c * r0, q - .02, .98 + d * r0), (c * (r0 + r1) / 2 + d * .02, q - .035, .98 + d * (r0 + r1) / 2 - c * .02), (c * r1, q + .05, .98 + d * r1 - .02)], [.05, .06, .012], s, 6, True)
        kugel(0, -.13, 1.0, .19, s, sx=.95, sz=1.05); kugel(0, -.30, .93, .10, s, sx=1.05, sy=.9, sz=.85, n=10, m=6); kugel(0, -.39, .975, .038, "Lack_Schwarz", sx=1.2, sz=.8, n=8, m=5); [kugel(v * .075, -.295, 1.05, .022, "Lack_Schwarz", n=6, m=4) for v in (-1, 1)]; [kugel(v * .15, -.06, 1.19, .06, s, sy=.6, n=8, m=5) for v in (-1, 1)]; k(-.05, .05, -.388, -.33, .872, .885, "Lack_Schwarz"); rohr([(.1, .55, .12), (.42, .55, .10), (.50, .30, .08), (.42, .12, .10)], [.045, .04, .035, .06], s, 7, True)


def balken(p, d=.11, s="Lack_Braun", vor=.05):
    """Fachwerkbalken laengs eines Zuges (x, z), jeder ein wenig anders tief, damit sich an Kreuzungen nichts gleich weit vorn ueberdeckt"""
    balken.nr = (getattr(balken, "nr", 0) + 1) % 9; vor += balken.nr * .004
    for (a, c), (e, f) in zip(p, p[1:]): l = math.hypot(e - a, f - c); u, w = -(f - c) / l * d, (e - a) / l * d; platte([(a + u, c + w), (a - u, c - w), (e - u, f - w), (e + u, f + w)], -vor, 0, s)


@ort("apotheke", 12, 12, 2, reihe=True, kamera=((-6.4, -11.2, 1.9), (.2, 0, 4.8), 22), innen=((-4.3, 1.5, 1.8), (1.6, 8, 1.5), 19, (2.5, 4.2, 150)))
def apotheke():
    """Zwei goldene Loewen neben einem alten Holzportal, Fachwerk in Rot und Creme, Giebel, gruenes Kreuz"""
    b, t, h = 11.6, 11.6, 8.0; W = Wand(-b / 2, b / 2, 4.0, "Sandstein", dick=.35)
    tuer(W, 0, 1.5, 3.05, "bogen", stil="glas", s="Lack_Gruen", rahmen="Nussholz", oben=.62); [schaufenster(W, *q, .8, 3.1, "bogen", "Nussholz", 2, 2.05) for q in ((-5.1, -2.5), (2.5, 5.1))]
    W.bau(); koerper(b, t, h, "Putz_Creme", dach=None, attika=0, hinten="Klinker_Rot"); [k(v * .85, v * (b / 2 + .02), -.10, 0, 0, .45, "Granit", .03) for v in (-1, 1)]
    U = Wand(-b / 2 - .35, b / 2 + .35, h, "Putz_Creme", z0=4.0)
    with lage(0, -.45, 0):
        for x in (-4.3, -1.45, 1.45, 4.3): fenster(U, x, 5.1, 1.2, 1.7, rahmen="Lack_Rot", teile=(3, 4), bank=None)
        U.bau()
        for q in (4.12, 4.95, 6.95, 7.85): balken([(-b / 2 - .35, q), (b / 2 + .35, q)])
        for x in (-6.0, -5.1, -3.5, -2.25, -.65, .65, 2.25, 3.5, 5.1, 6.0): balken([(x, 4.1), (x, 7.9)], .09)
        for x0, x1 in ((-6.0, -5.1), (5.1, 6.0), (-.65, .65)): balken([(x0, 5.0), (x1, 6.9)], .08); balken([(x1, 5.0), (x0, 6.9)], .08)
        for x0, x1 in ((-3.5, -2.25), (2.25, 3.5)): balken([(x0, 4.95), ((x0 + x1) / 2, 6.0), (x1, 4.95)], .08)
    for v in (-1, 1): k(v * (b / 2 + .35), v * b / 2, -.45, t, 4.0, h, "Putz_Creme")
    k(-b / 2 - .4, b / 2 + .4, -.5, 0, 3.86, 4.04, "Lack_Braun", .03)
    for i in range(13): x = -5.7 + i * .95; platte([(0, 3.86), (-.42, 3.86), (-.42, 3.72), (-.1, 3.5), (0, 3.45)], x - .07, x + .07, "Lack_Braun", "yz")
    dach_sattel(b + .7, t + .45, h, 4.4, "Ziegeldach", y=-.45, ueber=.45, giebel="Putz_Creme")
    with lage(0, -.45, 0):
        platte([(-2.6, h - .1), (2.6, h - .1), (0, h + 3.7)], -.62, 3.5, "Putz_Creme"); dach_sattel(5.2, 4.0, h - .1, 3.8, "Ziegeldach", y=-.62, ueber=.35, laengs=True, dick=.12)
        with lage(0, -.62, 0):
            balken([(-2.0, h + .75), (2.0, h + .75)]); balken([(0, h + .75), (0, h + 3.2)], .08); balken([(-1.9, h + .05), (-1.0, h + 2.0)], .08); balken([(1.9, h + .05), (1.0, h + 2.0)], .08); balken([(-2.6, h), (2.6, h)])
            for x in (-.95, .95): platte(umriss(x - .38, x + .38, h + .95, h + 1.85), -.05, -.02, "Stubenlicht"); ring_(umriss(x - .44, x + .44, h + .90, h + 1.92), .07, -.09, -.01, "Lack_Rot"); k(x - .02, x + .02, -.08, -.02, h + .95, h + 1.85, "Lack_Rot")
    for v in (-1, 1): k(v * .95, v * 1.75, -.85, 0, 0, .95, "Sandstein", .03); k(v * .90, v * 1.80, -.90, 0, .95, 1.05, "Sandstein", .02); loewe(v * 1.35, -.46, 1.05, 1.12, v * 12, "Bronze"); stoss(min(v * .95, v * 1.75), max(v * .95, v * 1.75), -.85, 0, 0, 2.2); pilaster(v * 2.1, .45, 3.3, .3, "Nussholz", .10, True)
    k(-2.35, 2.35, -.16, 0, 3.3, 3.74, "Nussholz", .02); schrift("Löwenapotheke", 0, -.20, 3.50, .33, "Gold", "UnifrakturCook-Bold", .03, 1.05)
    rohr([(4.6, -.45, 4.9), (4.6, -2.0, 4.9)], .03, "Eisen", 6); [rohr([(4.6, -1.2, 4.9), (4.6, -1.2, 4.75)], .015, "Eisen", 5) for _ in (0,)]
    with lage(4.6, -1.35, 4.35, 90):
        k(-.42, .42, -.09, .09, -.14, .14, "Kreuzgruen", .02); k(-.14, .14, -.09, .09, -.42, .42, "Kreuzgruen", .02)
        for y in (-.11, .11): neon([(-.38, -.10), (-.10, -.10), (-.10, -.38), (.10, -.38), (.10, -.10), (.38, -.10), (.38, .10), (.10, .10), (.10, .38), (-.10, .38), (-.10, .10), (-.38, .10)], "Neon_Gruen", .022, y, zu=True)
    aussenlicht(3.9, -2.0, 4.2, "gruen", .5); laterne(-2.1, 2.6, -.2); laterne(2.1, 2.6, -.2); huelle(-b / 2, b / 2, 0, t, tueren=((0, 1.3),))
    raum(-5.4, 5.4, .35, 8.6, 3.6, "Schach_Gruen", "Putz_Creme", "Lack_Creme", (.95, "Eiche"), W, sims="Eiche", fuss="Eiche")
    with teil("innen"):
        for i in range(4): k(-5.4, 5.4, 1.7 + i * 2.0, 1.95 + i * 2.0, 3.36, 3.6, "Eiche", .02)
        apothekerschrank(0, 8.55, 9.4); apothekerschrank(-5.35, 5.1, 4.6, 90); [moebel("Ladentheke", x, 6.0) for x in (-2, 0, 2)]; moebel("Kasse", 1.7, 6.05, z_=.97); moebel("Waage", .3, 6.0, z_=.97)
        for x, r in ((-2.5, .13), (-2.1, .10), (-1.6, .12)): drehen(x, 6.0, .97, [(0, 0), (r * .7, 0), (r, r * .7), (r * .9, r * 1.5), (r * .6, r * 1.7), (r * .7, r * 1.9), (0, r * 2.4)], "Porzellan" if x != -2.1 else "Lack_Blau", 14)
        moebel("Vitrine_Hoch", 5.1, 3.0, -90); moebel("Vitrine_Hoch", 5.1, 4.4, -90); moebel("Bank_Holz", -3.4, 1.5, 180); moebel("Leiter", 3.6, 7.8); loewe(4.6, 7.4, 0, .75, -40, "Bronze"); stoss(4.2, 5.0, 7.0, 7.9)
        for v in (-1, 1): k(v * 2.4, v * 5.3, .38, .85, 0, .78, "Eiche", .015); stoss(min(v * 2.4, v * 5.3), max(v * 2.4, v * 5.3), .38, .85); [drehen(v * (2.9 + i * .5), .6, .78, [(0, 0), (.09, 0), (.13, .12), (.14, .34), (.05, .46), (.06, .52), (0, .56)], ("Buntglas_Gruen", "Buntglas_Blau", "Buntglas_Rot", "Buntglas_Gelb", "Buntglas_Gruen")[i], 14) for i in range(5)]
        for x, y in ((-2.6, 3.8), (2.6, 3.8), (0, 6.2)): moebel("Lampe_Kugel", x, y, z_=3.5)
    licht(-2.6, 3.8, 2.3, "warm", 1.1); licht(2.6, 3.8, 2.3, "warm", 1.1); licht(0, 6.6, 2.4, "weiss", 1.)
    theke_platz(0, 5.1); mensch(-1.7, 4.9, 80, "gast", "schaut"); sitz(-3.1, 1.5, 90, .47, "gast"); sitz(-3.8, 1.5, 90); T.Z.G.klang = "Laden"
    tun(-4.3, 5.2, 180, "ansehen", "Die Schubladen lesen", "Alraune, Baldrian, Zimt. Eine Lade trägt nur ein Fragezeichen."); tun(.7, 5.1, 90, "ansehen", "Die alte Waage anstoßen", "Sie wiegt genauer als mancher Richter.")


def apothekerschrank(x, y, b, dreh=0, s="Eiche"):
    """Hohe Wand aus Schubladen und Gefaessen, Rueckseite bei y, vorn ist -y"""
    with lage(x, y, 0, dreh):
        k(-b / 2, b / 2, -.45, 0, 0, 1.15, s); k(-b / 2 - .03, b / 2 + .03, -.48, 0, 1.15, 1.20, s, .01); n = max(3, round(b / .34)); r = random.Random(int(b * 10)); w = b / n; stoss(-b / 2, b / 2, -.46, 0, 0, 2.6)
        for i in range(n):
            for j in range(4): a = -b / 2 + i * w; k(a + .015, a + w - .015, -.465, -.45, .08 + j * .265, .32 + j * .265, s, .008); k(a + w * .28, a + w * .72, -.469, -.464, .22 + j * .265, .28 + j * .265, "Porzellan"); kugel(a + w / 2, -.48, .15 + j * .265, .014, "Messing", n=6, m=4)
        k(-b / 2, b / 2, -.03, 0, 1.2, 2.75, s); k(-b / 2 - .05, b / 2 + .05, -.34, 0, 2.75, 2.92, s, .03); m = max(2, round(b / 1.55))
        for i in range(m + 1): q = -b / 2 + b * i / m; k(q - .03, q + .03, -.30, 0, 1.2, 2.75, s, .01)
        for h in (1.55, 1.95, 2.35): k(-b / 2, b / 2, -.28, 0, h, h + .025, s)
        for h in (1.2, 1.575, 1.975, 2.375):
            for i in range(int(b / .19)):
                q = -b / 2 + .10 + i * .19
                if min(abs(q + b / 2 - b * c / m) for c in range(m + 1)) < .09: continue
                g = r.uniform(.8, 1.1); st = r.choice(["Porzellan", "Porzellan", "Bernstein", "Bernstein", "Lack_Blau", "Flaschengruen"]); drehen(q, -.16, h, [(0, 0), (.055 * g, 0), (.062 * g, .02), (.060 * g, .16 * g), (.035 * g, .20 * g), (.045 * g, .23 * g), (0, .25 * g)], st, 9); k(q - .035, q + .035, -.225, -.220, h + .05, h + .12, "Papier")


@ort("hutsalon", 9, 11, 2, reihe=True, kamera=((-4.9, -10.8, 1.8), (.3, 0, 5.0), 21), innen=((-3.0, 1.3, 1.75), (1.4, 7, 1.5), 19, (1.9, 3.7, 160)))
def hutsalon():
    """Auberginefarbenes Haus mit einem Hut als Dach: riesige Melone mit Band und Feder, Vordach wie eine Krempe"""
    b, t, h = 8.6, 10.6, 6.9; W = Wand(-b / 2, b / 2, h, "Putz_Pflaume", dick=.3)
    tuer(W, 0, 1.3, 2.7, "bogen", stil="glas", s="Lack_Schwarz", griff="Gold", oben=.6); [schaufenster(W, *q, .55, 2.95, "bogen", "Lack_Schwarz", 1) for q in ((-3.9, -1.25), (1.25, 3.9))]
    for x in (-2.6, 0, 2.6): fenster(W, x, 4.75, .95, 1.5, "bogen", "Lack_Schwarz", (2, 3), sturz="bogen", bank="Kalkstein", licht=x != 0)
    W.bau(); koerper(b, t, h, "Putz_Pflaume", attika=.5, kante="Lack_Schwarz"); gesims(-b / 2, b / 2, h - .1, "Lack_Creme", "gross", .3); zahnschnitt(-b / 2, b / 2, h - .24, "Lack_Creme"); [k(v * .7, v * b / 2, -.08, 0, 0, .40, "Marmor_Schwarz", .02) for v in (-1, 1)]
    for x in (-3.8, 3.8): banner(x, 4.3, 6.4, .5, "Tuch_Schwarz", -.14, True, "Gold")
    n = 28; prof = [(1.0, .30), (1.35, .06), (1.75, -.04), (2.1, .02), (2.32, .22), (2.36, .24), (2.33, .15), (2.1, -.07), (1.7, -.13), (1.0, -.04)]; m = len(prof)
    with lage(0, 0, 3.45):  # Krempe als Vordach
        w = [PI + PI * i / n for i in range(n + 1)]; T.flaechen([(r * 1.7 * math.cos(a), r * .60 * math.sin(a), c) for a in w for r, c in prof], [(i * m + j, (i + 1) * m + j, (i + 1) * m + j + 1, i * m + j + 1) for i in range(n) for j in range(m - 1)], "Tuch_Schwarz", 50); k(-1.7, 1.7, -.02, .01, -.04, .30, "Tuch_Schwarz"); rohr([(1.74 * math.cos(a), .62 * math.sin(a), .26) for a in w], .10, "Tuch_Creme", 8); k(-1.5, 1.5, -1.0, -.9, 3.62, 3.72, "Lack_Schwarz")
    schrift("Hutsalon Krempe", 0, -1.02, 4.02, .56, "Schrift_Gold", "Lobster-Regular", .06)
    with lage(0, 3.0, h + .55, -8, kipp=9):  # der grosse Hut auf dem Dach
        drehen(0, 0, 0, [(0, .02), (2.2, .02), (3.0, .10), (3.5, .42), (3.62, .60), (3.55, .62), (3.45, .50), (2.95, .22), (2.12, .20), (2.12, 1.0), (2.08, 1.9), (1.85, 2.7), (1.3, 3.2), (.6, 3.42), (0, 3.46)], "Tuch_Schwarz", 56, glatt=50); drehen(0, 0, .20, [(2.13, 0), (2.17, .02), (2.17, .72), (2.12, .74)], "Tuch_Creme", 40); k(1.95, 2.35, -.5, .5, .30, .85, "Tuch_Creme", .12)
        with lage(1.6, -1.55, .5, neig=16):
            rohr([(0, 0, 0), (.25, -.1, 1.3), (.9, -.15, 2.6)], [.05, .04, .015], "Lack_Creme", 6, True)
            for i in range(10): q = i / 9; c = .02 + .45 * q * q; platte([(c, .15 + 2.3 * q), (c + .53, .55 + 2.3 * q), (c + .26, .62 + 2.3 * q)], -.12, -.10, "Tuch_Creme"); platte([(c, .15 + 2.3 * q), (c - .44, .60 + 2.3 * q), (c + .08, .62 + 2.3 * q)], -.12, -.10, "Tuch_Creme")
    T.Z.G.hoch = 11; aussenlicht(-1.5, -3.0, 8.6, "pink", 1.6); aussenlicht(0, -2.2, 5.2, "pink", .7); aussenlicht(0, -.8, 2.9, "warm", .5); [moebel("Buchs", x, -.55) for x in (-1.05, 1.05)]; huelle(-b / 2, b / 2, 0, t, tueren=((0, 1.15),))
    raum(-4.0, 4.0, .3, 8.2, 3.5, "Parkett_Hell", "Tapete_Creme", "Lack_Creme", (.9, "Lack_Creme"), W, fuss="Lack_Schwarz")
    with teil("innen"):
        for x in (-2.7, -.9, .9, 2.7): hutwand(x, 8.18, 1.6)
        moebel("Ladentheke", 1.2, 6.2); moebel("Kasse", 1.8, 6.25, z_=.97); moebel("Laden_Huttisch", -1.7, 4.4); spiegel(3.96, 3.6, -90); spiegel(-3.96, 5.6, 90); moebel("Sofa", -3.45, 2.6, 90); moebel("Teppich_Rund", .9, 3.1, fest=False); moebel("Kronleuchter", 0, 3.6, z_=3.5)
        for v in (-1, 1):  # Schaufenster: Huete auf Staendern verschiedener Hoehe
            k(v * 1.25, v * 3.9, .33, 1.0, 0, .5, "Lack_Schwarz", .015); stoss(min(v * 1.25, v * 3.9), max(v * 1.25, v * 3.9), .33, 1.0)
            for i, (q, hh, f) in enumerate(((1.6, .35, "Stroh"), (2.15, .8, "Zylinder"), (2.75, .45, "Fedora"), (3.3, .95, "Melone"))): drehen(v * q, .65, .5, [(0, 0), (.10, 0), (.10, .015), (.014, .03), (.014, hh), (.07, hh + .02), (0, hh + .10)], "Gold", 10); moebel("Hut_" + f, v * q, .65, 20 * i, .5 + hh + .03, 1.15, False)
        drehen(.3, 6.2, .97, [(0, 0), (.10, 0), (.10, .015), (.014, .03), (.014, .3), (.07, .32), (0, .40)], "Gold", 10); moebel("Hut_Zylinder", .3, 6.2, 0, 1.30, 1.1, False)
    licht(0, 3.6, 2.3, "warm", 1.3); licht(-2.2, 6.6, 2.7, "warm", .7); licht(2.2, 6.6, 2.7, "warm", .7); licht(0, 1.6, 2.7, "pink", .35)
    theke_platz(1.2, 5.3); mensch(2.9, 2.6, 0, "gast", "schaut"); sitz(-3.4, 2.2, 0); sitz(-3.4, 3.0, 0, .47, "gast"); T.Z.G.klang = "Laden"
    tun(3.1, 3.6, 0, "ansehen", "Vor dem Spiegel den Hut richten", "Drei Grad nach links. Jetzt glaubt man dir alles.")


def hutwand(x, y, b, dreh=0, s="Lack_Creme"):
    """Regal voller Huete mit beleuchteten Boegen"""
    with lage(x, y, 0, dreh):
        k(-b / 2, b / 2, -.05, 0, 0, 2.9, "Tuch_Pflaume"); k(-b / 2, b / 2, -.42, 0, 0, .55, s, .02); [k(-b / 2 + .05 + i * b / 2, -.05 + i * b / 2, -.44, -.42, .08, .47, s, .015) for i in range(2)]; stoss(-b / 2, b / 2, -.44, 0, 0, 2.6)
        for v in (-1, 1): k(v * b / 2 - .04, v * b / 2 + .04, -.40, 0, 0, 2.55, s, .015)
        platte([(-b / 2, 2.62)] + [(-b / 2 * math.cos(PI * i / 12) * .96, 2.62 + .30 * math.sin(PI * i / 12)) for i in range(13)] + [(b / 2, 2.62), (b / 2, 3.1), (-b / 2, 3.1)], -.40, -.34, s); hs = ["Fedora", "Melone", "Zylinder", "Stroh"]
        for j, h in enumerate((.95, 1.40, 1.85, 2.28)):
            k(-b / 2, b / 2, -.36, -.05, h, h + .025, s, .005); k(-b / 2 + .05, b / 2 - .05, -.35, -.335, h - .02, h, "Lampenschirm")
            for i in range(4): q = i + j * 3 + int(abs(x) * 4) + (x > 0) * 5; hut(-b * .375 + i * b / 4, -.20, h + .03, q % 5, *HUTFARBEN[(q * 3 + j) % len(HUTFARBEN)])
        for i in range(3): drehen(-b / 3 + i * b / 3, -.21, .55, [(0, 0), (.17, 0), (.17, .20), (.18, .20), (.18, .27), (0, .27)], ("Tuch_Creme", "Tuch_Creme", "Tuch_Petrol")[i], 14)
        auslage(0, -.30, 1.45)


HUTFARBEN = [("Tuch_Rot", "Lack_Schwarz"), ("Tuch_Creme", "Tuch_Rot"), ("Lack_Grau", "Lack_Schwarz"), ("Tuch_Petrol", "Gold"), ("Tuch_Gold", "Tuch_Pflaume"), ("Tuch_Creme", "Lack_Schwarz"), ("Lack_Schwarz", "Tuch_Creme"), ("Lack_Braun", "Tuch_Creme"), ("Tuch_Gruen", "Gold"), ("Lack_Weiss", "Tuch_Blau"), ("Kornblond", "Tuch_Rot")]


def hut(x, y, z_, art, s, band, g=1.):
    """Hut im Regal: 0 Fedora, 1 Melone, 2 Zylinder, 3 Strohhut, 4 Glocke"""
    k_ = {0: [(.0, .012), (.185, .035), (.17, .008), (.105, .012), (.10, .05), (.088, .125), (.05, .135), (0, .115)], 1: [(0, .01), (.16, .035), (.155, .012), (.10, .012), (.102, .06), (.08, .115), (.045, .135), (0, .14)], 2: [(0, .01), (.165, .035), (.155, .010), (.092, .012), (.088, .10), (.102, .20), (.10, .205), (0, .205)], 3: [(0, .01), (.19, .012), (.19, .02), (.10, .022), (.10, .09), (.095, .095), (0, .095)], 4: [(0, .0), (.145, .0), (.13, .03), (.105, .06), (.10, .11), (.06, .15), (0, .16)]}[art]
    with lage(x, y, z_ + .005, 0, 1.12 * g): drehen(0, 0, 0, k_, s, 18, glatt=50); r = {0: .104, 1: .104, 2: .094, 3: .103, 4: .121}[art]; q = .062 if art == 4 else .02; drehen(0, 0, q, [(r + .002, 0), (r + .002, .026)], band, 18)


def spiegel(x, y, dreh, b=.9, h=1.9, s="Gold"):
    with lage(x, y, 0, dreh): p = umriss(-b / 2, b / 2, .25, .25 + h, "bogen"); ring_(einzug(p, -.07), .10, -.06, 0, s); platte(p, -.02, -.015, "Spiegel")


@ort("grandhotel", 32, 26, 8, kamera=((-15, -27, 2.0), (0, 0, 10.0), 19), innen=[((-3.6, 1.0, 1.9), (2.4, 14, 2.6), 17, (1.9, 7.0, 120)), ((9.0, 1.0, 1.9), (12.0, 12, 1.3), 18, (11.0, 6.4, -100))])
def grandhotel():
    """Belle-Epoque-Palast: Mansarddach mit Ecktuermen, Baldachin aus Glas, roter Teppich, Fahnen, Lorbeer"""
    b, t, h = 28.0, 24.0, 14.4; W = Wand(-b / 2, b / 2, h, "Kalkstein", dick=.45); alle = (-11.5, -8.6, -5.7, -2.5, 0, 2.5, 5.7, 8.6, 11.5)
    tuer(W, 0, 2.6, 3.5, "bogen", stil="messing", s="Mahagoni", griff="Gold", fluegel=2, oben=.95)
    for x in (-11.5, -8.6, -5.7, 5.7, 8.6, 11.5): schaufenster(W, x - 1.0, x + 1.0, .75, 3.9, "bogen", "Lack_Weiss", 2, 2.6)
    for v in (-1, 1): schaufenster(W, min(v * 1.8, v * 3.2), max(v * 1.8, v * 3.2), .75, 3.9, "bogen", "Lack_Weiss", 2, 2.6)
    for zz, hh, f, st in ((5.7, 2.4, "eckig", "dach"), (9.0, 2.1, "korb", "keil"), (12.0, 1.6, "eckig", "keil")): fenster_reihe(W, alle, zz, 1.15, hh, form=f, sturz=st, bank="Kalkstein")
    W.bau(); koerper(b, t, h, "Kalkstein", dach=None, attika=0, hinten="Klinker_Gelb"); quadern(-b / 2, b / 2, .5, 4.4, "Kalkstein", .7, .42, .07); [k(v * 1.4, v * (b / 2 + .05), -.16, 0, 0, .55, "Granit", .03) for v in (-1, 1)]
    gesims(-b / 2, b / 2, 4.55, "Kalkstein", "gross", .5); gesims(-b / 2, b / 2, 8.55, "Kalkstein", "band", .3); gesims(-b / 2, b / 2, h - .35, "Kalkstein", "gross", .8, gross=1.4); zahnschnitt(-b / 2, b / 2, h - .55, "Kalkstein", .14, .20, .18)
    for x in (-13.4, -10.05, -7.15, -4.1, 4.1, 7.15, 10.05, 13.4): pilaster(x, 5.2, h - .6, .5, "Kalkstein", .14, True)
    for x in (-8.6, 0, 8.6): balkon(x, 5.6, 2.6 if x else 5.4, 1.0, "Kalkstein")
    dach_walm(b, t, h, 3.6, "Schieferdach", ueber=.5, oben=(b - 5, t - 5)); [gaube(x, h + .55, .15, 1.2, 1.6, t=3) for x in (-9.0, -6.2, 6.2, 9.0)]
    for v in (-1, 1):
        with lage(v * 12.2, 1.6, 0): z(0, 0, h - .2, h + 2.8, 2.3, "Kalkstein", n=16); turmhelm(0, 0, h + 2.8, 2.3, 5.2, "Kupferdach", 16, "zwiebel"); platte(umriss(-.4, .4, h + .7, h + 2.2, "bogen"), -2.36, -2.25, "Stubenlicht")
    platte([(-3.4, h + .2), (3.4, h + .2), (3.4, h + 2.0), (2.2, h + 2.4), (1.2, h + 3.4), (0, h + 3.8), (-1.2, h + 3.4), (-2.2, h + 2.4), (-3.4, h + 2.0)], -.35, .6, "Kalkstein"); schrift("GRANDHOTEL", 0, -.40, h + 1.75, .62, "Gold", "Cinzel", .08, 1.02, fett=.012); schrift("HALDEN", 0, -.40, h + .88, .52, "Gold", "Cinzel", .08, 1.25, fett=.012); aussenlicht(0, -2.6, h + .6, "gold", 2.0)
    for i in range(8): x = -3.5 + i; rohr([(x, 0, 5.0), (x, -2.2, 4.5), (x, -4.3, 3.75)], .035, "Eisen", 6, True)  # Glasvordach
    q = [(0, 5.02), (-1.1, 4.82), (-2.2, 4.54), (-3.3, 4.18), (-4.3, 3.78)]; f = [(j, j + 1, 6 + j, 5 + j) for j in range(4)]; T.flaechen([(x, y, zz) for x in (-3.55, 3.55) for y, zz in q], f, "Opalglas", 60, (0, 0, 1)); T.flaechen([(x, y, zz - .02) for x in (-3.55, 3.55) for y, zz in q], f, "Milchlicht", 60, (0, 0, -1))
    k(-3.6, 3.6, -4.42, -4.30, 3.45, 3.85, "Lack_Schwarz", .02); birnen([(-3.5, -4.45, 3.42), (3.5, -4.45, 3.42)], abstand=.25); schrift("GRANDHOTEL HALDEN", 0, -4.46, 3.66, .22, "Gold", "Cinzel", .03, 1.2, fett=.006); [saeule(x, -4.2, 0, 3.5, .10, "Eisen", "eisen") for x in (-3.3, 3.3)]
    k(-1.4, 1.4, -7.6, .4, .0, .02, "Laeufer_Rot"); [k(v * 1.45 - .02, v * 1.45 + .02, -7.6, 0, 0, .025, "Messing") for v in (-1, 1)]; [moebel("Absperrung", x, y, 90) for x in (-2.1, 2.1) for y in (-6.6, -5.0)]; [moebel("Kegelbaum", x, -.9) for x in (-4.6, 4.6, -7.1, 7.1, -10.05, 10.05)]
    for x, s, s2 in ((-7.15, "Tuch_Rot", "Tuch_Gold"), (-4.6, "Tuch_Blau", "Tuch_Creme"), (4.6, "Tuch_Blau", "Tuch_Creme"), (7.15, "Tuch_Rot", "Tuch_Gold")): fahne(x, 5.6, s, s2, 2.6, 1.9, "Gold")
    for x in (-10, -4.2, 4.2, 10): aussenlicht(x, -1.8, 1.0, "gold", 1.4)
    aussenlicht(0, -2.6, 3.4, "gold", 1.8); huelle(-b / 2, b / 2, 0, t, 5, ((0, 2.45),)); mensch(-1.9, -1.1, -90, "personal", "steht")
    raum(-8.0, 8.0, .45, 14.4, 5.4, "Marmor_Creme", "Marmor_Creme", "Lack_Creme", (1.1, "Marmor_Rot"), W, [("r", 4.0, 7.0, 3.4, "bogen"), ("l", 4.0, 7.0, 3.4, "bogen")], sims="Gold", fuss=None)
    raum(8.35, 13.5, .45, 14.4, 4.4, "Parkett_Dunkel", "Tapete_Gold", "Lack_Creme", (1.0, "Mahagoni"), W, [("l", 4.0, 7.0, 3.4, "bogen")], sims="Gold"); raum(-13.5, -8.35, .45, 14.4, 4.4, "Parkett_Dunkel", "Tapete_Petrol", "Lack_Creme", (1.4, "Mahagoni"), W, [("r", 4.0, 7.0, 3.4, "bogen")], sims="Gold")
    with teil("innen"):
        p = umriss(4.0, 7.0, 0, 3.4, "bogen")
        for v in (-1, 1): T.flaechen([(xx, a, c) for xx in (v * 8.0, v * 8.35) for a, c in p], [(i, i + 1, len(p) + i + 1, len(p) + i) for i in range(len(p) - 1)], "Marmor_Rot", 30, lambda c, q: float((5.5 - c[1]) * q[1] + (1.7 - c[2]) * q[2]) > 0)
        for x in (-5.2, 5.2):
            for y in (3.2, 8.0, 12.4): saeule(x, y, 0, 5.4, .30, "Marmor_Gruen", "korinth")
        k(-3.4, 3.4, 11.2, 11.9, 0, 1.1, "Mahagoni", .03); k(-3.5, 3.5, 11.1, 12.0, 1.1, 1.16, "Marmor_Schwarz", .01); [kassette(-3.3 + i * 1.1, -2.3 + i * 1.1, .15, .95, 11.17, "Mahagoni") for i in range(6)]; stoss(-3.5, 3.5, 11.1, 12.0); stoss(-3.5, 3.5, 13.9, 14.4)
        k(-3.2, 3.2, 14.1, 14.4, 0, 3.4, "Mahagoni", .02); [k(-3.0 + i * .30, -2.76 + i * .30, 14.05, 14.1, 1.2 + j * .26, 1.42 + j * .26, "Eiche", .005) for i in range(20) for j in range(6)]; [kugel(-2.88 + i * .30, 14.04, 1.27 + j * .26, .02, "Gold", n=5, m=3) for i in range(20) for j in range(6) if (i * 7 + j * 3) % 5]; uhr(0, 14.1, 3.9, .42, "Gold"); schrift("EMPFANG", 0, 14.06, 3.05, .22, "Gold", "Cinzel", .03, 1.2)
        for x in (-2.6, 2.6): moebel("Tischlampe", x, 11.6, z_=1.16)
        k(-1.4, 1.4, .5, 10.4, 0, .012, "Laeufer_Rot"); moebel("Kronleuchter", 0, 6.2, z_=5.4, gross=2.3); [moebel("Kronleuchter", x, 7.6, z_=4.4, gross=1.2) for x in (-11, 11)]; [moebel("Palme", x, y) for x in (-7.3, 7.3) for y in (1.4, 13.6)]
        for v in (-1, 1): moebel("Sofa", v * 3.4, 8.6, 0); moebel("Sessel", v * 6.9, 9.6, -90 * v); moebel("Tisch_Rund", v * 3.4, 7.4)
        for x in (9.9, 12.1):  # Restaurant
            for y in (2.2, 8.6, 11.0): moebel("Tisch_Decke", x, y); moebel("Stuhl_Gold", x, y + .86, 0); moebel("Stuhl_Gold", x, y - .86, 180)
        k(9.0, 12.8, 13.2, 13.7, 0, .95, "Mahagoni", .02); k(8.95, 12.85, 13.15, 13.75, .95, 1.0, "Marmor_Weiss", .01); stoss(8.95, 12.85, 13.15, 13.75); [auslage(9.3 + i * .62, 13.42, 1.0) for i in range(6)]; moebel("Wandbild_Gross", 11, 14.38, z_=2.5); [moebel("Wandlampe", 13.48, y, -90, 2.1) for y in (3, 6, 9, 12)]
        k(-11.9, -11.3, 2.6, 9.2, 0, 1.05, "Mahagoni", .03); k(-12.0, -11.15, 2.5, 9.3, 1.05, 1.10, "Marmor_Gruen", .01); stoss(-12.0, -11.15, 2.5, 9.3); [moebel("Hocker", -10.75, 3.2 + i * 1.05, 90) for i in range(6)]; [moebel("Barregal", -13.2, 3.7 + i * 2.15, 90) for i in range(3)]; moebel("Fluegel", -10.6, 12.2, 200); moebel("Zapfen", -11.55, 5.5, 90, 1.1)
    licht(0, 6.2, 3.4, "gold", 2.4, 12); licht(11, 7.6, 2.9, "gold", 1.2); licht(-11, 7.0, 2.8, "gold", 1.1); licht(0, 13.0, 2.8, "warm", .9); licht(11, 12.6, 2.6, "warm", .6); licht(-12.6, 6, 2.2, "gold", .5)
    T.Z.G.theke = (10.9, 12.5, 90); mensch(10.9, 14.0, -90, "personal", "bedient"); mensch(0, 12.7, -90, "personal", "schreibt"); mensch(-12.45, 6, 0, "personal", "bedient"); sitz(-10.75, 4.25, 180, .78, "gast"); sitz(-10.75, 6.35, 180, .78); sitz(9.9, 3.06, -90, .5, "gast"); sitz(9.9, 1.34, 90, .5, "gast"); sitz(12.1, 9.46, -90, .5, "gast"); sitz(-3.4, 8.5, -90, .47); sitz(3.4, 8.5, -90, .47, "gast"); mensch(1.6, 9.8, 90, "gast", "steht"); T.Z.G.klang = "Hotel"
    tun(-9.3, 10.2, 120, "hoeren", "Dem Pianisten einen Wunsch nennen", "Er spielt etwas anderes. Es ist besser."); tun(-10.35, 9.6, 180, "trinken", "Ein Glas an der Bar", "Eis, Zitrone, Schweigen."); tun(12.1, 1.34, 90, "sitzen", "Sich an den Tisch setzen", "Die Serviette ist gefaltet wie ein Schwan. Er schaut dich an.", True, .5)


FARBEN = ["Neon_Weiss", "Neon_Gelb", "Neon_Orange", "Neon_Rot", "Neon_Pink", "Neon_Lila", "Neon_Blau", "Neon_Tuerkis"]


@ort("spielhalle", 15, 18, 3, reihe=True, kamera=((-7.0, -12.6, 1.8), (.2, 0, 4.7), 21), innen=((-5.6, .9, 1.8), (2.6, 11, 1.4), 18, (1.6, 4.6, 130)))
def spielhalle():
    """Schwarzes Haus, ueber dessen ganze Front ein Komet aus Neon zieht, mit einer leuchtenden Kugel als Kern"""
    b, t, h = 14.6, 17.6, 8.4; W = Wand(-b / 2, b / 2, h, "Kachel_Schwarz", dick=.3, oben=[(b / 2, 9.8), (3.0, 8.8), (-b / 2, 7.2)])
    tuer(W, 0, 2.4, 2.7, "fase", art="schiebe", stil="spiegel", s="Lack_Schwarz", griff="Lack_Silber", fluegel=2, oben=.4); [schaufenster(W, *q, .35, 2.9, "fase", "Lack_Silber", 3) for q in ((-6.6, -2.2), (2.2, 6.6))]; W.bau(); koerper(b, t, 7.2, "Klinker_Schwarz", attika=0); T.Z.G.hoch = 10.4
    X, K = 4.4, 7.0; kugel(X, -.55, K, 1.05, "Lack_Gelb", n=24, m=14); [rohr([(X + r * math.cos(a), -.55 - math.sqrt(max(0, 1.25 - r * r)), K + r * math.sin(a)) for a in [2 * PI * i / 28 for i in range(28)]], .035, s, 6, zu=True) for r, s in ((1.08, "Neon_Weiss"), (.72, "Neon_Gelb"), (.36, "Neon_Orange"))]
    for i, s in enumerate(FARBEN): w = 1.10 - i * .30; neon([(X - .55, -.35, K + w * .95), (X - 3.2, -.22, K + w * 1.05 - .55), (X - 6.5, -.16, K + w * .85 - 1.6 - i * .05), (-6.9 + (i % 3) * .8 + i * .25, -.12, K - 2.35 - i * .10 + w * .25)], s, .040, rund=True)
    for x, zz, r in ((-5.4, 6.4, .22), (6.6, 4.6, .2), (6.5, 8.6, .16), (-6.5, 3.9, .14)): stern(x, -.10, zz, r, "Neon_Weiss")
    schrift("KOMET", 0, -.34, 4.0, .92, "Neon_Pink", "Monoton-Regular", .06); schrift("SPIELHALLE", 0, -1.02 if False else -.30, 3.32, .28, "Neon_Tuerkis", "Audiowide-Regular", .05, 1.25)
    for q, s in ((.12, "Neon_Blau"), (.22, "Neon_Pink")): [neon([(x0, q), (x1, q)], s, .02, -.05) for x0, x1 in ((-7.2, -1.35), (1.35, 7.2))]
    v = [(-1.9, 0), (-1.9, -.9), (0, -2.0), (1.9, -.9), (1.9, 0)]; platte(v, 2.92, 3.08, "Lack_Silber", "xy"); neon([(a, c, 3.0) for a, c in einzug(v, -.03)[1:4]], "Neon_Tuerkis", .03); [kugel(x, y, 2.91, .05, "Neon_Weiss", n=6, m=4) for x, y in ((-1.2, -.6), (0, -.6), (1.2, -.6), (0, -1.3))]
    for q in (-1.45, 1.45): rohr([(q, -.12, 0), (q, -.12, 2.9)], .05, "Neon_Tuerkis", 8)
    aussenlicht(3.8, -2.4, 6.4, "gold", 1.0); aussenlicht(-3.0, -2.0, 4.2, "pink", .9); aussenlicht(0, -1.2, 2.6, "tuerkis", .6); huelle(-b / 2, b / 2, 0, t, tueren=((0, 2.25),))
    raum(-6.9, 6.9, .3, 13.6, 3.7, "Sternteppich", "Lack_Nacht", "Lack_Schwarz", (.5, "Lack_Pflaume"), W, sims=None, fuss=None)
    with teil("innen"):
        for i in range(7): moebel("Spielautomat", -6.45, 2.2 + i * .95, 90)
        for i in range(8): moebel("Spielautomat", -4.2 + i * .95, 13.1, 0)
        for i in range(4): moebel("Flipper", 6.0, 2.4 + i * 1.35, -90)
        for y in (6.2, 9.4):
            for i in range(4): moebel("Spielautomat", -2.0 + i * .95, y - .45, 0); moebel("Spielautomat", -2.0 + i * .95, y + .45, 180)
        k(4.0, 4.7, 8.6, 11.6, 0, 1.05, "Lack_Nacht", .03); k(3.92, 4.78, 8.5, 11.7, 1.05, 1.12, "Lack_Silber", .02); neon([(3.95, 8.55, .15), (3.95, 11.65, .15)], "Neon_Pink", .02); neon([(3.93, 8.52, 1.0), (3.93, 11.68, 1.0)], "Neon_Tuerkis", .02); stoss(3.92, 4.78, 8.5, 11.7); [moebel("Hocker", 3.4, 9.0 + i * .75, 90) for i in range(3)]; moebel("Kasse", 4.35, 11.2, -90, 1.12)
        with lage(6.88, 10.2, 0, -90): k(-1.5, 1.5, -.06, 0, 1.4, 2.9, "Lack_Schwarz", .02); schrift("MÜNZEN", 0, -.10, 2.55, .28, "Neon_Gelb", "Audiowide-Regular", .03); schrift("LIMO  EIS  GLÜCK", 0, -.10, 2.0, .17, "Neon_Pink", "Audiowide-Regular", .03); schrift("GIBT ES NICHT ZURÜCK", 0, -.10, 1.65, .11, "Neon_Weiss", "Audiowide-Regular", .02)
        for i, s in enumerate(FARBEN): neon([(-6.8, .6 + i * .10, 3.55 - i * .02), (-2.0, 4.5 + i * .30, 3.60), (2.0, 7.5 + i * .3, 3.60), (6.8, 12.4 + i * .12, 3.55)], s, .025, rund=True)
        tanzmatte(-4.4, 10.8)
    licht(-4.5, 4.5, 2.6, "blau", 1.4); licht(1.0, 7.8, 2.9, "lila", 1.4); licht(5.0, 4.5, 2.6, "pink", 1.2); licht(4.0, 11.0, 2.4, "tuerkis", 1.0); licht(-4.2, 11.0, 2.6, "pink", .9); licht(0, 1.6, 2.9, "weiss", .7)
    mensch(5.45, 10.1, 180, "personal", "bedient"); T.Z.G.theke = (3.35, 11.35, 0); mensch(-5.7, 3.15, 180, "gast", "spielt"); mensch(-1.05, 4.95, 90, "gast", "spielt"); mensch(4.9, 3.75, 0, "gast", "spielt"); mensch(-4.4, 10.1, 90, "gast", "tanzt"); mensch(-2.3, 12.2, 90, "gast", "spielt"); sitz(3.4, 9.0, 0, .78, "gast"); sitz(3.4, 9.75, 0, .78); T.Z.G.klang = "Spielhalle"; T.Z.G.dunkel = True
    tun(.55, 12.2, 90, "ansehen", "Eine Runde Kometenjagd spielen", "Platz sieben. Platz eins heißt seit 1987 MARA."); tun(4.9, 5.1, 0, "ansehen", "Flippern", "Die Kugel hat ihren eigenen Willen. Respekt.")


def stern(x, y, z_, r, s):
    for i in range(4):
        with lage(x, y, z_, neig=45 * i): q = r * (1 if i % 2 == 0 else .55); k(-.012, .012, -.012, .012, -q, q, s)


def tanzmatte(x, y):
    k(x - .9, x + .9, y - .9, y + .9, 0, .02, "Lack_Schwarz"); f = ["Neon_Pink", "Neon_Tuerkis", "Neon_Gelb", "Neon_Lila"]
    for i in range(3):
        for j in range(3): k(x - .85 + i * .57, x - .30 + i * .57, y - .85 + j * .57, y - .30 + j * .57, .02, .025, "Lack_Schwarz" if (i + j) % 2 == 0 else f[(i + j * 2) % 4])
