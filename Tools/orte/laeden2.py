"""Weitere Laeden: Tee, Schmuck, Pfand, Blumen, Buechsen, Gewuerze, Wein, Autos, Fisch, Schrott"""
from gemeinsam import *  # noqa: F401,F403
from gemeinsam import PI, k, kx, z, kugel, drehen, rohr, platte, lage, teil
import orte_teile as T


def laterne_papier(x, y, z_, s="Neon_Rot", g=1.):
    """Haengende Papierlaterne"""
    drehen(x, y, z_, [(.08 * g, 0), (.20 * g, .06 * g), (.26 * g, .20 * g), (.20 * g, .34 * g), (.08 * g, .40 * g)], "Schirm_" + s if s in ("Blau", "Gruen", "Rosa") else s, 14); [drehen(x, y, z_ + q * g, [(.09 * g, 0), (.09 * g, .03 * g)], "Lack_Schwarz", 12) for q in (-.02, .39)]; rohr([(x, y, z_ + .4 * g), (x, y, z_ + .75 * g)], .008, "Eisen", 4)


@ort("teekontor", 11, 14, 2, reihe=True, kamera=((-5.6, -11.6, 1.8), (.1, 0, 4.6), 22), innen=((-4.2, 1.1, 1.75), (2, 8, 1.4), 18, (.8, 4.4, 140)))
def teekontor():
    """Dunkles Holzhaus mit geschwungenen gruenen Dachkanten, Holzgitter und roten Laternen, runde Mondtuer"""
    b, t, h = 10.4, 13.6, 7.2; W = Wand(-b / 2, b / 2, h, "Bretter_Teer")
    tuer(W, 0, 1.9, 2.75, "eckig", stil="gitter", s="Lack_Rot", fluegel=2, griff="Gold"); schaufenster(W, -4.6, -1.5, .7, 2.7, "eckig", "Lack_Rot", 6, 2.2); schaufenster(W, 1.5, 4.6, .7, 2.7, "eckig", "Lack_Rot", 6, 2.2)
    for x in (-3.2, 0, 3.2): fenster(W, x, 4.7, 1.5, 1.5, "rund", "Lack_Rot", (3, 3), licht=True, bank=None)
    W.bau(); koerper(b, t, h, "Bretter_Teer", attika=0, dach=None)
    for zz, aus, hoch in ((3.5, 1.5, .8), (h, 1.3, 2.2)):  # geschwungene Daecher
        n = 16; q = [(0, 1.), (.35, .55), (.7, .22), (1., .12)]; e = [(-b / 2 - .5 + (b + 1.0) * i / n, .2 - (aus + .2) * f, zz + hoch * g + .55 * abs(i / n * 2 - 1) ** 5 * f) for i in range(n + 1) for f, g in q]; f4 = [(i * 4 + j, i * 4 + 4 + j, i * 4 + 5 + j, i * 4 + 1 + j) for i in range(n) for j in range(3)]
        T.flaechen(e, f4, "Schuppen_Tuerkis", 40, (0, -.5, 1)); T.flaechen([(x, y, c - .09) for x, y, c in e], f4, "Lack_Rot", 40, (0, 0, -1)); rohr([(e[i * 4 + 3][0], e[i * 4 + 3][1], e[i * 4 + 3][2] - .04) for i in range(n + 1)], .08, "Gold", 6, True)
        for v in (-1, 1): rohr([(v * (b / 2 + .5), -aus + .1, zz + hoch * .12 + .5), (v * (b / 2 + .75), -aus - .15, zz + hoch * .12 + .75), (v * (b / 2 + .72), -aus - .1, zz + hoch * .12 + 1.05)], [.07, .06, .02], "Gold", 6, True)
    e = [(-b / 2 - .5, .2, h + 2.2), (b / 2 + .5, .2, h + 2.2), (b / 2 + .5, t, h + .3), (-b / 2 - .5, t, h + .3)]; T.flaechen(e, [(0, 1, 2, 3)], "Schuppen_Tuerkis", 0, (0, 0, 1)); T.Z.G.hoch = 10.4; k(-b / 2 - .5, b / 2 + .5, .1, .35, h + 2.1, h + 2.35, "Lack_Rot", .05); [platte([(.2, h), (.2, h + 2.2), (t, h + .3), (t, h)], v * b / 2 - .02, v * b / 2 + .02, "Bretter_Teer", "yz") for v in (-1, 1)]
    for x in (-5.0, -1.25, 1.25, 5.0): saeule(x, -.18, 0, 3.6, .11, "Lack_Rot", "glatt")
    k(-1.6, 1.6, -.36, -.20, 2.95, 3.5, "Lack_Schwarz", .03); schrift("TEEKONTOR", 0, -.40, 3.22, .30, "Gold", "AlmendraDisplay-Regular", .03, 1.1, fett=.012)
    for x in (-4.2, -2.6, 2.6, 4.2): laterne_papier(x, -.95, 2.55)
    for x in (-3.2, 0, 3.2): laterne_papier(x, -.9, 6.1, "Neon_Orange", 1.2)
    aussenlicht(-3, -1.4, 2.3, "rot", .9); aussenlicht(3, -1.4, 2.3, "rot", .9); aussenlicht(0, -1.6, 5.8, "gold", 1.0); moebel("Buchs", -1.6, -.7) if False else [z(v * 1.6, -.75, 0, .5, .22, "Bronze", .28, 14) for v in (-1, 1)]; huelle(-b / 2, b / 2, 0, t, tueren=((0, 1.75),))
    raum(-4.9, 4.9, .3, 10.4, 3.3, "Dielen_Rot", "Putz_Creme", "Lack_Schwarz", (1.0, "Mahagoni"), W, fuss="Mahagoni", sims="Mahagoni")
    with teil("innen"):
        for v in (-1, 1):
            with lage(v * 4.88, 5.2, 0, 90 * -v): teeschrank(5.6)
        k(-1.8, 1.8, 7.6, 8.2, 0, .95, "Mahagoni", .02); k(-1.95, 1.95, 7.5, 8.3, .95, 1.02, "Ebenholz", .02); stoss(-1.95, 1.95, 7.5, 8.3); teekanne(-1.2, 7.9, 1.02, "Lack_Schwarz", 1.2); moebel("Waage", .1, 7.9, 0, 1.02); moebel("Kasse", 1.4, 7.95, 0, 1.02)
        ring_([(1.4 * math.cos(2 * PI * i / 36), 1.75 + 1.4 * math.sin(2 * PI * i / 36)) for i in range(36)], .14, 10.2, 10.38, "Lack_Rot"); platte([(1.38 * math.cos(2 * PI * i / 36), 1.75 + 1.38 * math.sin(2 * PI * i / 36)) for i in range(36)], 10.34, 10.36, "Tuch_Gold"); [rohr([(-1.0 + i * .5, 10.32, .6), (-.8 + i * .45, 10.32, 1.7), (-.9 + i * .5, 10.32, 2.7 - abs(i - 2) * .3)], .035, "Lack_Gruen", 6, True) for i in range(5)]; [kugel(-1.0 + i * .33, 10.3, 1.5 + (i * 7 % 5) * .25, .10, "Laubwand", sx=2, sy=.3, n=7, m=4) for i in range(7)]
        for x, y in ((-1.7, 3.0), (1.7, 5.0)):  # niedrige Teetische
            kx(x, y, 0, 1.3, .9, .38, "Mahagoni", .02); stoss(x - .65, x + .65, y - .45, y + .45, 0, .38); teekanne(x, y, .38); [drehen(x + v * .35, y + .1, .38, [(0, 0), (.03, 0), (.045, .05), (.04, .05)], "Porzellan", 9) for v in (-1, 1)]; [kx(x + v * .98, y, 0, .5, .5, .14, "Tuch_Rot", .06) for v in (-1, 1)]
        for x, y in ((-1.7, 3.0), (1.7, 5.0), (0, 7.6)): laterne_papier(x, y, 2.35, "Lampenschirm", 1.4)
    licht(-1.7, 3.0, 2.1, "gold", 1.1); licht(1.7, 5.0, 2.1, "gold", 1.1); licht(0, 7.4, 2.1, "gold", 1.0); licht(0, 9.6, 2.6, "warm", .5, 5); theke_platz(0, 6.8, tief=1.9); sitz(-2.68, 3.0, 0, .16, "gast"); sitz(-.72, 3.0, 180, .16); mensch(3.6, 6.8, 0, "gast", "schaut"); klang("Laden")
    tun(.65, 5.0, 0, "trinken", "Rauchtee trinken", "Er schmeckt nach Lagerfeuer und alten Schulden.", True, .16)


def teeschrank(b):
    """Wand aus Teedosen und Laden"""
    k(-b / 2, b / 2, -.42, 0, 0, .9, "Mahagoni", .01); k(-b / 2, b / 2, -.04, 0, .9, 2.6, "Mahagoni"); stoss(-b / 2, b / 2, -.44, 0, 0, 2.4); n = round(b / .4); r = random.Random(4)
    for i in range(n):
        x = -b / 2 + (i + .5) * b / n
        for j in range(3): k(x - .18, x + .18, -.435, -.42, .06 + j * .28, .30 + j * .28, "Mahagoni", .006); drehen(x, -.44, .18 + j * .28, [(.03, 0), (.03, .02), (0, .02)], "Messing", 8, (0, -1, 0))
        for h in (.95, 1.5, 2.05): s = r.choice(["Lack_Rot", "Lack_Schwarz", "Lack_Petrol", "Gold", "Lack_Gruen"]); drehen(x, -.20, h, [(0, 0), (.13, 0), (.13, .30), (.10, .33), (.10, .38), (0, .39)], [s, s, "Gold", "Gold", "Gold"], 12); k(x - .06, x + .06, -.337, -.325, h + .08, h + .22, "Papier")
    for h in (.93, 1.48, 2.03, 2.58): k(-b / 2, b / 2, -.36, 0, h - .03, h, "Mahagoni")


def teekanne(x, y, z_, s="Porzellan", g=1.):
    drehen(x, y, z_, [(0, 0), (.06 * g, 0), (.10 * g, .05 * g), (.09 * g, .11 * g), (.04 * g, .13 * g), (.015 * g, .16 * g), (0, .17 * g)], s, 14); rohr([(x + .09 * g, y, z_ + .05 * g), (x + .15 * g, y, z_ + .08 * g), (x + .17 * g, y, z_ + .13 * g)], .015 * g, s, 6, True); rohr([(x - .08 * g, y, z_ + .11 * g), (x - .15 * g, y, z_ + .10 * g), (x - .09 * g, y, z_ + .03 * g)], .012 * g, s, 5, True)


