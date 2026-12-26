"""Baut Huete, Telefon, Waffen, Strassenmoebel und Hausteile, vollstaendig eigene Modelle, mit Blender (bpy).

Aufruf: python Tools/requisiten_bauen.py zielordner [bild]
Vorn ist +X, oben +Z, Masse in Metern. Die Namen der Stoffe werden im Spiel zu Materialien M_<Name>.
"""
import math, os, random, sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import bpy
from mathutils import Vector, Matrix
import autos_bauen as A
from autos_bauen import netz, kasten, drehteil, rohr, zusammen, ausgeben, STOFFE

STOFFE.update({"Filz": ((.022, .020, .020), 0, .95), "Band": ((.008, .008, .01), 0, .55), "Stahl": ((.09, .09, .1), 1, .3), "Schirm": ((.2, .4, .9), 0, .2), "Stein": ((.12, .11, .1), 0, .75), "Messing": ((.62, .4, .14), 1, .25),
               "Rot": ((.32, .012, .012), .1, .4), "Gruen": ((.012, .05, .03), .1, .4), "Stroh": ((.5, .36, .17), 0, .8), "Papier": ((.55, .5, .42), 0, .9), "Markise": ((.25, .02, .025), 0, .85), "Geruest": ((.02, .02, .022), .6, .6),
               "Leder": ((.085, .028, .014), 0, .45), "Glas": ((.5, .55, .55), 0, .05), "Bernstein": ((.42, .13, .015), 0, .12), "Flaschengruen": ((.01, .07, .025), 0, .12), "Marmor": ((.10, .095, .09), 0, .18), "Dielen": ((.075, .036, .016), 0, .38), "Teppich": ((.13, .012, .014), 0, .95), "Samt": ((.20, .008, .012), 0, .9), "Spiegel": ((.5, .5, .5), 1, .05),
               "Tapete": ((.025, .055, .035), 0, .85), "Wandblau": ((.018, .032, .055), 0, .8), "Wandrot": ((.10, .018, .016), 0, .85), "Kachel": ((.42, .40, .34), 0, .25), "Kachelgruen": ((.02, .085, .055), 0, .22), "Decke": ((.16, .145, .12), 0, .9), "Gemaelde": ((.10, .07, .04), 0, .6), "Lampenschirm": ((1, .62, .26), 0, .7), "Gluehbirne": ((1, .74, .40), 0, .4), "Glut": ((1, .22, .03), 0, .8), "Stadtnacht": ((.012, .02, .045), 0, .9), "Fensterlicht": ((1, .66, .30), 0, .5), "Taefelholz": ((.095, .042, .018), 0, .40), "Kachelwand": ((.40, .38, .32), 0, .25), "Buchrot": ((.10, .014, .014), 0, .6), "Buchgruen": ((.014, .045, .028), 0, .6), "Buchhell": ((.26, .20, .12), 0, .7)})
STOFFE.update({"Meer": ((.01, .03, .04), 0, .08), "Haeuserzeile": ((.012, .014, .02), 0, .85)})
STOFFE.update({"Plakat": ((.35, .2, .12), 0, .4), "Laternenlicht": ((1, .8, .55), 0, .3), "Ampelrot": ((.8, .03, .02), 0, .3), "Ampelgelb": ((.8, .45, .02), 0, .3), "Ampelgruen": ((.03, .7, .25), 0, .3), "Blauschild": ((.01, .06, .35), 0, .4), "Alu": ((.3, .31, .33), .9, .35)})
STOFFE.update({"Rinde": ((.045, .034, .026), 0, .9), "Laub": ((.030, .075, .022), 0, .75), "Laubkern": ((.008, .020, .007), 0, .9)})
STOFFE.update({"Holz": ((.14, .06, .025), 0, .35), "Weisswand": ((.62, .6, .55), 0, .6), "Ziegel": ((.16, .045, .025), 0, .8), "Schiefer": ((.035, .04, .05), 0, .5), "Kupfer": ((.07, .17, .13), .2, .6), "Kronenlicht": ((1, .7, .35), 0, .5), "Fensterlicht": ((1, .66, .3), 0, .5)})


def hut(form):
    s = "Stroh" if form == "Stroh" else "Filz"; n = 32
    h, taille, krempe = {"Fedora": (.102, .80, .049), "Melone": (.112, .80, .040), "Zylinder": (.185, 1.03, .045), "Stroh": (.085, .97, .070)}[form]; a, b = .101, .083
    e, f = [], []
    ringe = []  # (Radiusfaktor, Hoehe) der Krone von unten nach oben, dann nach innen
    if form == "Melone": ringe = [(math.cos(i / 9 * math.pi / 2) ** .62, math.sin(i / 9 * math.pi / 2) * h) for i in range(9)]
    else: ringe = [(1 - (1 - taille) * (i / 6) ** 1.3, h * .93 * i / 6) for i in range(7)] + [(taille * .975, h * .985), (taille * .90, h)] + [(taille * q, h) for q in (.7, .48, .26, .08)]
    for q, z in ringe:
        t = z / h; innen = q < taille * .95 and form != "Melone"
        for i in range(n):
            w = 2 * math.pi * i / n; x, y, zz = a * q * math.cos(w), b * q * math.sin(w), z
            if form == "Fedora":
                kn = math.exp(-((abs(math.remainder(w, 2 * math.pi)) - .66) / .34) ** 2) * max(0, t - .30) / .70; y *= 1 - .44 * kn; x *= 1 - .09 * kn      # Kniffe vorn
                hinten = max(0, -x / a); x *= 1 - .10 * t * hinten                                                                                          # hinten schraeger Schwung
                if t > .8: zz -= .027 * math.exp(-(((x - .012) / .082) ** 2 + (y / .026) ** 2) ** 1.4) * min(1, (t - .8) * 6)              # Tropfenkniff, laeuft vorn spitz zu
                zz += (.013 * (x / a) - .006 * hinten) * t * t
            e.append((x, y, zz))
    k = len(ringe)
    f = [(i + j * n, (i + 1) % n + j * n, (i + 1) % n + (j + 1) * n, i + (j + 1) * n) for j in range(k - 1) for i in range(n)] + [tuple((k - 1) * n + i for i in range(n))]
    # Krempe
    e2 = []; stufen = 7
    for j in range(stufen):
        q = j / (stufen - 1)
        for i in range(n):
            w = 2 * math.pi * i / n; c, si = math.cos(w), math.sin(w); r = krempe * q
            if form == "Fedora": z = -.027 * q ** 1.5 * max(0, c) ** 1.3 + .024 * q ** 1.7 * max(0, -c) ** .9 + .009 * q * q * si * si * (1 - .5 * c)
            elif form == "Melone": z = .020 * q ** 2.5 * si * si - .006 * q * c * c
            elif form == "Zylinder": z = .022 * q ** 2.2 * si * si - .010 * q * c * c
            else: z = 0
            e2.append((( a + r) * c, (b + r * (.92 if form != "Stroh" else 1)) * si, z))
    f2 = [(i + j * n, i + (j + 1) * n, (i + 1) % n + (j + 1) * n, (i + 1) % n + j * n) for j in range(stufen - 1) for i in range(n)]
    netz("Krone", e, f, [s], mods=[("SUBSURF", dict(levels=1, render_levels=1))]); netz("Krempe", e2, f2, [s], mods=[("SOLIDIFY", dict(thickness=.0035, offset=0)), ("SUBSURF", dict(levels=1, render_levels=1))])
    rand = [e2[(stufen - 1) * n + i] for i in range(n)]; rohr("Rand", rand + rand[:1], .0028, "Band" if form != "Stroh" else s, weich=False)
    netz("Futter", [(a * .99 * math.cos(2 * math.pi * i / n), b * .99 * math.sin(2 * math.pi * i / n), .006) for i in range(n)], [tuple(range(n))], ["Band"])  # innen zu, damit nie eine Luecke hell durchscheint
    hoehe = {"Fedora": .034, "Melone": .022}.get(form, .032)
    def dicke(z): return next((q0 + (q1 - q0) * (z - z0) / max(1e-6, z1 - z0) for (q0, z0), (q1, z1) in zip(ringe, ringe[1:]) if z0 <= z <= z1), 1) + .016
    e3 = [(a * dicke(z) * math.cos(2 * math.pi * i / n), b * dicke(z) * math.sin(2 * math.pi * i / n), z) for z in (.001, .004, hoehe - .003, hoehe) for i in range(n)]
    netz("Band", e3, [(i + j * n, (i + 1) % n + j * n, (i + 1) % n + (j + 1) * n, i + (j + 1) * n) for j in range(3) for i in range(n)], ["Band"], mods=[("SOLIDIFY", dict(thickness=.002, offset=1))])
    for x, w in ((-.016, .024), (.016, .024), (0, .010)): kasten("Schleife", (x, b * 1.035, hoehe * .52), (w, .006, hoehe * .86), "Band", .002)



def maske():
    """Ballmaske als Eule. Sitzt im selben Bezug wie ein Hut: Nullpunkt an der Krempe, das Gesicht liegt darunter."""
    ay, az, loch = .031, -.042, .0165; rand = [(0, .030), (.018, .035), (.040, .050), (.074, .084), (.077, .045), (.085, .004), (.083, -.034), (.068, -.060), (.044, -.069), (.022, -.074), (.010, -.090), (0, -.100)]
    def weite(w):  # vom Auge bis zum Rand oder zur Mitte
        c, s = math.cos(w), math.sin(w); best = 9
        for (y0, z0), (y1, z1) in zip(rand, rand[1:] + rand[:1]):
            dy, dz = y1 - y0, z1 - z0; n = c * dz - s * dy
            if abs(n) < 1e-9: continue
            r = ((y0 - ay) * dz - (z0 - az) * dy) / n; q = ((y0 - ay) * s - (z0 - az) * c) / n
            if r > 0 and -1e-6 <= q <= 1 + 1e-6: best = min(best, r)
        return best
    def tiefe(y, z):  # Woelbung ueber dem Gesicht, in der Mitte der Schnabel
        return .1135 - 6.6 * y * y - .9 * max(0, z) ** 1.5 + .017 * math.exp(-(y / .0095) ** 2) * min(1, max(0, (-.036 - z) / .030)) - .010 * max(0, (-.088 - z) / .012)
    winkel = sorted({2 * math.pi * i / 128 for i in range(128)} | {math.atan2(z - az, y - ay) % (2 * math.pi) for y, z in rand}); n, m = len(winkel), 16; aussen = []
    for seite in (1, -1):
        e, f = [], []
        for j in range(m + 1):
            q = j / m
            for w in winkel:
                r = loch + (weite(w) - loch) * q; y, z = ay + r * math.cos(w), az + r * math.sin(w); feder = math.cos(30 * w + 3 * math.sin(q * 7)) * .0011 * math.sin(math.pi * min(1, q * 1.05)) ** .6 * min(1, y / .012)
                e.append((tiefe(y, z) + feder + .0045 * math.exp(-((r - loch) / .008) ** 2) + .0025 * math.exp(-((r - .034) / .004) ** 2) * min(1, y / .012), seite * y, z))
        for j in range(m):
            for i in range(n):
                a, b, c, d = i + j * n, (i + 1) % n + j * n, (i + 1) % n + (j + 1) * n, i + (j + 1) * n; f.append((a, d, c, b) if seite > 0 else (a, b, c, d))
        netz("Eule", e, f, ["Filz"], mods=[("SOLIDIFY", dict(thickness=.0022, offset=-1))])
        ring = e[:n]; rohr("Augenrand", [(x + .0012, y, z) for x, y, z in ring] + [(ring[0][0] + .0012, ring[0][1], ring[0][2])], .0016, "Messing", weich=False)
        aussen += [[(tiefe(y, z) + .0006, seite * y, z) for y, z in rand]]
        rohr("Schlaefe", [(tiefe(.082, -.012), seite * .082, -.012), (.045, seite * .090, -.008), (0, seite * .094, 0), (-.06, seite * .080, .004), (-.100, 0, .006)], .0022, "Band", weich=False)
    rohr("Saum", aussen[0] + aussen[1][::-1], .0014, "Messing", weich=False)
    schnabel = [(tiefe(0, z) + .0012, 0, z) for z in (-.040, -.055, -.070, -.085, -.097)]; rohr("Schnabel", schnabel, .0042, "Messing")


