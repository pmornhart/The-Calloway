"""Moebel und Dinge, die in den eigenen Haeusern oft vorkommen. Jedes gibt es nur einmal als Modell SM_M_<Name>, das Spiel stellt es beliebig oft auf.
Vorn ist -y (dort steht oder sitzt man davor; wer auf einem Stuhl sitzt, schaut nach -y), Ursprung auf dem Boden in der Mitte."""
import math, random
from orte_teile import *  # noqa: F401,F403
from orte_teile import BAUER, PI, k, kx, kugel, z, drehen, rohr, platte, lage, scheibe, flaechen, zug, schrift, gelaender


def m(f): BAUER[f.__name__] = f; return f


def beine(b, t, h, s, r=.022, ein=.04, unten=.7):
    for x in (-b / 2 + ein, b / 2 - ein):
        for y in (-t / 2 + ein, t / 2 - ein): z(x, y, 0, h, r * unten, s, r, 8)


@m
def Stuhl():
    beine(.42, .42, .44, "Nussholz"); k(-.21, .21, -.21, .21, .43, .47, "Nussholz", .012); k(-.19, .19, -.19, .18, .47, .50, "Leder", .015)
    for x in (-.18, .18): rohr([(x, .19, .44), (x, .215, .70), (x * .95, .25, .95)], .016, "Nussholz", 6)
    for q in (.62, .74): k(-.18, .18, .205, .225, q, q + .05, "Nussholz", .008)
    k(-.20, .20, .225, .255, .86, .97, "Nussholz", .015)
@m
def Stuhl_Gold():
    beine(.42, .42, .44, "Gold", .016); k(-.21, .21, -.21, .21, .43, .47, "Gold", .012); k(-.19, .19, -.19, .18, .47, .52, "Tuch_Rot", .02); p = [(-.17, .20, .46), (-.18, .23, .80), (0, .26, .98), (.18, .23, .80), (.17, .20, .46)]; rohr(p, .014, "Gold", 6, True); k(-.13, .13, .215, .245, .60, .84, "Tuch_Rot", .012)
@m
def Stuhl_Eisen():
    beine(.40, .40, .44, "Eisen", .011, unten=1); z(0, 0, .44, .465, .20, "Lack_Gruen", n=18); rohr([(-.17, .16, .45), (-.17, .20, .74), (0, .22, .86), (.17, .20, .74), (.17, .16, .45)], .010, "Eisen", 6, True); rohr([(-.10, .19, .47), (0, .21, .70), (.10, .19, .47)], .007, "Eisen", 5, True)
@m
def Hocker():
    drehen(0, 0, 0, [(0, 0), (.20, 0), (.20, .015), (.03, .04), (.022, .10), (.022, .66), (.12, .68), (.17, .69), (.185, .72), (.175, .76), (.14, .775), (0, .78)], ["Messing"] * 6 + ["Leder"] * 5, 18); drehen(0, 0, .26, [(.155, 0), (.165, .008), (.155, .016)], "Messing", 18)
    for i in range(3): a = 2 * PI * i / 3; rohr([(0, 0, .265), (math.cos(a) * .16, math.sin(a) * .16, .268)], .007, "Messing", 5)
@m
def Hocker_Holz(): beine(.36, .36, .46, "Eiche", .02, unten=1.1); z(0, 0, .45, .49, .19, "Eiche", n=16)
@m
def Tisch_Rund(): drehen(0, 0, 0, [(0, 0), (.24, 0), (.25, .02), (.06, .05), (.035, .10), (.035, .66), (.10, .70), (.12, .72)], "Eisen", 16); drehen(0, 0, 0, [(0, .72), (.36, .72), (.375, .735), (.375, .75), (.36, .76), (0, .76)], "Marmor_Weiss", 28)
@m
def Tisch_Eck(): k(-.60, .60, -.40, .40, .72, .76, "Nussholz", .012); k(-.54, .54, -.34, .34, .64, .72, "Nussholz"); beine(1.16, .76, .72, "Nussholz", .034)
@m
def Tisch_Decke():
    n = 28; e = [(.52 * math.cos(2 * PI * i / n), .52 * math.sin(2 * PI * i / n), .765) for i in range(n)] + [((.54 + (.05 if i % 2 else 0)) * math.cos(2 * PI * i / n), (.54 + (.05 if i % 2 else 0)) * math.sin(2 * PI * i / n), .20) for i in range(n)]
    flaechen(e, [tuple(range(n))] + [(i, (i + 1) % n, n + (i + 1) % n, n + i) for i in range(n)], "Leinen", 50, lambda c, q: q[2] > 0 or q[0] * c[0] + q[1] * c[1] > 0); z(0, 0, 0, .25, .24, "Eisen", .06)
    drehen(0, 0, .765, [(0, 0), (.032, 0), (.040, .07), (.035, .07), (.028, .01)], "Lampenschirm", 12)
    for a in (-90, 90, 0, 180):
        with lage(0, 0, .766, a): drehen(.34, 0, 0, [(0, .003), (.07, .003), (.115, .017), (.110, .021), (0, .008)], "Porzellan", 18); k(.31, .33, -.15, -.147, .001, .004, "Alu"); drehen(.30, .16, 0, [(0, .002), (.028, .003), (.004, .012), (.004, .075), (.032, .11), (.028, .16)], "Glas", 10)
