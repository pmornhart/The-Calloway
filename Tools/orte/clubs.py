"""Clubs und Bars der Nacht"""
from gemeinsam import *  # noqa: F401,F403
from gemeinsam import PI, k, kx, z, kugel, drehen, rohr, platte, lage, teil
from laeden2 import flaschenwand, laterne_papier  # noqa: F401
import orte_teile as T


def dunkel(): T.Z.G.dunkel = True


def buehne(x0, x1, y0, y1, h=.35, s="Dielen_Schwarz", rand="Neon_Rot"):
    with teil("innen"): k(x0, x1, y0, y1, 0, h, s, .01); k(x0 - .04, x1 + .04, y0 - .04, y0, h - .08, h + .02, "Messing"); stoss(x0, x1, y0, y1, 0, h); neon([(x0 + .1, .06), (x1 - .1, .06)], rand, .018, y0 - .03)


def discokugel(x, y, z_, r=.42):
    with teil("innen"):
        n, m = 18, 10; e = [(x + r * math.sin(PI * j / m) * math.cos(2 * PI * i / n), y + r * math.sin(PI * j / m) * math.sin(2 * PI * i / n), z_ + r * math.cos(PI * j / m)) for j in range(m + 1) for i in range(n)]; T.flaechen(e, [(j * n + i, j * n + (i + 1) % n, j * n + n + (i + 1) % n, j * n + n + i) for j in range(m) for i in range(n)], "Spiegel", 0); rohr([(x, y, z_ + r), (x, y, z_ + r + 1.4)], .012, "Chrom", 5)


def nische(x, y, dreh, s="Leder", b=2.0):
    """Sitznische: hohe gepolsterte Bank mit Tisch. Rueckseite bei y, offen nach -y"""
    with teil("innen"):
        with lage(x, y, 0, dreh):
            k(-b / 2, b / 2, -.62, -.12, .12, .45, s, .06); k(-b / 2, b / 2, -.16, 0, .12, 1.25, s, .05); [k(q - .015, q + .015, -.18, -.15, .55, 1.2, "Messing") for q in (-b / 4, 0, b / 4)]; k(-b / 2, b / 2, -.55, 0, 0, .12, "Ebenholz"); stoss(-b / 2, b / 2, -.62, 0, 0, 1.2)
            drehen(0, -1.15, 0, [(0, 0), (.24, 0), (.24, .02), (.035, .05), (.035, .68), (.42, .72), (.44, .74), (.42, .76), (0, .76)], ["Messing"] * 5 + ["Ebenholz"] * 3, 20); stoss(-.40, .40, -1.55, -.78, 0, .76); drehen(0, -1.15, .76, [(0, 0), (.05, 0), (.055, .10), (.05, .10), (0, .02)], "Lampenschirm", 10)


@ort("club", 14, 20, 3, reihe=True, kamera=((-7.0, -13.2, 1.8), (.1, 0, 4.8), 21), innen=((-5.4, 1.4, 1.75), (2, 13, 1.5), 18, (1.4, 5.6, 140)))
def club():
    """Club Karmesin: Haus ganz hinter rotem Samt aus Stahl, riesiger roter Mund aus Neon als Eingang"""
    dunkel(); b, t, h = 13.4, 19.4, 9.0; W = Wand(-b / 2, b / 2, h, "Lack_Rot", dick=.5); tuer(W, 0, 1.8, 2.6, "korb", stil="voll", s="Lack_Schwarz", griff="Gold", fluegel=2); W.bau(); koerper(b, t, h, "Putz_Schwarz")
    n = 54  # Faltenwurf
    for x0, x1, zz in ((-b / 2, -1.9, 0), (1.9, b / 2, 0), (-1.9, 1.9, 4.7)):
        m = round((x1 - x0) * 5); e = [(x0 + (x1 - x0) * i / m, -.18 - .16 * math.sin(i * 1.7) - .05 * math.sin(i * .6), q) for q in (zz, h) for i in range(m + 1)]; T.flaechen(e, [(i, i + 1, m + 2 + i, m + 1 + i) for i in range(m)], "Lack_Rot", 60, (0, -1, 0))
    k(-b / 2, b / 2, -.55, .1, h - .1, h + .35, "Gold", .04); k(-1.95, 1.95, -.12, 0, 2.9, 4.8, "Lack_Schwarz")
    for s, g in (("Neon_Rot", 1.0), ("Neon_Pink", .86)):  # Lippen
        o = [(-3.1, 3.7), (-1.9, 4.6), (-.75, 5.15), (0, 4.85), (.75, 5.15), (1.9, 4.6), (3.1, 3.7)]; i_ = [(-3.1, 3.7), (-1.6, 4.05), (0, 4.1), (1.6, 4.05), (3.1, 3.7)]; u = [(-3.1, 3.7), (-1.9, 2.95) if False else (-1.8, 3.15), (0, 2.85), (1.8, 3.15), (3.1, 3.7)]; q = lambda p: [(a * g, 3.9 + (c - 3.9) * g) for a, c in p]; [neon(q(p), s, .06, -.62, True) for p in (o, i_, u)]
    platte(weich2([(-3.0, 3.7), (-1.9, 4.5), (-.75, 5.05), (0, 4.75), (.75, 5.05), (1.9, 4.5), (3.0, 3.7), (1.6, 4.02), (0, 4.06), (-1.6, 4.02)]), -.58, -.40, "Lack_Pflaume"); schrift("Karmesin", 0, -.68, 6.6, 1.35, "Neon_Weiss", "Pacifico-Regular", .08)
    [moebel("Absperrung", x, -1.5, 90) for x in (-1.5, 1.5)]; k(-1.2, 1.2, -2.6, 0, 0, .015, "Laeufer_Rot"); aussenlicht(0, -2.4, 4.0, "rot", 1.8); aussenlicht(-4, -2.4, 6, "pink", 1.0); aussenlicht(4, -2.4, 6, "pink", 1.0); huelle(-b / 2, b / 2, 0, t, tueren=((0, 1.65),)); mensch(1.5, -.7, -90, "personal", "steht")
    raum(-6.2, 6.2, .5, 16.6, 4.4, "Dielen_Schwarz", "Tuch_Rot", "Lack_Schwarz", (1.1, "Ebenholz"), W, sims="Gold", fuss="Ebenholz"); buehne(-3.0, 3.0, 13.6, 16.6)
    with teil("innen"):
        [falten(v * (3.4 + i * .7), 16.3, 0, 4.4, .75, "Samt") for v in (-1, 1) for i in range(4)]; moebel("Mikrofon", 0, 14.4, 0, .35); moebel("Klavier", -2.2, 15.4, 0, .35); [moebel("Barregal", 6.0, y, -90) for y in (4.6, 6.7, 8.8)]; [moebel("Hocker", 4.1, 3.8 + i * .95, -90) for i in range(6)]
        z(0, 9.6, 0, .03, 2.3, "Spiegel", n=36); rohr([(2.3 * math.cos(q), 9.6 + 2.3 * math.sin(q), .03) for q in [2 * PI * i / 40 for i in range(40)]], .03, "Neon_Rot", 6, zu=True); neon([(-2.6, 1.2), (-1.0, 2.6), (.2, 1.9), (1.2, 3.0), (2.6, 2.2)], "Neon_Pink", .04, 16.4, True)
    theke(4.7, 5.3, 3.2, 9.6, 1.05, "Ebenholz", "Marmor_Rot", 7, "x-", "Gold"); theke_platz(3.95, 9.9 if False else 9.2, 0, tief=1.75); [nische(-6.1, y, 90, "Samt") for y in (3.0, 5.6, 8.2, 10.8)]; discokugel(0, 9.6, 3.7)
    tisch(-1.2, 5.2, wer="gg"); tisch(1.4, 6.0, wer="--", dreh=50)
    [licht(*q) for q in ((0, 9.6, 3.0, "rot", 1.6), (-4.6, 4.4, 2.6, "pink", 1.0), (-4.6, 9.4, 2.6, "rot", 1.0), (4.4, 6.0, 2.4, "gold", .9), (0, 14.2, 3.4, "gold", 1.3), (0, 2.4, 3.0, "rot", .6))]
    mensch(0, 14.9, -90, "personal", "singt"); [mensch(x, y, a, "gast", "tanzt") for x, y, a in ((-.8, 9.2, 20), (.7, 10.2, 200), (.9, 8.7, 120))]; sitz(-5.7, 5.6, 0, .47, "gast"); sitz(-5.7, 8.2, 0); sitz(4.1, 4.75, 0, .78, "gast"); sitz(4.1, 6.65, 0, .78); klang("Club")
    tun(3.9, 7.4, 0, "trinken", "Einen roten Drink bestellen", "Kirsche, Bitter, ein Geheimnis."); tun(0, 12.6, 90, "hoeren", "Der Sängerin zuhören", "Sie singt, als wäre die Tür schon zu.")