def telefon():
    kasten("Gehaeuse", (-.001, 0, 0), (.0078, .0715, .147), "Dunkel", .0035); kasten("Kante", (-.001, 0, 0), (.0060, .0722, .1477), "Chrom", .0028)
    y, z, r, x = .0336, .0713, .009, .0031; ecken = [(x, 0, 0)]; uv = []
    for cy, cz, w0 in ((y - r, z - r, 0), (-(y - r), z - r, 90), (-(y - r), -(z - r), 180), (y - r, -(z - r), 270)): ecken += [(x, cy + r * math.cos(math.radians(w0 + i * 15)), cz + r * math.sin(math.radians(w0 + i * 15))) for i in range(7)]
    m = len(ecken) - 1; o = netz("Schirm", ecken, [(0, 1 + i, 1 + (i + 1) % m) for i in range(m)], ["Schirm"], glatt=False); l = o.data.uv_layers.new(name="UVMap")
    for p in o.data.loops: v = o.data.vertices[p.vertex_index].co; l.data[p.index].uv = (.5 + v.y / (2 * y), .5 + v.z / (2 * z))   # von vorn gesehen liegt +Y rechts
    for dz in (.058, .040): drehteil("Linse", [(0, .0016), (.0062, .0016), (.0078, 0), (.0078, -.001)], (-.0052, -.021, dz), (-1, 0, 0), "Stahl", 20)


def waffe(form):
    def griff(x=0, holz=True, wink=.24): kasten("Griff", (x - .012, 0, -.045), (.042, .026, .10), "Holz" if holz else "Dunkel", .008, (0, wink, 0))
    def buegel(x): rohr("Buegel", [(x, 0, -.002), (x + .006, 0, -.030), (x + .040, 0, -.032), (x + .052, 0, -.002)], .003, "Stahl"); rohr("Abzug", [(x + .026, 0, 0), (x + .020, 0, -.022)], .0025, "Stahl")
    def lauf(x0, x1, r, z, s="Stahl"): drehteil("Lauf", [(0, 0), (r, 0), (r, x1 - x0), (r * .6, x1 - x0), (r * .6, x1 - x0 - .01), (0, x1 - x0 - .01)], (x0, 0, z), (1, 0, 0), s, 18)
    if form in ("Pistole", "Fluester"):
        griff(); buegel(.014); kasten("Schlitten", (.068, 0, .034), (.195, .024, .028), "Stahl", .005); kasten("Rahmen", (.060, 0, .012), (.165, .021, .020), "Stahl", .004); lauf(.16, .175, .008, .036)
        for i in range(6): kasten("Rille", (-.012 + i * .006, 0, .036), (.0025, .0255, .020), "Dunkel", 0)
        kasten("Kimme", (-.020, 0, .051), (.008, .014, .006), "Stahl", .001); kasten("Korn", (.150, 0, .051), (.010, .004, .006), "Stahl", .001); kasten("Hahn", (-.034, 0, .036), (.014, .008, .016), "Stahl", .003)
        if form == "Fluester": lauf(.165, .335, .017, .036, "Dunkel"); lauf(.170, .176, .0178, .036); lauf(.325, .331, .0178, .036)
    elif form == "Revolver":
        griff(-.004, True, .34); buegel(.012); kasten("Rahmen", (.035, 0, .022), (.095, .017, .062), "Stahl", .006); lauf(.08, .235, .0085, .042); kasten("Schiene", (.155, 0, .026), (.15, .010, .014), "Stahl", .004); kasten("Korn", (.222, 0, .056), (.016, .004, .012), "Stahl", .002)
        drehteil("Trommel", [(0, 0), (.0205, 0), (.0215, .004), (.0215, .038), (.019, .042), (0, .042)], (.026, 0, .028), (1, 0, 0), "Stahl", 24); rohr("Hahn", [(-.012, 0, .040), (-.026, 0, .058)], .004, "Stahl")
        for i in range(6): w = i * math.pi / 3; rohr("Kerbe", [(.040, .0212 * math.cos(w), .028 + .0212 * math.sin(w)), (.068, .0212 * math.cos(w), .028 + .0212 * math.sin(w))], .0022, "Dunkel")
    elif form in ("Flinte", "Karabiner"):
        lang = .62 if form == "Flinte" else .58
        netz("Schaft", [(x, y * b, z) for x, u, o, b in ((-.36, -.115, .005, .02), (-.20, -.075, -.003, .02), (-.06, -.035, .005, .016), (.02, -.018, .020, .018)) for y, z in ((-1, u), (1, u), (1, o), (-1, o))], [(i * 4 + j, i * 4 + (j + 1) % 4, i * 4 + 4 + (j + 1) % 4, i * 4 + 4 + j) for i in range(3) for j in range(4)] + [(0, 1, 2, 3), (12, 13, 14, 15)], ["Holz"], mods=[("BEVEL", dict(width=.008, segments=2))])
        kasten("Kolbenplatte", (-.362, 0, -.055), (.008, .038, .118), "Dunkel", .003); kasten("Kasten", (.075, 0, .018), (.15, .030, .050), "Stahl", .006); buegel(.02)
        if form == "Flinte": lauf(.13, .13 + lang, .011, .030); lauf(.13, .55, .010, .008); drehteil("Vorderschaft", [(0, 0), (.019, 0), (.021, .01), (.021, .15), (.018, .16), (0, .16)], (.30, 0, .008), (1, 0, 0), "Holz", 18)
        else: lauf(.13, .13 + lang, .0085, .030); kasten("Vorderschaft", (.27, 0, .012), (.30, .030, .030), "Holz", .010); rohr("Kammergriff", [(.09, 0, .034), (.09, -.035, .026), (.088, -.05, .012)], .005, "Stahl"); kasten("Magazin", (.085, 0, -.022), (.07, .018, .045), "Stahl", .004)
        kasten("Korn", (.12 + lang, 0, .046), (.012, .004, .012), "Stahl", .002)
    else:  # Trommel
        griff(.0, True, .30); buegel(.016); kasten("Kasten", (.09, 0, .028), (.26, .034, .050), "Stahl", .006); lauf(.21, .43, .010, .034); drehteil("Kompensator", [(0, 0), (.014, 0), (.014, .035), (0, .035)], (.42, 0, .034), (1, 0, 0), "Stahl", 18)
        for i in range(9): drehteil("Rippe", [(.0, 0), (.0155, 0), (.0155, .004), (0, .004)], (.225 + i * .010, 0, .034), (1, 0, 0), "Stahl", 18)
        drehteil("Trommel", [(0, -.026), (.062, -.026), (.066, -.020), (.066, .020), (.062, .026), (0, .026)], (.135, 0, -.045), (1, 0, 0), "Stahl", 32); drehteil("Naht", [(.050, .0268), (.053, .0275), (.056, .0268)], (.135, 0, -.045), (1, 0, 0), "Dunkel", 32); kasten("Vordergriff", (.27, 0, -.035), (.036, .028, .095), "Holz", .009, (0, .12, 0))
        netz("Kolben", [(x, y * .018, z) for x, u, o in ((-.30, -.125, -.005), (-.16, -.075, .010), (-.035, -.010, .035)) for y, z in ((-1, u), (1, u), (1, o), (-1, o))], [(i * 4 + j, i * 4 + (j + 1) % 4, i * 4 + 4 + (j + 1) % 4, i * 4 + 4 + j) for i in range(2) for j in range(4)] + [(0, 1, 2, 3), (8, 9, 10, 11)], ["Holz"], mods=[("BEVEL", dict(width=.008, segments=2))])


def bank():
    for i in range(4): kasten("Latte", (-.17 + i * .115, 0, .46), (.095, 1.7, .032), "Holz", .008)
    for i in range(3): kasten("Lehne", (-.265 - i * .035, 0, .60 + i * .125), (.028, 1.7, .095), "Holz", .008, (0, -.27, 0))
    for y in (-.72, .72):
        rohr("Bein", [(.20, y, .0), (.22, y, .25), (.20, y, .43), (-.05, y, .43), (-.22, y, .45), (-.31, y, .70), (-.36, y, .93)], .021, "Geruest"); rohr("Bein", [(-.30, y, 0), (-.22, y, .22), (-.20, y, .43)], .021, "Geruest"); rohr("Arm", [(-.28, y, .66), (0, y, .70), (.20, y, .68), (.22, y, .58), (.17, y, .52)], .017, "Geruest")


def hydrant():
    drehteil("Hydrant", [(0, .72), (.05, .715), (.055, .69), (.10, .665), (.13, .61), (.135, .57), (.155, .565), (.155, .535), (.115, .53), (.11, .14), (.12, .12), (.165, .115), (.165, .06), (.12, .055), (.12, 0)], (0, 0, 0), (0, 0, 1), "Rot", 24)
    for a, r, l in (((1, 0, 0), .075, .20), ((0, 1, 0), .052, .18), ((0, -1, 0), .052, .18)): drehteil("Stutzen", [(r * .8, .08), (r * .8, l - .05), (r, l - .045), (r, l), (r * .45, l + .005), (r * .4, l + .035), (0, l + .035)], (0, 0, .42), a, "Rot", 18)


def tonne():
    """Stadtmuelleimer: Edelstahl, rund, Einwurf rundum unter dem Deckel"""
    drehteil("Korb", [(0, .05), (.20, .05), (.215, .06), (.225, .74), (.215, .75), (.20, .74), (.19, .30), (0, .30)], (0, 0, 0), (0, 0, 1), "Alu", 32); drehteil("Fuss", [(0, 0), (.17, 0), (.17, .05), (0, .05)], (0, 0, 0), (0, 0, 1), "Dunkel", 24)
    for z in (.16, .62): drehteil("Ring", [(.222, z - .012), (.232, z - .008), (.232, z + .008), (.222, z + .012)], (0, 0, 0), (0, 0, 1), "Dunkel", 32)
    for i in range(3): w = i * math.tau / 3; kasten("Stuetze", (.20 * math.cos(w), .20 * math.sin(w), .84), (.025, .025, .22), "Dunkel", .004, (0, 0, w))
    drehteil("Deckel", [(0, .93), (.235, .93), (.245, .945), (.235, .965), (.10, .995), (0, 1.0)], (0, 0, 0), (0, 0, 1), "Alu", 32); drehteil("Beutel", [(.18, .70), (.205, .755), (.21, .74)], (0, 0, 0), (0, 0, 1), "Dunkel", 24)


def briefkasten():
    kasten("Kasten", (0, 0, .78), (.42, .50, .72), "Gruen", .02); kasten("Dach", (0, 0, 1.12), (.42, .50, .36), "Gruen", .16); kasten("Klappe", (.205, 0, 1.13), (.05, .36, .10), "Messing", .012); kasten("Schild", (.213, 0, .88), (.01, .26, .16), "Papier", .004)
    for x in (-.16, .16):
        for y in (-.20, .20): kasten("Fuss", (x, y, .21), (.05, .05, .42), "Gruen", .01)


def bogen(name, a, b, c, d, feld):
    """Plakatflaeche mit den Ecken unten links, unten rechts, oben rechts, oben links, von vorn gesehen. feld verschiebt die Auswahl im Bild (T_Plakate)."""
    o = netz(name, [a, b, c, d], [(0, 1, 2, 3)], ["Plakat"], glatt=False); u = o.data.uv_layers.new(name="UVMap"); r = .004
    for l in o.data.loops: x, y = ((r, r), (1 - r, r), (1 - r, 1 - r), (r, 1 - r))[l.vertex_index]; u.data[l.index].uv = (feld + x, y)
    return o


def vitrine():
    """Leuchtkasten mit zwei Plakaten, 1,2 x 1,8 m, steht quer zum Gehweg"""
    kasten("Rahmen", (0, 0, 1.52), (.16, 1.36, 2.02), "Dunkel", .03); kasten("Sockel", (0, 0, .26), (.13, .92, .52), "Dunkel", .01); kasten("Platte", (0, 0, .02), (.30, 1.1, .04), "Alu", .006); kasten("Band", (0, 0, 2.55), (.165, 1.365, .03), "Alu", .004)
    for s, f in ((1, 0), (-1, 3)): kasten("Kante", (s * .078, 0, 1.52), (.012, 1.26, 1.92), "Alu", .003); x = s * .0855; bogen("Plakat", (x, -s * .59, .64), (x, s * .59, .64), (x, s * .59, 2.41), (x, -s * .59, 2.41), f)