@m
def Tisch_Lang(): k(-1.1, 1.1, -.38, .38, .73, .78, "Eiche", .015); beine(2.1, .66, .73, "Eiche", .045); k(-1., 1., -.03, .03, .30, .36, "Eiche")
@m
def Sessel():
    k(-.42, .42, -.40, .42, .12, .30, "Leder", .05); k(-.30, .30, -.42, .25, .30, .46, "Leder", .06); k(-.42, .42, .22, .44, .28, .92, "Leder", .09)
    for v in (-1, 1): k(v * .29 if v > 0 else -.44, .44 if v > 0 else -.29, -.42, .40, .28, .62, "Leder", .07)
    beine(.76, .74, .13, "Ebenholz", .025)
@m
def Sofa():
    k(-.95, .95, -.40, .42, .12, .30, "Samt", .05); k(-.95, .95, .20, .44, .28, .90, "Samt", .09)
    for x in (-.42, .42): k(x - .41, x + .41, -.43, .24, .30, .47, "Samt", .06); k(x - .40, x + .40, .10, .26, .46, .80, "Samt", .06)
    for v in (-1, 1): k(min(v * .82, v * 1.0), max(v * .82, v * 1.0), -.42, .42, .20, .62, "Samt", .07)
    beine(1.8, .74, .13, "Ebenholz", .025)
@m
def Bank_Holz():
    for q in (-.16, -.02, .12): k(-.80, .80, q - .06, q + .06, .43, .47, "Eiche", .01)
    for q in (.60, .76): k(-.80, .80, .20, .23, q, q + .11, "Eiche", .01)
    for x in (-.68, .68): k(x - .03, x + .03, -.18, .20, .36, .43, "Eiche"); k(x - .03, x + .03, -.18, -.12, 0, .40, "Eiche", .01); k(x - .03, x + .03, .16, .22, 0, .90, "Eiche", .01)
@m
def Kirchenbank():
    k(-1.3, 1.3, -.20, .20, .42, .46, "Eiche", .01); k(-1.3, 1.3, .20, .24, .30, .95, "Eiche", .01); k(-1.3, 1.3, .17, .30, .93, .98, "Eiche", .015); k(-1.3, 1.3, .38, .56, .10, .15, "Eiche", .01)
    for x in (-1.3, 1.3): platte([(-.25, 0), (.30, 0), (.30, .98), (.18, 1.04), (.10, .92), (.02, .62), (-.25, .56)], x - .03, x + .03, "Eiche", "yz")
@m
def Kinositz():
    k(-.27, .27, -.22, .22, .38, .50, "Samt", .04); k(-.27, .27, .18, .30, .36, 1.02, "Samt", .05); k(-.27, .27, .28, .32, .30, .95, "Eisen", .02); k(-.05, .05, -.05, .20, 0, .40, "Eisen", .01)
    for x in (-.30, .30): k(x - .03, x + .03, -.20, .26, .58, .64, "Nussholz", .015); k(x - .02, x + .02, -.05, .22, 0, .60, "Eisen", .01)
@m
def Barregal():
    r = random.Random(4); k(-1.0, 1.0, .10, .32, 0, 1.0, "Nussholz", .015); k(-1.04, 1.04, .06, .34, 1.0, 1.05, "Marmor_Schwarz", .01); k(-1.0, 1.0, .28, .32, 1.05, 2.45, "Spiegel"); k(-1.06, 1.06, .04, .34, 2.45, 2.58, "Nussholz", .02)
    for x in (-1.0, 0, 1.0): k(x - .035, x + .035, .10, .32, 1.05, 2.45, "Nussholz", .008)
    for h in (1.05, 1.50, 1.95):
        if h > 1.1: k(-.97, .97, .12, .30, h - .015, h, "Glas"); k(-.97, .97, .115, .13, h - .025, h + .005, "Messing")
        for i in range(17):
            x = -.90 + i * .1125
            if abs(x) < .06: continue
            g = r.uniform(.85, 1.15); drehen(x, .21, h, [(0, 0), (.032 * g, 0), (.034 * g, .15 * g), (.012, .20 * g), (.011, .28 * g), (0, .285 * g)], r.choice(["Bernstein", "Flaschengruen", "Bernstein", "Glas", "Buchrot", "Lack_Blau"]), 8)
    k(-.95, .95, .12, .15, 2.42, 2.445, "Lampenschirm")
@m
def Buecherregal():
    r = random.Random(6); k(-.6, .6, .24, .28, 0, 2.4, "Nussholz"); k(-.64, .64, -.06, .30, 2.4, 2.5, "Nussholz", .02); k(-.62, .62, -.04, .28, 0, .10, "Nussholz")
    for x in (-.59, .59): k(x - .025, x + .025, -.03, .28, .1, 2.4, "Nussholz")
    for j in range(6):
        h = .10 + j * .385; k(-.57, .57, -.02, .26, h, h + .025, "Nussholz"); x = -.55
        while x < .50: b = r.uniform(.025, .06); o = r.uniform(.22, .32); k(x, x + b - .003, r.uniform(0, .04), .22, h + .025, h + .025 + o, r.choice(["Buchrot", "Buchgruen", "Buchhell", "Leder", "Lack_Blau"])); x += b if r.random() > .05 else .12
@m
def Kistenregal():
    r = random.Random(9)
    for x in (-.95, .95):
        for y in (-.22, .22): k(x - .025, x + .025, y - .025, y + .025, 0, 2.3, "Eisen")
    for h in (.12, .82, 1.52): k(-.97, .97, -.25, .25, h, h + .04, "Altholz")
    for h in (.16, .86, 1.56):
        x = -.88
        while x < .55: b = r.uniform(.30, .52); o = r.uniform(.25, .50); k(x, x + b, -.20, .20, h, h + o, r.choice(["Karton", "Kistenholz", "Karton", "Blech" if False else "Lack_Gruen"]), .01); k(x + b * .3, x + b * .7, -.204, -.198, h + o * .4, h + o * .6, "Papier"); x += b + .05