@ort("juwelier", 10, 11, 2, reihe=True, kamera=((-5.0, -10.6, 1.8), (.1, 0, 4.4), 23), innen=((-3.7, 1.1, 1.75), (2, 7, 1.4), 18, (.8, 3.4, 150)))
def juwelier():
    """Schwarzer Marmor, Messing und ein riesiger geschliffener Diamant aus Glas ueber dem Eingang"""
    b, t, h = 9.6, 10.6, 8.6; W = Wand(-b / 2, b / 2, h, "Marmor_Schwarz", dick=.4)
    tuer(W, 0, 1.4, 2.7, "fase", stil="messing", s="Messing", griff="Gold"); [schaufenster(W, *q, 1.05, 2.45, "fase", "Gold", 1) for q in ((-4.2, -2.9), (-2.5, -1.2), (1.2, 2.5), (2.9, 4.2))]
    for x in (-3.4, -1.15, 1.15, 3.4): fenster(W, x, 5.2, .75, 2.5, "spitz", "Gold", (2, 5), licht=abs(x) > 2, bank=None)
    W.bau(); koerper(b, t, h, "Putz_Schwarz", kante="Gold"); [k(-b / 2 - .02, b / 2 + .02, -.06, 0, q, q + .06, "Gold") for q in (3.5, 4.75, 8.1)]; [k(x - .03, x + .03, -.05, 0, 3.5, h, "Gold") for x in (-4.6, -2.3, 2.3, 4.6)]
    schrift("TESSEN", 0, -.10, 3.12, .40, "Gold", "PoiretOne-Regular", .05, 1.5, fett=.02)
    with lage(0, -.95, 5.35):  # Diamant
        n = 8; r0, r1 = .62, 1.12; a = [2 * PI * i / n for i in range(n)]; e = [(r0 * math.cos(q), r0 * math.sin(q), .62) for q in a] + [(r1 * math.cos(q + PI / n), r1 * math.sin(q + PI / n), .18) for q in a] + [(r1 * math.cos(q + PI / n), r1 * math.sin(q + PI / n), .08) for q in a] + [(0, 0, -1.35)]
        f = [tuple(range(n))] + [(i, (i + 1) % n, n + i) for i in range(n)] + [((i + 1) % n, n + (i + 1) % n, n + i) for i in range(n)] + [(n + i, n + (i + 1) % n, 2 * n + (i + 1) % n, 2 * n + i) for i in range(n)] + [(2 * n + i, 2 * n + (i + 1) % n, 3 * n) for i in range(n)]
        T.flaechen(e, f, [("Diamant", "Milchlicht", "Neon_Tuerkis", "Diamant", "Diamant")[i * 3 % 5] for i in range(len(f))], 0); [rohr([(e[n + i][0] * 1.01, e[n + i][1] * 1.01, .13), (e[n + (i + 1) % n][0] * 1.01, e[n + (i + 1) % n][1] * 1.01, .13)], .025, "Gold", 5) for i in range(n)]; rohr([(0, .3, .62), (0, .95, 1.1)], .04, "Gold", 6); rohr([(0, 0, .62), (0, .1, 1.15), (0, .95, 1.5)], .03, "Gold", 6)
    aussenlicht(0, -2.3, 5.8, "tuerkis", 1.0); aussenlicht(0, -2.2, 3.9, "weiss", .8); aussenlicht(-3, -1, 3.1, "gold", .5); aussenlicht(3, -1, 3.1, "gold", .5); [k(v * .85, v * b / 2, -.06, 0, 0, .3, "Marmor_Weiss", .01) for v in (-1, 1)]; huelle(-b / 2, b / 2, 0, t, tueren=((0, 1.25),))
    raum(-4.4, 4.4, .4, 8.2, 3.5, "Marmor_Creme", "Tapete_Schwarz", "Lack_Creme", (1.1, "Marmor_Schwarz"), W, sims="Gold", fuss="Gold")
    with teil("innen"):
        for x, y, d in ((-1.9, 5.3, 0), (0, 5.3, 0), (1.9, 5.3, 0), (-3.6, 2.6, 90), (-3.6, 4.4, 90) , (3.6, 2.6, -90)): moebel("Vitrine_Tief", x, y, d); schmuck(x, y, d)
        for i in range(4): moebel("Vitrine_Hoch", -3.0 + i * 2.0, 7.95)
        for i, s in enumerate(("Buntglas_Rot", "Buntglas_Gruen", "Diamant", "Buntglas_Blau")): stein(-3.0 + i * 2.0, 7.9, 1.45, .10, s)
        k(-1.0, 1.0, 1.0, 4.4, 0, .012, "Laeufer_Schwarz"); moebel("Sessel", 3.5, 6.4, -90); spiegel(-4.36, 6.4, 90, .7, 1.3)
    lampen("Kronleuchter", ((0, 3.4),), 3.5, "weiss", 1.8); licht(-2.6, 6.6, 2.6, "weiss", .7); licht(2.6, 6.6, 2.6, "weiss", .7); theke_platz(0, 4.5, tief=1.9); waren(-2.4, 2.4, 5.2, 1.02, 6); mensch(-2.8, 3.4, 180, "gast", "schaut"); mensch(1.9, 1.6, -60, "personal", "steht"); klang("Laden")
    tun(-1.0, 7.0, 90, "ansehen", "Den grünen Stein betrachten", "Er war schon dreimal gestohlen. Einmal vom Besitzer."); tun(3.4, 6.4, 180, "sitzen", "In den Sessel setzen", "Hier flüstert sogar die Uhr.", True, .42)


def stein(x, y, z_, r, s): T.flaechen([(x + r * math.cos(PI / 3 * i), y + r * math.sin(PI / 3 * i), z_ + r * .3) for i in range(6)] + [(x + r * .55 * math.cos(PI / 3 * i), y + r * .55 * math.sin(PI / 3 * i), z_ + r * .75) for i in range(6)] + [(x, y, z_ - r * .8)], [(i, (i + 1) % 6, 6 + (i + 1) % 6, 6 + i) for i in range(6)] + [tuple(range(6, 12))] + [((i + 1) % 6, i, 12) for i in range(6)], s, 0)


def schmuck(x, y, d):
    with lage(x, y, 0, d):
        for i in range(5): q = -.6 + i * .3; (stein(q, -.02, .93, .035, ("Buntglas_Rot", "Diamant", "Buntglas_Blau", "Gold", "Buntglas_Gruen")[i]) if i % 2 else rohr([(q + .07 * math.cos(a), -.02 + .09 * math.sin(a), .90) for a in [2 * PI * j / 12 for j in range(12)]], .009, "Gold", 5, zu=True))


@ort("pfandhaus", 11, 12, 2, reihe=True, kamera=((-5.4, -11.0, 1.8), (.1, 0, 4.4), 22), innen=((-4.2, 1.1, 1.75), (2, 7, 1.4), 18, (-1.2, 3.4, 60)))
def pfandhaus():
    """Schmutziggelbes Eckhaus, Fenster hinter Gittern, voll mit fremden Sachen, drei goldene Kugeln am Ausleger"""
    b, t, h = 10.6, 11.6, 7.8; W = Wand(-b / 2, b / 2, h, "Klinker_Gelb")
    tuer(W, 1.6, 1.2, 2.4, stil="stahl", s="Lack_Braun"); schaufenster(W, -4.8, .4, .7, 2.75, "eckig", "Lack_Braun", 4); schaufenster(W, 2.9, 4.8, .7, 2.75, "eckig", "Lack_Braun", 2)
    for x in (-3.8, -1.2, 1.4, 4.0): fenster(W, x, 4.6, 1.0, 1.8, rahmen="Lack_Braun", sturz="keil", licht=x == -1.2)
    W.bau(); koerper(b, t, h, "Klinker_Gelb"); gesims(-b / 2, b / 2, h - .2, "Lack_Braun", "gross", .3); [gitterband(x0, x1, -.10, .72, 2.72, "Eisen", .16, False) for x0, x1 in ((-4.75, .35), (2.95, 4.75))]
    k(-b / 2, b / 2, -.18, 0, 2.95, 3.65, "Lack_Gelb", .02); schrift("PFANDHAUS LUX", -.6, -.22, 3.3, .46, "Lack_Rot", "BlackOpsOne-Regular", .03, 1.0); schrift("ANKAUF · VERKAUF · KEINE FRAGEN", 0, -.06, 4.05, .20, "Neon_Gelb", "Audiowide-Regular", .03)
    rohr([(4.2, 0, 4.9), (4.2, -1.7, 4.9)], .05, "Messing", 8); rohr([(4.2, 0, 5.8), (4.2, -1.5, 4.95)], .03, "Messing", 6)
    for dx, dy, dz in ((-.42, -1.35, 4.1), (.42, -1.35, 4.1), (0, -1.35, 3.42)): kugel(4.2 + dx, dy, dz, .33, "Gold", n=22, m=14); rohr([(4.2, -1.35, 4.9), (4.2 + dx * .6, dy, 4.6), (4.2 + dx, dy, dz + .3)], .025, "Messing", 6)
    neon([(.75, .15), (.75, 2.62), (2.45, 2.62), (2.45, .15)], "Neon_Rot", .02, -.06); aussenlicht(3.6, -2.2, 4.4, "gold", .8); aussenlicht(-2.5, -1.2, 2.9, "gold", .7); aussenlicht(1.6, -1.0, 2.2, "rot", .4); moebel("Fahrrad", -3.2, -.5); huelle(-b / 2, b / 2, 0, t, tueren=((1.6, 1.05),))
    raum(-5.0, 5.0, .3, 9.0, 3.2, "Dielen_Grau", "Tapete_Creme", "Lack_Creme", (1.0, "Altholz"), W)
    with teil("innen"):
        theke(-5.0, 2.8, 5.8, 6.4, 1.0, "Altholz", "Eiche", 7, fuss=None); gitterband(-5.0, 2.8, 6.1, 1.05, 2.5, "Eisen", .14, False); k(-5.0, 2.86, 6.05, 6.15, 2.5, 2.56, "Eisen"); k(-1.6, -.8, 6.04, 6.16, 1.05, 1.45, "Lack_Schwarz") if False else None; T.Z.G.hind[-1:]; stoss(2.8, 5.0, 6.0, 6.2, 0, 2.5); gitterband(2.8, 5.0, 6.1, 0, 2.5, "Eisen", .14, False)
        moebel("Kistenregal", -3.6, 8.75); moebel("Buecherregal", -1.2, 8.8); moebel("Kistenregal", 1.2, 8.75); moebel("Aktenschrank", 3.2, 8.6); moebel("Klavier", -4.5, 3.4, 90); moebel("Vitrine_Tief", -1.2, 3.8, 90); moebel("Vitrine_Tief", 4.4, 3.4, -90); moebel("Vitrine_Hoch", 4.6, 5.0, -90)
        [uhr(-4.6 + i * .9, 8.98, 2.75, .2, ("Nussholz", "Messing")[i % 2], (i * 5 % 12, i * 17 % 60)) for i in range(11)]
        for i in range(9):  # Schaufensterware
            x = -4.5 + i * .55; h_ = (.55, .3, .75, .4, .6, .35, .7, .45, .5)[i]; kx(x, .75, 0, .5, .6, .7 if i % 2 else .55, "Altholz", .01); (drehen(x, .75, .70 if i % 2 else .55, [(0, 0), (.09, 0), (.14, h_ * .5), (.05, h_ * .8), (.08, h_), (0, h_)], ("Bronze", "Porzellan", "Lack_Blau", "Zinn")[i % 4], 12) if i % 3 else geige(x, .75, .72))
        stoss(-4.8, .3, .4, 1.1); kx(3.9, .75, 0, 1.7, .6, .6, "Altholz", .01); stoss(3.0, 4.8, .4, 1.1); [geige(3.4 + i * .5, .75, .62) for i in range(3)]; geige(4.96, 7.4, 1.7); moebel("Lautsprecher", -2.2, 1.6); moebel("Boxsack", 3.6, 1.9, z_=3.2, fest=False); moebel("Globus", .2, 3.8); moebel("Kisten_Stapel", -4.4, 1.7)
    lampen("Lampe_Emaille", ((-2.4, 4.6), (2.4, 4.0), (-1.0, 7.4)), 3.2, "gold", 1.0); theke_platz(-1.2, 5.1, tief=1.95); waren(-4.4, .2, 6.0, 1.05, 5); mensch(3.6, 2.8, 0, "gast", "schaut"); klang("Laden")
    tun(-3.8, 3.4, 180, "hoeren", "Auf dem fremden Klavier eine Taste drücken", "Irgendwo im Haus hört jemand auf zu atmen."); tun(-.4, 3.8, 180, "ansehen", "Die Ringe zählen", "Siebenundzwanzig Eheringe. Kein Mitleid im Preis.")


def geige(x, y, z_):
    with lage(x, y, z_): p = [(0, 0), (.10, .02), (.12, .10), (.08, .17), (.10, .25), (.07, .33), (0, .35), (-.07, .33), (-.10, .25), (-.08, .17), (-.12, .10), (-.10, .02)]; platte(p, -.03, .03, "Mahagoni"); k(-.012, .012, -.045, -.03, .12, .60, "Ebenholz"); drehen(0, 0, .60, [(.02, 0), (.025, .04), (0, .07)], "Mahagoni", 8)