def weich2(p):
    """Runder geschlossener Umriss"""
    n = len(p); r = []
    for i in range(n):
        a, b, c, d = p[i - 1], p[i], p[(i + 1) % n], p[(i + 2) % n]
        for j in range(4): u = j / 4; r.append(tuple(.5 * (2 * b[q] + (c[q] - a[q]) * u + (2 * a[q] - 5 * b[q] + 4 * c[q] - d[q]) * u * u + (3 * b[q] - a[q] - 3 * c[q] + d[q]) * u ** 3) for q in (0, 1)))
    return r


@ort("kellerlicht", 12, 18, 3, reihe=True, kamera=((-6.0, -11.6, 1.8), (.1, 0, 3.6), 22), innen=((-4.6, 1.4, 1.75), (2, 11, 1.2), 18, (1.2, 5.0, 140)))
def kellerlicht():
    """Jazzkeller: niedriger Bruchsteinbau mit Halbkreisfenstern am Boden, aus denen warmes Licht faellt, eine Gluehbirne so gross wie ein Mensch"""
    dunkel(); b, t, h = 11.4, 17.4, 5.4; W = Wand(-b / 2, b / 2, h, "Schiefermauer", dick=.5); tuer(W, 0, 1.4, 2.4, "bogen", stil="bretter", s="Altholz", griff="Eisen")
    for x in (-4.4, -2.4, 2.4, 4.4): fenster(W, x, .12, 1.5, .9, "bogen", "Eisen", (3, 1), durch=True, bank=None, sturz="bogen", vorhang=None)
    for x in (-3.8, 3.8): fenster(W, x, 3.2, 1.2, 1.3, rahmen="Lack_Braun", bank="Sandstein", sturz="keil")
    W.bau(); koerper(b, t, h, "Schiefermauer", dach=None, attika=0); dach_sattel(b, t, h, 3.2, "Schieferdach", ueber=.3, giebel="Schiefermauer"); [gaube(x, h + .5, .9, 1.1, 1.2) for x in (-3, 3)]; T.Z.G.hoch = 8.8
    with lage(0, -.95, 3.75):  # die Birne
        kugel(0, 0, .55, .62, "Lampenschirm", n=26, m=16); drehen(0, 0, -.05 + .0, [(.30, 0), (.30, .1)], "Lampenschirm", 20); drehen(0, 0, .95, [(.52, 0), (.36, .28), (.30, .42), (.33, .48), (.30, .54), (.33, .60), (.30, .66), (.33, .72), (.2, .85), (0, .88)], ["Lampenschirm"] * 2 + ["Messing"] * 7, 24); neon([(-.2, .2), (-.16, .7), (-.06, .45), (0, .75), (.06, .45), (.16, .7), (.2, .2)], "Neon_Orange", .02, -.60); rohr([(0, 0, 1.8), (0, 0, 2.3), (0, .95, 2.5)], .05, "Eisen", 7, True)
    schrift("KELLER", -2.75, -.10, 2.72, .52, "Neon_Gelb", "Fascinate-Regular", .05); schrift("LICHT", 2.75, -.10, 2.72, .52, "Neon_Gelb", "Fascinate-Regular", .05); aussenlicht(0, -2.2, 3.9, "gold", 1.6); [aussenlicht(x, -.8, .7, "gold", .45) for x in (-3.4, 3.4)]; moebel("Fass", -5.2, -.6); huelle(-b / 2, b / 2, 0, t, tueren=((0, 1.25),))
    raum(-5.2, 5.2, .5, 15.4, 3.2, "Dielen_Dunkel", "Klinker_Russ", None, None, W, sims=None, fuss=None); m = 14
    with teil("innen"):  # Tonnengewoelbe
        q = [(5.2 * math.cos(PI * i / m), 1.9 + 2.0 * math.sin(PI * i / m)) for i in range(m + 1)]; T.flaechen([(x, y, c) for y in (.5, 15.4) for x, c in q], [(i, i + 1, m + 2 + i, m + 1 + i) for i in range(m)], "Klinker_Russ", 60, (0, 0, -1)); [T.flaechen([(x * .98, yy, 1.9 + (c - 1.9) * .96) for yy in (y - .2, y + .2) for x, c in q], [(i, i + 1, m + 2 + i, m + 1 + i) for i in range(m)], "Sandstein", 60, (0, 0, -1)) for y in (4.0, 8.0, 12.0)]; [platte(q + [(-5.2, 4.2), (5.2, 4.2)], y - .02, y + .02, "Klinker_Russ") for y in (.52, 15.38)]
        moebel("Klavier", -2.0, 14.2, 20, .3); kontrabass(1.1, 14.4, .3); schlagzeug(2.7, 14.2, .3); moebel("Mikrofon", 0, 12.9, 0, .3); [moebel("Barregal", -4.95, y, 90) for y in (2.6, 4.7)]; [moebel("Hocker", -3.2, 1.9 + i * .9, 90) for i in range(4)]; [moebel("Wandbild", 5.16, y, -90, 1.7, .8) for y in (3, 5, 7, 9)]
    buehne(-3.6, 3.8, 12.4, 15.4, .3, "Dielen_Hell", "Neon_Gelb"); theke(-4.3, -3.75, 1.5, 5.6, 1.05, "Altholz", "Eiche", 5, "x+"); theke_platz(-3.05, 5.2, 180, tief=1.65)
    for i, (x, y, w) in enumerate(((1.0, 3.4, "gg"), (3.6, 3.2, "gf"), (-.8, 6.0, "g-"), (1.6, 6.6, "fg"), (3.9, 6.4, "gg"), (-3.0, 8.0, "gg"), (-.4, 9.2, "gf"), (2.4, 9.6, "gg"))): tisch(x, y, wer=w, dreh=i * 33 % 90)
    lampen("Lampe_Emaille", ((1.0, 3.4), (1.6, 6.6), (-3.0, 7.6), (2.4, 9.6)), 3.6, "gold", .7); licht(0, 13.6, 2.9, "gold", 1.6); licht(-4.0, 3.4, 2.4, "gold", .7); licht(2.6, 14, 2.4, "rot", .5); mensch(1.1, 13.9, -90, "personal", "spielt"); mensch(0, 13.3, -90, "personal", "singt"); klang("Jazz"); sitz(-3.2, 2.8, 180, .78, "gast"); sitz(-3.2, 3.7, 180, .78)
    tun(.6, 11.4, 90, "hoeren", "Der Band zuhören", "Der Bass sagt, was sonst keiner sagt."); tun(-3.0, 4.6, 180, "trinken", "Einen Whisky nehmen", "Torf und Rauch. Der Keller schmeckt genauso.")