@m
def Vitrine_Tief():
    k(-.75, .75, -.30, .30, 0, .62, "Nussholz", .015); k(-.70, .70, -.32, -.30, .10, .54, "Nussholz", .02); k(-.72, .72, -.27, .27, .62, .635, "Tuch_Blau")
    for x in (-.74, .74):
        for y in (-.29, .29): k(x - .012, x + .012, y - .012, y + .012, .62, .98, "Messing")
    for q in (-.295, .295): scheibe([(-.74, .63), (-.74, .97), (.74, .97), (.74, .63)], q)
    k(-.75, .75, -.30, .30, .975, .985, "Glas"); zug([(0, 0), (.012, 0), (.012, .02), (0, .02)], [(-.745, .295), (.745, .295), (.745, -.295), (-.745, -.295)][::-1], .975, "Messing", True)
@m
def Vitrine_Hoch():
    k(-.45, .45, -.22, .22, 0, .30, "Nussholz", .015); k(-.47, .47, -.24, .24, 2.05, 2.18, "Nussholz", .02); k(-.44, .44, .19, .21, .30, 2.05, "Tuch_Rot"); k(-.40, .40, -.15, .15, 2.03, 2.045, "Lampenschirm")
    for x in (-.44, .44):
        for y in (-.21, .20): k(x - .015, x + .015, y - .015, y + .015, .30, 2.05, "Messing")
    scheibe([(-.43, .31), (-.43, 2.04), (.43, 2.04), (.43, .31)], -.205)
    for h in (.88, 1.46): k(-.43, .43, -.19, .19, h, h + .01, "Glas")
@m
def Klavier():
    k(-.74, .74, -.05, .30, 0, 1.22, "Edelholz", .02); k(-.76, .76, -.08, .32, 1.22, 1.26, "Edelholz", .012); k(-.74, .74, -.34, 0, .60, .72, "Edelholz", .02); k(-.66, .66, -.31, -.10, .72, .735, "Weisslack"); k(-.50, .50, -.08, -.055, .82, 1.12, "Nussholz", .02)
    for i in range(35):
        if i % 7 not in (2, 6): k(-.645 + i * .0372 + .022, -.645 + i * .0372 + .040, -.24, -.10, .735, .748, "Edelholz")
    for x in (-.70, .70): k(x - .04, x + .04, -.33, -.25, 0, .60, "Edelholz", .012)
    k(-.22, .22, -.10, -.07, .92, 1.16, "Papier")
@m
def Fluegel():
    p = [(-.74, -.55), (.74, -.55), (.74, .30), (.62, .75), (.34, 1.10), (.10, 1.35), (-.25, 1.62), (-.55, 1.62), (-.74, 1.42)]; platte(p, .62, .96, "Edelholz", "xy"); k(-.70, .70, -.78, -.52, .60, .72, "Edelholz", .02); k(-.62, .62, -.76, -.58, .72, .735, "Weisslack")
    for i in range(35):
        if i % 7 not in (2, 6): k(-.605 + i * .0349 + .02, -.605 + i * .0349 + .037, -.70, -.58, .735, .748, "Edelholz")
    with lage(-.74, 0, .97, neig=-38): platte([(0, -.50), (1.45, -.50), (1.45, .30), (1.33, .75), (1.05, 1.08), (.80, 1.33), (.48, 1.60), (.19, 1.60), (0, 1.40)], 0, .025, "Edelholz", "xy")
    rohr([(.45, .2, .96), (.18, .2, 1.68)], .010, "Messing", 5); platte([(-.70, -.45), (.70, -.45), (.68, .28), (.28, 1.05), (-.28, 1.55), (-.70, 1.38)], .90, .905, "Gold", "xy")
    for x, y in ((-.62, -.40), (.62, -.40), (-.45, 1.35)): z(x, y, 0, .62, .04, "Edelholz", .07, 10)
@m
def Palme(): kuebel(0, 0, "Bronze", "palme", 1.1, False)
@m
def Buchs(): kuebel(0, 0, "Kalkstein", "kugel", 1., False)
@m
def Kegelbaum(): kuebel(0, 0, "Lack_Schwarz", "kegel", 1.05, False)