@ort("blumen", 10, 10, 2, kamera=((-5.4, -10.4, 1.8), (.1, 0, 3.0), 23), innen=((-3.6, 1.0, 1.75), (2, 6, 1.2), 18, (.6, 3.4, 150)))
def blumen():
    """Gewaechshaus aus weissem Eisen und Glas, ueberwachsen, davor Stufen voller Blumen"""
    b, t, h = 8.4, 9.0, 3.2; sg = [(b / 2, h)] + [(b / 2 * math.cos(PI * i / 14), h + 2.6 * math.sin(PI * i / 14)) for i in range(1, 14)] + [(-b / 2, h)]; W = Wand(-b / 2, b / 2, h, "Lack_Weiss", oben=sg, dick=.12)
    tuer(W, 0, 1.5, 2.5, "bogen", stil="glas", s="Lack_Gruen", fluegel=2, oben=.6); schaufenster(W, -4.0, -1.0, .5, 3.0, "eckig", "Lack_Weiss", 4, 1.9); schaufenster(W, 1.0, 4.0, .5, 3.0, "eckig", "Lack_Weiss", 4, 1.9)
    p = W.loch_(-3.2, 3.2, 3.55, 5.35, "bogen", True); scheibe(p, .06); [k(q - .025, q + .025, .02, .10, *(lambda a: (a[0], a[1]))(T.spanne(p, x=q)), "Lack_Weiss") for q in (-2.4, -1.6, -.8, 0, .8, 1.6, 2.4)]; W.bau()
    n = 14; q = [(b / 2 * math.cos(PI * i / n), h + 2.6 * math.sin(PI * i / n)) for i in range(n + 1)]
    for j in range(7): y = .1 + j * (t - .2) / 6; rohr([(x, y, c) for x, c in q], .045, "Lack_Weiss", 6, True); [k(v * b / 2 - .04, v * b / 2 + .04, y - .04, y + .04, 0, h, "Lack_Weiss") for v in (-1, 1)]
    for i in range(0, n + 1, 2): rohr([(q[i][0], .1, q[i][1]), (q[i][0], t - .1, q[i][1])], .03, "Lack_Weiss", 5)
    T.flaechen([(x, y, c) for y in (.06, t) for x, c in q], [(i, i + 1, n + 2 + i, n + 1 + i) for i in range(n)], "Glas", 60); T.flaechen([(v * b / 2, y, c) for v in (-1, 1) for y, c in ((.06, .5), (t, .5), (t, h), (.06, h))], [(0, 1, 2, 3), (4, 5, 6, 7)], "Glas", 0); [k(v * b / 2 - .08, v * b / 2 + .08, .1, t, 0, .5, "Klinker_Weiss") for v in (-1, 1)]; T.flaechen([(-b / 2, t, 0), (b / 2, t, 0)] + [(x, t, c) for x, c in q], [tuple(range(n + 3))], "Klinker_Weiss", 0); T.Z.G.hoch = 6
    schrift("Blumen Moritz", 0, -.10, 3.27, .50, "Neon_Pink", "GreatVibes-Regular", .05, fett=.02); buesche(-4.4, -3.3, -.15, .1, 2.6, 4.2, saat=5); buesche(3.4, 4.4, -.15, .1, 3.0, 4.6, saat=8); r = random.Random(9); [kugel(r.choice((-1, 1)) * r.uniform(3.3, 4.3), -.2, r.uniform(2.8, 4.4), .07, "Lack_Rosa", n=6, m=4) for _ in range(24)]
    for v in (-1, 1): [stufe_blumen(v * 2.7, -.45 - j * .4, .75 - j * .3, 2.6, j + v) for j in range(3)]; stoss(min(v * 1.35, v * 4.05), max(v * 1.35, v * 4.05), -1.45, 0, 0, 1.0)
    birnen([(-4.2, -.3, 3.1), (-2.1, -.5, 2.9), (0, -.3, 3.05), (2.1, -.5, 2.9), (4.2, -.3, 3.1)], abstand=.35); aussenlicht(-2.6, -1.8, 2.4, "warm", .8); aussenlicht(2.6, -1.8, 2.4, "pink", .7); huelle(-b / 2, b / 2, 0, t, tueren=((0, 1.35),), dick=.12)
    raum(-4.1, 4.1, .15, 8.9, 3.2, "Terrazzo_Gruen", "Glas", None, None, W, sims=None, fuss=None, waende="")
    with teil("innen"):
        moebel("Werkbank", 0, 6.4, 0); k(-1.2, 1.2, 6.0, 6.8, .9, .94, "Lack_Gruen", .01); moebel("Kasse", .8, 6.5, 0, .94); [strauss(-.7 + i * .5, 6.4, .94, i) for i in range(3)]
        for x, d in ((-3.75, 90), (3.75, -90)):
            for y in (2.2, 4.4, 6.6): 
                with lage(x, y, 0, d): [stufe_blumen(0, -.1 - j * .38, .85 - j * .32, 1.9, int(y * 3) + j) for j in range(3)]; stoss(-1.0, 1.0, -1.1, .2, 0, 1.2)
        moebel("Palme", -2.6, 8.2); moebel("Palme", 2.6, 8.2); moebel("Kegelbaum", 0, 8.3); [moebel("Laden_Orchidee", -1.6 + i * .8, 8.5, 0, 1.4, 1, False) for i in range(5)]; k(-2, 2, 8.4, 8.7, 1.36, 1.4, "Eiche"); [drehen(-1.6 + i * 1.6, 4.0 + (i % 2) * 1.4, 2.5, [(0, 0), (.16, .05), (.20, .16)], "Kupfer_Blank", 12) or kugel(-1.6 + i * 1.6, 4.0 + (i % 2) * 1.4, 2.75, .28, "Laubwand", n=9, m=6) or rohr([(-1.6 + i * 1.6, 4.0 + (i % 2) * 1.4, 2.7), (-1.6 + i * 1.6, 4.0 + (i % 2) * 1.4, 5.0)], .008, "Eisen", 4) for i in range(3)]
    lampen("Lampe_Emaille", ((-1.4, 2.4), (1.4, 2.4), (0, 5.8)), 4.0, "warm", 1.2); theke_platz(0, 5.3, tief=2.0); waren(-1.0, .4, 6.3, .95, 3); mensch(-2.2, 3.4, 160, "gast", "schaut"); klang("Laden")
    tun(2.2, 4.4, 0, "ansehen", "An den Rosen riechen", "Für einen Atemzug riecht Port Halden nach Mai.")


def stufe_blumen(x, y, h, b, saat):
    """Holzstufe mit Eimern voller Blumen"""
    k(x - b / 2, x + b / 2, y - .18, y + .18, h - .06, h, "Eiche"); [k(x + v * (b / 2 - .1) - .03, x + v * (b / 2 - .1) + .03, y - .1, y + .1, 0, h, "Eiche") for v in (-1, 1)] if h > .1 else None; r = random.Random(int(saat * 13 + 5)); n = round(b / .42)
    for i in range(n): strauss(x - b / 2 + (i + .5) * b / n, y, h, r.randrange(9))


def strauss(x, y, z_, i):
    z(x, y, z_, z_ + .22, .10, "Zinn", .13, 10); r = random.Random(i); s = ("Lack_Rot", "Lack_Rosa", "Lack_Gelb", "Lack_Weiss", "Lack_Pflaume", "Lack_Orange")[i % 6]; kugel(x, y, z_ + .30, .15, "Laubwand", sz=.8, n=8, m=5); [kugel(x + r.uniform(-.15, .15), y + r.uniform(-.15, .15), z_ + .36 + r.random() * .13, .048, s, n=6, m=4) for _ in range(11)]


@ort("buechsenmacher", 11, 12, 2, reihe=True, kamera=((-5.4, -11.0, 1.8), (.1, 0, 4.2), 22), innen=((-4.2, 1.1, 1.75), (2, 7, 1.4), 18, (.8, 3.4, 150)))
def buechsenmacher():
    """Jagdhaus aus dunklem Holz und Bruchstein, Geweih im Giebel, eiserne Laeden, ein Hirsch aus Messing"""
    b, t, h = 10.4, 11.6, 5.6; W = Wand(-b / 2, b / 2, 3.5, "Schiefermauer", dick=.4)
    tuer(W, 0, 1.3, 2.5, "korb", stil="bretter", s="Nussholz", griff="Eisen"); schaufenster(W, -4.5, -1.5, 1.0, 2.7, "korb", "Eisen", 6, 1.85); schaufenster(W, 1.5, 4.5, 1.0, 2.7, "korb", "Eisen", 6, 1.85); W.bau()
    koerper(b, t, h, "Bretter_Gruen", dach=None, attika=0); U = Wand(-b / 2 - .4, b / 2 + .4, h, "Bretter_Gruen", oben=[(b / 2 + .4, h), (0, h + 4.6), (-b / 2 - .4, h)], z0=3.5)
    with lage(0, -.4, 0): [fenster(U, x, 4.2, 1.1, 1.3, rahmen="Lack_Rot", teile=(2, 2), sturz=None, bank="Nussholz") for x in (-3.0, 3.0)]; fenster(U, 0, 4.3, 1.3, 1.6, rahmen="Lack_Rot", teile=(2, 3), bank="Nussholz"); U.bau(); [k(x + v * .85 - .28, x + v * .85 + .28, -.07, 0, 4.2, 5.5, "Lack_Rot", .015) for x in (-3.0, 3.0) for v in (-1, 1)]
    dach_sattel(b + .8, t + .4, h, 4.6, "Holzschindel", y=-.4, laengs=True, ueber=.75, giebel="Bretter_Gruen"); [k(x - .1, x + .1, -.8, 0, 3.3, 3.52, "Nussholz", .02) for x in [-5.2 + i * 1.3 for i in range(9)]]; T.Z.G.hoch = 10.6
    for v in (-1, 1): platte([(v * .0, h + 4.7), (v * (b / 2 + 1.3), h - .55), (v * (b / 2 + 1.0), h - .75), (v * .0, h + 4.25)][::v], -1.22, -1.12, "Nussholz")
    with lage(0, -.5, 7.3): geweih(1.9)
    k(-2.6, 2.6, -.55, -.42, 3.6, 4.05, "Nussholz", .03) if False else None; k(-4.2, 4.2, -.60, -.40, 2.95, 3.45, "Nussholz", .03); schrift("BÜCHSENMACHEREI KORN", 0, -.64, 3.2, .30, "Messing", "Rye-Regular", .03)
    laterne(-1.05, 2.35, 0); laterne(1.05, 2.35, 0); aussenlicht(0, -2.2, 6.4, "gold", 1.0); aussenlicht(-3, -1.4, 2.9, "gold", .6); aussenlicht(3, -1.4, 2.9, "gold", .6); moebel("Fass", 4.8, -.5); moebel("Kiste", -4.7, -.45); huelle(-b / 2, b / 2, 0, t, tueren=((0, 1.15),))
    raum(-4.8, 4.8, .4, 9.0, 3.3, "Dielen_Dunkel", "Bretter_Natur", "Lack_Creme", None, W, fuss="Nussholz", sims="Nussholz")
    with teil("innen"):
        for y in (2.0, 4.2, 6.4, 8.4): k(-4.8, 4.8, y - .12, y + .12, 3.05, 3.3, "Altholz", .02)
        theke(-3.6, 1.8, 6.0, 6.6, .95, "Nussholz", "Eiche", 5, fuss=None); moebel("Laden_Waffenwand", 0, 8.9) if "Laden_Waffenwand" in LADEN else None; moebel("Kistenregal", -4.5, 3.6, 90); moebel("Vitrine_Tief", 4.3, 3.4, -90); moebel("Ofen", 4.2, 6.2, -90); moebel("Sessel", 3.0, 7.6, -60); k(-1.2, 1.2, 2.6, 4.4, 0, .02, "Fell", .0)
        with lage(4.75, 6.2, 2.55, -90): geweih(.6)
        with lage(-4.75, 6.4, 2.3, 90): geweih(.7)
        for i in range(4): gewehr(-2.6 + i * 1.5, 8.94, 1.3 + (i % 2) * .5); gewehr(-2.6 + i * 1.5, 8.94, 2.3 + (i % 2) * .3)
        k(-3.8, 3.8, 8.92, 8.98, .9, 2.95, "Tuch_Gruen"); k(-4.0, 4.0, 8.55, 9.0, 0, .85, "Nussholz", .02); stoss(-4.0, 4.0, 8.55, 9.0)
        for v in (-1, 1): schaukasten(W, v * 1.5, v * 4.5, .6, .95, "Nussholz"); [gewehr(v * 3.0, .75 + .02 * i, 1.10 + i * .28) for i in range(3)]
    lampen("Lampe_Emaille", ((-2.0, 3.4), (2.0, 3.4), (-1.0, 6.2)), 3.3, "gold", 1.); licht(4.0, 6.1, .8, "rot", .35, 3); theke_platz(-.8, 5.3, tief=1.95); waren(-3.2, 1.4, 6.3, 1.0, 6); mensch(-3.0, 3.6, 180, "gast", "schaut"); klang("Laden")
    tun(3.1, 6.6, 0, "ansehen", "Sich am Ofen die Hände wärmen", "Zwei Minuten ohne Stadt."); sitz(2.9, 7.5, 180, .42)