def kontrabass(x, y, z_):
    with lage(x, y, z_, 12, neig=-6): p = weich2([(0, .10), (.28, .14), (.34, .42), (.20, .68), (.24, .92), (.10, 1.10), (0, 1.12), (-.10, 1.10), (-.24, .92), (-.20, .68), (-.34, .42), (-.28, .14)]); platte(p, -.10, .10, "Mahagoni"); k(-.03, .03, -.15, -.10, .55, 1.72, "Ebenholz"); drehen(0, -.10, 1.72, [(.04, 0), (.05, .06), (.02, .16), (0, .17)], "Mahagoni", 8); [rohr([(q, -.16, .35), (q, -.155, 1.72)], .003, "Chrom", 3) for q in (-.02, -.007, .007, .02)]; rohr([(0, 0, 0), (0, 0, .1)], .01, "Chrom", 5)
    stoss(x - .35, x + .35, y - .2, y + .2, 0, 1.5)


def schlagzeug(x, y, z_):
    with lage(x, y, z_):
        drehen(0, .2, .30, [(0, 0), (.30, 0), (.30, .42), (0, .42)], ["Leinen", "Lack_Rot", "Leinen"], 24, (0, -1, 0)); drehen(0, .2 - .40, .30, [(.28, 0), (.32, 0), (.32, .03), (.28, .03)], "Chrom", 24, (0, -1, 0)); [(drehen(q, w, hh, [(0, 0), (r, 0), (r, .18), (0, .18)], ["Lack_Rot", "Lack_Rot", "Leinen"], 18), rohr([(q, w, 0), (q, w, hh)], .012, "Chrom", 5)) for q, w, hh, r in ((-.48, .1, .50, .18), (.5, .25, .42, .20), (-.16, .1, .66, .13), (.16, .1, .66, .13))]
        for q, w, hh in ((-.62, .4, 1.05), (.62, .45, 1.12)): rohr([(q, w, 0), (q, w, hh)], .010, "Chrom", 5); drehen(q, w, hh, [(0, .03), (.24, 0), (.24, .004), (0, .035)], "Messing", 20)
        drehen(0, .85, 0, [(0, .45), (.17, .45), (.17, .52), (0, .53)], "Leder", 14); rohr([(0, .85, 0), (0, .85, .45)], .02, "Chrom", 6)
    stoss(x - .75, x + .75, y - .3, y + 1.0, 0, 1.2)


@ort("schwarze_moewe", 14, 18, 3, reihe=True, kamera=((-6.6, -12.6, 1.8), (.1, 0, 4.0), 22), innen=((-5.4, 1.4, 1.75), (2, 10, 1.3), 18, (1.2, 5.2, 140)))
def schwarze_moewe():
    """Matrosenkneipe wie ein altes Schiffsheck: geteerte Planken, Galeriefenster, schwarze Moewe mit gespannten Fluegeln am Giebel, Netz und Anker"""
    dunkel(); b, t, h = 13.0, 17.4, 6.4; W = Wand(-b / 2, b / 2, h, "Bretter_Teer", oben=[(b / 2, h), (b / 2 + .0, h + .6)] + [(x, h + .6 + 2.2 * math.cos(x / (b / 2) * PI / 2)) for x in (5.2, 3.9, 2.6, 1.3, 0, -1.3, -2.6, -3.9, -5.2)] + [(-b / 2, h + .6), (-b / 2, h)], dick=.4)
    tuer(W, 0, 1.4, 2.45, "korb", stil="bullauge", s="Lack_Petrol", griff="Messing"); [fenster(W, x, 1.1, 1.05, 1.05, "rund", "Messing", (2, 2), durch=True, bank=None, vorhang=None) for x in (-5.0, -3.4, -1.9, 1.9, 3.4, 5.0)]
    [fenster(W, x, 3.9, 1.2, 1.7, "korb", "Gold", (3, 4), licht=True, bank=None) for x in (-4.9, -3.3, -1.7, 0, 1.7, 3.3, 4.9)]; W.bau(); koerper(b, t, h, "Bretter_Teer", dach="Dachgrau", attika=.2); k(-b / 2 - .1, b / 2 + .1, -.35, 0, 3.4, 3.72, "Lack_Rot", .05); k(-b / 2 - .1, b / 2 + .1, -.35, 0, 5.8, 6.1, "Lack_Rot", .05); [drehen(x, -.32, 3.72, [(.07, 0), (.10, .1), (.05, .3), (.09, .9), (.05, 1.7), (.09, 2.1)], "Gold", 10) for x in (-5.7, -4.1, -2.5, -.85, .85, 2.5, 4.1, 5.7)]
    for v in (-1, 1): rohr([(v * b / 2, -.1, 0), (v * (b / 2 + .12), -.25, 3.5), (v * b / 2, -.1, 7.2)], .16, "Lack_Rot", 8, True)
    with lage(0, -.45, 7.35):  # Moewe
        kugel(0, 0, 0, .34, "Lack_Schwarz", sx=.8, sy=.7, sz=1.5, n=14, m=8); kugel(.05, -.05, .60, .22, "Lack_Schwarz", n=12, m=8); drehen(.2, -.08, .60, [(.07, 0), (.05, .2), (0, .36)], "Neon_Orange", 8, (1, 0, -.15)); kugel(.13, -.24, .66, .035, "Neon_Rot", n=6, m=4)
        for v in (-1, 1): platte([(v * .2, .35), (v * 1.0, .95), (v * 1.9, .85), (v * 3.0, .15), (v * 2.2, .25), (v * 1.9, 0), (v * 1.5, .15), (v * 1.1, -.15), (v * .7, -.05), (v * .2, -.35)][::v], -.10, .02, "Lack_Schwarz"); neon([(v * .3, .45), (v * 1.0, .98), (v * 1.9, .88), (v * 3.0, .15)], "Neon_Weiss", .025, -.13, True)
    schrift("DIE SCHWARZE MÖWE", 0, -.42, 3.56, .30, "Gold", "Rye-Regular", .03, 1.1); T.Z.G.hoch = 9.2
    with lage(-5.4, -.8, 0, 20): rohr([(0, 0, .1), (0, 0, 1.6)], .07, "Eisen", 8); rohr([(-.6, 0, .55), (-.4, 0, .15), (0, 0, .05), (.4, 0, .15), (.6, 0, .55)], .08, "Eisen", 8, True); k(-.45, .45, -.05, .05, 1.35, 1.45, "Altholz", .02); rohr([(.14 * math.cos(q), 0, 1.74 + .14 * math.sin(q)) for q in [2 * PI * i / 12 for i in range(12)]], .03, "Eisen", 6, zu=True)
    stoss(-6, -4.8, -1.1, -.5, 0, 1.6); laterne(-1.05, 2.5, -.1); laterne(1.05, 2.5, -.1); moebel("Fass", 5.0, -.7); moebel("Fass", 5.8, -.6); aussenlicht(0, -2.4, 6.4, "weiss", 1.2); aussenlicht(-3.4, -1.4, 2.6, "gold", .6); aussenlicht(3.4, -1.4, 2.6, "gold", .6); huelle(-b / 2, b / 2, 0, t, tueren=((0, 1.25),))
    raum(-6.0, 6.0, .4, 13.8, 3.3, "Dielen_Grau", "Bretter_Teer", None, None, W, sims=None, fuss="Altholz")
    with teil("innen"):
        T.flaechen([(-6, .4, 3.3), (6, .4, 3.3), (6, 13.8, 3.3), (-6, 13.8, 3.3)], [(0, 1, 2, 3)], "Dielen_Dunkel", 0, (0, 0, -1)); [k(-6, 6, y - .12, y + .12, 3.02, 3.3, "Altholz", .02) for y in (1.6, 3.8, 6.0, 8.2, 10.4, 12.6)]
        [moebel("Barregal", -3.6 + i * 2.05, 13.5) for i in range(3)]; [moebel("Hocker_Holz", -4.0 + i * .95, 10.0) for i in range(6)]; moebel("Klavier", 5.55, 5.0, -90); moebel("Hocker_Holz", 4.8, 5.0); [kugel(5.23, 4.6 + i * .19, .55 + (i * 7 % 5) * .12, .025, "Lack_Schwarz", n=6, m=4) for i in range(5)]; steuerrad(0, 13.7, 2.65)
        moebel("Fass", 5.5, 11.4); moebel("Fass", 5.5, 12.2); moebel("Fass_Liegend", 5.3, 13.0, -90); [rohr([(x, y, 3.0), (x + 1.2, y + .8, 2.55), (x + 2.6, y + .2, 3.0)], .02, "Leinen", 5, True) for x, y in ((-5.8, 2.4), (-1.6, 4.6), (2.4, 2.2))]; [platte([(5.98 - .02 * j, 0)] * 0 or [(7.2 + j * .6, 1.2), (7.7 + j * .6, 1.2), (7.45 + j * .6, 2.0)], 5.95, 5.98, "Lack_Rot", "yz") for j in range(2)]
    theke(-5.0, 2.2, 10.6, 11.2, 1.05, "Altholz", "Eiche", 8, "y-", "Kupfer_Blank"); theke_platz(1.6, 9.95, tief=1.85)
    for i, (x, y, w) in enumerate(((-3.8, 2.8, "gg"), (-1.0, 3.6, "g-"), (2.6, 2.6, "gf"), (-3.6, 6.2, "gg"), (-.6, 7.0, "fg"), (2.4, 7.6, "gg"))): tisch(x, y, "Tisch_Rund", "Hocker_Holz", 3, w + "-", dreh=i * 41)
    lampen("Lampe_Emaille", ((-3.8, 2.8), (2.6, 2.8), (-3.6, 6.4), (2.4, 7.4), (-1.4, 10.9)), 3.3, "gold", .9, 1.1, .9); sitz(-3.05, 10.0, 90, .49, "gast"); sitz(-1.15, 10.0, 90, .49); mensch(4.6, 5.0, 0, "gast", "spielt"); mensch(4.0, 6.8, 130, "gast", "singt"); klang("Kneipe")
    tun(-.2, 9.95, 90, "trinken", "Einen Rum kippen", "Er brennt wie Heimweh."); tun(4.7, 4.0, 45, "ansehen", "Die Einschusslöcher im Klavier zählen", "Fünf. Das tiefe C trifft trotzdem.")