def kuebel(x, y, s="Kalkstein", form="kugel", gross=1., stossen=True):
    with lage(x, y, 0, 0, gross):
        drehen(0, 0, 0, [(0, 0), (.20, 0), (.22, .03), (.20, .06), (.28, .40), (.32, .42), (.32, .47), (.26, .47), (.24, .42), (0, .42)], s, 16); r = random.Random(5)
        if form == "palme":
            rohr([(0, 0, .4), (.03, .02, .9), (.01, 0, 1.45)], [.05, .04, .035], "Rinde", 7)
            for i in range(11):
                a = 2 * PI * i / 11 + r.random() * .4; l = r.uniform(.7, .95); e = []
                for j, t in enumerate((0, .25, .5, .75, 1)):
                    for v in (-1, 0, 1): w = v * .075 * math.sin(PI * min(1, .12 + j * .23)); e.append((math.cos(a) * l * t - math.sin(a) * w, math.sin(a) * l * t + math.cos(a) * w, 1.45 + l * (.75 * t - 1.05 * t * t) - .03 * abs(v)))
                f = [(3 * j + c, 3 * j + c + 1, 3 * j + c + 4, 3 * j + c + 3) for j in range(4) for c in (0, 1)]; flaechen(e, f, "Blatt", 50, (0, 0, 1)); flaechen([(a_, b, c - .003) for a_, b, c in e], f, "Blatt", 50, (0, 0, -1))
        else:
            e = []; n, mm = 14, 9; w = lambda: r.uniform(.93, 1.07)
            for j in range(mm + 1):
                for i in range(n):
                    a, b = 2 * PI * i / n, PI * (j / mm - .5)
                    if form == "kugel": q = .36 * w(); e.append((q * math.cos(b) * math.cos(a), q * math.cos(b) * math.sin(a), .80 + q * math.sin(b)))
                    else: q = .33 * (1.02 - j / mm); e.append((q * math.cos(a) * w(), q * math.sin(a) * w(), .46 + 1.25 * j / mm))
            flaechen(e, [(j * n + i, j * n + (i + 1) % n, j * n + n + (i + 1) % n, j * n + n + i) for j in range(mm) for i in range(n)], "Laubwand")


@m
def Stehlampe(): drehen(0, 0, 0, [(0, 0), (.16, 0), (.16, .02), (.02, .05), (.012, .10), (.012, 1.5)], "Messing", 14); drehen(0, 0, 1.38, [(.21, 0), (.13, .28), (.128, .28), (.205, 0)], "Lampenschirm", 18)
@m
def Tischlampe(): drehen(0, 0, 0, [(0, 0), (.08, 0), (.08, .015), (.012, .03), (.012, .28)], "Messing", 12); drehen(0, 0, .24, [(.15, 0), (.07, .14), (0, .15)], "Lampenschirm", 14)
@m
def Lampe_Kugel(): rohr([(0, 0, 0), (0, 0, -.7)], .008, "Messing", 5); kugel(0, 0, -.84, .15, "Milchlicht", n=14, m=8); drehen(0, 0, -.72, [(0, .04), (.05, .03), (.06, 0)], "Messing", 12)
@m
def Lampe_Emaille(): rohr([(0, 0, 0), (0, 0, -.8)], .008, "Eisen", 5); drehen(0, 0, -1.0, [(.21, 0), (.19, .05), (.06, .13), (.04, .20), (0, .21)], "Lack_Gruen", 18); drehen(0, 0, -.995, [(0, .04), (.185, .04), (.205, 0)], "Weisslack", 18); kugel(0, 0, -.98, .045, "Gluehbirne", n=10, m=6)
@m
def Lampe_Stoff(): rohr([(0, 0, 0), (0, 0, -.7)], .006, "Eisen", 5); drehen(0, 0, -1.02, [(.26, 0), (.18, .30), (.178, .30), (.255, 0)], "Lampenschirm", 20)
@m
def Lampe_Roehre(): k(-.62, .62, -.07, .07, -.05, 0, "Lack_Weiss", .01); k(-.60, .60, -.045, -.015, -.085, -.05, "Kaltlicht"); k(-.60, .60, .015, .045, -.085, -.05, "Kaltlicht")
@m
def Kronleuchter():
    rohr([(0, 0, 0), (0, 0, -.9)], .012, "Gold", 6); drehen(0, 0, -1.35, [(0, 0), (.05, .03), (.10, .10), (.05, .18), (.03, .3), (.07, .38), (.03, .46), (0, .5)], "Gold", 14)
    for n, r, h, q in ((8, .55, -1.12, 0), (5, .30, -.92, .3)):
        for i in range(n):
            a = 2 * PI * i / n + q; c, s = math.cos(a), math.sin(a); rohr([(c * .04, s * .04, h - .05), (c * r * .5, s * r * .5, h - .16), (c * r, s * r, h - .02)], .010, "Gold", 5, True); drehen(c * r, s * r, h - .02, [(0, 0), (.04, .01), (.045, .025)], "Gold", 8); z(c * r, s * r, h, h + .08, .010, "Weisslack", n=6); kugel(c * r, s * r, h + .105, .02, "Gluehbirne", sz=1.5, n=6, m=5)
            for j in range(4): kugel(c * r * (.3 + j * .2), s * r * (.3 + j * .2), h - .20 + abs(j - 1.5) * .02, .013, "Glas", sz=1.6, n=5, m=3)
@m
def Wandlampe(): k(-.05, .05, -.03, 0, -.10, .12, "Messing", .01); rohr([(0, -.03, -.03), (0, -.12, -.05), (0, -.13, .03)], .009, "Messing", 5, True); drehen(0, -.13, .02, [(.04, 0), (.085, .15), (.082, .15), (.038, 0)], "Lampenschirm", 12)
@m
def Spielautomat():
    p = [(-.42, 0), (.40, 0), (.40, 1.82), (-.18, 1.82), (-.30, 1.72), (-.28, 1.52), (-.02, 1.42), (.06, 1.05), (-.36, .94), (-.42, .82)]
    for x in (-.35, .35): platte(p, x - .02, x + .02, "Lack_Schwarz", "yz")
    q = [(a + (.012 if a < 0 else -.012), b) for a, b in p]; st = ["Lack_Rot", "Lack_Schwarz", "Lack_Schwarz", "Neon_Pink", "Lack_Schwarz", "Lack_Schwarz", "Schirm_Blau", "Lack_Schwarz", "Lack_Schwarz", "Lack_Schwarz"]
    flaechen([(x, *w) for w in q for x in (-.33, .33)], [(2 * i, 2 * i + 1, (2 * i + 3) % 20, (2 * i + 2) % 20) for i in range(10)], st)
    for i, (x, s) in enumerate(((.05, "Neon_Gelb"), (.13, "Neon_Rot"), (.21, "Neon_Gruen"))): z(x, -.15, 1.005 , 1.03, .022, s, n=10)
    rohr([(-.14, -.15, .99), (-.14, -.16, 1.09)], .008, "Chrom", 6); kugel(-.14, -.16, 1.11, .028, "Lack_Rot", n=10, m=6)
    for i in range(5): kx(-.22 + i * .11, .017 + .001 * i, 1.14 + (i * 37 % 5) * .045, .05, .02, .03, ["Neon_Gelb", "Neon_Pink", "Neon_Gruen", "Neon_Weiss", "Neon_Orange"][i])
    k(-.12, .12, -.40, -.385, .30, .55, "Eisen", .01); k(-.04, .04, -.405, -.39, .44, .50, "Neon_Orange")
