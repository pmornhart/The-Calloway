"""Baut Huete, Telefon, Waffen, Strassenmoebel und Hausteile, vollstaendig eigene Modelle, mit Blender (bpy).

Aufruf: python Tools/requisiten_bauen.py zielordner [bild]
Vorn ist +X, oben +Z, Masse in Metern. Die Namen der Stoffe werden im Spiel zu Materialien M_<Name>.
"""
import math, os, sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import bpy
from mathutils import Vector, Matrix
import autos_bauen as A
from autos_bauen import netz, kasten, drehteil, rohr, zusammen, ausgeben, STOFFE

STOFFE.update({"Filz": ((.022, .020, .020), 0, .95), "Band": ((.008, .008, .01), 0, .55), "Stahl": ((.09, .09, .1), 1, .3), "Schirm": ((.2, .4, .9), 0, .2), "Stein": ((.12, .11, .1), 0, .75), "Messing": ((.62, .4, .14), 1, .25),
               "Rot": ((.32, .012, .012), .1, .4), "Gruen": ((.012, .05, .03), .1, .4), "Stroh": ((.5, .36, .17), 0, .8), "Papier": ((.55, .5, .42), 0, .9), "Markise": ((.25, .02, .025), 0, .85), "Geruest": ((.02, .02, .022), .6, .6)})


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
    drehteil("Tonne", [(0, .02), (.25, .02), (.26, .0), (.285, .55), (.29, .80), (.305, .81), (.305, .83)], (0, 0, 0), (0, 0, 1), "Stahl", 32); drehteil("Deckel", [(.315, .80), (.32, .845), (.25, .885), (.06, .905), (0, .905)], (0, 0, 0), (0, 0, 1), "Stahl", 32); rohr("Griff", [(-.07, 0, .90), (-.05, 0, .955), (.05, 0, .955), (.07, 0, .90)], .011, "Stahl")
    for i in range(24): w = i * math.pi / 12; rohr("Sicke", [(.267 * math.cos(w), .267 * math.sin(w), .08), (.291 * math.cos(w), .291 * math.sin(w), .74)], .008, "Stahl")


def briefkasten():
    kasten("Kasten", (0, 0, .78), (.42, .50, .72), "Gruen", .02); kasten("Dach", (0, 0, 1.12), (.42, .50, .36), "Gruen", .16); kasten("Klappe", (.205, 0, 1.13), (.05, .36, .10), "Messing", .012); kasten("Schild", (.213, 0, .88), (.01, .26, .16), "Papier", .004)
    for x in (-.16, .16):
        for y in (-.20, .20): kasten("Fuss", (x, y, .21), (.05, .05, .42), "Gruen", .01)


def zelle():
    for x in (-.44, .44):
        for y in (-.44, .44): kasten("Pfosten", (x, y, 1.15), (.08, .08, 2.3), "Rot", .012)
    kasten("Dach", (0, 0, 2.38), (1.04, 1.04, .22), "Rot", .04); kasten("Haube", (0, 0, 2.54), (.84, .84, .14), "Rot", .06); kasten("Boden", (0, 0, .06), (1.0, 1.0, .12), "Geruest", .01); kasten("Leuchte", (0, 0, 2.24), (.5, .5, .04), "Taxischild", .01)
    for x, y in ((.46, 0), (0, .46), (0, -.46)):
        d = (.02, .80, 1.62) if x else (.80, .02, 1.62); kasten("Glas", (x, y, 1.36), d, "Scheibe", 0); kasten("Sockel", (x, y, .34), (.04, .80, .44) if x else (.80, .04, .44), "Rot", .006); kasten("Schild", (x * 1.10, y * 1.10, 2.38), (.012, .66, .12) if x else (.66, .012, .12), "Taxischild", .004)
        for i in range(1, 6): kasten("Sprosse", (x, y, .56 + i * .27), (.035, .80, .022) if x else (.80, .035, .022), "Rot", 0)
        for t in (-.14, .14): kasten("Sprosse", (x or t, y or t, 1.36), (.035, .022, 1.62) if x else (.022, .035, 1.62), "Rot", 0)
    kasten("Ruecken", (-.46, 0, 1.2), (.04, .82, 2.2), "Rot", .006); kasten("Apparat", (-.38, .05, 1.42), (.14, .24, .38), "Dunkel", .02); rohr("Hoerer", [(-.29, -.16, 1.52), (-.27, -.16, 1.42), (-.29, -.16, 1.32)], .022, "Dunkel")