def steuerrad(x, y, z_, r=.55):
    with lage(x, y, z_): rohr([(r * math.cos(q), -.08, r * math.sin(q)) for q in [2 * PI * i / 24 for i in range(24)]], .04, "Mahagoni", 7, zu=True); drehen(0, -.03, 0, [(0, .1), (.09, .09), (.10, 0)], "Messing", 14, (0, -1, 0)); [rohr([(0, -.08, 0), (r * 1.35 * math.cos(q), -.08, r * 1.35 * math.sin(q))], [.022, .026], "Mahagoni", 6) for q in [2 * PI * i / 8 for i in range(8)]]


@ort("rote_tuer", 11, 16, 2, reihe=True, kamera=((-5.0, -10.8, 1.8), (.1, 0, 4.0), 22), innen=((-4.2, 1.3, 1.75), (2, 9, 1.3), 18, (1.2, 5.0, 140)))
def rote_tuer():
    """Kein Schild. Eine fensterlose schwarze Ziegelwand und darin, angestrahlt, eine viel zu grosse rote Tuer"""
    dunkel(); b, t, h = 10.4, 15.4, 8.6; W = Wand(-b / 2, b / 2, h, "Klinker_Schwarz", dick=.6); tuer(W, 0, 1.5, 2.5, "eckig", stil="kassette", s="Lack_Rot", griff="Gold")
    [W.loch_(x - .55, x + .55, zz, zz + 1.5, "eckig") and None for x in () for zz in ()]; W.bau(); koerper(b, t, h, "Klinker_Schwarz")
    for x in (-3.7, 3.7):  # zugemauerte Fenster
        for zz in (1.2, 4.6): k(x - .6, x + .6, -.012, .0, zz, zz + 1.9, "Klinker_Russ"); k(x - .75, x + .75, -.08, 0, zz - .14, zz, "Granit", .02); k(x - .75, x + .75, -.05, 0, zz + 1.9, zz + 2.15, "Granit", .02)
    ring_(umriss(-1.7, 1.7, 0, 6.2), .22, -.22, 0, "Lack_Rot"); k(-1.6, 1.6, -.10, 0, 2.62, 6.1, "Lack_Rot"); [k(v * .84, v * 1.6, -.10, 0, 0, 2.62, "Lack_Rot") for v in (-1, 1)]  # die grosse Tuer, die kleine sitzt darin
    for v in (-1, 1): [ring_(umriss(min(v * .18, v * 1.42), max(v * .18, v * 1.42), a, c), .07, -.15, -.10, "Lack_Rot") for a, c in ((2.85, 4.2), (4.4, 5.85))]
    drehen(1.22, -.12, 3.2 - .9, [(0, .20), (.12, .16), (.16, .08), (.07, .04), (.07, 0), (.17, 0)], "Gold", 18, (0, -1, 0)); k(-.16, .16, -.17, -.12, 3.5 - .75, 2.80, "Gold"); k(-.3, .3, -.16, -.1, 2.75, 2.95, "Gold", .02)
    [k(-1.9 - i * .25, 1.9 + i * .25, -.4 - i * .22, .0, -.0, .001, "Granit") for i in range(1)]; rohr([(0, 0, 7.1), (0, -1.6, 7.35), (0, -1.9, 7.1)], .04, "Eisen", 6, True); drehen(0, -1.9, 6.8, [(.42, 0), (.14, .22), (.06, .34)], "Eisen", 16); kugel(0, -1.9, 6.82, .10, "Laternenlicht", n=8, m=6); aussenlicht(0, -2.4, 5.8, "warm", 2.2); aussenlicht(0, -1.4, 1.4, "rot", .5); huelle(-b / 2, b / 2, 0, t, tueren=((0, 1.3),)); mensch(1.9, -.7, -90, "personal", "steht")
    raum(-4.7, 4.7, .6, 12.6, 3.3, "Laeufer_Rot", "Tuch_Schwarz", "Lack_Schwarz", (1.2, "Lack_Rot"), W, sims="Gold", fuss="Gold")
    with teil("innen"):
        for i in range(12): moebel("Wandlampe", 0, 0, 0, -5) if False else None
        for y in (3.0, 5.6, 8.2): moebel("Wandlampe", -4.66, y, 90, 1.9); moebel("Wandlampe", 4.66, y, -90, 1.9)
        for i, (x, y) in enumerate(((-2.0, 12.56), (2.0, 12.56))): moebel("Wandbild_Gross", x, y, 0, 2.2)
        moebel("Fluegel", 2.4, 10.2, 200); [tuer_deko(-4.68, 1.6, 90, .7), tuer_deko(4.68, 11.2, -90, 1.0)]; moebel("Barregal", -4.45, 10.0, 90)
    theke(-3.6, -3.05, 8.6, 11.6, 1.05, "Lack_Rot", "Marmor_Schwarz", 4, "x+", "Gold"); theke_platz(-2.35, 11.0, 180, tief=1.65); [nische(-4.62, y, 90, "Samt", 2.1) for y in (3.0, 5.4)]; [nische(4.62, y, -90, "Samt", 2.1) for y in (3.0, 5.4, 7.8)]; tisch(0, 7.2, "Kartentisch", "Stuhl_Gold", 4, "ggfg", 1.05) if True else None
    lampen("Lampe_Stoff", ((0, 7.2), (-3.2, 3.0), (3.2, 5.4)), 3.3, "gold", .9); licht(0, 2.4, 2.7, "rot", .9); licht(2.2, 9.8, 2.7, "rot", .9); licht(-3.4, 10.2, 2.4, "gold", .6); sitz(-4.2, 3.0, 0, .47, "gast"); sitz(-4.2, 5.4, 0); sitz(4.2, 5.4, 180, .47, "gast"); mensch(2.0, 11.3, -80, "personal", "spielt"); klang("Jazz")
    tun(-2.3, 9.6, 180, "trinken", "Bestellen, ohne etwas zu sagen", "Man stellt dir das Richtige hin."); tun(3.7, 10.6, 45, "ansehen", "Durch das Schlüsselloch der zweiten roten Tür sehen", "Jemand sieht zurück.")