@m
def Flipper():
    for x in (-.30, .30):
        z(x, -.50, 0, .80, .02, "Chrom", n=8); z(x, .60, 0, .86, .02, "Chrom", n=8)
    with lage(0, 0, .82, kipp=4): k(-.35, .35, -.62, .70, 0, .22, "Lack_Rot", .02); k(-.31, .31, -.57, .66, .22, .225, "Schirm_Blau"); k(-.33, .33, -.60, .68, .26, .265, "Glas"); [drehen(x, y, .225, [(0, 0), (.05, 0), (.055, .02), (.03, .035), (0, .035)], s, 12) for x, y, s in ((-.12, .3, "Neon_Gelb"), (.12, .32, "Neon_Pink"), (0, .12, "Neon_Gruen"))]
    k(-.35, .35, .56, .74, 1.10, 1.78, "Lack_Schwarz", .02); k(-.31, .31, .545, .56, 1.16, 1.72, "Schirm_Rosa"); schrift("KOMET", 0, .535, 1.55, .10, "Neon_Gelb", "Monoton-Regular", .01)
@m
def Einarmiger():
    k(-.30, .30, -.28, .30, 0, .70, "Lack_Rot", .03); k(-.30, .30, -.10, .30, .70, 1.35, "Chrom", .04); drehen(0, .30, 1.35, [(0, 0), (.30, 0), (.30, .40), (0, .40)], "Gold", 24, (0, -1, 0), von=0, bis=180) if False else k(-.26, .26, -.08, .28, 1.35, 1.62, "Gold", .06); k(-.20, .20, -.105, -.09, 1.40, 1.57, "Milchlicht")
    for x in (-.145, 0, .145): k(x - .06, x + .06, -.115, -.10, .90, 1.14, "Weisslack", .008); kugel(x, -.115, 1.02, .035, "Lack_Rot" if x else "Gold", sy=.3, n=10, m=6)
    k(-.24, .24, -.24, -.10, .70, .74, "Chrom", .01); rohr([(.31, .05, .85), (.37, .02, 1.05), (.37, -.02, 1.30)], .012, "Chrom", 6); kugel(.37, -.02, 1.33, .035, "Lack_Rot", n=10, m=6)
@m
def Roulette():
    platte([(-1.35, -.6), (.9, -.6), (1.25, -.35), (1.25, .35), (.9, .6), (-1.35, .6)], .74, .80, "Tuch_Gruen", "xy"); zug([(0, 0), (.05, .02), (.06, .08), (0, .10)], [(-1.35, .6), (.9, .6), (1.25, .35), (1.25, -.35), (.9, -.6), (-1.35, -.6)], .73, "Mahagoni", True)
    drehen(.62, 0, .80, [(.44, 0), (.46, .05), (.42, .07), (.30, .03), (.10, .035), (.05, .08), (.02, .12), (0, .13)], ["Mahagoni", "Mahagoni", "Mahagoni", "Eisen", "Gold", "Gold", "Gold"], 28)
    for i in range(24): a = 2 * PI * i / 24; kx(.62 + math.cos(a) * .35, math.sin(a) * .35, .845, .05, .05, .008, "Lack_Rot" if i % 2 else "Lack_Schwarz", dreh=math.degrees(a))
    for i in range(12):
        for j in range(3): kx(-1.18 + i * .105, -.12 + j * .13, .80, .09, .11, .002, "Lack_Rot" if (i + j) % 2 else "Lack_Schwarz")
    for i, s in enumerate(("Lack_Rot", "Lack_Blau", "Lack_Schwarz", "Lack_Weiss")): z(-.9 + i * .08, .38, .80, .83 + .02 * (i % 3), .02, s, n=10)
    for x in (-.95, .65): k(x - .22, x + .22, -.22, .22, 0, .74, "Mahagoni", .04)
@m
def Kartentisch():
    drehen(0, 0, 0, [(0, 0), (.30, 0), (.30, .05), (.08, .12), (.07, .60), (.25, .72), (.62, .74), (.68, .76), (.66, .80), (.58, .785), (0, .785)], ["Mahagoni"] * 9 + ["Tuch_Gruen"], 28)
    for i in range(7): a = i * .9; kx(math.cos(a) * .35, math.sin(a) * .35, .786, .06, .09, .002, "Weisslack", dreh=i * 50)
    for i, s in enumerate(("Lack_Rot", "Lack_Blau", "Lack_Gelb")): z(.05 + i * .05, -.05, .786, .81 + i * .012, .02, s, n=10)