LADEN = set(T.L.TEILE)and {"Laden_" + n for n in T.L.TEILE}


def geweih(g, s="Messing"):
    """Hirschkopf mit Geweih, Blick nach -y"""
    kugel(0, -.10 * g, 0, .16 * g, s, sy=1.1, sz=1.2, n=12, m=8); kugel(0, -.26 * g, -.10 * g, .09 * g, s, sy=1.5, sz=.9, n=10, m=6); drehen(0, .0, -.2 * g, [(0, -.02), (.24 * g, -.02), (.24 * g, .03), (0, .03)], "Nussholz", 16, (0, -1, 0)); [kugel(v * .19 * g, -.06 * g, .10 * g, .05 * g, s, sx=1.8, sz=.7, n=8, m=5) for v in (-1, 1)]
    for v in (-1, 1):
        rohr([(v * .07 * g, -.06 * g, .14 * g), (v * .24 * g, -.10 * g, .40 * g), (v * .50 * g, -.12 * g, .66 * g), (v * .50 * g, -.12 * g, 1.05 * g)], [.034 * g, .030 * g, .024 * g, .006 * g], "Kornblond", 7, True)
        for a, c, d, e in ((.20, .34, .10, .62), (.36, .53, .28, .92), (.50, .70, .74, .98)): rohr([(v * a * g, -.10 * g, c * g), (v * d * g, -.16 * g, e * g)], [.02 * g, .005 * g], "Kornblond", 6)


def gewehr(x, y, z_):
    with lage(x, y, z_): platte([(-.62, -.02), (-.60, .10), (-.28, .05), (-.05, .06), (.25, .04), (.25, 0), (-.05, -.02), (-.30, -.02)], -.025, .025, "Mahagoni"); rohr([(-.05, 0, .055), (.70, 0, .055)], .014, "Eisen", 6); k(-.10, .02, -.02, .02, .03, .08, "Eisen"); [k(q - .02, q + .02, -.06, .05, -.05, .02, "Messing") for q in (-.4, .3)]


@ort("gewuerz", 14, 18, 3, reihe=True, kamera=((-7.0, -13.2, 1.8), (.1, 0, 6.0), 20), innen=((-5.6, 1.1, 1.75), (2, 9, 1.4), 18, (.8, 4.4, 140)))
def gewuerz():
    """Schmaler hoher Speicher mit Ladeluken, Flaschenzug, orange gekalkt, bunte Pulverkegel vor der Tuer"""
    b, t, h = 13.4, 17.4, 9.6; g = [(b / 2, h)] + [(b / 2 - .9, h), (b / 2 - .9, h + 1.3), (b / 2 - 2.3, h + 1.6), (b / 2 - 2.6, h + 3.2), (1.6, h + 3.5), (1.4, h + 4.4), (0, h + 5.0)]; W = Wand(-b / 2, b / 2, h, "Putz_Ocker", oben=g + [(-x, c) for x, c in reversed(g[:-1])], dick=.45)
    tuer(W, 0, 2.2, 3.0, "korb", stil="bretter", s="Lack_Gruen", griff="Eisen", fluegel=2); [schaufenster(W, *q, .8, 2.9, "korb", "Lack_Gruen", 3) for q in ((-6.0, -3.9), (-3.5, -1.7), (1.7, 3.5), (3.9, 6.0))]
    for i, zz in enumerate((4.2, 6.8, 9.6)):
        k(-1.0, 1.0, -.06, 0, zz, zz + 1.9, "Bretter_Gruen", .01); [k(v * 1.0 - .09, v * 1.0 + .09, -.09, 0, zz - .1, zz + 2.0, "Sandstein") for v in (-1, 1)]; k(-1.15, 1.15, -.12, 0, zz + 1.95, zz + 2.12, "Sandstein", .02); k(-1.2, 1.2, -.35, 0, zz - .16, zz, "Eiche", .02)
        for x in ((-5.2, -3.1, 3.1, 5.2) if i < 2 else (-2.6, 2.6)): fenster(W, x, zz + .2, .9, 1.3, "korb", "Lack_Gruen", (2, 2), sturz="bogen", bank="Sandstein")
    W.bau(); koerper(b, t, h, "Putz_Ocker", dach=None, attika=0, hinten="Klinker_Rot"); dach_sattel(b - 1.6, t - .5, h, 4.0, "Ziegeldach", y=.45, laengs=True, giebel="Klinker_Rot", ueber=.1); k(-.14, .14, -1.7, .4, 12.35, 12.6, "Eiche", .02); drehen(-.06, -1.45, 12.05, [(.2, 0), (.24, .02), (.18, .06), (.24, .10), (.2, .12)], "Eisen", 14, (1, 0, 0)); rohr([(0, -1.45, 12.0), (0, -1.45, 8.6)], .02, "Leinen", 5); T.Z.G.hoch = 14.8
    with lage(0, -1.45, 7.6): moebel("Sack", 0, 0, 0, 0, 1.3, False); rohr([(-.2, 0, .85), (0, 0, 1.1), (.2, 0, .85)], .015, "Leinen", 5)
    k(-4.4, 4.4, -.10, 0, 3.3, 3.95, "Lack_Rot", .02); schrift("GEWÜRZSPEICHER KARG", 0, -.14, 3.62, .40, "Gold", "AlmendraDisplay-Regular", .03, 1.05, fett=.014)
    for i, x in enumerate((-5.6, -4.6, -3.6, -2.6, 2.6, 3.6, 4.6, 5.6)): kegel_gewuerz(x, -.62, i)
    laterne(-1.4, 2.6); laterne(1.4, 2.6); [markise(min(v * 1.6, v * 6.2), max(v * 1.6, v * 6.2), 3.2, 1.3, "Streif_Gelb", .5, y=-.1) for v in (-1, 1)]; aussenlicht(-3.8, -1.2, 2.4, "gold", 1.0); aussenlicht(3.8, -1.2, 2.4, "gold", 1.0); aussenlicht(0, -2.0, 6.0, "gold", 1.0); huelle(-b / 2, b / 2, 0, t, tueren=((0, 2.0),))
    raum(-6.2, 6.2, .45, 13.6, 3.9, "Dielen_Hell", "Putz_Terra", "Lack_Creme", None, W, sims=None, fuss="Altholz")
    with teil("innen"):
        for y in (3.6, 7.2, 10.8):
            k(-6.2, 6.2, y - .14, y + .14, 3.6, 3.9, "Altholz", .02)
            for x in (-3.4, 3.4): kx(x, y, 0, .3, .3, 3.6, "Altholz", .02); stoss(x - .16, x + .16, y - .16, y + .16); [rohr([(x, y, 3.0), (x + v * .55, y, 3.6)], .07, "Altholz", 4) for v in (-1, 1)]
        for j, y in enumerate((3.0, 5.4)):
            for i in range(5): kegel_gewuerz(-2.0 + i * 1.0, y, i + j * 3)
        apothekerschrank(0, 13.55, 8.0, s="Altholz"); theke(-2.6, 2.6, 9.4, 10.0, .95, "Altholz", "Eiche", 5, fuss=None); moebel("Waage", -1.4, 9.7, 0, 1.0); moebel("Kasse", 1.9, 9.75, 0, 1.0)
        for x, y in ((-5.7, 2.0), (-5.6, 2.7), (-5.8, 3.4), (5.7, 2.2), (5.6, 2.9), (5.7, 8.6), (5.2, 9.0), (-5.6, 9.4)): moebel("Sack", x, y)
        moebel("Kistenregal", -5.9, 6.4, 90); moebel("Kistenregal", 5.9, 5.6, -90); [rohr([(-4 + i * 1.3, 7.2, 3.6), (-4 + i * 1.3, 7.2, 3.0)], .01, "Leinen", 4) or [kugel(-4 + i * 1.3 + math.cos(j) * .07, 7.2 + math.sin(j) * .07, 3.05 - j * .06, .05, ("Lack_Rot", "Laubwand", "Lack_Creme")[i % 3], sz=1.6, n=6, m=4) for j in range(9)] for i in range(7)]
    lampen("Lampe_Emaille", ((0, 4.2), (-4.6, 5), (4.6, 7), (0, 9.2)), 3.8, "gold", 1.1); theke_platz(0, 8.7, tief=1.95); waren(-1.0, 1.4, 9.6, 1.0, 4); mensch(-2.6, 4.2, 40, "gast", "schaut"); klang("Laden"); tun(1.0, 4.2, 90, "ansehen", "Am Safran riechen", "Teurer als Gold, sagt Karg. Und ehrlicher.")


def kegel_gewuerz(x, y, i):
    """Offener Sack mit Pulverkegel"""
    s = ("Gewuerz_Rot", "Gewuerz_Gelb", "Gewuerz_Gruen", "Lack_Pflaume", "Gewuerz_Gelb", "Kaffeebohne", "Gewuerz_Rot")[i % 7]; drehen(x, y, 0, [(0, 0), (.30, 0), (.36, .15), (.35, .50), (.40, .56), (.36, .62), (.33, .56)], "Leinen", 14); drehen(x, y, .52, [(.35, 0), (.18, .22), (0, .38)], s, 16); stoss(x - .32, x + .32, y - .32, y + .32, 0, .8)