def tuer_deko(x, y, dreh, g):
    with lage(x, y, 0, dreh, g): k(-.55, .55, -.06, 0, 0, 2.3, "Lack_Rot", .01); [kassette(a, a + .44, c, d, -.06, "Lack_Rot") for a in (-.5, .06) for c, d in ((.12, 1.0), (1.12, 2.15))]; ring_(umriss(-.6, .6, 0, 2.36), .08, -.10, 0, "Gold"); kugel(.42, -.10, 1.05, .035, "Gold", n=8, m=5)


@ort("kessel_acht", 22, 26, 6, kamera=((-10.4, -17.6, 1.9), (0, 0, 7.0), 20), innen=((-8.6, 1.6, 1.9), (2, 16, 3.0), 18, (1.0, 7.0, 130)))
def kessel_acht():
    """Alte Giesserei: russiger Ziegel, Saegezahndach, ein riesiger rostiger Kessel mit gluehendem Riss und einer Acht"""
    dunkel(); b, t, h = 21.0, 25.0, 9.0; o = [(b / 2, 7.4)]
    for i in range(3): x = b / 2 - i * 7; o += [(x, 7.4), (x - .3, 11.4), (x - 7, 7.6)] if i == 0 else [(x - .001, 7.6), (x - .3, 11.4), (x - 7 + (0 if i < 2 else 0), 7.6 if i < 2 else 7.4)]
    W = Wand(-b / 2, b / 2, h, "Klinker_Russ", oben=o[1:], dick=.5); tuer(W, 0, 3.0, 3.2, stil="stahl", s="Eisen", fluegel=2, art="schiebe"); [fenster(W, x, 1.4, 1.7, 3.6, "korb", "Eisen", (4, 6), licht=True, sturz="bogen", bank="Granit", vorhang=None) for x in (-8.8, -6.2, 6.2, 8.8)]; W.bau(); koerper(b, t, 7.4, "Klinker_Russ", attika=0)
    for i in range(3): x = b / 2 - i * 7; T.flaechen([(x - .3, .2, 11.4), (x - .3, t, 11.4), (x - 7, t, 7.6), (x - 7, .2, 7.6)], [(0, 1, 2, 3)], "Wellblech_Rost", 0, (0, 0, 1)); T.flaechen([(x - .02, .2, 7.5), (x - .02, t, 7.5), (x - .3, t, 11.4), (x - .3, .2, 11.4)], [(0, 1, 2, 3)], "Fensterlicht", 0, (1, 0, 0)); [k(x - .2, x + .02, .2 + j * 4.1, .3 + j * 4.1, 7.5, 11.4, "Eisen") for j in range(7)]
    with lage(0, -1.2, 6.8):  # Kessel
        drehen(0, 0, 0, [(0, -2.0), (1.0, -1.85), (1.8, -1.3), (2.15, -.5), (2.2, .6), (2.35, .7), (2.35, 1.0), (2.1, 1.0), (2.0, .7)], ["Wellblech_Rost"] * 6 + ["Glut"] * 2, 36, glatt=45); [k(v * 2.2 - .25, v * 2.2 + .25, -.3, .3, -.1, .7, "Eisen", .08) for v in (-1, 1)]; drehen(0, 0, .82, [(0, 0), (2.05, 0)], "Glut", 30); neon([(-1.2, -.9), (-.7, -.2), (-.85, .2), (-.3, .75)], "Neon_Orange", .05, -2.18); schrift("8", .35, -2.20, .0, 1.9, "Neon_Orange", "BlackOpsOne-Regular", .12)
    [k(v * 2.9 - .2, v * 2.9 + .2, -1.5, .1, 6.6, 7.1, "Eisen", .03) for v in (-1, 1)]; [rohr([(v * 2.9, -1.4, 6.7), (v * 2.9, 0, 5.2)], .1, "Eisen", 6) for v in (-1, 1)]; schrift("KESSEL", 0, -.12, 3.95, .85, "Neon_Orange", "BlackOpsOne-Regular", .10, 1.25); rohr([(8.6, 18, 7), (8.6, 18, 19)], .8, "Klinker_Russ", 16); T.Z.G.hoch = 14
    [(drehen(x, -1.2, 0, [(0, 0), (.34, 0), (.34, .9), (0, .9)], "Wellblech_Rost", 14), [kugel(x + math.cos(i) * .14, -1.2 + math.sin(i) * .14, .98, .14, "Feuer", sz=2.0, n=8, m=5) for i in range(4)], stoss(x - .4, x + .4, -1.6, -.8, 0, 1)) for x in (-3.4, 3.4)]; aussenlicht(0, -4.0, 7.4, "gold", 2.0); [aussenlicht(x, -1.8, 1.8, "gold", .9) for x in (-3.4, 3.4)]; huelle(-b / 2, b / 2, 0, t, 5, ((0, 2.8),))
    raum(-10.0, 10.0, .5, 22.0, 7.0, "Estrich", "Klinker_Russ", None, None, W, sims=None, fuss=None)
    with teil("innen"):
        T.flaechen([(-10, .5, 7), (10, .5, 7), (10, 22, 7), (-10, 22, 7)], [(0, 1, 2, 3)], "Wellblech_Rost", 0, (0, 0, -1)); [(k(-10, 10, y - .15, y + .15, 6.0, 6.5, "Eisen"), [k(v * 9.6 - .15, v * 9.6 + .15, y - .15, y + .15, 0, 6.5, "Eisen") for v in (-1, 1)]) for y in (4, 9, 14, 19)]
        drehen(0, 15.6, 5.6, [(0, -1.6), (1.2, -1.4), (1.9, -.6), (2.0, .3), (2.15, .4), (2.15, .6), (1.9, .6)], "Wellblech_Rost", 28); drehen(0, 15.6, 5.55, [(0, .5), (1.9, .5)], "Glut", 24); [rohr([(v * 1.9, 15.6, 6.0), (v * 1.4, 15.6, 7.0)], .06, "Eisen", 6) for v in (-1, 1)]; rohr([(1.2, 15.0, 4.6), (1.0, 14.4, 3.2), (1.0, 14.4, 1.4)], [.10, .08, .06], "Neon_Orange", 7, True)
        k(-2.4, 2.4, 18.6, 20.4, 0, 1.2, "Eisen", .02); k(-2.5, 2.5, 18.5, 20.5, 1.2, 1.26, "Edelstahl"); stoss(-2.5, 2.5, 18.5, 20.5); [drehen(x, 19.3, 1.27, [(0, 0), (.17, 0), (.17, .02), (0, .025)], "Lack_Schwarz", 18) for x in (-.6, .6)]; k(-.2, .2, 19.1, 19.5, 1.26, 1.34, "Lack_Grau"); [moebel("Lautsprecher", x, 20.6, 0, 0, 1.8) for x in (-4.0, 4.0)]; k(-9.96, -9.9, 6, 20, 0, 7, "Eisen") if False else None
        for i in range(6):
            for j in range(5): k(-3.0 + i * 1.0 + .02, -2.0 + i * 1.0 - .02, 9.0 + j * 1.0 + .02, 10.0 + j * 1.0 - .02, 0, .02, ("Eisen", "Neon_Orange", "Eisen", "Neon_Rot", "Eisen")[(i * 2 + j) % 5])
        [moebel("Barregal", -9.7, 6.0 + i * 2.1, 90) for i in range(4)]; [moebel("Hocker", -7.3, 5.4 + i * .95, 90) for i in range(8)]; [(z(x, y, 0, 1.05, .28, "Wellblech_Rost", n=14), z(x, y, 1.05, 1.1, .42, "Edelstahl", n=18), stoss(x - .4, x + .4, y - .4, y + .4, 0, 1.1)) for x, y in ((6.8, 4.0), (8.4, 7.0), (6.8, 10.0), (8.4, 13.0), (5.6, 16.0), (-5.4, 16.4))]
    theke(-8.6, -8.0, 5.0, 13.0, 1.08, "Wellblech_Rost", "Edelstahl", 8, "x+", "Eisen"); theke_platz(-7.2, 13.4 if False else 12.6, 180, tief=1.85)
    [licht(*q) for q in ((0, 14.4, 3.4, "gold", 1.8, 9), (0, 9.4, 5.4, "rot", 1.6, 11), (-7.6, 8.4, 2.9, "gold", 1.2), (6.8, 7.0, 3.4, "rot", 1.2), (0, 19.0, 3.8, "pink", 1.2), (0, 3.4, 4.0, "gold", 1.0))]
    [mensch(x, y, a, "gast", "tanzt") for x, y, a in ((-1.6, 10.4, 60), (.2, 9.6, 200), (1.6, 11.2, 130), (-.4, 12.2, 280), (2.0, 9.4, 20))]; mensch(0, 21.0, -90, "personal", "arbeitet"); mensch(7.4, 4.2, 180, "gast", "trinkt"); mensch(6.3, 3.6, 40, "gast", "redet"); sitz(-7.3, 6.35, 180, .78, "gast"); sitz(-7.3, 8.25, 180, .78); klang("Club")
    tun(0, 13.4, 90, "ansehen", "In den glühenden Strahl sehen", "Früher war das Stahl. Heute ist es Licht. Fast schade."); tun(-7.0, 10.6, 180, "trinken", "Einen Feuerwasser nehmen", "Er kommt mit Löschsand.")