@m
def Billard():
    k(-1.35, 1.35, -.75, .75, .70, .84, "Mahagoni", .03); k(-1.22, 1.22, -.62, .62, .84, .845, "Tuch_Gruen")
    for x in (-1.1, 1.1):
        for y in (-.5, .5): drehen(x, y, 0, [(0, 0), (.09, 0), (.07, .1), (.12, .4), (.10, .7)], "Mahagoni", 12)
    for x, y, s in ((-.5, .1, "Weisslack"), (.4, 0, "Lack_Rot"), (.5, .05, "Lack_Gelb"), (.5, -.05, "Lack_Blau"), (.6, 0, "Lack_Schwarz"), (.6, .1, "Lack_Gruen"), (.6, -.1, "Lack_Orange")): kugel(x, y, .875, .03, s, n=8, m=6)
    rohr([(-1.2, -.45, .90), (-.55, .08, .88)], [.014, .006], "Eiche", 6)
@m
def Fass(): drehen(0, 0, 0, [(0, .03), (.26, .03), (.26, 0), (.28, 0), (.335, .28), (.345, .45), (.335, .62), (.28, .90), (.26, .90), (.26, .87), (0, .87)], "Altholz", 20); [drehen(0, 0, h, [(r, 0), (r + .012, .002), (r + .012, .05), (r, .052)], "Eisen", 20) for h, r in ((.06, .29), (.24, .327), (.62, .327), (.80, .295))]
@m
def Fass_Liegend():
    with lage(0, 0, .42, kipp=90, gross=1.): drehen(0, 0, -.45, [(0, .03), (.26, .03), (.26, 0), (.28, 0), (.335, .28), (.345, .45), (.335, .62), (.28, .90), (.26, .90), (.26, .87), (0, .87)], "Eiche", 20); [drehen(0, 0, h - .45, [(r, 0), (r + .012, .002), (r + .012, .05), (r, .052)], "Eisen", 20) for h, r in ((.06, .29), (.24, .327), (.62, .327), (.80, .295))]
    for y in (-.28, .28): platte([(-.34, 0), (.34, 0), (.34, .22), (.18, .12), (-.18, .12), (-.34, .22)], y - .04, y + .04, "Altholz")
    rohr([(0, -.42, .20), (0, -.50, .20), (0, -.50, .17)], .014, "Messing", 6)
@m
def Kiste(): k(-.38, .38, -.28, .28, .02, .50, "Kistenholz", .01); [k(-.40, .40, y - .012, y + .012, h, h + .07, "Kistenholz") for y in (-.285, .285) for h in (.02, .22, .43)]; [k(x - .035, x + .035, y - .02, y + .02, 0, .52, "Kistenholz") for x in (-.36, .36) for y in (-.29, .29)]
@m
def Kisten_Stapel():
    for x, y, h, d in ((-.42, 0, 0, 0), (.44, .03, 0, 5), (0, 0, .53, -8)):
        with lage(x, y, h, d): Kiste()
@m
def Sack(): r = random.Random(3); n = 12; drehen(0, 0, 0, [(0, 0), (.24, .01), (.30, .10), (.29, .35), (.25, .58), (.19, .66), (.22, .72), (.20, .72), (.15, .64), (0, .63)], "Stroh", n)
@m
def Palette_Voll():
    for y in (-.45, 0, .45): k(-.6, .6, y - .05, y + .05, 0, .10, "Altholz")
    k(-.6, .6, -.5, .5, .10, .13, "Altholz")
    for i in range(3):
        for j in range(2):
            for h in range(3): k(-.58 + i * .39, -.21 + i * .39, -.47 + j * .48, -.02 + j * .48, .13 + h * .36, .48 + h * .36, "Karton" if (i + j + h) % 3 else "Kistenholz", .01)
@m
def Schreibtisch():
    k(-.80, .80, -.40, .40, .73, .78, "Mahagoni", .015); k(-.72, .72, -.32, .32, .78, .784, "Leder")
    for x in (-.55, .55): k(x - .20, x + .20, -.36, .36, .06, .73, "Mahagoni", .012); [k(x - .16, x + .16, .355, .372, h, h + .17, "Mahagoni", .012) for h in (.10, .30, .50)]; [kugel(x, .385, h + .085, .015, "Messing", n=8, m=5) for h in (.10, .30, .50)]
    k(-.35, .35, -.34, -.30, .20, .73, "Mahagoni"); k(-.18, .12, .02, .24, .785, .79, "Papier"); k(.25, .45, -.10, .18, .785, .84, "Papier"); z(-.45, -.10, .784, .88, .035, "Leder", n=10)
@m
def Aktenschrank(): k(-.24, .24, -.30, .30, 0, 1.32, "Lack_Gruen", .012); [(k(-.21, .21, -.318, -.30, h, h + .28, "Lack_Gruen", .012), k(-.06, .06, -.335, -.318, h + .17, h + .19, "Chrom"), k(-.05, .05, -.322, -.316, h + .21, h + .25, "Papier")) for h in (.04, .36, .68, 1.0)]
@m
def Werkbank():
    k(-1.0, 1.0, -.35, .35, .82, .90, "Altholz", .012); beine(1.9, .6, .82, "Altholz", .045, unten=1); k(-.95, .95, -.28, .30, .22, .26, "Altholz"); k(-.95, -.35, -.33, .25, .60, .82, "Altholz", .01); kx(.6, -.22, .90, .10, .22, .14, "Eisen", .02); kx(.6, -.36, .92, .14, .05, .12, "Eisen", .015); rohr([(.6, -.44, .97), (.6, -.36, .97)], .012, "Chrom", 6); rohr([(.49, -.44, .97), (.71, -.44, .97)], .007, "Chrom", 5)
    kx(-.5, .05, .90, .40, .20, .18, "Lack_Rot", .015); rohr([(-.05, .1, .91), (.25, -.05, .91)], .010, "Chrom", 6); k(.0, .10, -.18, -.10, .90, .94, "Holz", .01)