@ort("weinkeller", 16, 18, 5, kamera=((-7.8, -13.4, 1.8), (.1, 0, 3.6), 21), innen=((-5.6, 1.4, 1.75), (2, 11, 1.3), 18, (1.0, 5.0, 140)))
def weinkeller():
    """Ein Weinfass als Haus: die Front ist der Boden eines liegenden Riesenfasses in einem Huegel aus Reben und Stein"""
    R = 3.9; W = Wand(-7.4, 7.4, 4.2, "Sandstein", oben=[(7.4, 3.2), (5.6, 4.0), (3.9, 4.6), (-3.9, 4.6), (-5.6, 4.0), (-7.4, 3.2)], dick=.5)
    tuer(W, 0, 1.7, 2.7, "bogen", stil="bretter", s="Eiche", griff="Eisen", fluegel=2); W.loch.append(dict(W.loch[-1])) if False else None
    [fenster(W, x, 1.3, 1.0, 1.4, "bogen", "Eiche", (2, 2), True, durch=True, bank="Sandstein") for x in (-5.6, 5.6)]; W.bau(); n = 40
    a = [2 * PI * i / n for i in range(n)]; kreis = [(R * math.cos(q), 3.55 + R * math.sin(q)) for q in a]; kreis = [(x, max(0, c)) for x, c in kreis]; tl = umriss(-.95, .95, 0, 2.95, "bogen"); platte(kreis, -.55, -.35, "Bretter_Natur", loecher=[tl[::-1]]); ring_(kreis, .30, -.80, -.02, "Eiche"); [T.flaechen([(R * q * math.cos(u), y, max(0, 3.55 + R * q * math.sin(u))) for y, q in ((-.80 + j * .2, 1.0 + .01 * j), (-.65 + j * .2, 1.0 + .01 * j)) for u in a], [(i, (i + 1) % n, n + (i + 1) % n, n + i) for i in range(n)], "Eisen", 40) for j in range(0)]
    ring_(tl, .14, -.72, -.02, "Sandstein"); k(-3.1, 3.1, -.75, -.5, 3.2, 3.5, "Eiche", .03); schrift("WEINKELLER", 0, -.66, 4.35, .74, "Gold", "Cinzel", .05, 1.05, fett=.012); schrift("REBE", 0, -.66, 5.4, .62, "Gold", "Cinzel", .05, 1.3, fett=.012)
    for i in range(6): r = random.Random(i); [kugel((i - 2.5) * .28 + r.uniform(-.1, .1), -.62, 6.25 + j * .16 - abs(i - 2.5) * -.10, .12, "Lack_Pflaume", n=9, m=6) for j in range(4)]
    drehen(0, -.70, .55 + 3.05, [(.14, 0), (.16, .06), (0, .08)], "Messing", 14, (0, -1, 0)); T.Z.G.hoch = 8.4
    e = []; nx, ny = 12, 9; f_ = lambda x, y: max(0.3, (3.4 + 4.4 * math.exp(-((x / 5.2) ** 4))) * min(1, (18.2 - y) / 4.) if True else 0)
    e = [(-7.9 + 15.8 * i / nx, .05 + 17.6 * j / ny, 0 if i in (0, nx) else f_(-7.9 + 15.8 * i / nx, 17.6 * j / ny)) for j in range(ny + 1) for i in range(nx + 1)]; T.flaechen(e, [(j * (nx + 1) + i, j * (nx + 1) + i + 1, (j + 1) * (nx + 1) + i + 1, (j + 1) * (nx + 1) + i) for j in range(ny) for i in range(nx)], "Moos", 50, (0, 0, 1)); T.flaechen([e[i] for i in range(nx + 1)] + [(e[i][0], .05, 0) for i in range(nx + 1)], [(i, i + 1, nx + 2 + i, nx + 1 + i) for i in range(nx)], "Moos", 0, (0, -1, 0)); k(-7.8, 7.8, 17.6, 17.8, 0, 1.6, "Sandstein"); [buesche(x - 1, x + 1, y - .3, y + .3, f_(x, y) - .1, .7, saat=int(x * 3 + y)) for x in (-5, 0, 5) for y in (4, 8, 12)]
    for x in (-4.7, 4.7): moebel("Fass", x, -.8); moebel("Fass", x + (.75 if x > 0 else -.75), -.7)
    laterne(-1.55, 2.5, -.8); laterne(1.55, 2.5, -.8); aussenlicht(0, -2.8, 4.6, "gold", 1.6); aussenlicht(-5.6, -1.4, 2.6, "gold", .5); aussenlicht(5.6, -1.4, 2.6, "gold", .5); huelle(-7.6, 7.6, 0, 17.6, tueren=((0, 1.5),))
    raum(-6.0, 6.0, .5, 14.0, 3.1, "Terrazzo_Dunkel", "Klinker_Braun", None, None, W, sims=None, fuss=None); m = 14
    with teil("innen"):  # Gewoelbe
        for x0 in (-6.0, -2.0, 2.0): q = [(x0 + 2 - 2 * math.cos(PI * i / m), 2.6 + 1.35 * math.sin(PI * i / m)) for i in range(m + 1)]; T.flaechen([(x, y, c) for y in (.5, 14.0) for x, c in q], [(i, i + 1, m + 2 + i, m + 1 + i) for i in range(m)], "Klinker_Braun", 60, (0, 0, -1)); [platte(q + [(x0 + 4, 4), (x0, 4)], y - .02, y + .02, "Klinker_Braun") for y in (.52, 13.98)]; [ring_ and T.flaechen([(x0 + 2 - (2 - d) * math.cos(PI * i / m), yy, 2.6 + (1.35 - d) * math.sin(PI * i / m)) for yy in (y - .18, y + .18) for i in range(m + 1) for d in (.12,)], [(i, i + 1, m + 2 + i, m + 1 + i) for i in range(m)], "Sandstein", 60, (0, 0, -1)) for y in (3.6, 7.2, 10.8)]
        for x in (-2, 2):
            for y in (3.6, 7.2, 10.8): kx(x, y, 0, .5, .5, 2.6, "Sandstein", .03); stoss(x - .26, x + .26, y - .26, y + .26); kx(x, y, 2.4, .62, .62, .2, "Sandstein", .03)
        for i in range(5): moebel("Fass_Liegend", -5.2, 1.8 + i * 1.5, 90, 0, 1.35)
        for y in (2.4, 4.6, 6.8, 9.0): flaschenwand(5.95, y, 2.1, -90)
        theke(-1.6, 1.6, 11.4, 12.0, 1.0, "Eiche", "Eiche", 4, fuss=None); flaschenwand(0, 13.95, 3.4); [flasche(-1.0 + i * .25, 11.7, 1.05, "Flaschengruen") for i in range(5)]
        for x, y in ((0, 3.0), (0, 6.4)): drehen(x, y, 0, [(0, 0), (.30, 0), (.36, .3), (.30, .9), (.42, .92), (.42, .97), (0, .97)], ["Eiche"] * 6, 18); stoss(x - .42, x + .42, y - .42, y + .42, 0, 1); [drehen(x + v * .18, y, .97, [(0, 0), (.035, 0), (.005, .015), (.005, .09), (.035, .13), (.03, .2)], "Glas", 9) for v in (-1, 1)]; moebel("Kerzen", x + 1.5, y + .4) if False else flasche(x, y + .2, .97); kugel(x, y - .2, 1.06, .025, "Feuer", sz=1.8, n=6, m=4)
    lampen("Lampe_Emaille", ((0, 3.0), (0, 6.4), (-4.0, 5.0), (4.0, 5.0), (0, 11.0)), 3.6, "gold", .8); theke_platz(0, 10.7, tief=1.9); [auslage(5.45, 2.0 + i * 1.6, 1.45, 180) for i in range(5)]; mensch(.75, 3.2, 170, "gast", "trinkt"); mensch(-.75, 2.9, 0, "gast", "trinkt"); klang("Bar")
    tun(0, 5.7, 90, "trinken", "Einen Schluck Rotwein probieren", "Beere, Leder, ein Hauch von Zollbetrug.")


def flaschenwand(x, y, b, dreh=0):
    """Regal mit liegenden Flaschen"""
    with lage(x, y, 0, dreh):
        k(-b / 2, b / 2, -.03, 0, 0, 2.3, "Altholz"); stoss(-b / 2, b / 2, -.42, 0, 0, 2.2); n = round(b / .17); r = random.Random(int(b * 9 + y))
        for i in range(0, n + 1, 3): q = -b / 2 + b * i / n; k(q - .015, q + .015, -.38, 0, 0, 2.3, "Altholz")
        for j in range(13):
            k(-b / 2, b / 2, -.36, 0, .04 + j * .175, .06 + j * .175, "Altholz") if j % 2 == 0 else None
            for i in range(n):
                if r.random() < .85: drehen(-b / 2 + (i + .5) * b / n, -.40, .115 + j * .175, [(0, 0), (.022, 0), (.022, .08), (.045, .14)], ["Lack_Rot" if r.random() < .5 else "Gold"] * 2 + ["Flaschengruen"], 7, (0, 1, 0))


@ort("autohaus", 28, 22, 10, kamera=((-13.5, -19, 1.9), (0, 0, 4.0), 21), innen=((-10.6, 1.6, 1.8), (2, 12, 1.4), 18, (-2.0, 5.0, 130)))
def autohaus():
    """Gebogene Glashalle mit fliegendem weissem Dach, ein Wagen auf dem drehenden Teller, ein anderer auf der Saeule"""
    b, t, h = 26.0, 20.0, 5.0; n = 20; W = Wand(-4.0, 4.0, h, "Lack_Weiss", dick=.2); tuer(W, 0, 3.0, 2.9, art="schiebe", stil="glas", s="Chrom", fluegel=2, oben=.4); W.bau()
    for v in (-1, 1):  # gebogene Glasfluegel
        p = [(v * (4 + 9 * math.sin(PI / 2 * i / n)), 6.0 - 6.0 * math.cos(PI / 2 * i / n)) for i in range(n + 1)]; T.flaechen([(x, y, q) for q in (.25, h) for x, y in p], [(i, i + 1, n + 2 + i, n + 1 + i) for i in range(n)], "Glas", 60); [k(x - .04, x + .04, y - .04, y + .04, 0, h, "Chrom") for x, y in p[::2]]; [rohr([(x, y, q) for x, y in p], .05, "Lack_Weiss", 6, True) for q in (.12, h - .05)]; [stoss(min(p[i][0], p[i + 2][0]) - .1, max(p[i][0], p[i + 2][0]) + .1, p[i][1] - .1, p[i + 2][1] + .1, 0, h) for i in range(0, n, 2)]; k(v * 12.9, v * 13.1, 6, t, 0, h, "Lack_Weiss"); stoss(min(v * 12.9, v * 13.1), max(v * 12.9, v * 13.1), 6, t, 0, h)
    k(-13, 13, t - .2, t, 0, h, "Lack_Weiss"); stoss(-13, 13, t - .2, t, 0, h); [stoss(min(v * 1.55, v * 4), max(v * 1.55, v * 4), 0, .25, 0, h) for v in (-1, 1)]
    dach = [(x, y) for x, y in [(14.2 * math.sin(PI * (i / 24 - .5)), 7.0 - 9.6 * math.cos(PI * (i / 24 - .5))) for i in range(25)]] + [(14.2, t + .4), (-14.2, t + .4)]; platte(dach, h, h + .35, "Lack_Weiss", "xy"); platte(einzug(dach, .35), h + .35, h + .9, "Lack_Rot", "xy"); neon([(x, y, h + .18) for x, y in einzug(dach, -.04)[:25]], "Neon_Rot", .05)
    schrift("AUTOHAUS HALDEN", 0, -2.75, h + 1.35, 1.0, "Neon_Weiss", "Audiowide-Regular", .16, 1.05); k(-6.6, 6.6, -2.45, -2.35, h + .8, h + .9, "Chrom"); [rohr([(x, -2.4, h + .9), (x, -1.2, h + .5)], .04, "Chrom", 6) for x in (-5, 5)]; T.Z.G.hoch = 8.5
    with lage(-10.8, -5.2, 0): drehen(0, 0, 0, [(0, 0), (1.3, 0), (1.3, .15), (.35, .3), (.28, 3.4), (1.2, 3.55), (1.2, 3.65), (0, 3.65)], ["Lack_Schwarz"] * 3 + ["Lack_Rot"] * 4, 26); stoss(-1.2, 1.2, -1.2, 1.2, 0, 3.6); moebel("Roadster", 0, 0, -25, 3.62, 1, False)
    [auto(x, -5.4, 0, f) for x, f in ((7.6, "Coupe"), (11.2, "Limousine"))]; [aussenlicht(x, -3.4, h - .3, "weiss", 1.4) for x in (-8, 0, 8)]; aussenlicht(-10.8, -8, 6, "weiss", 1.0)
    raum(-12.8, 12.8, .2, 19.8, h, "Marmor_Weiss", "Lack_Weiss", "Lack_Weiss", None, W, sims=None, fuss=None, waende="lrh")
    with teil("innen"):
        z(0, 9.0, 0, .22, 3.3, "Lack_Schwarz", n=40); rohr([(3.32 * math.cos(q), 9.0 + 3.32 * math.sin(q), .12) for q in [2 * PI * i / 40 for i in range(40)]], .03, "Neon_Rot", 6, zu=True); stoss(-2.9, 2.9, 6.4, 11.6, 0, 1.6); moebel("Staatskarosse", 0, 9.0, -35, .22, 1, False); auto(-8.4, 7.4, 30, "Coupe"); auto(8.4, 7.4, -30, "Limousine"); auto(-9.2, 13.6, 90, "Roadster")
        for q in (-8, 0, 8): [k(q + v * 1.6 - .05, q + v * 1.6 + .05, 4.0, 16, h - .06, h - .02, "Kaltlicht") for v in (-1, 1)]
        moebel("Schreibtisch", 6.6, 15.8); moebel("Stuhl", 6.0, 14.7, 180); moebel("Stuhl", 7.2, 14.7, 180); moebel("Sofa", 11.6, 13.0, -90); moebel("Palme", 12.0, 17.5); moebel("Palme", -12.0, 17.5); theke(-3.4, 1.2, 16.6, 17.3, 1.05, "Lack_Rot", "Lack_Weiss", 1, fuss=None); schrift("HALDEN", -1.1, 19.7, 3.4, 1.0, "Neon_Rot", "Audiowide-Regular", .10)
        [k(-12.78, -12.72, y - 1.1, y + 1.1, 1.4, 3.0, ("Lack_Rot", "Lack_Petrol", "Lack_Gelb")[i]) for i, y in enumerate((9.0, 12.4, 15.8))]
    [licht(x, y, 4.4, "weiss", 1.8, 11) for x, y in ((-8, 8), (0, 8), (8, 8), (0, 15.6))]; theke_platz(-1.1, 15.9, tief=2.1); mensch(3.6, 6.4, 120, "gast", "schaut"); mensch(4.2, 5.9, 130, "personal", "redet"); sitz(6.0, 14.7, 90, .47, "gast"); sitz(11.5, 13.0, 180); klang("Halle")
    tun(0, 5.6, 90, "ansehen", "Den Wagen auf dem Teller umrunden", "Er dreht sich nicht um dich. Aber fast.")