@ort("goldfisch", 16, 22, 3, reihe=True, kamera=((-7.6, -14.0, 1.8), (.1, 0, 5.0), 21), innen=((-6.4, 1.5, 1.8), (2, 13, .8), 18, (1.4, 6.0, 130)))
def goldfisch():
    """Runde glaeserne Front wie ein Goldfischglas, darin schwebt ein riesiger goldener Fisch; innen leuchtet der Boden"""
    dunkel(); b, t, h = 15.4, 21.4, 9.6; W = Wand(-b / 2, b / 2, h, "Kachel_Tuerkis", dick=.4); tuer(W, 0, 1.9, 2.6, "eckig", stil="glas", s="Gold", fluegel=2, griff="Gold")
    kreis = [(3.6 * math.cos(2 * PI * i / 40), 6.1 + 2.9 * math.sin(2 * PI * i / 40)) for i in range(40)]; W.bau(); koerper(b, t, h, "Putz_Nacht")
    platte([(x * .98, 6.1 + (c - 6.1) * .98) for x, c in kreis], -.06, -.02, "Wasserlicht"); ring_(kreis, .26, -1.1, -.02, "Gold"); m = 10; e = [(3.45 * math.cos(2 * PI * i / 40) * math.cos(PI / 2 * j / m), -.55 - 1.15 * math.sin(PI / 2 * j / m), 6.1 + 2.75 * math.sin(2 * PI * i / 40) * math.cos(PI / 2 * j / m)) for j in range(m) for i in range(40)]; T.flaechen(e, [(j * 40 + i, j * 40 + (i + 1) % 40, j * 40 + 40 + (i + 1) % 40, j * 40 + 40 + i) for j in range(m - 1) for i in range(40)], "Glas", 60)
    with lage(0, -.62, 6.2): goldfisch_stueck(1.0)
    [kugel(-2.0 + (i * 13 % 9) * .12, -.6, 6.6 + i * .22, .05 + (i % 3) * .03, "Milchlicht", n=8, m=5) for i in range(8)]; [rohr([(x, -.2, 3.45), (x + .3, -.3, 4.3), (x - .2, -.3, 5.0), (x + .1, -.3, 5.5)], [.06, .05, .03, .01], "Lack_Gruen", 6, True) for x in (-1.8, 1.4, 2.0)]
    schrift("Goldfisch", 0, -.9, 3.16 - .12, .0001 or .62, "Neon_Gelb", "Pacifico-Regular", .06) if False else schrift("GOLDFISCH", 0, -.14, 2.98, .46, "Neon_Gelb", "MonotonX" if False else "Monoton-Regular", .05, 1.0)
    for v in (-1, 1): [rohr([(v * (4.6 + i * .75), -.10, .3), (v * (4.6 + i * .75 + .3), -.10, 2.4), (v * (4.6 + i * .75 - .2), -.10, 4.8), (v * (4.6 + i * .75 + .2), -.10, 7.6), (v * (4.6 + i * .75), -.10, 9.2)], .04, ("Neon_Tuerkis", "Neon_Blau", "Neon_Tuerkis", "Neon_Blau")[i], 7, True) for i in range(4)]
    aussenlicht(0, -3.2, 6.0, "gold", 1.8); aussenlicht(-5, -2, 4, "tuerkis", 1.0); aussenlicht(5, -2, 4, "tuerkis", 1.0); k(-1.3, 1.3, -2.8, 0, 0, .015, "Laeufer_Blau"); huelle(-b / 2, b / 2, 0, t, 5, ((0, 1.75),))
    raum(-7.2, 7.2, .4, 18.4, 4.6, "Terrazzo_Dunkel", "Lack_Nacht", "Lack_Schwarz", (1.1, "Kachel_Tuerkis"), W, sims="Gold", fuss="Gold")
    with teil("innen"):
        k(-3.0, 3.0, 6.0, 12.0, .0, .03, "Wasserlicht"); [k(x - .03, x + .03, 6, 12, .03, .045, "Gold") for x in (-3, -1, 1, 3)]; [k(-3, 3, y - .03, y + .03, .03, .045, "Gold") for y in (6, 8, 10, 12)]; [platte([(x + .55 * math.cos(q) * g, y + .22 * math.sin(q) * g) for q in [2 * PI * i / 14 for i in range(14)]], .031, .034, "Lack_Orange", "xy") or platte([(x + .5 * g, y), (x + .85 * g, y + .22 * g), (x + .85 * g, y - .22 * g)], .031, .034, "Lack_Orange", "xy") for x, y, g in ((-1.8, 7.2, .9), (1.2, 9.0, 1.2), (-.6, 11.0, .8), (2.0, 11.2, .7))]
        for x in (-7.16, 7.16):  # Aquarien in der Wand
            for y in (4.0, 8.0, 12.0): 
                with lage(x, y, 0, 90 if x < 0 else -90): k(-1.4, 1.4, -.10, 0, 1.3, 2.7, "Gold", .02); k(-1.3, 1.3, -.12, -.10, 1.4, 2.6, "Wasserlicht"); [(kugel(q, -.16, r, .07, "Lack_Orange", sx=1.7, n=8, m=5), platte([(q + .10, r), (q + .22, r + .08), (q + .22, r - .08)], -.17, -.15, "Lack_Orange")) for q, r in ((-.7, 1.9), (.2, 2.3), (.6, 1.7))]
        [moebel("Barregal", -2.1 + i * 2.1, 18.1) for i in range(3)]; [moebel("Hocker", -2.7 + i * .9, 15.3) for i in range(7)]
    theke(-3.4, 3.4, 15.9, 16.5, 1.05, "Lack_Nacht", "Gold", 7, "y-", "Gold"); theke_platz(2.9, 15.2, tief=1.9); [nische(-7.0, y, 90, "Samtblau" if False else "Tuch_Petrol") for y in (2.8, 6.0, 9.6)]; [nische(7.0, y, -90, "Tuch_Petrol") for y in (2.8, 6.0, 9.6)]; discokugel(0, 9.0, 3.9)
    [licht(*q) for q in ((0, 9.0, 1.4, "tuerkis", 1.8, 8), (-5.2, 5.0, 2.8, "blau", 1.0), (5.2, 5.0, 2.8, "blau", 1.0), (0, 15.4, 2.6, "gold", 1.1), (0, 2.6, 3.0, "gold", .8), (-5.2, 11, 2.8, "tuerkis", .8))]; [mensch(x, y, a, "gast", "tanzt") for x, y, a in ((-1.0, 8.2, 30), (.9, 9.8, 210), (1.6, 7.4, 120))]; sitz(-6.6, 6.0, 0, .47, "gast"); sitz(6.6, 6.0, 180); sitz(6.6, 9.6, 180, .47, "gast"); sitz(-.9, 15.3, 90, .78, "gast"); sitz(.9, 15.3, 90, .78); klang("Club")
    tun(-2.0, 5.4, 90, "ansehen", "Nach unten durch das Glas sehen", "Etwas Großes dreht unter dir um."); tun(0, 15.1, 90, "trinken", "Einen Goldfisch trinken", "So heißt der Drink. Hoffentlich.")