@m
def Reifen(): [drehen(0, 0, .02 + i * .22, [(.19, 0), (.31, .0), (.34, .05), (.34, .16), (.31, .21), (.19, .21), (.19, 0)], "Gummi", 20) for i in range(4)]
@m
def Motor(): k(-.35, .35, -.24, .24, .55, .85, "Eisen", .03); k(-.32, .32, -.15, .15, .85, 1.0, "Alu", .02); [z(-.24 + i * .16, 0, 1.0, 1.05, .035, "Chrom", n=8) for i in range(4)]; drehen(-.42, 0, .70, [(0, 0), (.13, 0), (.13, .05), (0, .05)], "Chrom", 16, (1, 0, 0)); [rohr([(x, y, 0), (x * .7, y * .6, .58)], .025, "Lack_Rot", 6) for x in (-.45, .45) for y in (-.35, .35)]; [rohr([(-.24 + i * .16, -.15, .90), (-.24 + i * .16, -.27, .82), (-.24 + i * .13, -.30, .60)], .022, "Kupfer_Blank", 6, True) for i in range(4)]
@m
def Kasse(): k(-.20, .20, -.18, .18, 0, .12, "Messing", .015); platte([(-.16, .12), (.18, .12), (.18, .42), (.02, .42), (-.10, .24)], -.18, .18, "Messing", "yz"); k(-.15, .15, .03, .05, .42, .54, "Glas"); [z(-.12 + i * .08, -.13 + j * .045, .17 + j * .055, .185 + j * .06, .013, "Weisslack", n=8) for i in range(4) for j in range(2)]; rohr([(.19, 0, .25), (.25, -.02, .27), (.25, -.05, .36)], .008, "Chrom", 5); kugel(.25, -.05, .37, .018, "Lack_Schwarz", n=8, m=5)
@m
def Garderobe(): drehen(0, 0, 0, [(0, 0), (.22, 0), (.20, .03), (.03, .07), (.022, .2), (.020, 1.75), (.04, 1.80), (0, 1.84)], "Nussholz", 12); [rohr([(math.cos(a) * .02, math.sin(a) * .02, 1.62), (math.cos(a) * .17, math.sin(a) * .17, 1.66), (math.cos(a) * .20, math.sin(a) * .20, 1.76)], .011, "Nussholz", 5, True) for a in (0, PI / 2, PI, 1.5 * PI)]; platte([(-.02, .95), (.24, .98), (.23, 1.62), (.14, 1.68), (.05, 1.60)], -.05, .05, "Stoff")
@m
def Staffelei():
    for x in (-.32, .32): rohr([(x, -.10, 0), (x * .25, .08, 1.75)], .016, "Eiche", 5)
    rohr([(0, .55, 0), (0, .10, 1.6)], .016, "Eiche", 5); k(-.34, .34, -.09, -.01, .68, .71, "Eiche"); 
    with lage(0, -.02, .71, kipp=-6): k(-.36, .36, -.02, .01, 0, .90, "Weisslack"); k(-.34, .34, -.024, -.02, .02, .88, "Gemaelde")
@m
def Boxsack(): rohr([(0, 0, 0), (0, 0, -.75)], .010, "Eisen", 5); drehen(0, 0, -2.0, [(0, 0), (.15, .01), (.18, .06), (.18, 1.10), (.15, 1.18), (0, 1.25)], ["Leder"] * 5, 18); [drehen(0, 0, h, [(.182, 0), (.186, .03), (.182, .06)], "Dunkel", 18) for h in (-1.75, -1.15)]
@m
def Mikrofon(): drehen(0, 0, 0, [(0, 0), (.13, 0), (.13, .02), (.015, .04), (.010, .08), (.010, 1.42)], "Chrom", 14); kugel(0, -.02, 1.50, .05, "Chrom", sy=.8, sz=1.45, n=14, m=8); k(-.052, .052, -.062, .02, 1.49, 1.505, "Lack_Schwarz")
@m
def Wandbild(): k(-.48, .48, -.04, 0, -.36, .36, "Gold", .02); k(-.40, .40, -.046, -.04, -.28, .28, "Gemaelde")
@m
def Wandbild_Gross(): k(-1.0, 1.0, -.06, 0, -.70, .70, "Gold", .03); k(-.88, .88, -.068, -.06, -.58, .58, "Gemaelde")
@m
def Wanduhr(): fremd(Q.uhr, (0, -.05, 0), (0, -1, 0), .26, (9, 41))
@m
def Kerzen(): drehen(0, 0, 0, [(0, 0), (.13, 0), (.13, .02), (.02, .05), (.015, 1.1), (.10, 1.14), (0, 1.15)], "Messing", 12); [(z(x, y, 1.15, h, .022, "Weisslack", n=8), kugel(x, y, h + .02, .012, "Glut", sz=2, n=6, m=4)) for x, y, h in ((0, 0, 1.45), (-.06, .03, 1.35), (.06, .02, 1.38))]
@m
def Notenpult(): drehen(0, 0, 0, [(0, 0), (.16, 0), (.02, .06), (.012, .1), (.012, 1.0)], "Eisen", 8); [None for _ in ()]; k(-.25, .25, -.02, 0, 1.0, 1.30, "Eisen", .01); k(-.20, .20, -.03, -.02, 1.02, 1.28, "Papier")
@m
def Absperrung():
    for x in (-.75, .75): drehen(x, 0, 0, [(0, 0), (.16, 0), (.16, .02), (.03, .05), (.02, .1), (.02, .88), (.04, .92), (0, .97)], "Messing", 12)
    rohr([(-.75, 0, .86), (-.35, 0, .70), (0, 0, .65), (.35, 0, .70), (.75, 0, .86)], .022, "Tuch_Rot", 7, True)