@ort("werkstatt", 20, 18, 8, kamera=((-9.6, -16, 1.9), (0, 0, 3.4), 21), innen=((-7.8, 1.4, 1.8), (1, 11, 1.2), 18, (.4, 4.6, 140)))
def werkstatt():
    """Wellblechhalle mit Bogendach und einem riesigen Kolben aus Stahl auf dem Dach, Reifenstapel, Grube"""
    b, t, h = 18.0, 16.0, 4.0; n = 18; o = [(b / 2, h)] + [(b / 2 * math.cos(PI * i / n), h + 3.4 * math.sin(PI * i / n)) for i in range(1, n)] + [(-b / 2, h)]; W = Wand(-b / 2, b / 2, h, "Wellblech_Rost", oben=o)
    tuer(W, 0, 4.2, 3.6, art="offen", stil="keine", s="Lack_Gelb"); W.loch_(4.0, 7.6, 1.2, 3.2, "eckig", True); ring_(umriss(4.0, 7.6, 1.2, 3.2), .08, -.04, .1, "Eisen"); [k(4 + i * .9 - .02, 4.02 + i * .9, .02, .08, 1.2, 3.2, "Eisen") for i in range(1, 4)]; k(4, 7.6, .02, .08, 2.18, 2.22, "Eisen"); scheibe(umriss(4.0, 7.6, 1.2, 3.2), .05); W.bau()
    k(-7.9, -3.0, -.10, 0, 0, 3.4, "Lack_Gelb", .01); [k(-7.9, -3.0, -.14, -.10, .1 + i * .42, .14 + i * .42, "Eisen") for i in range(8)]; [k(v * b / 2 - .06, v * b / 2 + .06, 0, t, 0, h, "Wellblech_Rost") for v in (-1, 1)]; k(-b / 2, b / 2, t - .1, t, 0, h, "Wellblech_Rost"); platte(o, t - .1, t, "Wellblech_Rost")
    T.flaechen([(x * 1.02, y, c + .05) for y in (-.35, t + .1) for x, c in o], [(i, i + 1, n + 2 + i, n + 1 + i) for i in range(n)], "Wellblech", 60, (0, 0, 1)); T.flaechen([(x, y, c) for y in (.1, t) for x, c in o], [(i, i + 1, n + 2 + i, n + 1 + i) for i in range(n)], "Wellblech", 60, (0, 0, -1)); rohr([(x * 1.02, -.35, c + .05) for x, c in o], .09, "Lack_Gelb", 6, True)
    with lage(0, .6, 7.2):  # Kolben mit Pleuel
        with lage(0, 0, 0, neig=18): drehen(0, 0, 1.6, [(0, 0), (.95, 0), (1.0, .06), (1.0, .28), (.93, .30), (.93, .38), (1.0, .40), (1.0, .60), (.93, .62), (.93, .70), (1.0, .72), (1.0, 1.7), (.94, 1.8), (0, 1.8)], "Edelstahl", 30); platte([(-.24, 0), (.24, 0), (.18, 1.7), (-.18, 1.7)], -.16, .16, "Eisen"); drehen(0, .22, 0, [(.24, 0), (.46, 0), (.46, .44), (.24, .44)], "Eisen", 22, (0, -1, 0))
    T.Z.G.hoch = 11; schrift("KOLBEN", 0, -.44, 5.6, 1.15, "Neon_Orange", "BlackOpsOne-Regular", .14); schrift("WERKSTATT", 0, -.40, 4.55, .5, "Lack_Schwarz", "BlackOpsOne-Regular", .05, 1.2); [k(x - .02, x + .02, -.4, 0, 5.5, 5.6, "Eisen") for x in (-2, 2)]
    for x, y in ((-8.2, -1.2), (-7.4, -1.0), (-8.0, -2.1), (8.0, -1.0)): moebel("Reifen", x, y)
    [drehen(8.0 - i * .05, -2.2 - i * .02, i * .9, [(.24, 0), (.28, .0), (.28, .85), (.24, .88), (0, .88)], ("Lack_Rot", "Lack_Blau")[i], 16) for i in range(2)]; auto(-5.4, -4.4, 12, "Lieferwagen"); moebel("Motor", 5.8, -1.3, 20); aussenlicht(-5, -1.8, 4.2, "gold", 1.2); aussenlicht(4, -1.8, 4.2, "gold", 1.0); aussenlicht(0, -2.4, 6.6, "gold", .9); huelle(-b / 2, b / 2, 0, t, tueren=((0, 4.0),), dick=.12)
    raum(-8.9, 8.9, .1, 15.8, 4.0, "Estrich", "Wellblech_Rost", None, (1.2, "Lack_Grau"), W, sims=None, fuss=None)
    with teil("innen"):
        for x, f, zz in ((-5.4, "Coupe", 1.75), (4.6, "Limousine", 0)):
            if zz: [k(x + v * 1.35 - .14, x + v * 1.35 + .14, 7.9, 8.2, 0, 3.2, "Lack_Blau", .02) for v in (-1, 1)]; [k(x + v * .55 - .15, x + v * .55 + .15, 6.4, 9.8, zz - .14, zz - .02, "Lack_Gelb", .02) for v in (-1, 1)]; [stoss(x + v * 1.35 - .16, x + v * 1.35 + .16, 7.8, 8.3, 0, 3) for v in (-1, 1)]
            moebel(f, x, 8.1, 0 if zz else 180, zz, 1, not zz)
        moebel("Werkbank", -6.6, 15.2); moebel("Werkbank", -4.2, 15.2); moebel("Werkbank", 6.4, 15.2); moebel("Kistenregal", 1.6, 15.5); moebel("Motor", -1.0, 12.6, 30); moebel("Reifen", 8.2, 11.0); moebel("Reifen", 8.2, 12.0); moebel("Reifen", 8.1, 3.4); moebel("Fass", -8.3, 11.8); moebel("Fass", -8.2, 12.6); moebel("Schreibtisch", -7.6, 3.4, 90); moebel("Stuhl", -8.4, 3.4, 90) if False else None
        [k(x - .02, x + .02, 15.60, 15.66, 1.6 + (i % 3) * .1, 2.2, "Edelstahl") for i, x in enumerate([-7.6 + j * .28 for j in range(16)])]; k(-7.8, -3.0, 15.66, 15.72, 1.4, 2.5, "Lack_Rot"); k(-1.4, 1.4, 6.0, 10.4, .0, .012, "Lack_Schwarz"); [k(v * 1.42 - .06, v * 1.42 + .06, 6.0, 10.4, 0, .02, "Lack_Gelb") for v in (-1, 1)]
        [rohr([(x, y, 3.9), (x, y, 6.2)], .01, "Eisen", 4) for x in (-5, 0, 5) for y in (4, 8, 12)]
    lampen("Lampe_Emaille", ((-5, 5), (4.6, 5.4), (0, 12.4), (-5, 13.2)), 4.6, "gold", 1.6, 1.1, 1.6); theke_platz(-6.6, 3.4, 180, tief=1.6); mensch(4.6, 5.0, 90, "personal", "arbeitet"); mensch(-3.4, 6.4, 130, "gast", "steht"); klang("Werkstatt")
    tun(-1.0, 11.6, 90, "ansehen", "Den zerlegten Motor ansehen", "Alles da. Nur in der falschen Reihenfolge.")


@ort("tankstelle", 28, 12, 14, kamera=((-13.0, -21, 1.9), (0, -4, 3.4), 21), innen=((-4.8, 1.3, 1.75), (2, 6, 1.4), 18, (.6, 3.2, 150)))
def tankstelle():
    """Tankstelle mit fliegendem Runddach auf zwei Pilzstuetzen, vier Zapfsaeulen, blauem und rotem Neon"""
    b, t, h = 12.4, 9.0, 4.0; W = Wand(-b / 2, b / 2, h, "Kachel_Weiss"); tuer(W, 0, 1.6, 2.5, art="schiebe", stil="glas", s="Lack_Rot", fluegel=2, oben=.4); schaufenster(W, -5.8, -1.2, .7, 2.9, "rund" if False else "fase", "Lack_Rot", 4); schaufenster(W, 1.2, 5.8, .7, 2.9, "fase", "Lack_Rot", 4); W.bau(); koerper(b, t, h, "Kachel_Weiss", kante="Lack_Rot"); [k(-b / 2 - .02, b / 2 + .02, -.03, 0, q, q + .16, "Lack_Blau") for q in (3.15,)]; schrift("OST", 0, -.08, 3.62, .5, "Neon_Rot", "Audiowide-Regular", .06, 1.3)
    with lage(-10.2, 0, 0): U = Wand(-3.2, 3.2, 4.0, "Kachel_Weiss"); k(-2.4, 2.4, -.08, 0, 0, 3.2, "Lack_Blau", .01); [k(-2.4, 2.4, -.11, -.08, .3 + i * .5, .34 + i * .5, "Eisen") for i in range(6)]; U.bau(); koerper(6.4, 9, 4.0, "Kachel_Weiss", kante="Lack_Rot"); schrift("WAGENWÄSCHE", 0, -.08, 3.6, .36, "Neon_Blau", "Audiowide-Regular", .05); stoss(-3.2, 3.2, 0, 9, 0, 4)
    for x in (-5.6, 5.6):  # Pilzdach
        drehen(x, -7.4, 0, [(.55, 0), (.45, .3), (.38, 2.6), (.6, 3.6), (1.6, 4.35), (4.4, 4.75), (5.0, 4.85), (5.05, 5.15), (4.7, 5.35), (0, 5.6)], ["Lack_Rot"] * 2 + ["Lack_Weiss"] * 4 + ["Lack_Rot"] * 3, 40, glatt=45); rohr([(x + 5.08 * math.cos(q), -7.4 + 5.08 * math.sin(q), 5.0) for q in [2 * PI * i / 48 for i in range(48)]], .05, "Neon_Rot", 6, zu=True); rohr([(x + 3.0 * math.cos(q), -7.4 + 3.0 * math.sin(q), 4.50) for q in [2 * PI * i / 36 for i in range(36)]], .05, "Neon_Blau", 6, zu=True); stoss(x - .5, x + .5, -7.9, -6.9, 0, 4); aussenlicht(x, -9.4, 4.0, "weiss", 1.8); aussenlicht(x, -5.4, 4.0, "weiss", 1.4)
        k(x - 2.4, x + 2.4, -8.0, -6.8, 0, .16, "Kantstein", .04); [zapfsaeule(x + v * 1.7, -7.4) for v in (-1, 1)]
    with lage(12.6, -11.0, 0): rohr([(0, 0, 0), (0, 0, 7.4)], .14, "Chrom", 10); drehen(0, 0, 7.6, [(0, -.16), (1.3, -.16), (1.36, 0), (1.3, .16), (0, .16)], ["Milchlicht", "Lack_Rot", "Lack_Rot", "Milchlicht"], 34, (0, -1, 0)); schrift("OST", 0, -.20, 7.6, .85, "Lack_Rot", "Audiowide-Regular", .03); k(-1.0, 1.0, -.10, .10, 4.4, 5.9, "Lack_Blau", .03); [schrift(q, 0, -.13, 5.55 - i * .42, .24, "Neon_Weiss", "PressStart2P-Regular", .02) for i, q in enumerate(("1,54", "1,39", "1,71"))]; stoss(-.2, .2, -.2, .2, 0, 7)
    T.Z.G.hoch = 9; auto(5.6, -10.2, 90, "Limousine"); moebel("Automat", -5.4 + .0, -.6) if False else None; moebel("Reifen", 7.2, -.8); aussenlicht(-10, -1.4, 3.0, "blau", .7); huelle(-b / 2, b / 2, 0, t, tueren=((0, 1.45),))
    raum(-5.9, 5.9, .3, 7.4, 3.2, "Schach_Blau", "Lack_Creme", "Lack_Weiss", (1.1, "Kachel_Weiss"), W, sims=None, fuss="Lack_Rot")
    with teil("innen"):
        theke(1.4, 4.6, 5.0, 5.6, 1.0, "Lack_Rot", "Edelstahl", 4, fuss="Chrom"); moebel("Kasse", 3.0, 5.35, 0, 1.05); [regal_bunt(x, 3.0, 2.2, 90, i) for i, x in enumerate((-3.6, -1.6))]; [kuehlschrank(-5.0 + i * 1.05, 7.0, i) for i in range(5)]; regal_bunt(3.0, 7.36, 3.6, 0, 7); moebel("Kaffeemaschine", 5.3, 3.0, -90, .95); kx(5.4, 3.0, 0, .7, 1.4, .95, "Lack_Rot", .02); stoss(5.0, 5.9, 2.3, 3.7)
        [k(x - 1.2, x + 1.2, y - .08, y + .08, 3.14, 3.18, "Kaltlicht") for x in (-3, 3) for y in (2.4, 5.2)]
    [licht(x, y, 2.8, "weiss", 1.0) for x in (-3, 3) for y in (2.4, 5.4)]; theke_platz(3.0, 4.3, tief=1.95); waren(1.7, 2.6, 5.3, 1.05, 2); waren(3.5, 4.5, 5.3, 1.05, 3); mensch(-2.6, 2.6, 180, "gast", "schaut"); klang("Laden")
    tun(4.7, 2.2, 45, "trinken", "Einen Becher Tankstellenkaffee nehmen", "Er hält wach. Mehr verspricht er nicht.")