def haltestelle():
    """Bushaeuschen: Glasrueckwand, Dach, Bank und ein Leuchtkasten an der Seite. Offen nach +X."""
    for y in (-1.75, -.58, .58, 1.75): kasten("Pfosten", (-.38, y, 1.18), (.06, .06, 2.36), "Dunkel", .008)
    kasten("Dach", (.06, 0, 2.42), (1.16, 3.8, .07), "Dunkel", .02); kasten("Dachkante", (.645, 0, 2.42), (.02, 3.8, .10), "Alu", .004); kasten("Licht", (.02, 0, 2.375), (.08, 2.9, .02), "Laternenlicht", .004); kasten("Schriftband", (.658, .0, 2.42), (.006, 1.2, .075), "Blauschild", 0)
    for y in (-1.165, 0, 1.165): kasten("Scheibe", (-.38, y, 1.28), (.014, 1.08, 1.86), "Scheibe", 0)
    for z in (.33, 2.24): kasten("Schiene", (-.38, 0, z), (.05, 3.5, .04), "Alu", .004)
    kasten("Bank", (-.12, .45, .47), (.36, 1.9, .045), "Holz", .01)
    for y in (-.30, 1.2): kasten("Bankfuss", (-.14, y, .23), (.20, .05, .46), "Dunkel", .006)
    kasten("Kasten", (.06, -1.80, 1.22), (1.02, .13, 2.10), "Dunkel", .02)
    for s, f in ((1, 1), (-1, 6)): y = -1.80 + s * .068; bogen("Plakat", (.06 + s * .455, y, .52), (.06 - s * .455, y, .52), (.06 - s * .455, y, 1.885), (.06 + s * .455, y, 1.885), f)
    rohr("Mast", [(.52, 2.05, 0), (.52, 2.05, 2.9)], .03, "Alu", weich=False); drehteil("Zeichen", [(0, .012), (.22, .012), (.22, -.012), (0, -.012)], (.52, 2.05, 2.76), (0, 1, 0), "Blauschild", 32); drehteil("Zeichenring", [(.22, .013), (.235, .013), (.235, -.013), (.22, -.013)], (.52, 2.05, 2.76), (0, 1, 0), "Weisswand", 32)
    for x, b, h in ((-.075, .04, .22), (.075, .04, .22), (0, .12, .04)): kasten("H", (.52 + x, 2.05, 2.76), (b, .032, h), "Weisswand", 0)
    kasten("Fahrplan", (.52, 2.05, 1.55), (.03, .34, .48), "Weisswand", .006)