@m
def Lautsprecher(): k(-.35, .35, -.30, .30, 0, 1.6, "Lack_Schwarz", .02); [drehen(0, -.30, h, [(0, 0), (r * .3, .0), (r * .9, -.05), (r, .015), (r * 1.08, .015), (r * 1.08, 0)], "Dunkel", 20, (0, -1, 0)) for h, r in ((.42, .24), (1.02, .24), (1.42, .09))]
@m
def Mischpult():
    k(-.7, .7, -.3, .3, .0, .85, "Lack_Schwarz", .02); platte([(-.40, .85), (.35, .85), (.35, 1.02), (-.40, .90)], -.75, .75, "Eisen", "yz")
    for i in range(18): kx(-.68 + i * .08, -.25 + (i * 5 % 7) * .025, .925 + (i * 5 % 7) * .004, .025, .04, .02, "Lack_Weiss"); kugel(-.68 + i * .08, .15, .99, .012, ["Neon_Gruen", "Neon_Rot", "Lack_Silber"][i % 3], n=6, m=4)
@m
def Teppich_Rund(): z(0, 0, 0, .012, 1.4, "Laeufer_Rot", n=36)
@m
def Teppich_Gross(): k(-1.5, 1.5, -1.0, 1.0, 0, .012, "Laeufer_Blau")
@m
def Zapfen(): drehen(0, 0, 0, [(0, 0), (.09, 0), (.08, .02), (.035, .05), (.035, .26), (.07, .30), (.07, .36), (0, .40)], "Messing", 14); [(rohr([(x, -.04, .30), (x, -.10, .30), (x, -.11, .25)], .012, "Messing", 6), rohr([(x, -.05, .33), (x, -.07, .46)], .010, "Lack_Schwarz", 6)) for x in (-.05, .05)]
@m
def Kaffeemaschine(): k(-.34, .34, -.22, .22, 0, .10, "Edelstahl", .02); k(-.32, .32, -.05, .20, .10, .44, "Lack_Rot", .04); k(-.34, .34, -.20, .22, .40, .50, "Edelstahl", .03); [(z(x, -.12, .32, .40, .035, "Chrom", n=12), rohr([(x, -.14, .33), (x, -.27, .32)], .012, "Lack_Schwarz", 6)) for x in (-.16, .16)]; [z(-.2 + i * .13, 0, .50, .56, .035, "Porzellan", n=10) for i in range(4)]
@m
def Waage(): k(-.16, .16, -.12, .12, 0, .06, "Messing", .02); z(0, 0, .06, .32, .012, "Messing", n=8); rohr([(-.22, 0, .30), (0, 0, .33), (.22, 0, .30)], .009, "Messing", 6); [(drehen(x, 0, .12, [(0, 0), (.06, .005), (.09, .03), (.088, .034), (0, .01)], "Messing", 14), rohr([(x - .08, 0, .15), (x, 0, .30), (x + .08, 0, .15)], .003, "Messing", 4)) for x in (-.22, .22)]
@m
def Globus(): drehen(0, 0, 0, [(0, 0), (.2, 0), (.05, .06), (.03, .5), (.08, .55)], "Nussholz", 14); kugel(0, 0, .86, .28, "Lack_Petrol", n=20, m=12); drehen(0, 0, .85, [(.29, 0), (.34, 0), (.34, .03), (.29, .03), (.29, 0)], "Nussholz", 24)
@m
def Ofen(): drehen(0, 0, .12, [(0, 0), (.24, 0), (.26, .05), (.24, .5), (.27, .55), (.22, .60), (0, .66)], "Eisen", 16); k(-.10, .10, -.262, -.235, .30, .46, "Glut", .01); rohr([(0, .05, .75), (0, .05, 2.6)], .06, "Eisen", 8); [rohr([(x, y, 0), (x * .8, y * .8, .15)], .02, "Eisen", 5) for x in (-.2, .2) for y in (-.2, .2)]
@m
def Leiter(): [rohr([(x, -.25, 0), (x, .25, 2.4)], .022, "Eiche", 6) for x in (-.22, .22)]; [rohr([(-.22, -.25 + .5 * i / 8, .3 * i), (.22, -.25 + .5 * i / 8, .3 * i)], .014, "Eiche", 5) for i in range(1, 8)]
@m
def Ladentheke():
    k(-1.0, 1.0, -.28, .28, .08, .92, "Nussholz", .015); k(-1.0, 1.0, -.24, .24, 0, .08, "Ebenholz"); k(-1.05, 1.05, -.34, .32, .92, .97, "Nussholz", .015); [(k(x - .28, x + .28, -.30, -.28, .18, .82, "Nussholz", .02), k(x - .20, x + .20, -.315, -.29, .28, .72, "Nussholz", .025)) for x in (-.66, 0, .66)]