def zapfsaeule(x, y):
    with lage(x, y, .16): k(-.32, .32, -.24, .24, 0, 1.55, "Lack_Rot", .06); k(-.26, .26, -.26, .26, .95, 1.42, "Lack_Weiss", .02); [k(-.20, .20, v * .27 - .01, v * .27 + .01, 1.12, 1.32, "Anzeige") for v in (-1, 1)]; drehen(0, .07, 1.92, [(0, 0), (.34, 0), (.36, .07), (.34, .14), (0, .14)], "Milchlicht", 22, (0, -1, 0)); k(-.06, .06, -.05, .05, 1.5, 1.65, "Lack_Rot"); [rohr([(v * .30, 0, .9), (v * .55, -.05, .3), (v * .48, -.05, 1.05), (v * .36, -.05, 1.15)], .025, "Gummi", 6, True) for v in (-1, 1)]; [k(v * .36 - .03, v * .36 + .03, -.12, .02, 1.05, 1.22, "Eisen") for v in (-1, 1)]
    stoss(x - .4, x + .4, y - .3, y + .3, 0, 2)


def regal_bunt(x, y, b, dreh=0, saat=1):
    """Supermarktregal mit bunten Packungen, beidseitig"""
    with lage(x, y, 0, dreh):
        r = random.Random(saat); k(-b / 2, b / 2, -.02, .02, 0, 1.5, "Lack_Weiss"); stoss(-b / 2, b / 2, -.36, .36, 0, 1.5)
        for h in (.08, .5, .92, 1.3):
            k(-b / 2, b / 2, -.34, .34, h, h + .03, "Lack_Weiss")
            for v in (-1, 1):
                q = -b / 2 + .08
                while q < b / 2 - .12: w = r.uniform(.10, .2); hh = r.uniform(.14, .3); s = r.choice(["Lack_Rot", "Lack_Gelb", "Lack_Tuerkis", "Lack_Gruen", "Lack_Orange", "Lack_Rosa", "Lack_Blau", "Lack_Creme"]); k(q, q + w, v * .30 - .05, v * .30 + .02, h + .03, h + .03 + hh, s, .006); q += w + .02


def kuehlschrank(x, y, i):
    with lage(x, y, 0):
        k(-.5, .5, -.32, .34, 0, .25, "Lack_Schwarz"); k(-.5, .5, .28, .34, .25, 2.05, "Kaltlicht"); [k(v * .5 - .03, v * .5 + .03, -.32, .34, .25, 2.05, "Lack_Schwarz") for v in (-1, 1)]; k(-.5, .5, -.32, .34, 2.05, 2.2, "Neon_Blau" if i % 2 else "Neon_Rot", .02); stoss(-.5, .5, -.34, .34, 0, 2.2); r = random.Random(i)
        for h in (.30, .72, 1.14, 1.56): k(-.47, .47, -.24, .28, h, h + .02, "Chrom"); s = r.choice(["Lack_Rot", "Flaschengruen", "Bernstein", "Lack_Orange", "Lack_Blau"]); [flasche(-.38 + j * .127, -.12, h + .02, s, .9) for j in range(7)]
        scheibe([(-.47, .27), (-.47, 2.03), (.47, 2.03), (.47, .27)], -.31)


@ort("schrottplatz", 38, 38, 2, kamera=((-17, -22, 2.4), (0, 0, 5.5), 20), innen=((-9, 3.4, 2.0), (3, 16, 2.6), 18, (-3.0, 8.0, 130)))
def schrottplatz():
    """Hof hinter einem Tor aus gestapelten Autowracks, gelber Kran mit Magnet, Wellblechhuette mit Lichterkette"""
    b, t = 36, 36; [k(v * 5.2, v * 18, -.05, .05, 0, 3.0, "Wellblech_Rost") for v in (-1, 1)]; [k(v * (5.3 + i * 2.1) - .08, v * (5.3 + i * 2.1) + .08, .05, .25, 0, 3.2, "Eisen") for v in (-1, 1) for i in range(7)]; [k(v * 18 - .05, v * 18 + .05, 0, t, 0, 3.0, "Wellblech_Rost") for v in (-1, 1)]; k(-18, 18, t - .05, t + .05, 0, 3.0, "Wellblech_Rost")
    for v in (-1, 1):  # Tor aus Wracks
        [wrack(v * 4.0, .2, j * 1.05, 90 + (j * 37 % 9 - 4), j + (3 if v > 0 else 0), 1) for j in range(5)]; stoss(min(v * 3.0, v * 5.2), max(v * 3.0, v * 5.2), -2.2, 2.6, 0, 6); huelle_ = stoss(min(v * 5.0, v * 18), max(v * 5.0, v * 18), -.15, .15, 0, 3); stoss(min(v * 17.9, v * 18.1), max(v * 17.9, v * 18.1), 0, t, 0, 3)
    stoss(-18, 18, t - .1, t + .1, 0, 3); k(-5.4, 5.4, -.4, .8, 5.3, 5.7, "Eisen", .03); schrift("ROST", 0, -.62, 6.7, 1.9, "Lack_Orange", "BlackOpsOne-Regular", .20, 1.1); birnen([(-5.2, -.5, 5.72), (5.2, -.5, 5.72)], abstand=.45); schrift("SCHROTTPLATZ", 0, -.5, 5.5, .32, "Neon_Gelb", "BlackOpsOne-Regular", .05, 1.3); aussenlicht(0, -2.4, 6.0, "gold", 1.6); aussenlicht(0, 2, 5, "gold", 1.2)
    with lage(9, 24, 0):  # Kran
        [k(v * 1.2 - .3, v * 1.2 + .3, -2.2, 2.2, 0, .8, "Eisen", .15) for v in (-1, 1)]; k(-1.6, 1.6, -1.6, 1.8, .9, 3.2, "Lack_Gelb", .1); k(-1.5, .1, -1.75, -.6, 1.6, 3.6, "Lack_Gelb", .06); k(-1.4, 0, -1.78, -1.74, 2.2, 3.4, "Fensterlicht"); a, e = (0, -1, 3.0), (-6.5, -7, 11.5); [rohr([(a[0] + dx, a[1], a[2] + dz), (e[0] + dx * .3, e[1], e[2] + dz * .3)], .08, "Lack_Gelb", 6) for dx in (-.4, .4) for dz in (0, .8)]
        for i in range(12): q, w = i / 12, (i + 1) / 12; p = lambda f, dx, dz: tuple(a[j] + (e[j] - a[j]) * f + (dx, 0, dz)[j] * (1 - .7 * f) for j in range(3)); rohr([p(q, -.4, 0), p(w, .4, .8)], .035, "Lack_Gelb", 4); rohr([p(q, .4, 0), p(w, -.4, .8)], .035, "Lack_Gelb", 4)
        rohr([e, (e[0], e[1], 6.4)], .03, "Eisen", 5); drehen(e[0], e[1], 5.9, [(0, 0), (1.0, 0), (1.05, .1), (1.0, .4), (.3, .5), (0, .6)], "Eisen", 22); stoss(-1.7, 1.7, -2.2, 2.2, 0, 4); wrack(e[0], e[1], 4.7, 20, 2)
    T.Z.G.hoch = 12; n = 0
    for x, y, m in ((-14.6, 10, 4), (-14.4, 15, 3), (-14.8, 20, 5), (-14.4, 25.5, 3), (-9.0, 31, 4), (-3.4, 31.5, 3), (15, 10, 3), (15, 15.5, 4), (3, 32, 2), (14.8, 32, 3)): [wrack(x, y, j * 1.05, 90 * (y > 28) + (n * 7 + j * 5) % 11 - 5, n * 3 + j) for j in range(m)]; n += 1; stoss(x - (2.4 if y > 28 else 1.1), x + (2.4 if y > 28 else 1.1), y - (1.1 if y > 28 else 2.4), y + (1.1 if y > 28 else 2.4), 0, 3)
    r = random.Random(3)
    for cx, cy in ((-4.5, 24), (3.5, 27)):  # Schrotthaufen
        for _ in range(70): a_, d = r.uniform(0, 2 * PI), r.random() ** .6 * 3.0; hh = 1.9 * (1 - d / 3.2); kx(cx + math.cos(a_) * d, cy + math.sin(a_) * d, max(0, hh - .4), r.uniform(.2, 1.4), r.uniform(.05, .4), r.uniform(.05, .5), r.choice(["Eisen", "Wellblech_Rost", "Lack_Rot", "Lack_Blau", "Edelstahl", "Wellblech_Rost"]), 0, r.uniform(0, 180))
        drehen(cx, cy, 0, [(3.0, 0), (1.6, 1.0), (0, 1.7)], "Wellblech_Rost", 14); stoss(cx - 2.6, cx + 2.6, cy - 2.6, cy + 2.6, 0, 2)
    with lage(-11.0, 5.0, 0, 0):  # Bude des Schrotthaendlers, offen
        k(-3.2, 3.2, 3.0, 3.1, 0, 2.7, "Wellblech_Blau"); [k(v * 3.2 - .05, v * 3.2 + .05, 0, 3.1, 0, 2.7, "Wellblech_Blau") for v in (-1, 1)]; platte([(-3.6, 2.75), (3.6, 2.75), (3.6, 2.85), (-3.6, 2.85)], -1.0, 3.4, "Wellblech_Rost"); stoss(-3.2, 3.2, 3.0, 3.2); [stoss(v * 3.2 - .1, v * 3.2 + .1, 0, 3.1) for v in (-1, 1)]; birnen([(-3.5, -1.0, 2.7), (3.5, -1.0, 2.7)], abstand=.4)
    moebel("Reifen", -6.6, 9.4); moebel("Reifen", -6.0, 10.0); moebel("Reifen", 7.0, 4.0); moebel("Fass", 6.4, 3.0); [laterne_mast(x, y) for x, y in ((6.0, 12.0), (-7.0, 19.0))]
    raum(-17.9, 17.9, .15, 35.9, 9.0, "Hofpflaster", "Wellblech_Rost", None, None, None, sims=None, fuss=None, waende="")
    with teil("innen"):
        moebel("Schreibtisch", -11.0, 6.0); moebel("Kasse", -11.6, 6.0, 0, .8); moebel("Kistenregal", -13.0, 7.7); moebel("Sofa", -8.8, 7.0, -90); moebel("Ofen", -9.0, 7.7) if False else moebel("Fass", -5.6, 5.0); [kugel(-5.6 + math.cos(i) * .14, 5.0 + math.sin(i) * .14, .98, .13, "Feuer", sz=2.2, n=8, m=5) for i in range(4)]
        moebel("Kiste", -4.4, 5.2, 20); moebel("Kiste", -5.4, 3.7, -10); moebel("Motor", 5.6, 8.4, 30); moebel("Motor", 7.4, 9.4, 80)
    licht(-11, 5.2, 2.3, "gold", 1.2); licht(-5.6, 5.0, 1.8, "rot", 1.0); licht(6.0, 11.4, 4.6, "weiss", 2.0, 14); licht(-7.0, 18.4, 4.6, "weiss", 2.0, 14); theke_platz(-11.0, 4.9, tief=2.1); mensch(-6.5, 4.4, 40, "gast", "steht"); mensch(5.6, 7.4, 90, "personal", "arbeitet"); sitz(-4.4, 5.2, 180, .5, "gast"); klang("Hof")
    tun(-5.4, 4.2, 90, "ansehen", "Sich am Feuerfass wärmen", "Rost knistert auch im Regen."); sitz(-8.9, 7.0, 180)