def litfass():
    """Litfasssaeule mit sechs Plakaten rundum"""
    drehteil("Saeule", [(0, 3.02), (.52, 3.02), (.58, 2.96), (.58, 2.86), (.50, 2.80), (.49, 2.78), (.49, .46), (.56, .42), (.56, .06), (.60, 0), (0, 0)], (0, 0, 0), (0, 0, 1), "Stein", 36); drehteil("Haube", [(0, 3.42), (.04, 3.40), (.10, 3.24), (.30, 3.12), (.50, 3.04), (.50, 3.02), (0, 3.02)], (0, 0, 0), (0, 0, 1), "Kupfer", 36)
    for i in range(6):
        n, w0, w1 = 6, i * math.tau / 6 + .03, (i + 1) * math.tau / 6 - .03; e, f = [], []
        for j in range(n + 1): w = w0 + (w1 - w0) * j / n; e += [(.497 * math.cos(w), .497 * math.sin(w), .98), (.497 * math.cos(w), .497 * math.sin(w), 1.72 + .02 * (i % 2))]
        o = netz("Plakat", e, [(j * 2, j * 2 + 2, j * 2 + 3, j * 2 + 1) for j in range(n)], ["Plakat"]); u = o.data.uv_layers.new(name="UVMap")
        for l in o.data.loops: v = l.vertex_index; u.data[l.index].uv = (i + .004 + .992 * (v // 2) / n, .996 if v % 2 else .004)
        o2 = netz("Plakat", [(x, y, z + .82) for x, y, z in e], [(j * 2, j * 2 + 2, j * 2 + 3, j * 2 + 1) for j in range(n)], ["Plakat"]); u = o2.data.uv_layers.new(name="UVMap")
        for l in o2.data.loops: v = l.vertex_index; u.data[l.index].uv = (i + 3 + .004 + .992 * (v // 2) / n, .996 if v % 2 else .004)


def fahrrad():
    """Zwei Stadtraeder an einem Buegel"""
    for y0, farbe, kipp in ((-.24, "Rot", .10), (.26, "Dunkel", -.08)):
        alt = set(bpy.data.objects)
        for x in (-.52, .52):
            drehteil("Reifen", [(.335, -.016), (.350, -.014), (.352, 0), (.350, .014), (.335, .016), (.322, .010), (.322, -.010)], (x, 0, .352), (0, 1, 0), "Gummi", 32); drehteil("Felge", [(.322, -.010), (.312, -.009), (.312, .009), (.322, .010)], (x, 0, .352), (0, 1, 0), "Alu", 32); drehteil("Nabe", [(0, -.05), (.018, -.05), (.018, .05), (0, .05)], (x, 0, .352), (0, 1, 0), "Alu", 12)
            for i in range(9): w = i * math.pi / 9; rohr("Speiche", [(x - .314 * math.cos(w), 0, .352 - .314 * math.sin(w)), (x + .314 * math.cos(w), 0, .352 + .314 * math.sin(w))], .0016, "Alu", weich=False)
            rohr("Blech", [(x + .372 * math.cos(w), 0, .352 + .372 * math.sin(w)) for w in (math.pi * (.10 + .8 * j / 8) for j in range(9))], .010, farbe)
        tret, sattel, kopf = (-.06, 0, .29), (-.20, 0, .82), (.36, 0, .86)
        for a, b in (((-.52, 0, .352), tret), ((-.52, 0, .352), (-.17, 0, .72)), (tret, sattel), (tret, (.385, 0, .74)), ((-.17, 0, .72), kopf)): rohr("Rahmen", [a, b], .015, farbe, weich=False)
        rohr("Gabel", [(.34, 0, .96), (.385, 0, .74), (.44, 0, .56), (.52, 0, .352)], .013, farbe); rohr("Lenker", [(.20, -.27, 1.03), (.30, -.24, 1.05), (.345, -.06, 1.03), (.345, .06, 1.03), (.30, .24, 1.05), (.20, .27, 1.03)], .011, "Alu"); kasten("Sattel", (-.22, 0, .90), (.25, .13, .055), "Leder", .02); rohr("Stuetze", [sattel, (-.215, 0, .88)], .012, "Alu", weich=False)
        drehteil("Blatt", [(0, -.006), (.085, -.006), (.085, .006), (0, .006)], (tret[0], -.045, tret[2]), (0, 1, 0), "Alu", 24); rohr("Kurbel", [(-.06, -.07, .29), (.05, -.07, .17)], .009, "Alu", weich=False); rohr("Kurbel", [(-.06, .07, .29), (-.17, .07, .41)], .009, "Alu", weich=False); kasten("Pedal", (.05, -.115, .17), (.07, .08, .02), "Dunkel", .004); kasten("Pedal", (-.17, .115, .41), (.07, .08, .02), "Dunkel", .004)
        kasten("Korb", (-.50, 0, .84), (.34, .24, .02), "Alu", .004); drehteil("Lampe", [(0, .04), (.035, .04), (.04, 0), (0, -.03)], (.42, 0, .93), (1, 0, 0), "Alu", 16)
        for o in set(bpy.data.objects) - alt: o.matrix_world = Matrix.Translation((0, y0, 0)) @ Matrix.Rotation(kipp, 4, "X") @ o.matrix_world
    rohr("Buegel", [(-.36, 0, 0), (-.36, 0, .70), (-.28, 0, .80), (.28, 0, .80), (.36, 0, .70), (.36, 0, 0)], .024, "Alu")


def automat():
    """Parkscheinautomat"""
    kasten("Saeule", (0, 0, .78), (.26, .32, 1.56), "Dunkel", .03); kasten("Front", (.131, 0, 1.22), (.012, .26, .50), "Alu", .006); kasten("Anzeige", (.139, .0, 1.36), (.008, .15, .09), "Schirm", .003); kasten("Schlitz", (.139, .075, 1.20), (.008, .05, .012), "Dunkel", 0); kasten("Ausgabe", (.135, 0, 1.02), (.012, .15, .08), "Dunkel", .006)
    for i in range(3): drehteil("Taste", [(0, .010), (.013, .010), (.014, 0)], (.137, -.06 + i * .045, 1.255), (1, 0, 0), ("Gruen", "Weisswand", "Rot")[i], 14)
    kasten("Tafel", (0, 0, 1.80), (.03, .36, .36), "Blauschild", .01); kasten("Solar", (0, 0, 2.03), (.24, .32, .02), "Glanz" if "Glanz" in STOFFE else "Dunkel", .004, (0, -.35, 0)); rohr("Mast", [(0, 0, 1.5), (0, 0, 2.02)], .022, "Dunkel", weich=False)
    for s in (1, -1):  # das P auf beiden Seiten
        x = s * .018; kasten("P", (x, s * -.055, 1.80), (.006, .042, .25), "Weisswand", 0); bogen_ = [(x, s * (-.055 + .10 * math.sin(w)), 1.862 + .062 * math.cos(w)) for w in (math.pi * j / 10 for j in range(11))]; rohr("P", bogen_, .017, "Weisswand")


def ampel():
    """Ampelmast mit Ausleger: Der Arm zeigt nach +X ueber die Fahrbahn, die Lichter blicken nach +Y (im Spiel -Y), dem Verkehr entgegen."""
    drehteil("Mast", [(0, 6.05), (.05, 6.05), (.065, 5.9), (.085, .5), (.12, .42), (.13, .0)], (0, 0, 0), (0, 0, 1), "Dunkel", 20); rohr("Ausleger", [(0, 0, 5.72), (.6, 0, 5.92), (2.0, 0, 6.02), (5.75, 0, 6.05)], .045, "Dunkel")
    def kopf(x, y, z, s):
        kasten("Gehaeuse", (x, y, z), (.32 * s, .20 * s, .98 * s), "Dunkel", .04 * s); kasten("Blende", (x, y - .10 * s, z), (.56 * s, .012, 1.22 * s), "Dunkel", .02 * s)
        for i, f in enumerate(("Ampelrot", "Ampelgelb", "Ampelgruen")):
            h = z + (.31 - i * .31) * s; drehteil("Licht", [(0, .035 * s), (.06 * s, .030 * s), (.108 * s, .005), (.108 * s, -.02)], (x, y + .10 * s, h), (0, 1, 0), f, 24)
            schute = [(x + .125 * s * math.cos(w), h + .125 * s * math.sin(w)) for w in (math.pi * (-.12 + 1.24 * j / 12) for j in range(13))]; n = len(schute)
            netz("Schute", [(a, y + .09 * s, b) for a, b in schute] + [(a, y + .28 * s, b) for a, b in schute] + [(x + (a - x) * .94, y + .28 * s, h + (b - h) * .94) for a, b in schute] + [(x + (a - x) * .94, y + .09 * s, h + (b - h) * .94) for a, b in schute], [(k * n + j, k * n + j + 1, (k + 1) * n + j + 1, (k + 1) * n + j) for k in range(3) for j in range(n - 1)], ["Dunkel"])
    kopf(5.45, 0, 5.52, 1.); kopf(3.1, 0, 5.50, 1.); kopf(0, .22, 3.05, .82); kasten("Knopf", (0, .12, 1.10), (.10, .07, .17), "Rot", .01)


def leuchte():
    """Strassenlaterne von heute: schlanker Mast, flacher Leuchtkopf 1,35 m vor dem Mast (gleiche Stelle wie bei der alten Laterne)"""
    drehteil("Mast", [(0, 5.95), (.040, 5.95), (.045, 5.8), (.075, .9), (.09, .86), (.09, .10), (.13, .08), (.13, 0)], (0, 0, 0), (0, 0, 1), "Dunkel", 20); kasten("Klappe", (.086, 0, .55), (.012, .09, .30), "Alu", .004)
    rohr("Arm", [(0, 0, 5.85), (.10, 0, 5.94), (.45, 0, 5.98), (.95, 0, 6.0)], .032, "Dunkel"); kasten("Kopf", (1.28, 0, 5.99), (.78, .27, .075), "Dunkel", .03, (0, -.05, 0)); kasten("Rippen", (1.10, 0, 6.035), (.30, .20, .03), "Alu", .008, (0, -.05, 0)); kasten("Licht", (1.34, 0, 5.948), (.52, .20, .012), "Laternenlicht", .003, (0, -.05, 0))


def laterne():
    """Gusseiserner Mast mit Schwanenhals, die Lampe haengt 1,35 m vor dem Mast"""
    drehteil("Mast", [(0, 5.2), (.045, 5.2), (.05, 5.0), (.075, 4.98), (.075, 4.93), (.05, 4.90), (.062, 1.35), (.10, 1.32), (.10, 1.24), (.075, 1.20), (.09, .60), (.15, .52), (.16, .40), (.15, .34), (.20, .20), (.22, .0)], (0, 0, 0), (0, 0, 1), "Geruest", 20)
    rohr("Hals", [(0, 0, 5.1), (.02, 0, 5.75), (.40, 0, 6.10), (1.05, 0, 6.12), (1.35, 0, 5.98), (1.35, 0, 5.80)], .030, "Geruest"); rohr("Zier", [(.03, 0, 5.15), (.45, 0, 5.40), (.62, 0, 5.75), (.45, 0, 5.92), (.30, 0, 5.78), (.42, 0, 5.66)], .016, "Geruest")
    drehteil("Schirm", [(0, 5.86), (.06, 5.85), (.09, 5.80), (.14, 5.74), (.27, 5.66), (.29, 5.62), (.27, 5.63), (.12, 5.70)], (1.35, 0, 0), (0, 0, 1), "Geruest", 28); drehteil("Kugel", [(.11, 5.68), (.155, 5.60), (.15, 5.52), (.10, 5.44), (0, 5.41)], (1.35, 0, 0), (0, 0, 1), "Laternenlicht", 24)


def gully(): drehteil("Rost", [(0, .012), (.10, .012), (.11, .006), (.20, .006), (.21, .012), (.31, .012), (.33, .008), (.36, .010), (.37, 0)], (0, 0, 0), (0, 0, 1), "Geruest", 36)


def kisten():
    for x, y, z, w, g in ((0, 0, 0, .1, .62), (.10, .72, 0, -.12, .56), (.04, .20, .62, .35, .46)):
        kasten("Kiste", (x, y, z + g / 2), (g, g, g), "Holz", .006, (0, 0, w))
        for s in (-1, 1):
            for t in (-.44, 0, .44): kasten("Leiste", Vector((x, y, z + g / 2)) + Matrix.Rotation(w, 3, "Z") @ Vector((s * g * .5, 0, t * g)), (.03, g * 1.02, .07), "Holz", .004, (0, 0, w)); kasten("Leiste", Vector((x, y, z + g / 2)) + Matrix.Rotation(w, 3, "Z") @ Vector((0, s * g * .5, t * g)), (g * 1.02, .03, .07), "Holz", .004, (0, 0, w))


def zeitung():
    kasten("Tisch", (0, 0, .48), (.75, 2.1, .96), "Gruen", .02); kasten("Rueckwand", (-.42, 0, 1.25), (.08, 2.2, 2.4), "Gruen", .02); kasten("Dach", (.15, 0, 2.52), (1.5, 2.5, .10), "Gruen", .03, (0, .09, 0)); kasten("Lampe", (.55, 0, 2.38), (.08, 1.6, .05), "Taxischild", .01)
    for y in (-1.06, 1.06): kasten("Wange", (-.05, y, 1.25), (.75, .06, 2.4), "Gruen", .015)
    for i in range(6):
        kasten("Stapel", (.12, -.85 + i * .34, .99 + (i % 3) * .02), (.42, .28, .05 + (i % 3) * .04), "Papier", .004)
        for j in range(3): kasten("Heft", (-.36 + .02 * j, -.86 + i * .345, 1.30 + j * .36), (.012, .25, .32), ("Papier", "Rot", "Gruen", "Weisswand")[(i * 3 + j * 2) % 4], .002, (0, -.12, 0))
    # Rueckseite zur Strasse: Sockel, Leisten und Plakate, sonst steht dort eine leere gruene Wand
    kasten("Sockel", (-.47, 0, .16), (.05, 2.24, .32), "Dunkel", .01); kasten("Leiste", (-.475, 0, 2.30), (.05, 2.24, .07), "Messing", .008)
    for i, (f, g) in enumerate((("Papier", "Rot"), ("Weisswand", "Dunkel"), ("Papier", "Gruen"))):
        y = -.70 + i * .70; kasten("Rahmen", (-.468, y, 1.34), (.03, .60, 1.52), "Messing", .006); kasten("Plakat", (-.482, y, 1.34), (.02, .53, 1.45), f, 0); kasten("Kopf", (-.494, y, 1.88), (.008, .46, .24), g, 0); kasten("Bild", (-.494, y, 1.34), (.008, .40, .62), g, 0)
        for j in range(3): kasten("Zeile", (-.494, y, .92 - j * .09), (.008, .42 - .08 * j, .035), "Dunkel", 0)


# --- Hausteile. Die Hauswand liegt bei X = 0, aussen ist +X.
def fenster():
    """Umrahmung fuer eine Oeffnung von 1 x 1 m um den Ursprung, im Spiel auf die Fenstergroesse gestreckt"""
    for s in (-1, 1): kasten("Gewaende", (.05, s * .56, .0), (.10, .12, 1.0), "Stein", 0)
    kasten("Sturz", (.065, 0, .545), (.13, 1.34, .09), "Stein", 0); kasten("Gesims", (.10, 0, .602), (.20, 1.46, .032), "Stein", 0); kasten("Schlussstein", (.09, 0, .555), (.18, .16, .12), "Stein", 0); kasten("Bank", (.11, 0, -.53), (.22, 1.38, .05), "Stein", 0)
    for s in (-1, 1): kasten("Konsole", (.07, s * .52, -.585), (.14, .10, .07), "Stein", 0)
    for z in (-.485, .02, .485): kasten("Rahmen", (.018, 0, z), (.036, 1.0, .030), "Holz", 0)
    for s in (-1, 0, 1): kasten("Rahmen", (.018, s * .482, 0), (.036, .036, 1.0), "Holz", 0)


def lisene():
    """Mauerstreifen fuer die Hausecke, 1 x 1 m, im Spiel auf Breite und Hoehe gestreckt. Verdeckt Fenster, die sonst um die Ecke abgeschnitten waeren."""
    kasten("Grund", (.03, 0, .5), (.06, 1.0, 1.0), "Stein", 0)
    for y in (-.36, 0, .36): kasten("Streifen", (.06, y, .5), (.12, .22, 1.0), "Stein", 0)


def brunnen():
    """Brunnen im Park: profilierter Rand um das Becken (Radius 7,5 m wie kTeichRadius), zwei Schalen auf einem Fuss, Wasserstrahlen"""
    drehteil("Rand", [(8.10, .22), (8.30, .22), (8.30, .34), (8.18, .40), (8.18, .58), (8.34, .64), (8.36, .74), (7.62, .74), (7.50, .70), (7.50, .45)], (0, 0, 0), (0, 0, 1), "Stein", 72)
    drehteil("Fuss", [(1.5, .5), (1.5, .84), (1.25, .92), (.80, 1.02), (.52, 1.25), (.42, 1.62), (.50, 1.95), (.78, 2.12), (1.75, 2.42), (2.18, 2.70), (2.30, 2.72), (2.32, 2.84), (2.14, 2.84), (1.95, 2.70), (.40, 2.62)], (0, 0, 0), (0, 0, 1), "Stein", 48)
    drehteil("Aufsatz", [(.46, 2.6), (.40, 2.8), (.26, 3.0), (.20, 3.4), (.28, 3.62), (.78, 3.78), (1.02, 3.96), (1.08, 3.98), (1.08, 4.06), (.96, 4.06), (.86, 3.98), (.20, 3.94)], (0, 0, 0), (0, 0, 1), "Stein", 40)
    drehteil("Knauf", [(.20, 3.9), (.16, 4.10), (.10, 4.22), (.17, 4.36), (.18, 4.48), (.11, 4.60), (.04, 4.72), (0, 4.74)], (0, 0, 0), (0, 0, 1), "Messing", 24)
    for r, z in ((2.08, 2.78), (.94, 4.02)): drehteil("Wasser", [(r, z), (0, z)], (0, 0, 0), (0, 0, 1), "Meer", 40)
    def strahl(w, r0, z0, r1, z1, hoch, d):
        q = [(i / 8, r0 + (r1 - r0) * i / 8) for i in range(9)]; rohr("Strahl", [(math.cos(w) * r, math.sin(w) * r, z0 + (z1 - z0) * t + 4 * hoch * t * (1 - t)) for t, r in q], d, "Glas", weich=False)
    for i in range(18): strahl(math.tau * i / 18, 2.28, 2.82, 3.35, .70, .22, .020)
    for i in range(10): strahl(math.tau * (i + .5) / 10, 1.06, 4.05, 1.62, 2.80, .10, .014)
    for i in range(12):
        w = math.tau * (i + .5) / 12; drehteil("Duese", [(.09, .5), (.07, .74), (.035, .82), (0, .83)], (math.cos(w) * 6.4, math.sin(w) * 6.4, 0), (0, 0, 1), "Messing", 12); strahl(w, 6.38, .82, 2.9, .70, 1.5, .022)


def denkmal():
    """Denkmal in kleinen Parks: Stufen, Sockel mit Tafel, Saeule, oben eine Weltkugel aus Messing"""
    for i, b in enumerate((4.6, 3.9, 3.2)): kasten("Stufe", (0, 0, .30 + i * .20), (b, b, .20), "Stein", .02)
    kasten("Plinthe", (0, 0, .90), (2.3, 2.3, .26), "Stein", .03); kasten("Sockel", (0, 0, 1.85), (1.8, 1.8, 1.7), "Stein", .03); kasten("Kranz", (0, 0, 2.78), (2.2, 2.2, .14), "Stein", .03); kasten("Kranz2", (0, 0, 2.90), (1.95, 1.95, .12), "Stein", .03)
    for i in range(4): w = i * math.pi / 2; kasten("Tafel", (.91 * math.cos(w), .91 * math.sin(w), 1.9), (.05, 1.15, .85), "Messing", .012, (0, 0, w))
    drehteil("Basis", [(.78, 2.95), (.78, 3.06), (.70, 3.12), (.74, 3.20), (.60, 3.28)], (0, 0, 0), (0, 0, 1), "Stein", 40)
    n, e = 64, []
    for z, r in ((3.25, .58), (5.0, .56), (6.8, .52), (8.3, .47)): e += [((r - (.028 if i % 4 in (1, 2) else 0)) * math.cos(math.tau * i / n), (r - (.028 if i % 4 in (1, 2) else 0)) * math.sin(math.tau * i / n), z) for i in range(n)]
    netz("Saeule", e, [(j * n + i, j * n + (i + 1) % n, (j + 1) * n + (i + 1) % n, (j + 1) * n + i) for j in range(3) for i in range(n)], ["Stein"], glatt=False)
    drehteil("Kapitell", [(.47, 8.25), (.52, 8.34), (.50, 8.42), (.62, 8.62), (.80, 8.80)], (0, 0, 0), (0, 0, 1), "Stein", 40); kasten("Abakus", (0, 0, 8.88), (1.7, 1.7, .16), "Stein", .03)
    drehteil("Fuss", [(.42, 8.96), (.40, 9.04), (.16, 9.14), (.10, 9.34), (0, 9.34)], (0, 0, 0), (0, 0, 1), "Messing", 24); drehteil("Kugel", [(.52 * math.sin(math.pi * i / 14), 9.82 - .52 * math.cos(math.pi * i / 14)) for i in range(15)], (0, 0, 0), (0, 0, 1), "Messing", 28)
    for k in range(3): M = Matrix.Rotation(.5 + k * 1.05, 3, "X"); rohr("Reif", [tuple(M @ Vector((.62 * math.cos(math.tau * i / 28), .62 * math.sin(math.tau * i / 28), 0)) + Vector((0, 0, 9.82))) for i in range(29)], .022, "Messing", weich=False)


def grab(art):
    """Grabstein, die Schrift zeigt nach +X. Rund und Kreuz sind alter Sandstein, die Stele ist polierter Marmor mit Messingtafel und frischen Blumen"""
    platte = lambda e, d, stoff, x=0.0: netz("Stein", [(x + s * d / 2, y, z) for s in (1, -1) for y, z in e], [tuple(range(len(e))), tuple(range(2 * len(e) - 1, len(e) - 1, -1))] + [(i, len(e) + i, len(e) + (i + 1) % len(e), (i + 1) % len(e)) for i in range(len(e))], [stoff], glatt=False, mods=[("BEVEL", dict(width=.012, segments=2, limit_method="ANGLE", angle_limit=.6))])
    if art == "Rund":
        kasten("Sockel", (0, 0, .09), (.34, .86, .20), "Stein", .02); schulter = [(-.33, .16), (.33, .16), (.33, .72), (.27, .75)] + [(.27 * math.cos(math.pi * i / 14), .75 + .25 * math.sin(math.pi * i / 14)) for i in range(1, 14)] + [(-.27, .75), (-.33, .72)]
        platte(schulter, .15, "Stein"); platte([(y * .74, .20 + (z - .16) * .86) for y, z in schulter], .012, "Dunkel", .079)
        for i, b in enumerate((.30, .36, .22, .30)): kasten("Zeile", (.087, 0, .74 - i * .105), (.006, b, .030), "Stein", 0)
    elif art == "Kreuz":
        kasten("Stufe", (0, 0, .06), (.52, .80, .16), "Stein", .02); kasten("Sockel", (0, 0, .27), (.34, .56, .30), "Stein", .025); kasten("Tafel", (.175, 0, .28), (.012, .38, .17), "Dunkel", .004)
        platte([(-.085, .40), (.085, .40), (.070, .98), (.30, .965), (.30, 1.145), (.070, 1.13), (.085, 1.42), (-.085, 1.42), (-.070, 1.13), (-.30, 1.145), (-.30, .965), (-.070, .98)], .13, "Stein")
        drehteil("Ring", [(.20, -.035), (.245, -.035), (.245, .035), (.20, .035), (.20, -.035)], (0, 0, 1.055), (1, 0, 0), "Stein", 32)
    else:
        kasten("Sockel", (0, 0, .08), (.40, .92, .18), "Marmor", .015); platte([(-.36, .16), (.36, .16), (.36, 1.08), (.10, 1.20), (-.36, 1.12)], .16, "Marmor"); kasten("Tafel", (.084, 0, .74), (.012, .46, .28), "Messing", .004)
        for i, b in enumerate((.34, .24)): kasten("Zeile", (.092, 0, .80 - i * .10), (.004, b, .030), "Dunkel", 0)
        kasten("Einfassung", (.86, 0, .05), (1.20, .92, .12), "Marmor", .02); kasten("Erde", (.86, 0, .105), (1.04, .76, .03), "Laubkern", .01); w = random.Random(5)
        for i in range(26):
            x, y = .52 + .62 * w.random(), -.30 + .60 * w.random(); rohr("Stiel", [(x, y, .10), (x + .02, y + .01, .17)], .004, "Gruen"); drehteil("Bluete", [(0, .165), (.028, .175), (.036, .200), (.022, .220), (0, .214)], (x + .02, y + .01, 0), (0, 0, 1), "Rot" if i % 3 else "Papier", 9)


def spitze(x, y, z, r=.026):
    netz("Spitze", [(x + r, y, z + .05), (x, y + r, z + .05), (x - r, y, z + .05), (x, y - r, z + .05), (x, y, z + .18), (x, y, z - .02)], [(i, (i + 1) % 4, 4) for i in range(4)] + [((i + 1) % 4, i, 5) for i in range(4)], ["Geruest"], glatt=False)


def zaun():
    """Zwei Meter Eisenzaun entlang X, steht auf einer niedrigen Mauer"""
    for z in (.10, .86): kasten("Holm", (0, 0, z), (2.0, .034, .034), "Geruest", 0)
    kasten("Pfosten", (-1, 0, .62), (.07, .07, 1.24), "Geruest", .008); drehteil("Knauf", [(.05, 1.24), (.055, 1.27), (.03, 1.30), (.05, 1.35), (.03, 1.40), (0, 1.41)], (-1, 0, 0), (0, 0, 1), "Geruest", 10)
    for i in range(1, 14): x = -1 + i / 7; kasten("Stab", (x, 0, .51), (.020, .020, 1.02), "Geruest", 0); spitze(x, 0, 1.0)


def friedhofstor():
    """Zwei Pfeiler mit Kugel und ein Bogen aus Eisen, darunter offene Fluegel. Blickt nach +X, Durchgang 3,9 m"""
    for s in (-1, 1):
        y = s * 2.35; kasten("Fuss", (0, y, .22), (.86, .86, .44), "Stein", .03); kasten("Pfeiler", (0, y, 1.75), (.66, .66, 2.7), "Stein", .025); kasten("Kranz", (0, y, 3.14), (.86, .86, .14), "Stein", .03); kasten("Platte", (0, y, 3.26), (.70, .70, .12), "Stein", .03)
        drehteil("Kugel", [(.24 * math.sin(math.pi * i / 12), 3.58 - .26 * math.cos(math.pi * i / 12)) for i in range(13)], (0, y, 0), (0, 0, 1), "Stein", 24)
        for z in (.28, 1.15, 2.05): kasten("Holm", (-.95, s * 1.96, z), (1.80, .04, .05), "Geruest", 0)  # der offene Fluegel steht nach hinten
        for i in range(12): x = -.12 - i * .155; h = 2.05 + .42 * (1 - i / 11) ** 1.6; kasten("Stab", (x, s * 1.96, (h + .12) / 2), (.024, .024, h - .12), "Geruest", 0); spitze(x, s * 1.96, h, .03)
    for r, z0 in ((0, 3.35), (.62, 3.35)): rohr("Bogen", [(0, -2.05 + 4.1 * i / 20, z0 + r + .55 * math.sin(math.pi * i / 20)) for i in range(21)], .030, "Geruest")
    for i in range(1, 20): y = -2.05 + 4.1 * i / 20; z = 3.35 + .55 * math.sin(math.pi * i / 20); kasten("Steg", (0, y, z + .31), (.018, .018, .62), "Geruest", 0)


def feuertreppe():
    """Eine Etage, 3,5 m hoch: Absatz mit Gelaender und schraege Leiter"""
    kasten("Absatz", (.62, 0, 0), (1.16, 3.6, .05), "Geruest", 0)
    for y in (-1.75, -.9, 0, .9, 1.75): rohr("Traeger", [(.02, y, -.55), (1.1, y, -.04)], .018, "Geruest", weich=False)
    for z in (.5, 1.0): rohr("Lauf", [(.04, -1.78, z), (1.18, -1.78, z), (1.18, 1.78, z), (.04, 1.78, z)], .016, "Geruest", weich=False)
    for i in range(19): rohr("Stab", [(1.18, -1.78 + i * .1978, .02), (1.18, -1.78 + i * .1978, 1.0)], .008, "Geruest", weich=False)
    for x in (.35, .85): rohr("Wange", [(x, -1.45, .0), (x, 1.30, 3.5)], .024, "Geruest", weich=False)
    for i in range(1, 13): kasten("Stufe", (.60, -1.45 + 2.75 * i / 13, 3.5 * i / 13), (.50, .16, .02), "Geruest", 0)


def eingang():
    for i in range(3): kasten("Stufe", (.65 - i * .22, 0, .08 + i * .16), (1.3 - i * .44, 2.6 - i * .3, .16), "Stein", .012)
    kasten("Tuer", (.05, 0, 1.70), (.08, 1.30, 2.40), "Holz", .01)
    for s in (-1, 1):
        kasten("Pilaster", (.14, s * .86, 1.78), (.26, .30, 2.6), "Stein", .02); kasten("Kapitell", (.17, s * .86, 3.02), (.32, .38, .12), "Stein", .015); kasten("Sockel", (.17, s * .86, .62), (.32, .36, .28), "Stein", .015)
        for z, h in ((1.05, .7), (2.0, .95)): kasten("Fuellung", (.095, s * .31, z), (.02, .44, h), "Dunkel" if z > 1.5 else "Holz", .008)
        rohr("Gelaender", [(1.25, s * 1.15, .05), (1.25, s * 1.15, .95), (.25, s * 1.15, 1.42)], .022, "Geruest", weich=False); drehteil("Laterne", [(0, .16), (.05, .14), (.07, .05), (.055, -.10), (0, -.12)], (.42, s * .86, 2.45), (0, 0, 1), "Taxischild", 14); rohr("Arm", [(.27, s * .86, 2.62), (.42, s * .86, 2.62)], .014, "Messing", weich=False)
    kasten("Gebaelk", (.20, 0, 3.17), (.40, 2.24, .20), "Stein", .02); kasten("Oberlicht", (.07, 0, 2.90), (.05, 1.24, .10), "Taxischild", .004); kasten("Griff", (.11, .10, 1.60), (.05, .03, .30), "Messing", .01)
    netz("Giebel", [(x, y, z) for x in (.0, .40) for y, z in ((-1.18, 3.27), (1.18, 3.27), (0, 3.78))], [(0, 1, 2), (3, 5, 4), (0, 3, 4, 1), (1, 4, 5, 2), (2, 5, 3, 0)], ["Stein"], glatt=False)


def markise():
    n = 12
    for i in range(n):
        y0, y1 = -.5 + i / n, -.5 + (i + 1) / n; netz("Bahn", [(0, y0, 0), (0, y1, 0), (1.25, y1, -.62), (1.25, y0, -.62), (1.25, y1, -.82), (1.25, y0, -.82)], [(0, 1, 2, 3), (3, 2, 4, 5)], ["Markise" if i % 2 else "Weisswand"], glatt=False, mods=[("SOLIDIFY", dict(thickness=.015))])


# --- Innenraeume fuer die Story-Szenen
def tisch():
    """Runder Tisch, 84 cm breit, 74 cm hoch. Masse muessen zu tisch:: in CallowaySzene.h passen"""
    drehteil("Platte", [(0, .74), (.402, .74), (.415, .737), (.42, .728), (.418, .715), (.405, .705), (.385, .702), (0, .702)], (0, 0, 0), (0, 0, 1), "Holz", 56); drehteil("Einlage", [(0, .7412), (.335, .7412), (.337, .7405)], (0, 0, 0), (0, 0, 1), "Leder", 56); drehteil("Reif", [(.338, .7405), (.340, .7416), (.346, .7416), (.348, .7405)], (0, 0, 0), (0, 0, 1), "Messing", 56)
    drehteil("Saeule", [(.10, .702), (.075, .66), (.045, .63), (.05, .56), (.072, .48), (.066, .40), (.042, .33), (.05, .24), (.075, .19), (.06, .14), (0, .14)], (0, 0, 0), (0, 0, 1), "Holz", 28)
    for i in range(3): w = i * 2 * math.pi / 3 + math.pi / 2; c, s = math.cos(w), math.sin(w); rohr("Fuss", [(.03 * c, .03 * s, .20), (.14 * c, .14 * s, .17), (.23 * c, .23 * s, .07), (.30 * c, .30 * s, .025)], .024, "Holz"); drehteil("Knauf", [(0, .055), (.028, .045), (.032, .025), (.02, 0), (0, 0)], (.30 * c, .30 * s, 0), (0, 0, 1), "Messing", 14)


def stuhl():
    """Sitz 46 cm hoch, die Lehne steht bei -X, man schaut nach +X"""
    kasten("Polster", (0, 0, .445), (.42, .43, .05), "Leder", .022); kasten("Zarge", (0, 0, .405), (.40, .41, .05), "Holz", .008)
    for y in (-.18, .18):
        rohr("Vorderbein", [(.18, y, .41), (.185, y, .25), (.175, y, 0)], .016, "Holz"); rohr("Hinterbein", [(-.25, y, 0), (-.20, y, .22), (-.19, y, .45), (-.215, y, .70), (-.265, y, .97)], .017, "Holz")
    kasten("Lehne", (-.238, 0, .76), (.045, .33, .28), "Leder", .018, (0, -.16, 0)); kasten("Rahmen", (-.262, 0, .945), (.03, .40, .07), "Holz", .012, (0, -.18, 0)); kasten("Rahmen", (-.212, 0, .585), (.025, .36, .035), "Holz", .008, (0, -.12, 0))
    for y in (-.17, .17):
        for i in range(5): drehteil("Nagel", [(0, .004), (.004, .003), (.006, 0)], (.212, y * (i - 2) / 2, .425), (1, 0, 0), "Messing", 8)


def glaeser():
    """Karaffe und zwei Glaeser, stehen auf der Tischplatte (Ursprung = Tischmitte auf der Platte)"""
    drehteil("Karaffe", [(0, .003), (.048, .003), (.052, .02), (.050, .085), (.030, .115), (.016, .135), (.015, .175), (.021, .185), (.019, .186), (.013, .176)], (-.13, -.25, .001), (0, 0, 1), "Glas", 24); drehteil("Cognac", [(0, .006), (.045, .006), (.047, .02), (.046, .07), (0, .07)], (-.13, -.25, .001), (0, 0, 1), "Bernstein", 24); drehteil("Stopfen", [(.012, .175), (.014, .19), (.024, .205), (.02, .228), (0, .235)], (-.13, -.25, .001), (0, 0, 1), "Glas", 14)
    for x, y in ((-.25, .12), (.0, .27)): drehteil("Glas", [(0, .008), (.030, .008), (.034, .082), (.0365, .082), (.0335, .001), (0, .001)], (x, y, .001), (0, 0, 1), "Glas", 24); drehteil("Schluck", [(0, .010), (.030, .010), (.031, .030), (0, .030)], (x, y, .001), (0, 0, 1), "Bernstein", 24)


RAUM = (7.6, 6.6, 3.3)  # Laenge (Blickachse der beiden), Breite, Hoehe


def raum(art):
    """Zimmer von innen: Boden bei Z = 0, Mitte im Ursprung. Die beiden sitzen auf der X-Achse, die Kamera steht meist bei +Y, deshalb ist die Wand bei -Y die schoenste."""
    l, b, h = RAUM; a, c = l / 2, b / 2; wand, sockel, decke = {"Bar": ("Wandblau", "Taefelholz", "Decke"), "Salon": ("Tapete", "Taefelholz", "Decke"), "Theater": ("Wandrot", "Taefelholz", "Decke"), "Halle": ("Kachelwand", "Kachelgruen", "Decke"), "Turm": ("Wandblau", "Marmor", "Decke")}[art]
    kasten("Boden", (0, 0, -.05), (l + .4, b + .4, .1), {"Halle": "Kachel", "Turm": "Marmor"}.get(art, "Dielen"), 0); kasten("Decke", (0, 0, h + .05), (l + .4, b + .4, .1), decke, 0)
    fenster = art in ("Turm", "Halle")  # Fensterfront statt Rueckwand
    for s in (-1, 1): kasten("Wand", (s * (a + .06), 0, h / 2), (.12, b + .24, h), wand, 0)
    kasten("Wand", (0, c + .06, h / 2), (l, .12, h), wand, 0)
    if not fenster: kasten("Wand", (0, -c - .06, h / 2), (l, .12, h), wand, 0)
    def taefel(x0, y0, x1, y1, n):
        """Taefelung mit Feldern, Fussleiste und Abschluss zwischen zwei Ecken"""
        d = Vector((x1 - x0, y1 - y0, 0)); lang = d.length; w = math.atan2(d.y, d.x); innen = Vector((-d.y, d.x, 0)) / lang; m = Vector((x0 + x1, y0 + y1, 0)) / 2
        for z, dick, hoch in ((.55, .03, 1.1), (.08, .055, .16), (1.12, .06, .05)): kasten("Taefel", m + innen * dick / 2 + Vector((0, 0, z)), (lang, dick, hoch), sockel, .004 if hoch < .5 else 0, (0, 0, w))
        for i in range(n): kasten("Feld", Vector((x0, y0, .62)) + d * ((i + .5) / n) + innen * .035, (lang / n - .16, .02, .74), sockel, .012, (0, 0, w))
    taefel(a, c, -a, c, 9); taefel(-a, c, -a, -c, 8); taefel(a, -c, a, c, 8)
    if not fenster: taefel(-a, -c, a, -c, 9)
    for s in (-1, 1): kasten("Stuck", (s * (a - .05), 0, h - .07), (.10, b, .14), decke, .03); kasten("Stuck", (0, s * (c - .05), h - .07), (l, .10, .14), decke, .03)
    def bild(x, y, w, wx, hz):  # gerahmtes Bild an der Wand
        q = Matrix.Rotation(w, 3, "Z"); kasten("Rahmen", (x, y, 1.85), (wx + .12, .05, hz + .12), "Messing", .012, (0, 0, w)); kasten("Leinwand", Vector((x, y, 1.85)) + q @ Vector((0, .03, 0)), (wx, .01, hz), "Gemaelde", 0, (0, 0, w))
    def wandlampe(x, y, w):
        q = Matrix.Rotation(w, 3, "Z"); p = Vector((x, y, 1.95)); rohr("Arm", [p, p + q @ Vector((0, .10, -.02)), p + q @ Vector((0, .14, .06))], .010, "Messing"); drehteil("Teller", [(0, .01), (.05, .008), (.055, 0)], p, q @ Vector((0, 1, 0)), "Messing", 18); drehteil("Schirm", [(.045, .16), (.085, .04), (.083, .04), (.043, .16)], p + q @ Vector((0, .14, .03)), (0, 0, 1), "Lampenschirm", 20)
    def tuer(x, y, w):
        q = Matrix.Rotation(w, 3, "Z"); o = Vector((x, y, 0)); kasten("Tuer", o + q @ Vector((0, .04, 1.05)), (.92, .06, 2.1), "Taefelholz", .01, (0, 0, w))
        for z, g in ((.55, .72), (1.52, .88)):
            for t in (-.21, .21): kasten("Fuellung", o + q @ Vector((t, .075, z)), (.32, .02, g), "Taefelholz", .012, (0, 0, w))
        for t in (-.53, .53): kasten("Zarge", o + q @ Vector((t, .05, 1.08)), (.12, .11, 2.16), "Taefelholz", .012, (0, 0, w))
        kasten("Sturz", o + q @ Vector((0, .05, 2.20)), (1.26, .13, .14), "Taefelholz", .016, (0, 0, w)); drehteil("Knauf", [(0, .05), (.026, .042), (.03, .028), (.012, .012), (.02, 0)], o + q @ Vector((.38, .07, 1.02)), q @ Vector((0, 1, 0)), "Messing", 16)
    # Lampe ueber der Tischmitte
    rohr("Kabel", [(0, 0, h), (0, 0, 2.18)], .006, "Dunkel", weich=False); drehteil("Haengelampe", [(.03, 2.20), (.05, 2.16), (.06, 2.12), (.24, 1.98), (.25, 1.965), (.236, 1.968), (.055, 2.105), (.03, 2.12)], (0, 0, 0), (0, 0, 1), "Messing" if art != "Halle" else "Gruen", 36); drehteil("Birne", [(0, 2.10), (.03, 2.08), (.042, 2.04), (.03, 2.005), (0, 1.995)], (0, 0, 0), (0, 0, 1), "Gluehbirne", 18)
    if art not in ("Halle", "Turm"): kasten("Teppich", (0, 0, .008), (3.4, 2.5, .014), "Teppich", .004)
    tuer(a, 1.75, math.pi / 2); wandlampe(a - .02, .75, math.pi / 2); wandlampe(-a + .02, -1.6, -math.pi / 2); wandlampe(-a + .02, 1.6, -math.pi / 2); bild(-a + .03, 0, -math.pi / 2, 1.2, .8); bild(-1.6, c - .03, math.pi, .8, 1.0); bild(1.7, c - .03, math.pi, .8, 1.0); wandlampe(0, c - .02, math.pi)
    y = -c
    if art == "Bar":
        # Tresen mit Messinglauf, dahinter Regal mit Spiegel und Flaschen
        kasten("Tresen", (0, y + 1.15, .54), (4.6, .55, 1.08), "Taefelholz", .012); kasten("Platte", (0, y + 1.17, 1.10), (4.8, .68, .05), "Marmor", .014); rohr("Lauf", [(-2.2, y + 1.52, .22), (2.2, y + 1.52, .22)], .022, "Messing", weich=False)
        for i in range(7): kasten("Feld", (-1.95 + i * .65, y + 1.435, .56), (.50, .02, .72), "Taefelholz", .012)
        for i in range(5): x = -1.8 + i * .9; drehteil("Hocker", [(0, .80), (.15, .80), (.17, .77), (.165, .73), (.03, .71), (.025, .10), (.16, .04), (.17, 0), (0, 0)], (x, y + 1.85, 0), (0, 0, 1), "Messing", 20); drehteil("Sitz", [(0, .845), (.14, .84), (.175, .81), (.17, .785), (0, .785)], (x, y + 1.85, 0), (0, 0, 1), "Leder", 20)
        kasten("Spiegel", (0, y + .035, 1.95), (4.4, .02, 1.3), "Spiegel", 0); flaschenregal(0, y + .16, 4.6, (1.32, 1.76, 2.20), 30)
        for x in (-2.35, 2.35): kasten("Pfeiler", (x, y + .16, 1.5), (.16, .32, 2.9), "Taefelholz", .012)
    elif art == "Salon":
        # Kamin mit Glut, links und rechts Buecherwaende
        kasten("Kaminbrust", (0, y + .20, 1.6), (1.9, .40, 3.2), "Taefelholz", .012); kasten("Kamin", (0, y + .43, .62), (1.7, .16, 1.24), "Marmor", .012); kasten("Oeffnung", (0, y + .52, .46), (.96, .02, .80), "Dunkel", 0); kasten("Sims", (0, y + .47, 1.28), (2.0, .34, .07), "Marmor", .016)
        for i in range(5): rohr("Scheit", [(-.30 + i * .13, y + .60, .10 + .03 * (i % 2)), (-.16 + i * .13, y + .56, .20 + .05 * (i % 3))], .035, "Glut")
        kasten("Rost", (0, y + .60, .05), (.80, .16, .05), "Geruest", .01); bild(0, y + .42, 0, 1.0, .9); drehteil("Uhr", [(0, .05), (.09, .045), (.11, .02), (.11, 0)], (0, y + .52, 1.46), (0, 1, 0), "Messing", 24)
        for x in (-2.35, 2.35): buecherwand(x, y + .17, 2.5, 2.7)
    elif art == "Theater":
        # Garderobe: Schminkspiegel mit Lampen, schwerer Vorhang
        for x in (-1.5, 1.5):
            kasten("Schminktisch", (x, y + .30, .74), (1.7, .55, .05), "Taefelholz", .012); kasten("Spiegel", (x, y + .06, 1.52), (1.2, .02, 1.0), "Spiegel", 0)
            for s in (-1, 1): kasten("Bein", (x + s * .75, y + .30, .36), (.07, .45, .72), "Taefelholz", .01)
            for i in range(6): drehteil("Birne", [(0, .06), (.026, .045), (.03, .02), (.015, 0)], (x - .68, y + .08, 1.08 + i * .18), (0, 1, 0), "Gluehbirne", 12); drehteil("Birne", [(0, .06), (.026, .045), (.03, .02), (.015, 0)], (x + .68, y + .08, 1.08 + i * .18), (0, 1, 0), "Gluehbirne", 12)
            for i in range(7): drehteil("Tiegel", [(0, .07), (.025, .07), (.03, .0), (0, 0)], (x - .5 + i * .16, y + .22 + .05 * (i % 2), .765), (0, 0, 1), ("Messing", "Rot", "Papier")[i % 3], 12)
        vorhang(-3.75, -2.55, y + .12, 3.1); vorhang(2.55, 3.75, y + .12, 3.1); vorhang(-.55, .55, y + .12, 3.1)
    else:
        # Fensterfront: Turm bodentief mit Stadtlichtern, Halle mit Sprossen und Bogenlicht
        skyline(y, 6.5 if art == "Turm" else 1.5); n = 6
        for i in range(n + 1): kasten("Pfosten", (-a + l * i / n, y, h / 2), (.07 if art == "Turm" else .10, .12, h), "Messing" if art == "Turm" else "Geruest", .006)
        for z in ((.04, h - .05) if art == "Turm" else (.45, 1.25, 2.05, 2.75)): kasten("Riegel", (0, y, z), (l, .10, .07), "Messing" if art == "Turm" else "Geruest", .006)
        kasten("Scheibe", (0, y - .02, h / 2), (l, .012, h), "Glas", 0)
        if art == "Halle":
            kasten("Bruestung", (0, y + .05, .22), (l, .2, .44), "Kachelgruen", .01)
            for x in (-2.2, 2.2):
                for i in range(5): kasten("Bank", (x, y + .42 + i * .085, .46), (1.9, .07, .03), "Taefelholz", .008)
                for s in (-.8, .8): kasten("Wange", (x + s, y + .58, .23), (.05, .42, .46), "Geruest", .01)
        else:
            kasten("Schreibtisch", (-2.55, y + 1.0, .74), (1.5, .75, .06), "Marmor", .014)
            for s in (-.62, .62): kasten("Wange", (-2.55 + s, y + 1.0, .36), (.09, .68, .72), "Taefelholz", .01)
            for x, g in ((2.7, 1.0), (3.2, .7)): drehteil("Vase", [(0, 0), (.10, 0), (.17, .22 * g), (.13, .5 * g), (.06, .66 * g), (.09, .74 * g), (.08, .74 * g)], (x, y + .7, 0), (0, 0, 1), "Messing", 24)


def skyline(y, hoch):
    """Port Halden bei Nacht vor dem Fenster: Haeuser in drei Reihen, einzelne Fenster brennen"""
    import random; z1 = random.Random(31); e, f = [], []
    kasten("Nacht", (0, y - 26, 2), (90, .1, 50), "Stadtnacht", 0); kasten("Dunst", (0, y - 14, -hoch - 5), (90, 24, .1), "Stadtnacht", 0)
    for weit, breite, oben in ((5, 2.2, 1.2), (10, 3.2, 4.2), (18, 4.6, 8.5)):
        x = -weit * 1.5 - 5
        while x < weit * 1.5 + 5:
            b1, h1 = breite * z1.uniform(.7, 1.3), oben * z1.uniform(.35, 1.2) - hoch * .35; v = y - weit; kasten("Haus", (x, v - 1, h1 / 2 - 12), (b1, 2, h1 + 24), "Haeuserzeile", 0); q = b1 * z1.uniform(.55, .75); g = b1 * z1.uniform(.25, .6); kasten("Stufe", (x, v - 1.2, h1 + g / 2), (q, 1.5, g), "Haeuserzeile", 0); spitz = z1.random()
            if spitz < .45: kasten("Turm", (x, v - 1.2, h1 + g * 1.5), (q * .5, 1.0, g), "Haeuserzeile", 0); rohr("Mast", [(x, v - 1.2, h1 + g * 2), (x, v - 1.2, h1 + g * 2 + b1 * .5)], .02 + weit * .002, "Haeuserzeile", weich=False)
            s = .24 + weit * .010
            for i in range(int(b1 / s) - 1):
                for j in range(int(9 / (s * 1.35))):
                    if z1.random() < .30:
                        a, c = x - b1 / 2 + s * (i + .75), h1 - s * 1.35 * (j + .8); k = len(e); w, g = s * .26, s * .40; e += [(a - w, v + .02, c - g), (a + w, v + .02, c - g), (a + w, v + .02, c + g), (a - w, v + .02, c + g)]; f.append((k + 3, k + 2, k + 1, k))
            x += b1 + z1.uniform(.05, .5)
    netz("Fensterlicht", e, f, ["Fensterlicht"])


def flaschenregal(x, y, breit, hoehen, n):
    import random; z1 = random.Random(5)
    for z in hoehen: kasten("Brett", (x, y, z - .02), (breit, .26, .03), "Holz", .006)
    for z in hoehen:
        for i in range(n):
            r = z1.uniform(.026, .038); g = z1.uniform(.20, .31); s = z1.choice(("Bernstein", "Flaschengruen", "Glas", "Bernstein", "Rot")); p = (x - breit / 2 + .12 + (breit - .24) * i / (n - 1), y + z1.uniform(-.05, .06), z - .003)
            drehteil("Flasche", [(0, 0), (r, 0), (r, g * .58), (r * .4, g * .74), (r * .36, g), (0, g)], p, (0, 0, 1), s, 12)
            if i % 2: drehteil("Etikett", [(r * 1.02, g * .16), (r * 1.02, g * .44)], p, (0, 0, 1), "Papier", 12)


def buecherwand(x, y, breit, hoch):
    import random; z1 = random.Random(int(x * 10) + 90); kasten("Rueck", (x, y - .15, hoch / 2), (breit, .03, hoch), "Holz", 0)
    for s in (-1, 1): kasten("Seite", (x + s * breit / 2, y, hoch / 2), (.05, .34, hoch), "Holz", .008)
    for i in range(7):
        z = .10 + i * (hoch - .14) / 6; kasten("Brett", (x, y, z), (breit, .33, .035), "Holz", .006)
        if i == 6: break
        p = x - breit / 2 + .05
        while p < x + breit / 2 - .08:
            d, g = z1.uniform(.022, .055), z1.uniform(.22, .33); kasten("Buch", (p + d / 2, y - .02 + z1.uniform(-.02, .02), z + .018 + g / 2), (d * .94, .21, g), z1.choice(("Leder", "Buchrot", "Buchgruen", "Leder", "Taefelholz", "Dunkel", "Buchhell")), 0); p += d + (.10 if z1.random() < .04 else 0)


def vorhang(x0, x1, y, hoch):
    n, m = 60, 2; e = []
    for j in range(m):
        for i in range(n + 1): t = i / n; e.append((x0 + (x1 - x0) * t, y + (.05 + .02 * math.sin(t * 9)) * math.sin(t * (x1 - x0) * 34 + .6 * j), hoch * j + .02))
    netz("Vorhang", e, [(i, i + 1, i + n + 2, i + n + 1) for i in range(n)], ["Samt"], mods=[("SOLIDIFY", dict(thickness=.006, offset=0))])


def wasserturm():
    for x in (-1.1, 1.1):
        for y in (-1.1, 1.1): kasten("Bein", (x, y, 1.5), (.16, .16, 3.0), "Geruest", 0)
        for y0, y1 in ((-1.1, 1.1), (1.1, -1.1)): rohr("Kreuz", [(x, y0, .2), (x, y1, 2.8)], .03, "Geruest", weich=False); rohr("Kreuz", [(y0, x, .2), (y1, x, 2.8)], .03, "Geruest", weich=False)
    drehteil("Fass", [(0, 3.0), (1.62, 3.0), (1.70, 3.1), (1.62, 5.9), (1.75, 5.92), (1.2, 6.6), (0, 7.2)], (0, 0, 0), (0, 0, 1), "Holz", 28)
    for z in (3.4, 4.1, 4.8, 5.5): drehteil("Reif", [(1.70, z), (1.72, z + .03), (1.70, z + .07)], (0, 0, 0), (0, 0, 1), "Geruest", 28)


def schornstein():
    kasten("Schaft", (0, 0, 1.1), (1.0, 1.5, 2.2), "Stein", .02); kasten("Kranz", (0, 0, 2.2), (1.2, 1.7, .2), "Stein", .03)
    for y in (-.4, .4): drehteil("Topf", [(.0, 2.75), (.12, 2.75), (.16, 2.8), (.20, 2.3)], (0, y, 0), (0, 0, 1), "Markise", 16)


# --- Daecher und Kronen fuer die Skyline: Einheitsmodelle, 1 x 1 x 1 Meter, das Spiel streckt sie auf die Grundflaeche (CallowayStadtbild.cpp)
def gaube(x, y, z, w, b=.10, h=.20, licht=False):
    """Kleines Dachfenster, w zeigt nach aussen"""
    c, s = math.cos(w), math.sin(w); q = lambda a, o, hz: (x + a * c - o * s, y + a * s + o * c, z + hz); tief = .16
    netz("Gaube", [q(0, -b / 2, 0), q(0, b / 2, 0), q(0, b / 2, h * .7), q(0, 0, h), q(0, -b / 2, h * .7), q(-tief, -b / 2, 0), q(-tief, b / 2, 0), q(-tief, b / 2, h * .7), q(-tief, 0, h), q(-tief, -b / 2, h * .7)],
         [(0, 1, 2, 3, 4), (1, 6, 7, 2), (2, 7, 8, 3), (3, 8, 9, 4), (4, 9, 5, 0)], ["Stein"], glatt=False)
    m = .006; netz("Scheibe", [q(m, -b * .3, h * .12), q(m, b * .3, h * .12), q(m, b * .3, h * .62), q(m, -b * .3, h * .62)], [(0, 1, 2, 3)], ["Fensterlicht" if licht else "Dunkel"], glatt=False)


def dach_sattel():
    u, d = .5, .035
    netz("Dach", [(-u, -u, 0), (u, -u, 0), (u, 0, 1), (-u, 0, 1), (u, u, 0), (-u, u, 0)], [(0, 1, 2, 3), (3, 2, 4, 5)], ["Ziegel"], glatt=False)
    g = u - .03; netz("Giebel", [(g, -g, 0), (g, g, 0), (g, 0, .97), (-g, -g, 0), (-g, g, 0), (-g, 0, .97)], [(0, 1, 2), (4, 3, 5)], ["Stein"], glatt=False); kasten("First", (0, 0, 1), (1.0, .03, .03), "Kupfer", 0)
    for x, l in ((-.28, False), (0, True), (.28, False)):
        for s in (-1, 1): gaube(x, s * .36, .16, s * math.pi / 2, .11, .30, l and s < 0)
    for s in (-1, 1): netz("Giebelfenster", [(s * (g + .004), -.06, .34), (s * (g + .004), .06, .34), (s * (g + .004), .06, .58), (s * (g + .004), -.06, .58)], [(0, 1, 2, 3) if s > 0 else (3, 2, 1, 0)], ["Fensterlicht" if s > 0 else "Dunkel"], glatt=False)


def dach_walm():
    u, k = .5, .2
    netz("Dach", [(-u, -u, 0), (u, -u, 0), (u, u, 0), (-u, u, 0), (-k, 0, 1), (k, 0, 1)], [(0, 1, 5, 4), (1, 2, 5), (2, 3, 4, 5), (3, 0, 4)], ["Ziegel"], glatt=False); kasten("First", (0, 0, 1), (k * 2, .03, .035), "Kupfer", 0)
    for s in (-1, 1): gaube(0, s * .37, .14, s * math.pi / 2, .13, .30, s > 0)


def dach_mansarde():
    u, a, b, z = .5, .39, .16, .70
    p = [(sx * q, sy * q, h) for q, h in ((u, 0), (a, z), (b, 1)) for sx, sy in ((-1, -1), (1, -1), (1, 1), (-1, 1))]
    netz("Dach", p, [(i, (i + 1) % 4, 4 + (i + 1) % 4, 4 + i) for i in range(4)] + [(4 + i, 4 + (i + 1) % 4, 8 + (i + 1) % 4, 8 + i) for i in range(4)] + [(8, 9, 10, 11)], ["Schiefer"], glatt=False)
    for s in (-1, 1): kasten("Kante", (0, s * a, z), (a * 2 + .02, .025, .05), "Kupfer", 0); kasten("Kante", (s * a, 0, z), (.025, a * 2 + .02, .05), "Kupfer", 0)
    for i, x in enumerate((-.29, -.097, .097, .29)):
        for s in (-1, 1): gaube(x, s * .465, .16, s * math.pi / 2, .10, .44, (i + (s > 0)) % 3 == 0); gaube(s * .465, x, .16, 0 if s > 0 else math.pi, .10, .44, (i + (s > 0)) % 3 == 1)


def dach_krone():
    """Art deco: hohe schlanke Stufen, dazwischen Lisenen und schmale Lichtschlitze, oben die Nadel"""
    z = 0
    for k, (q, h) in enumerate(((1.0, .05), (.80, .24), (.60, .21), (.42, .15), (.25, .09))):
        kasten("Stufe", (0, 0, z + h / 2), (q, q, h), "Stein", 0); n = (0, 5, 5, 3, 1)[k]
        for i in range(n):
            o = ((i + .5) / n - .5) * q * .80; breit = q / n * .26
            for s in (-1, 1):
                stoff_l = "Kronenlicht" if i % 2 == 0 else "Dunkel"; hoch = h * (.80 if i == n // 2 else .62)
                kasten("Licht", (o, s * (q / 2 + .001), z + h * .06 + hoch / 2), (breit, .006, hoch), stoff_l, 0); kasten("Licht", (s * (q / 2 + .001), o, z + h * .06 + hoch / 2), (.006, breit, hoch), stoff_l, 0)
            if i:
                for s in (-1, 1):
                    m = o - q * .40 / n; kasten("Lisene", (m, s * (q / 2 + .006), z + h * .52), (q * .025, .014, h * 1.04), "Stein", 0); kasten("Lisene", (s * (q / 2 + .006), m, z + h * .52), (.014, q * .025, h * 1.04), "Stein", 0)
        for sx in (-1, 1):
            for sy in (-1, 1): kasten("Pfeiler", (sx * q * .455, sy * q * .455, z + h * .58), (q * .09, q * .09, h * 1.16), "Stein", 0)
        if k: kasten("Rand", (0, 0, z + h), (q * .82, q * .82, .012), "Messing", 0)
        z += h
    drehteil("Nadel", [(0, z), (.07, z), (.05, z + .04), (.018, z + .10), (.004, 1.0), (0, 1.0)], (0, 0, 0), (0, 0, 1), "Messing", 8)


def dach_spitze():
    kasten("Sockel", (0, 0, .04), (1.0, 1.0, .08), "Stein", 0); kasten("Trommel", (0, 0, .13), (.86, .86, .12), "Stein", 0)
    for s in (-1, 1):
        for o in (-.27, 0, .27): kasten("Licht", (o, s * .432, .13), (.12, .008, .075), "Kronenlicht" if o == 0 else "Dunkel", 0); kasten("Licht", (s * .432, o, .13), (.008, .12, .075), "Kronenlicht" if o == 0 else "Dunkel", 0)
    e = [(math.cos(w) * r, math.sin(w) * r, z) for r, z in ((.52, .19), (.40, .24), (.20, .56), (.05, .86)) for w in [math.pi / 8 + i * math.pi / 4 for i in range(8)]]
    netz("Helm", e, [(k * 8 + i, k * 8 + (i + 1) % 8, k * 8 + 8 + (i + 1) % 8, k * 8 + 8 + i) for k in range(3) for i in range(8)] + [tuple(range(24, 32))], ["Kupfer"], glatt=False)
    drehteil("Knauf", [(0, .85), (.035, .87), (.045, .895), (.03, .92), (.006, .93), (.004, 1.0), (0, 1.0)], (0, 0, 0), (0, 0, 1), "Messing", 10)


def dach_kuppel():
    drehteil("Trommel", [(.50, 0), (.50, .05), (.455, .06), (.455, .28), (.49, .29), (.49, .33), (0, .33)], (0, 0, 0), (0, 0, 1), "Stein", 24, )
    for i in range(12):
        w = i * math.pi / 6; kasten("Licht", (math.cos(w) * .455, math.sin(w) * .455, .17), (.012, .11, .16), "Kronenlicht" if i % 3 == 0 else "Dunkel", 0, (0, 0, w))
    drehteil("Kuppel", [(math.cos(a) * .47, .33 + math.sin(a) * .42) for a in [i / 9 * math.pi / 2 * .94 for i in range(10)]] + [(0, .755)], (0, 0, 0), (0, 0, 1), "Kupfer", 24)
    for i in range(8): w = i * math.pi / 4; rohr("Rippe", [(math.cos(w) * math.cos(a) * .475, math.sin(w) * math.cos(a) * .475, .33 + math.sin(a) * .425) for a in [k / 6 * math.pi / 2 * .94 for k in range(7)]], .009, "Kupfer", weich=False)
    drehteil("Laterne", [(.09, .74), (.09, .76), (.065, .765), (.065, .85), (.09, .86), (.05, .90), (.008, .93), (.004, 1.0), (0, 1.0)], (0, 0, 0), (0, 0, 1), "Stein", 12)


def ballen():
    """Mitte und Radius der Laubballen des Strassenbaums"""
    b = [(Vector((0, 0, 4.3)), 1.5)]
    for i in range(7):
        w = i * math.tau / 7 + .3; b.append((Vector((math.cos(w) * 1.62, math.sin(w) * 1.62, 3.2 + (.0, .5, .2, .65, .1, .45, .3)[i])), (1.18, 1.0, 1.12, 1.05, 1.2, .98, 1.08)[i]))
    return b + [(Vector((.6, -.4, 5.15)), .95), (Vector((-.6, .45, 5.05)), .88)]


def baum():
    """Strassenbaum, gut 6 m hoch: Stamm mit Aesten, dunkle Ballen und davor Karten mit einem Blattbueschel (Tools/laub_malen.py)."""
    z = random.Random(1931); alle = ballen()
    rohr("Stamm", [(0, 0, 0), (.03, .02, .9), (-.02, .05, 1.8), (.04, 0, 2.8), (0, 0, 4.0)], .13, "Rinde"); drehteil("Fuss", [(.25, 0), (.18, .12), (.14, .35), (.125, .6), (0, .6)], (0, 0, 0), (0, 0, 1), "Rinde", 10)
    for i, (q, _) in enumerate(alle[1:8]): rohr("Ast", [(0, 0, 1.7 + .12 * i), (q.x * .45, q.y * .45, 2.35 + .1 * i), (q.x * .85, q.y * .85, q.z)], .045, "Rinde")
    for m, g in alle:
        e = [m + Vector((math.sin(a) * math.cos(b), math.sin(a) * math.sin(b), math.cos(a))) * g * (.58 + .12 * z.random()) for j in range(6) for i in range(8) for a, b in [(.05 + 3.04 * j / 5, math.tau * (i + .5 * (j % 2)) / 8)]]
        netz("Kern", e, [(j * 8 + i, j * 8 + 8 + i, j * 8 + 8 + (i + 1) % 8, j * 8 + (i + 1) % 8) for j in range(5) for i in range(8)], ["Laubkern"])
    e, f = [], []
    for m, g in alle:
        n = int(66 * g * g)
        for i in range(n):
            # Gleichmaessig verteilt, damit keine kahle Stelle bleibt
            h = 1 - 2 * (i + .5) / n; w = i * 2.39996 + z.uniform(-.3, .3); d = Vector((math.sqrt(1 - h * h) * math.cos(w), math.sqrt(1 - h * h) * math.sin(w), h)); v = m + d * g * (z.uniform(.74, 1.02) + .16 * max(0, z.gauss(0, .6)))
            if any((v - q).length < r * .62 for q, r in alle): continue
            quer = (d.cross(Vector((z.gauss(0, 1), z.gauss(0, 1), z.gauss(0, 1)))).normalized() + d * z.uniform(-.75, .75)).normalized(); lang = (d.cross(quer).normalized() + d * z.uniform(-.3, .3)).normalized(); t = z.uniform(.27, .46); k = len(e)
            e += [v - quer * t - lang * t, v + quer * t - lang * t, v + quer * t + lang * t, v - quer * t + lang * t]; f.append((k, k + 1, k + 2, k + 3))
    o = netz("Laub", e, f, ["Laub"]); u = o.data.uv_layers.new(name="UVMap")
    for l in o.data.loops: u.data[l.index].uv = ((0, 0), (1, 0), (1, 1), (0, 1))[l.vertex_index % 4]


def laubnormalen(o):
    """Blaetter leuchten wie die Rundung ihres Ballens, nicht jedes fuer sich. Sonst wirkt die Krone wie Konfetti."""
    me, alle, mitte = o.data, ballen(), Vector((0, 0, 3.3)); laub = {i for i, m in enumerate(me.materials) if m.name == "Laub"}
    def rund(v): m, g = min(alle, key=lambda b: (v - b[0]).length / b[1]); return ((v - m).normalized() * .75 + (v - mitte).normalized() * .45).normalized()
    for p in me.polygons:
        if p.material_index in laub and p.normal.dot(rund(p.center)) < 0: p.flip()
    me.update(); neu = [n.vector.copy() for n in me.corner_normals]
    for p in me.polygons:
        if p.material_index in laub:
            for i in p.loop_indices: neu[i] = rund(me.vertices[me.loops[i].vertex_index].co)
    me.normals_split_custom_set([tuple(n) for n in neu])


TEILE = {"Baum": baum, "Dach_Sattel": dach_sattel, "Dach_Walm": dach_walm, "Dach_Mansarde": dach_mansarde, "Dach_Krone": dach_krone, "Dach_Spitze": dach_spitze, "Dach_Kuppel": dach_kuppel,
         "Hut_Fedora": lambda: hut("Fedora"), "Hut_Melone": lambda: hut("Melone"), "Hut_Zylinder": lambda: hut("Zylinder"), "Hut_Stroh": lambda: hut("Stroh"), "Telefon": telefon,
         **{"Waffe_" + n: (lambda n=n: waffe(n)) for n in ("Pistole", "Revolver", "Flinte", "Karabiner", "Trommel", "Fluester")},
         "Bank": bank, "Hydrant": hydrant, "Tonne": tonne, "Briefkasten": briefkasten, "Vitrine": vitrine, "Haltestelle": haltestelle, "Litfass": litfass, "Fahrrad": fahrrad, "Automat": automat, "Ampel": ampel, "Leuchte": leuchte, "Laterne": laterne, "Gully": gully, "Kisten": kisten, "Zeitung": zeitung,
         "Grab_Rund": lambda: grab("Rund"), "Grab_Kreuz": lambda: grab("Kreuz"), "Grab_Stele": lambda: grab("Stele"), "Zaun": zaun, "Friedhofstor": friedhofstor,
         "Fenster": fenster, "Lisene": lisene, "Brunnen": brunnen, "Denkmal": denkmal, "Feuertreppe": feuertreppe, "Eingang": eingang, "Markise": markise, "Wasserturm": wasserturm, "Schornstein": schornstein,
         "Maske_Eule": maske, "Tisch": tisch, "Stuhl": stuhl, "Glaeser": glaeser, **{"Raum_" + n: (lambda n=n: raum(n)) for n in ("Bar", "Salon", "Theater", "Halle", "Turm")}}


import werke_bauen  # noqa: E402  Wahrzeichen: Hochofen, Kuehlturm, Werft, Bahnhofshalle ...
TEILE.update(werke_bauen.TEILE)


def schnappschuss(o, pfad):
    s = bpy.context.scene; s.unit_settings.scale_length = 1; ecken = [Vector(c) for c in o.bound_box]; m = sum(ecken, Vector()) / 8; g = max(o.dimensions) or 1
    if not s.world:
        w = bpy.data.worlds.new("w"); s.world = w; w.use_nodes = True; w.node_tree.nodes["Background"].inputs[0].default_value = (.32, .36, .44, 1); s.render.engine = "CYCLES"; s.cycles.samples = 10; s.cycles.use_denoising = True; s.render.resolution_x = s.render.resolution_y = 300; s.view_settings.view_transform = "AgX"
    neu = []
    for p, e in (((1.5, -1.8, 1.6), 60), ((-1, 1.6, 1.4), 30)): l = bpy.data.lights.new("l", "AREA"); l.energy = e * g * g; l.size = g; q = bpy.data.objects.new("l", l); q.location = m + Vector(p) * g; q.rotation_euler = (m - q.location).to_track_quat("-Z", "Y").to_euler(); s.collection.objects.link(q); neu.append(q)
    c = bpy.data.objects.new("c", bpy.data.cameras.new("c")); c.data.clip_start = .001; s.collection.objects.link(c); s.camera = c; c.location = m + Vector((1.5, -1.15, .75)).normalized() * g * 2.6; c.rotation_euler = (m - c.location).to_track_quat("-Z", "Y").to_euler(); c.data.lens = 72; neu.append(c)
    s.render.filepath = pfad; bpy.ops.render.render(write_still=True)
    for q in neu: bpy.data.objects.remove(q)


if __name__ == "__main__":
    bpy.ops.wm.read_factory_settings(use_empty=True); ordner = os.path.abspath(sys.argv[1]); nur = [a for a in sys.argv[2:] if a in TEILE]
    for name in nur or TEILE:
        A.MAT.clear(); TEILE[name](); o = zusammen("SM_" + name, blech=False); laubnormalen(o) if name == "Baum" else None; print("##", name, len(o.data.polygons), [round(x, 2) for x in o.dimensions], [m.name for m in o.data.materials])
        if "bild" in sys.argv: schnappschuss(o, f"{ordner}/{name}.png")
        ausgeben(o, ordner); bpy.context.scene.unit_settings.scale_length = 1
        for x in list(bpy.data.objects): bpy.data.objects.remove(x)
        for x in list(bpy.data.materials): bpy.data.materials.remove(x)