def goldfisch_stueck(g):
    n = 14; q = [(-1.75, .10), (-1.5, .42), (-.9, .78), (-.1, .86), (.6, .60), (1.1, .30)]; e = [(x * g, .5 * r * g * math.cos(2 * PI * i / n), r * g * math.sin(2 * PI * i / n)) for x, r in q for i in range(n)]; T.flaechen(e, [(j * n + i, j * n + (i + 1) % n, j * n + n + (i + 1) % n, j * n + n + i) for j in range(5) for i in range(n)], ["Lack_Orange"] * n + ["Schuppen_Gold"] * n * 4, 50)
    p = lambda l: [(a * g, c * g) for a, c in l]; platte(p(weich2([(1.0, .15), (1.8, 1.0), (2.7, 1.2), (2.2, .4), (2.9, -.1), (2.3, -.5), (2.5, -1.2), (1.6, -.8), (1.0, -.15)])), -.04, .04, "Lack_Orange"); platte(p(weich2([(-.8, .7), (-.3, 1.45), (.5, 1.35), (.9, .45)])), -.03, .03, "Lack_Orange"); platte(p(weich2([(-.3, -.7), (.2, -1.4), (.7, -1.2), (.4, -.6)])), -.03, .03, "Lack_Orange"); [(kugel(-1.25 * g, v * .28 * g, .22 * g, .17 * g, "Milchlicht", n=12, m=8), kugel(-1.28 * g, v * .40 * g, .22 * g, .085 * g, "Lack_Schwarz", n=8, m=6)) for v in (-1, 1)]