def wrack(x, y, z_, dreh, i, fest=0):
    """Plattgedruecktes Autowrack ohne Raeder und Scheiben"""
    s = ("Wellblech_Rost", "Lack_Petrol", "Lack_Rot", "Wellblech_Rost", "Lack_Grau", "Lack_Gruen", "Lack_Creme")[i % 7]; r = random.Random(i); q = [(-2.2, .15), (-2.25, .5), (-1.4, .62), (-.95, .92), (.5, .95), (1.0, .64), (2.1, .55), (2.2, .2), (2.0, .08), (-2.0, .08)]; q = [(a + r.uniform(-.06, .06), c + r.uniform(-.05, .05)) for a, c in q]
    with lage(x, y, z_, dreh, neig=r.uniform(-1.5, 1.5)):
        platte(q, -.82, .82, s); platte([(-.85, .64), (.42, .66), (.75, .62), (.45, .86), (-.75, .84)], -.835, .835, "Lack_Schwarz"); [platte([(a - .32, .06), (a + .32, .06), (a + .28, .36), (a - .28, .36)], -.835, .835, "Lack_Schwarz") for a in (-1.35, 1.35)]; [k(2.12, 2.24, v * .55 - .16, v * .55 + .16, .30, .48, "Chrom" if i % 2 else "Eisen", .02) for v in (-1, 1)]; k(-2.32, -2.2, -.8, .8, .2, .32, "Eisen", .02)


def laterne_mast(x, y): rohr([(x, y, 0), (x, y, 5.0), (x, y - .6, 5.2)], .06, "Eisen", 6); drehen(x, y - .6, 4.95, [(.3, 0), (.1, .2), (0, .24)], "Eisen", 12); kugel(x, y - .6, 5.0, .12, "Laternenlicht", n=8, m=5); stoss(x - .1, x + .1, y - .1, y + .1, 0, 5)


@ort("fischmarkt", 26, 30, 6, kamera=((-12.4, -18.5, 1.9), (0, 0, 5.0), 20), innen=((-9.0, 1.6, 1.9), (1, 16, 2.2), 18, (-1.0, 6.0, 130)))
def fischmarkt():
    """Offene Markthalle aus Eisen mit drei Bogendaechern, blauweiss gekachelt, ein grosser Fisch aus Blech ueber dem Tor"""
    b, t = 24.0, 28.0; h = 5.0
    for i, x in enumerate((-8, 0, 8)):
        n = 14; R = 4.0; hh = 2.6 if i != 1 else 4.0; q = [(x + R * math.cos(PI * j / n), h + hh * math.sin(PI * j / n)) for j in range(n + 1)]; T.flaechen([(a, y, c) for y in (-1.0, t) for a, c in q], [(j, j + 1, n + 2 + j, n + 1 + j) for j in range(n)], "Wellblech_Gruen", 60, (0, 0, 1)); T.flaechen([(a, y, c - .06) for y in (-1.0, t) for a, c in q], [(j, j + 1, n + 2 + j, n + 1 + j) for j in range(n)], "Lack_Creme", 60, (0, 0, -1)); [rohr([(a, y, c) for a, c in q], .09, "Lack_Petrol", 6, True) for y in (-1.0, 6, 13, 20, 27)]
        platte(q, -.10, -.02, "Glas"); [rohr([(x, -.06, h), (q[j][0], -.06, q[j][1])], .04, "Lack_Petrol", 5) for j in range(1, n)]; k(x - 4, x + 4, -.16, .1, h - .35, h, "Lack_Petrol", .03)
    [saeule(x, y, 0, h - .1, .13, "Lack_Petrol", "eisen") for x in (-12, -4, 4, 12) for y in (0, 7, 14, 21)]; k(-12, 12, t - .3, t, 0, h, "Kachel_Weiss"); stoss(-12, 12, t - .3, t, 0, h); [(k(v * 12 - .12, v * 12 + .12, .2, t, 0, 1.4, "Kachel_Blau"), stoss(v * 12 - .15, v * 12 + .15, .2, t, 0, h), T.flaechen([(v * 12, y, c) for y, c in ((.2, 1.4), (t, 1.4), (t, h), (.2, h))], [(0, 1, 2, 3)], "Glas", 0)) for v in (-1, 1)]
    [(k(v * 8 - 3.6, v * 8 + 3.6, 0, .3, 0, 1.1, "Kachel_Blau"), stoss(v * 8 - 3.7, v * 8 + 3.7, -.05, .3, 0, 1.2), k(v * 8 - 3.7, v * 8 + 3.7, -.12, .4, 1.1, 1.18, "Marmor_Weiss", .02)) for v in (-1, 1)]
    with lage(0, -1.3, 9.9): fisch_gross(); T.Z.G.hoch = 11.6
    schrift("FISCHMARKT", 0, -1.12, 5.6, .95, "Neon_Tuerkis", "Limelight-Regular", .10, 1.05); neon([(x + 4.0 * math.cos(PI * j / 14), h + 2.6 * math.sin(PI * j / 14)) for x in (-8,) for j in range(15)], "Neon_Blau", .04, -1.1); neon([(8 + 4.0 * math.cos(PI * j / 14), h + 2.6 * math.sin(PI * j / 14)) for j in range(15)], "Neon_Blau", .04, -1.1)
    [aussenlicht(x, -2.4, 4.4, "weiss", 1.2) for x in (-8, 0, 8)]; [moebel("Kisten_Stapel", x, -1.4, 15) for x in (-10.4, 10.2)]; [z(x, -1.3, 0, .5, .3, "Zinn", .36, 14) for x in (-6.6, 6.6)]; aussenlicht(0, -3.6, 9.0, "tuerkis", 1.2)
    raum(-11.8, 11.8, .35, 27.6, 5.0, "Kachel_Blau", "Kachel_Weiss", None, None, None, sims=None, fuss=None, waende=""); gang(-3.8, 3.8, -.6, .8)
    with teil("innen"):
        for x in (-8.6, 8.6):
            for y in (4.0, 9.6, 15.2): fischstand(x, y, 90 if x < 0 else -90, int(y))
        fischstand(0, 24.6, 0, 3, 7.0); [fischstand(x, 10.6, d, 5, 3.4) for x, d in ((-2.4, -90), (2.4, 90))] if False else fischstand(0, 9.0, 0, 4, 3.6); fischstand(0, 16.4, 0, 6, 3.6)
        for x in (-8, 0, 8):
            for y in (5, 12, 19, 25): rohr([(x, y, h + 2.2), (x, y, 3.6)], .008, "Eisen", 4)
    lampen("Lampe_Emaille", ((-8, 4), (0, 6), (8, 4), (-8, 12), (8, 12), (0, 14), (0, 22.6)), 4.6, "weiss", 1.5, 1.2, 1.7); theke_platz(0, 23.0, tief=2.7); waren(-3.0, 3.0, 24.4, 1.0, 7)
    for x, y, a in ((-6.2, 4.4, 180), (6.2, 9.2, 0), (-1.0, 7.7, 90), (.8, 15.1, 90)): mensch(x, y, a, "gast", "schaut")
    for x, y, a in ((-10.4, 4.0, 0), (10.4, 9.6, 180), (-10.4, 15.2, 0), (0, 10.6, -90)): mensch(x, y, a, "personal", "bedient")
    klang("Markt"); tun(6.2, 15.2, 0, "ansehen", "Dem Hummer in die Augen sehen", "Er blinzelt nicht. Du auch nicht. Unentschieden.")


def fisch_gross():
    """Drei Meter Fisch aus Schuppenblech, schaut nach links"""
    n = 14; q = [(-2.6, .05), (-2.3, .42), (-1.6, .80), (-.6, .95), (.6, .78), (1.6, .42), (2.1, .22)]; e = [(x, .42 * r / .95 * math.cos(2 * PI * i / n), r * math.sin(2 * PI * i / n)) for x, r in q for i in range(n)]; T.flaechen(e, [(j * n + i, j * n + (i + 1) % n, j * n + n + (i + 1) % n, j * n + n + i) for j in range(6) for i in range(n)], ["Lack_Silber"] * n * 2 + ["Schuppen_Tuerkis"] * n * 4, 50); platte([(2.0, .15), (3.1, .95), (2.8, 0), (3.1, -.95), (2.0, -.15)], -.05, .05, "Lack_Tuerkis"); platte([(-.9, .8), (-.3, 1.45), (.9, 1.1), (1.1, .5)], -.05, .05, "Lack_Tuerkis"); platte([(-.6, -.7), (-.1, -1.35), (.5, -.75)], -.05, .05, "Lack_Tuerkis"); [kugel(-1.95, v * .26, .18, .14, "Milchlicht", sy=.6, n=12, m=8) or kugel(-1.97, v * .33, .18, .07, "Lack_Schwarz", sy=.5, n=8, m=6) for v in (-1, 1)]; [rohr([(x, .3, -.6 if False else -.7), (x, .3, -2.0)], .05, "Eisen", 6) for x in (-1.0, 1.0)]; neon([(-2.4, .5), (-1.6, .95), (-.6, 1.12)], "Neon_Tuerkis", .03, -.4, True)


def fischstand(x, y, dreh, saat, b=4.4):
    """Marktstand mit Eis und Fischen"""
    with lage(x, y, 0, dreh):
        r = random.Random(saat); k(-b / 2, b / 2, -.55, .45, 0, .78, "Kachel_Weiss", .01); platte([(-.62, .74), (-.62, .84), (.5, 1.12), (.5, .74)], -b / 2 - .05, b / 2 + .05, "Edelstahl", "yz"); platte([(-.56, .85), (.45, 1.10), (.45, 1.16), (-.56, .92)], -b / 2 + .03, b / 2 - .03, "Eis", "yz"); stoss(-b / 2 - .05, b / 2 + .05, -.62, .52, 0, 1.2)
        for i in range(int(b * 5)):
            u, w = r.uniform(-b / 2 + .2, b / 2 - .2), r.uniform(-.42, .35); g = r.uniform(.7, 1.3); s = r.choice(["Fisch", "Fisch", "Lack_Silber", "Lack_Orange"])
            with lage(u, w, .95 + (w + .56) * .235 + .035, r.uniform(-20, 20) + 90, g, kipp=0): kugel(0, 0, 0, .05, s, sx=3.2, sz=.8, n=8, m=5); platte([(.14, -.01), (.24, .06), (.24, -.06)], -.006, .006, s, "xy")
        [rohr([(v * (b / 2 - .05), .45, .8), (v * (b / 2 - .05), .45, 2.5)], .03, "Lack_Petrol", 6) for v in (-1, 1)]; n = round(b / .3); [platte([(-1.0, 2.2), (.6, 2.75), (.6, 2.79), (-1.0, 2.24)], -b / 2 + b * i / n, -b / 2 + b * (i + 1) / n, "Lack_Blau" if i % 2 else "Lack_Weiss", "yz") for i in range(n)]; k(-.7, .7, -1.02, -.98, 2.05, 2.35, "Lack_Schwarz", .01); schrift(("KRABBE", "HERING", "HUMMER", "DORSCH", "AAL", "LACHS", "SCHOLLE")[saat % 7], 0, -1.04, 2.2, .2, "Weisslack", "Rye-Regular", .008)