def laterne():
    """Gusseiserner Mast mit Schwanenhals, die Lampe haengt 1,35 m vor dem Mast"""
    drehteil("Mast", [(0, 5.2), (.045, 5.2), (.05, 5.0), (.075, 4.98), (.075, 4.93), (.05, 4.90), (.062, 1.35), (.10, 1.32), (.10, 1.24), (.075, 1.20), (.09, .60), (.15, .52), (.16, .40), (.15, .34), (.20, .20), (.22, .0)], (0, 0, 0), (0, 0, 1), "Geruest", 20)
    rohr("Hals", [(0, 0, 5.1), (.02, 0, 5.75), (.40, 0, 6.10), (1.05, 0, 6.12), (1.35, 0, 5.98), (1.35, 0, 5.80)], .030, "Geruest"); rohr("Zier", [(.03, 0, 5.15), (.45, 0, 5.40), (.62, 0, 5.75), (.45, 0, 5.92), (.30, 0, 5.78), (.42, 0, 5.66)], .016, "Geruest")
    drehteil("Schirm", [(0, 5.86), (.06, 5.85), (.09, 5.80), (.14, 5.74), (.27, 5.66), (.29, 5.62), (.27, 5.63), (.12, 5.70)], (1.35, 0, 0), (0, 0, 1), "Geruest", 28); drehteil("Kugel", [(.11, 5.68), (.155, 5.60), (.15, 5.52), (.10, 5.44), (0, 5.41)], (1.35, 0, 0), (0, 0, 1), "Taxischild", 24)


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


# --- Hausteile. Die Hauswand liegt bei X = 0, aussen ist +X.
def fenster():
    """Umrahmung fuer eine Oeffnung von 1 x 1 m um den Ursprung, im Spiel auf die Fenstergroesse gestreckt"""
    for s in (-1, 1): kasten("Gewaende", (.05, s * .56, .0), (.10, .12, 1.0), "Stein", 0)
    kasten("Sturz", (.065, 0, .545), (.13, 1.34, .09), "Stein", 0); kasten("Gesims", (.10, 0, .602), (.20, 1.46, .032), "Stein", 0); kasten("Schlussstein", (.09, 0, .555), (.18, .16, .12), "Stein", 0); kasten("Bank", (.11, 0, -.53), (.22, 1.38, .05), "Stein", 0)
    for s in (-1, 1): kasten("Konsole", (.07, s * .52, -.585), (.14, .10, .07), "Stein", 0)
    for z in (-.485, .02, .485): kasten("Rahmen", (.018, 0, z), (.036, 1.0, .030), "Holz", 0)
    for s in (-1, 0, 1): kasten("Rahmen", (.018, s * .482, 0), (.036, .036, 1.0), "Holz", 0)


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


def wasserturm():
    for x in (-1.1, 1.1):
        for y in (-1.1, 1.1): kasten("Bein", (x, y, 1.5), (.16, .16, 3.0), "Geruest", 0)
        for y0, y1 in ((-1.1, 1.1), (1.1, -1.1)): rohr("Kreuz", [(x, y0, .2), (x, y1, 2.8)], .03, "Geruest", weich=False); rohr("Kreuz", [(y0, x, .2), (y1, x, 2.8)], .03, "Geruest", weich=False)
    drehteil("Fass", [(0, 3.0), (1.62, 3.0), (1.70, 3.1), (1.62, 5.9), (1.75, 5.92), (1.2, 6.6), (0, 7.2)], (0, 0, 0), (0, 0, 1), "Holz", 28)
    for z in (3.4, 4.1, 4.8, 5.5): drehteil("Reif", [(1.70, z), (1.72, z + .03), (1.70, z + .07)], (0, 0, 0), (0, 0, 1), "Geruest", 28)


def schornstein():
    kasten("Schaft", (0, 0, 1.1), (1.0, 1.5, 2.2), "Stein", .02); kasten("Kranz", (0, 0, 2.2), (1.2, 1.7, .2), "Stein", .03)
    for y in (-.4, .4): drehteil("Topf", [(.0, 2.75), (.12, 2.75), (.16, 2.8), (.20, 2.3)], (0, y, 0), (0, 0, 1), "Markise", 16)


TEILE = {"Hut_Fedora": lambda: hut("Fedora"), "Hut_Melone": lambda: hut("Melone"), "Hut_Zylinder": lambda: hut("Zylinder"), "Hut_Stroh": lambda: hut("Stroh"), "Telefon": telefon,
         **{"Waffe_" + n: (lambda n=n: waffe(n)) for n in ("Pistole", "Revolver", "Flinte", "Karabiner", "Trommel", "Fluester")},
         "Bank": bank, "Hydrant": hydrant, "Tonne": tonne, "Briefkasten": briefkasten, "Zelle": zelle, "Laterne": laterne, "Gully": gully, "Kisten": kisten, "Zeitung": zeitung,
         "Fenster": fenster, "Feuertreppe": feuertreppe, "Eingang": eingang, "Markise": markise, "Wasserturm": wasserturm, "Schornstein": schornstein}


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
        A.MAT.clear(); TEILE[name](); o = zusammen("SM_" + name); print("##", name, len(o.data.polygons), [round(x, 2) for x in o.dimensions], [m.name for m in o.data.materials])
        if "bild" in sys.argv: schnappschuss(o, f"{ordner}/{name}.png")
        ausgeben(o, ordner); bpy.context.scene.unit_settings.scale_length = 1
        for x in list(bpy.data.objects): bpy.data.objects.remove(x)
        for x in list(bpy.data.materials): bpy.data.materials.remove(x)