@ort("calloways", 20, 26, 4, reihe=True, kamera=((-9.6, -17.0, 1.9), (.1, 0, 6.0), 20), innen=((-7.6, 1.6, 1.9), (2, 16, 2.2), 18, (1.2, 6.8, 130)))
def calloways():
    """Der eigene Club: Art-deco-Front in Schwarz und Gold, Strahlenfaecher, der Name in riesiger Schreibschrift, zwei goldene Panther"""
    b, t, h = 19.0, 25.4, 11.0; W = Wand(-b / 2, b / 2, h, "Marmor_Schwarz", dick=.5, oben=[(b / 2, 9.2), (6.4, 9.2), (6.4, 10.2), (4.0, 10.2), (4.0, 11.4), (-4.0, 11.4), (-4.0, 10.2), (-6.4, 10.2), (-6.4, 9.2), (-b / 2, 9.2)]); tuer(W, 0, 2.6, 3.0, "treppe", stil="messing", s="Gold", griff="Gold", fluegel=2, oben=.4)
    [fenster(W, x, 1.0, 1.3, 3.4, "treppe", "Gold", (2, 5), durch=True, bank=None, vorhang="Tuch_Gold") for x in (-7.8, -5.6, -3.4, 3.4, 5.6, 7.8)]; [fenster(W, x, 6.6, 1.1, 1.9, "treppe", "Gold", (2, 3), licht=True, bank=None) for x in (-8.0, -6.6, 6.6, 8.0)]; W.bau(); koerper(b, t, 9.0, "Putz_Schwarz", attika=0)
    for i in range(15): a = PI * (i + .5) / 15; r = 4.6 if i % 2 == 0 else 3.6; platte([(.5 * math.cos(a - .05), 7.0 + .5 * math.sin(a - .05)), (r * math.cos(a - .035), 7.0 + r * .92 * math.sin(a - .035)), (r * math.cos(a + .035), 7.0 + r * .92 * math.sin(a + .035)), (.5 * math.cos(a + .05), 7.0 + .5 * math.sin(a + .05))], -.10 - .04 * (i % 2), 0, "Gold")
    [neon([(math.cos(PI * (i + .5) / 15) * 1.2, 7.0 + math.sin(PI * (i + .5) / 15) * 1.1), (math.cos(PI * (i + .5) / 15) * 4.2, 7.0 + math.sin(PI * (i + .5) / 15) * 3.9)], "Neon_Gelb", .025, -.17) for i in range(0, 15, 2)]; k(-5.2, 5.2, -.5, 0, 5.0, 6.95, "Lack_Schwarz", .05); [k(-5.3, 5.3, -.55, 0, q, q + .1, "Gold") for q in (4.95, 6.9)]; schrift("Calloway’s", 0, -.58, 5.95, 1.55, "Neon_Weiss", "GreatVibes-Regular", .10, fett=.035)
    v = [(-3.0, 0), (-3.0, -2.4), (3.0, -2.4), (3.0, 0)]; platte(v, 3.5, 3.75, "Gold", "xy"); platte(einzug(v, .1), 3.75, 3.95, "Lack_Schwarz", "xy"); birnen([(a, c, 3.46) for a, c in einzug(v, .1)], abstand=.22); [birnen([(x, -.5 - j * .5, 3.46) for x in (-2.6, 2.6)], abstand=.4) for j in range(4)]; [rohr([(x, 0, 4.9), (x, -2.2, 3.95)], .03, "Gold", 6) for x in (-2.8, 2.8)]
    for q in (-2.6, 2.6): kx(q, -.9, 0, .9, 1.7, .8, "Marmor_Schwarz", .02); stoss(q - .45, q + .45, -1.75, -.05, 0, 1.8); panther(q, -.9, .8, 1 if q < 0 else -1)
    k(-1.3, 1.3, -3.9, 0, 0, .015, "Laeufer_Gold"); [moebel("Absperrung", x, y, 90) for x in (-1.7, 1.7) for y in (-3.2,)]; aussenlicht(0, -2.0, 3.0, "gold", 1.6); aussenlicht(0, -3.4, 7.8, "gold", 1.8); [aussenlicht(x, -1.6, 1.2, "gold", 1.0) for x in (-6.6, 6.6)]; T.Z.G.hoch = 11.6; huelle(-b / 2, b / 2, 0, t, 5, ((0, 2.45),)); mensch(1.9, -2.6, -90, "personal", "steht")
    raum(-8.9, 8.9, .5, 21.8, 5.6, "Parkett_Dunkel", "Tapete_Schwarz", "Lack_Creme", (1.3, "Ebenholz"), W, sims="Gold", fuss="Gold"); buehne(-4.6, 4.6, 18.2, 21.8, .5, "Parkett", "Neon_Gelb")
    with teil("innen"):
        [falten(v_ * (4.9 + i * .75), 21.4, 0, 5.6, .8, "Tuch_Gold") for v_ in (-1, 1) for i in range(4)]; [platte([(.4 * math.cos(a - .05), 1.2 + .4 * math.sin(a - .05)), (4.4 * math.cos(a - .03), 1.2 + 4.0 * math.sin(a - .03)), (4.4 * math.cos(a + .03), 1.2 + 4.0 * math.sin(a + .03)), (.4 * math.cos(a + .05), 1.2 + .4 * math.sin(a + .05))], 21.66, 21.74, "Gold") for a in [PI * (i + .5) / 13 for i in range(13)]]; moebel("Fluegel", -2.6, 19.6, 160, .5); kontrabass(.6, 20.4, .5); schlagzeug(2.8, 19.8, .5); moebel("Mikrofon", 0, 18.8, 0, .5)
        [moebel("Barregal", 8.65, 5.4 + i * 2.1, -90) for i in range(4)]; [moebel("Hocker", 6.0, 4.8 + i * .95, -90) for i in range(8)]; [saeule(x, y, 0, 5.6, .28, "Marmor_Schwarz", "eckig") for x in (-4.8, 4.8) for y in (4.0, 14.4)]; z(0, 13.6, 0, .015, 2.6, "Parkett_Hell", n=36); rohr([(2.6 * math.cos(q), 13.6 + 2.6 * math.sin(q), .02) for q in [2 * PI * i / 40 for i in range(40)]], .02, "Gold", 5, zu=True)
        moebel("Wandbild_Gross", -8.86, 3.0, 90, 2.6)
    theke(6.6, 7.2, 4.4, 12.4, 1.08, "Ebenholz", "Marmor_Schwarz", 9, "x-", "Gold"); theke_platz(5.85, 12.0, 0, tief=1.85); [nische(-8.75, y, 90, "Tuch_Gruen", 2.4) for y in (6.0, 9.0, 12.0, 15.0)]
    [tisch(x, y, "Tisch_Decke", "Stuhl_Gold", 2, w, .9, d) for x, y, w, d in ((-3.4, 5.6, "gg", 0), (0, 7.4, "fg", 30), (3.2, 6.6, "gg", 80), (-3.6, 10.0, "gf", 60), (3.2, 10.2, "--", 20))]; lampen("Kronleuchter", ((0, 9.0),), 5.6, "gold", 2.2, 1.1, 2.0); lampen("Kronleuchter", ((-6, 11), (6, 8)), 5.6, "gold", 1.0, 1.1, 1.1); licht(0, 19.4, 3.8, "gold", 1.6); licht(0, 3, 3.6, "gold", .9); licht(0, 13.6, 4.0, "warm", 1.0)
    mensch(0, 19.2, -90, "personal", "singt"); mensch(.7, 20.0, -90, "personal", "spielt"); [mensch(x, y, a, "gast", "tanzt") for x, y, a in ((-.6, 13.3, 0), (.2, 13.3, 180))]; sitz(6.0, 5.75, 0, .78, "gast"); sitz(6.0, 7.65, 0, .78); sitz(-8.3, 9.0, 0, .47, "gast"); sitz(-8.3, 12.0, 0); klang("Jazz")
    tun(5.8, 9.2, 0, "trinken", "Einen auf das Haus nehmen", "Dein Haus. Dein Glas. Deine Rechnung."); tun(0, 16.9, 90, "hoeren", "Der Hausband zuhören", "Sie spielen dein Lied, bevor du es dir wünschst.")


def panther(x, y, z_, v):
    """Schreitender Panther, schaut nach -y"""
    s = "Gold"
    with lage(x, y, z_): kugel(0, .05, .62, .22, s, sx=.85, sy=2.4, sz=.95, n=14, m=8); kugel(0, -.62, .72, .17, s, sx=.95, sy=1.2, n=12, m=8); rohr([(0, -.45, .66), (0, -.72, .84), (0, -.92, .90)], [.16, .13, .12], s, 9, True); kugel(0, -.98, .92, .14, s, sy=1.15, n=12, m=8); kugel(0, -1.12, .88, .08, s, n=8, m=6); [kugel(q * .09, -.92, 1.04, .045, s, n=6, m=4) for q in (-1, 1)]; [kugel(q * .05, -1.09, .95, .016, "Neon_Gruen", n=5, m=4) for q in (-1, 1)]; [rohr([(q * .12, y0, .55), (q * .13, y0 + dy, .28), (q * .13, y0 + dy * .6, .03)], [.09, .06, .055], s, 7, True) for q, y0, dy in ((-1, -.42, -.18 * v), (1, -.42, .16 * v), (-1, .48, .14 * v), (1, .48, -.14 * v))]; rohr([(0, .52, .66), (0, .74, .5), (0, .80, .85), (0, .70, 1.05)], [.05, .04, .035, .025], s, 6, True)
