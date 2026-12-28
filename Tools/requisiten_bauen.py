"""Baut Huete, Telefon, Waffen, Strassenmoebel und Hausteile, vollstaendig eigene Modelle, mit Blender (bpy).

Aufruf: python Tools/requisiten_bauen.py zielordner [bild]
Vorn ist +X, oben +Z, Masse in Metern. Die Namen der Stoffe werden im Spiel zu Materialien M_<Name>.
"""
import math, os, random, sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import bpy
import bmesh
from mathutils import Vector, Matrix
import autos_bauen as A
from autos_bauen import netz, kasten, drehteil, rohr, zusammen, ausgeben, STOFFE

STOFFE.update({"Filz": ((.022, .020, .020), 0, .95), "Band": ((.008, .008, .01), 0, .55), "Stahl": ((.09, .09, .1), 1, .3), "Schirm": ((.2, .4, .9), 0, .2), "Stein": ((.12, .11, .1), 0, .75), "Messing": ((.62, .4, .14), 1, .25),
               "Rot": ((.32, .012, .012), .1, .4), "Gruen": ((.012, .05, .03), .1, .4), "Stroh": ((.5, .36, .17), 0, .8), "Papier": ((.55, .5, .42), 0, .9), "Markise": ((.25, .02, .025), 0, .85), "Geruest": ((.02, .02, .022), .6, .6),
               "Leder": ((.085, .028, .014), 0, .45), "Glas": ((.5, .55, .55), 0, .05), "Bernstein": ((.42, .13, .015), 0, .12), "Flaschengruen": ((.01, .07, .025), 0, .12), "Marmor": ((.10, .095, .09), 0, .18), "Dielen": ((.075, .036, .016), 0, .38), "Teppich": ((.13, .012, .014), 0, .95), "Samt": ((.20, .008, .012), 0, .9), "Spiegel": ((.5, .5, .5), 1, .05),
               "Tapete": ((.025, .055, .035), 0, .85), "Wandblau": ((.018, .032, .055), 0, .8), "Wandrot": ((.10, .018, .016), 0, .85), "Kachel": ((.42, .40, .34), 0, .25), "Kachelgruen": ((.02, .085, .055), 0, .22), "Decke": ((.16, .145, .12), 0, .9), "Gemaelde": ((.10, .07, .04), 0, .6), "Lampenschirm": ((1, .62, .26), 0, .7), "Gluehbirne": ((1, .74, .40), 0, .4), "Glut": ((1, .22, .03), 0, .8), "Stadtnacht": ((.012, .02, .045), 0, .9), "Fensterlicht": ((1, .66, .30), 0, .5), "Taefelholz": ((.095, .042, .018), 0, .40), "Kachelwand": ((.40, .38, .32), 0, .25), "Buchrot": ((.10, .014, .014), 0, .6), "Buchgruen": ((.014, .045, .028), 0, .6), "Buchhell": ((.26, .20, .12), 0, .7)})
STOFFE.update({"Nachtwald": ((.002, .003, .0035), 0, .95), "Nachtferne": ((.006, .008, .012), 0, .95), "Nachtberg": ((.011, .014, .022), 0, .95), "Nachtfeld": ((.008, .010, .012), 0, .9), "Nachtglanz": ((.02, .023, .03), 0, .3), "Nachtschein": ((.16, .11, .05), 0, .9), "Nachthimmel": ((.03, .033, .042), 0, 1)})
STOFFE.update({"Meer": ((.01, .03, .04), 0, .08), "Haeuserzeile": ((.012, .014, .02), 0, .85)})
STOFFE.update({"Plakat": ((.35, .2, .12), 0, .4), "Laternenlicht": ((1, .8, .55), 0, .3), "Ampelrot": ((.8, .03, .02), 0, .3), "Ampelgelb": ((.8, .45, .02), 0, .3), "Ampelgruen": ((.03, .7, .25), 0, .3), "Blauschild": ((.01, .06, .35), 0, .4), "Alu": ((.3, .31, .33), .9, .35)})
STOFFE.update({"Rasen": ((.030, .060, .018), 0, .95), "Rinde": ((.045, .034, .026), 0, .9), "Laub": ((.030, .075, .022), 0, .75), "Laubkern": ((.018, .042, .014), 0, .9), "Hecke": ((.030, .070, .020), 0, .9), "Poolwasser": ((.020, .17, .22), 0, .06)})
STOFFE.update({"Holz": ((.14, .06, .025), 0, .35), "Weisswand": ((.62, .6, .55), 0, .6), "Ziegel": ((.16, .045, .025), 0, .8), "Schiefer": ((.035, .04, .05), 0, .5), "Kupfer": ((.07, .17, .13), .2, .6), "Kronenlicht": ((1, .7, .35), 0, .5), "Fensterlicht": ((1, .66, .3), 0, .5)})
STOFFE.update({"Stadtplan": ((.36, .33, .24), 0, .7), "Kaistein": ((.085, .085, .09), 0, .62), "Kantenstein": ((.15, .148, .14), 0, .7)}); STOFFE.update({"NeonRot": ((.9, .03, .08), 0, .4), "NeonBlau": ((.05, .25, 1), 0, .4), "Wandocker": ((.15, .092, .042), 0, .85), "Leinen": ((.42, .38, .31), 0, .9), "Decke_Wolle": ((.05, .075, .06), 0, .95), "Edelholz": ((.045, .015, .007), 0, .14), "Schirmtuch": ((.007, .007, .008), 0, .42), "Erde": ((.050, .031, .018), 0, .92), "Erdschatten": ((.016, .010, .006), 0, .95), "Grube": ((.0015, .0012, .001), 0, 1.0),
               "Zuglack": ((.012, .052, .040), .1, .16), "Zierlack": ((.52, .42, .22), 0, .3), "Dachgrau": ((.055, .058, .062), .2, .5), "Zuginnen": ((.42, .36, .27), 0, .6), "Zugsitz": ((.055, .012, .016), 0, .85), "Zugboden": ((.05, .05, .052), 0, .45), "Zifferblatt": ((.9, .86, .74), 0, .5), "Anzeige": ((.35, .55, .75), 0, .3),
               "Platten": ((.07, .068, .066), 0, .25), "Backstein": ((.115, .046, .030), 0, .78), "Kantstein": ((.17, .165, .155), 0, .6), "Schotter": ((.085, .078, .070), 0, .85), "Rost": ((.075, .030, .016), .3, .75), "Planken": ((.085, .066, .048), 0, .34), "Schiffslack": ((.030, .042, .048), .1, .38), "Weisslack": ((.50, .50, .47), 0, .35), "Tauwerk": ((.22, .165, .095), 0, .9), "Rost_Container": ((.16, .040, .020), .1, .55), "Putz": ((.20, .175, .14), 0, .9)})


# --- Helfer fuer groessere Stuecke
def roh(name, ecken, flaechen, stoffe, wahl=None, glatt=True, dick=0, rand=True):
    """Netz, dessen Flaechen genau so herum bleiben, wie sie angegeben sind. dick: dazu die Rueckseite um so viel versetzt (Blaetter, Stoff)"""
    ecken = [Vector(v) for v in ecken]; flaechen = [tuple(f) for f in flaechen]; wahl = list(wahl) if wahl else [0] * len(flaechen)
    if dick:
        nrm = [Vector() for _ in ecken]
        for f in flaechen:
            q = (ecken[f[1]] - ecken[f[0]]).cross(ecken[f[2]] - ecken[f[0]])
            for i in f: nrm[i] += q
        k = len(ecken); ecken += [v - q.normalized() * dick for v, q in zip(ecken, nrm)]; kante = {(f[i], f[(i + 1) % len(f)]): w for f, w in zip(flaechen, wahl) for i in range(len(f))}; flaechen += [tuple(i + k for i in reversed(f)) for f in flaechen]; wahl += wahl
        for (a, b), w in kante.items():  # Rand schliessen
            if rand and (b, a) not in kante: flaechen.append((b, a, a + k, b + k)); wahl.append(w)
    me = bpy.data.meshes.new(name); me.from_pydata([tuple(v) for v in ecken], [], flaechen)
    for s in stoffe: me.materials.append(A.stoff(s))
    me.polygons.foreach_set("material_index", wahl); me.polygons.foreach_set("use_smooth", [glatt] * len(flaechen)); me.update()
    o = bpy.data.objects.new(name, me); bpy.context.scene.collection.objects.link(o); return o


def stelle(bauer, ort, dreh=0.0, gross=1.0):
    """Baut ein vorhandenes Stueck an einer anderen Stelle, um die Hochachse gedreht"""
    vorher = set(bpy.data.objects); bauer(); M = Matrix.Translation(ort) @ Matrix.Rotation(dreh, 4, "Z") @ Matrix.Scale(gross, 4)
    for o in set(bpy.data.objects) - vorher: o.matrix_world = M @ o.matrix_world


def kissen(name, mitte, mass, s, dreh=(0, 0, 0), eck=4.0, dicke=2.6, n=24, m=12):
    """Gepolsterter Koerper: weich gerundeter Quader. eck: wie eckig von oben, dicke: wie flach in der Hoehe"""
    pot = lambda w, k: math.copysign(abs(w) ** (2 / k), w); M = Matrix.Translation(mitte) @ A.Euler(dreh).to_matrix().to_4x4(); e = []
    for j in range(m + 1):
        b = -math.pi / 2 + math.pi * j / m
        for i in range(n): a = math.tau * (i + .5) / n; r = pot(math.cos(b), dicke); e.append(M @ Vector((mass[0] / 2 * r * pot(math.cos(a), eck), mass[1] / 2 * r * pot(math.sin(a), eck), mass[2] / 2 * pot(math.sin(b), dicke))))
    return netz(name, e, [(j * n + i, j * n + (i + 1) % n, j * n + n + (i + 1) % n, j * n + n + i) for j in range(1, m - 1) for i in range(n)] + [tuple(range(n, 2 * n)), tuple(range((m - 1) * n, m * n))], [s])


def ringe(name, a, b, r, profil, s, mitte=(0, 0, 0), n=6, kante=.6):
    """Kasten mit runden Ecken aus gestapelten Ringen, wie ein Drehteil mit eckigem Grundriss. profil: [(Zugabe nach aussen, Hoehe)] von unten nach oben"""
    def ring(o):
        q = max(.002, r + o); x, y = a + o - q, b + o - q
        return [(sx * x + q * math.cos(w), sy * y + q * math.sin(w)) for k, (sx, sy) in enumerate(((1, 1), (-1, 1), (-1, -1), (1, -1))) for w in (math.pi / 2 * (k + i / n) for i in range(n + 1))]
    e = [Vector((x, y, z)) + Vector(mitte) for o, z in profil for x, y in ring(o)]; m = 4 * (n + 1); k = len(profil)
    return netz(name, e, [(j * m + i, j * m + (i + 1) % m, j * m + m + (i + 1) % m, j * m + m + i) for j in range(k - 1) for i in range(m)] + [tuple(range(m)), tuple(range((k - 1) * m, k * m))], [s], mods=[("EDGE_SPLIT", dict(split_angle=kante, use_edge_sharp=False))])


def wand(name, umriss, loecher, lage, vorn, s, laibung=0.0, laib=None):
    """Ebene Flaeche mit Loechern. umriss und loecher sind Punktlisten (a, b), lage macht daraus einen Ort, vorn ist die Sichtseite. laibung: so tief gehen die Lochwaende nach hinten"""
    from mathutils.geometry import tessellate_polygon
    vorn = Vector(vorn); alle = [Vector((a, b, 0)) for r in [umriss] + loecher for a, b in r]; e = [Vector(lage(q.x, q.y)) for q in alle]; f = []
    for t in tessellate_polygon([[Vector((a, b, 0)) for a, b in r] for r in [umriss] + loecher]):
        q = (e[t[1]] - e[t[0]]).cross(e[t[2]] - e[t[0]])
        if q.length > 1e-9: f.append(tuple(t) if q.dot(vorn) > 0 else tuple(reversed(t)))
    roh(name, e, f, [s], glatt=False)
    if laibung:
        for l in loecher:
            p = [Vector(lage(a, b)) for a, b in l]; m = sum(p, Vector()) / len(p); k = len(p); q = p + [v - vorn * laibung for v in p]; g = []
            for i in range(k):
                v = (i, (i + 1) % k, k + (i + 1) % k, k + i); h = (q[v[1]] - q[v[0]]).cross(q[v[2]] - q[v[0]]); g.append(v if h.dot(m - (q[v[0]] + q[v[1]]) / 2) > 0 else v[::-1])
            roh(name, q, g, [laib or s], glatt=False)


def eckig(x0, z0, x1, z1, r=0.0, n=4):
    """Umriss eines Rechtecks, auf Wunsch mit runden Ecken"""
    if not r: return [(x0, z0), (x1, z0), (x1, z1), (x0, z1)]
    return [(cx + r * math.cos(w), cz + r * math.sin(w)) for k, (cx, cz) in enumerate(((x1 - r, z1 - r), (x0 + r, z1 - r), (x0 + r, z0 + r), (x1 - r, z0 + r))) for w in (math.pi / 2 * (k + i / n) for i in range(n + 1))]


def rauschen(x, y, z=0.0):
    from mathutils import noise
    return noise.noise(Vector((x, y, z)))


def huegel(name, x0, x1, y0, y1, nx, ny, hoehe, s):
    """Gelaende: hoehe(x, y) ueber einem Raster"""
    e = [(x, y, hoehe(x, y)) for j in range(ny + 1) for i in range(nx + 1) for x, y in [(x0 + (x1 - x0) * i / nx, y0 + (y1 - y0) * j / ny)]]; w = nx + 1
    return roh(name, e, [(j * w + i, j * w + i + 1, j * w + w + i + 1, j * w + w + i) for j in range(ny) for i in range(nx)], [s])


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



def krone():
    """Koenigskrone vom Theater: Goldreif mit acht Zacken und rotem Futter. Bezug wie ein Hut: Nullpunkt am Reif, vorn ist +X"""
    n, a, b = 96, .1045, .0865; ringe = []
    for j, q in enumerate((0, .25, .5, .75, 1)):
        for i in range(n):
            w = 2 * math.pi * i / n; zacke = 1 - abs(((8 * i / n) % 1) - .5) * 2; h = .034 + .040 * zacke ** 1.25 * (1.18 if i < 7 or i > n - 7 else 1); auf = 1 + .10 * q * q; ringe.append((a * auf * math.cos(w), b * auf * math.sin(w), -.004 + (h + .004) * q))
    netz("Reif", ringe, [(i + j * n, (i + 1) % n + j * n, (i + 1) % n + (j + 1) * n, i + (j + 1) * n) for j in range(4) for i in range(n)], ["Messing"], mods=[("SOLIDIFY", dict(thickness=.0028, offset=0))])
    for z, r in ((-.003, .0034), (.026, .0024)): p = [(a * 1.012 * math.cos(2 * math.pi * i / 48), b * 1.012 * math.sin(2 * math.pi * i / 48), z) for i in range(49)]; rohr("Reifen", p, r, "Messing", weich=False)
    for i in range(8):
        w = 2 * math.pi * (i + .5) / 8; q = 1.10; o = (a * q * math.cos(w), b * q * math.sin(w), .076); drehteil("Kugel", [(0, -.0065), (.0046, -.0046), (.0065, 0), (.0046, .0046), (0, .0065)], o, Vector((0, 0, 1)), "Messing", 10)
        o = (a * 1.022 * math.cos(w), b * 1.022 * math.sin(w), .012); drehteil("Stein", [(0, -.006), (.0045, -.0042), (.006, 0), (.0045, .0042), (0, .006)], o, Vector((0, 0, 1)), "Rot" if i % 2 else "Gruen", 10)
    m = 24; e = [(a * .985 * math.cos(v) * math.cos(2 * math.pi * i / m), b * .985 * math.cos(v) * math.sin(2 * math.pi * i / m), .058 * math.sin(v)) for v in (0, .35, .7, 1.05, 1.4) for i in range(m)]
    netz("Futter", e, [(i + j * m, (i + 1) % m + j * m, (i + 1) % m + (j + 1) * m, i + (j + 1) * m) for j in range(4) for i in range(m)] + [tuple(4 * m + i for i in range(m))], ["Rot"])


def narrenkappe():
    """Narrenkappe mit drei Zipfeln und Schellen, rot und gelb. Bezug wie ein Hut"""
    m, a, b = 32, .1045, .0865; e = [(a * math.cos(v) ** .7 * math.cos(2 * math.pi * i / m), b * math.cos(v) ** .7 * math.sin(2 * math.pi * i / m), -.012 + .112 * math.sin(v)) for v in (0, .22, .44, .66, .88, 1.1, 1.35) for i in range(m)]
    o = netz("Kappe", e, [(i + j * m, (i + 1) % m + j * m, (i + 1) % m + (j + 1) * m, i + (j + 1) * m) for j in range(6) for i in range(m)] + [tuple(6 * m + i for i in range(m))], ["Rot", "Stroh"], mods=[])
    for p in o.data.polygons: p.material_index = 1 if p.center.y < 0 else 0
    rohr("Bund", [(a * 1.012 * math.cos(2 * math.pi * i / 48), b * 1.012 * math.sin(2 * math.pi * i / 48), -.010) for i in range(49)], .0055, "Stroh", weich=False)
    for w, s in ((.5 * math.pi, "Rot"), (-.5 * math.pi, "Stroh"), (math.pi, "Rot")):
        # Jeder Zipfel steigt aus der Kappe, kippt nach aussen und haengt mit der Schelle herunter
        weg = [(.030, .066, .052), (.062, .098, .046), (.100, .116, .038), (.138, .108, .029), (.164, .078, .020), (.174, .044, .011), (.175, .026, .005)]; k = 14; e = []
        for j, (r, z, d) in enumerate(weg):
            r0, z0, _ = weg[max(0, j - 1)]; r1, z1, _ = weg[min(len(weg) - 1, j + 1)]; l = math.hypot(r1 - r0, z1 - z0); tr, tz = (r1 - r0) / l, (z1 - z0) / l
            for i in range(k): v = 2 * math.pi * i / k; q, u = d * math.cos(v), d * math.sin(v); x = r - tz * u; e.append((x * math.cos(w) - q * math.sin(w), x * math.sin(w) + q * math.cos(w), z + tr * u))
        netz("Zipfel", e, [(i + j * k, i + (j + 1) * k, (i + 1) % k + (j + 1) * k, (i + 1) % k + j * k) for j in range(len(weg) - 1) for i in range(k)] + [tuple((len(weg) - 1) * k + i for i in reversed(range(k)))], [s])
        drehteil("Schelle", [(0, -.011), (.0078, -.0078), (.011, 0), (.0078, .0078), (0, .011)], (.175 * math.cos(w), .175 * math.sin(w), .014), Vector((0, 0, 1)), "Messing", 12)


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
    o = roh(name, [a, b, c, d], [(0, 1, 2, 3)], ["Plakat"], glatt=False); u = o.data.uv_layers.new(name="UVMap"); r = .004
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


GRABNAMEN = {"Rund": ("HEINRICH", "SOMMER", "1921 – 1994"), "Rund2": ("ANNA", "WESSEL", "1908 – 1987"), "Rund3": ("KARL", "PETERSEN", "1933 – 2009"), "Kreuz": ("MARIA", "LINDT", "1899 – 1971"), "Kreuz2": ("JOHANN", "BRUNS", "1915 – 1982"),
             "Stele": ("FAMILIE", "VON REHM", "1872 – 1998"), "Stele2": ("DR. OTTO", "HAGEDORN", "1926 – 2011"), "Thorn": ("ELIAS", "THORN", "1938 – 2003"), "Calloway": ("LUCIAN", "CALLOWAY", "1970 – 2003")}


def grab(art):
    """Grabstein, die Schrift zeigt nach +X. Rund und Kreuz sind alter Sandstein, die Stele ist polierter Marmor mit Messingtafel und frischen Blumen"""
    platte = lambda e, d, stoff, x=0.0: netz("Stein", [(x + s * d / 2, y, z) for s in (1, -1) for y, z in e], [tuple(range(len(e))), tuple(range(2 * len(e) - 1, len(e) - 1, -1))] + [(i, len(e) + i, len(e) + (i + 1) % len(e), (i + 1) % len(e)) for i in range(len(e))], [stoff], glatt=False, mods=[("BEVEL", dict(width=.012, segments=2, limit_method="ANGLE", angle_limit=.6))])
    vor, nach, jahre = GRABNAMEN[art]; tomaten = art == "Calloway"; art = "Stele" if art in ("Thorn", "Calloway") else art.rstrip("23"); zeile = lambda t, x, z, h, s, breit: schrift(t, (x, 0, z), min(h, breit / max(len(t) * .80, 1)), s, math.pi / 2, .006, 1.05)
    if art == "Rund":
        kasten("Sockel", (0, 0, .09), (.34, .86, .20), "Stein", .02); schulter = [(-.33, .16), (.33, .16), (.33, .72), (.27, .75)] + [(.27 * math.cos(math.pi * i / 14), .75 + .25 * math.sin(math.pi * i / 14)) for i in range(1, 14)] + [(-.27, .75), (-.33, .72)]
        platte(schulter, .15, "Stein"); platte([(y * .74, .20 + (z - .16) * .86) for y, z in schulter], .012, "Dunkel", .079)
        for t, z, h in ((vor, .77, .050), (nach, .665, .066), (jahre, .545, .040)): zeile(t, .087, z, h, "Stein", .46)
        kasten("Strich", (.087, 0, .605), (.005, .16, .006), "Stein", 0)
    elif art == "Kreuz":
        kasten("Stufe", (0, 0, .06), (.52, .80, .16), "Stein", .02); kasten("Sockel", (0, 0, .27), (.34, .56, .30), "Stein", .025); kasten("Tafel", (.175, 0, .28), (.012, .44, .20), "Dunkel", .004)
        for t, z, h in ((vor, .345, .030), (nach, .290, .040), (jahre, .225, .026)): zeile(t, .183, z, h, "Stein", .38)
        platte([(-.085, .40), (.085, .40), (.070, .98), (.30, .965), (.30, 1.145), (.070, 1.13), (.085, 1.42), (-.085, 1.42), (-.070, 1.13), (-.30, 1.145), (-.30, .965), (-.070, .98)], .13, "Stein")
        drehteil("Ring", [(.20, -.035), (.245, -.035), (.245, .035), (.20, .035), (.20, -.035)], (0, 0, 1.055), (1, 0, 0), "Stein", 32)
    else:
        kasten("Sockel", (0, 0, .08), (.40, .92, .18), "Marmor", .015); platte([(-.36, .16), (.36, .16), (.36, 1.08), (.10, 1.20), (-.36, 1.12)], .16, "Marmor"); kasten("Tafel", (.084, 0, .74), (.012, .54, .34), "Messing", .004)
        for t, z, h in ((vor, .840, .046), (nach, .755, .066), (jahre, .645, .038)): zeile(t, .092, z, h, "Dunkel", .46)
        kasten("Strich", (.091, 0, .698), (.004, .20, .006), "Dunkel", 0)
        kasten("Einfassung", (.86, 0, .05), (1.20, .92, .12), "Marmor", .02); kasten("Erde", (.86, 0, .105), (1.04, .76, .03), "Laubkern", .01); w = random.Random(5)
        if tomaten:  # Isaak giesst es seit zwoelf Jahren, und umsonst giesst er nicht
            for i in range(6):
                x, y, h = .52 + .34 * (i % 3), -.19 + .38 * (i // 3), w.uniform(.52, .70); rohr("Stab", [(x, y, .10), (x, y, h + .08)], .006, "Holz", weich=False); rohr("Stiel", [(x + .012, y, .11), (x - .010, y + .012, h * .5), (x + .008, y - .008, h)], .006, "Gruen")
                for j in range(9):
                    a, z, l = j * 2.4 + i, .20 + (h - .16) * j / 9, .11 + .05 * w.random(); d = Vector((math.cos(a), math.sin(a), 0)); q = Vector((-d.y, d.x, 0)); m = Vector((x, y, z)); netz("Blatt", [m, m + d * l * .5 + q * .036 + Vector((0, 0, .030)), m + d * l - Vector((0, 0, .018)), m + d * l * .5 - q * .036 + Vector((0, 0, .030))], [(0, 1, 2, 3), (3, 2, 1, 0)], ["Gruen"], glatt=False)
                for j in range(4):
                    a, z, r = j * 1.7 + i * .9, .24 + (h - .30) * j / 4, w.uniform(.020, .031); drehteil("Tomate", [(r * math.sin(math.pi * k / 8), -r * .88 * math.cos(math.pi * k / 8)) for k in range(9)], (x + .058 * math.cos(a), y + .058 * math.sin(a), z), (0, 0, 1), "Rot" if (i + j) % 5 else "Gruen", 12)
            kx, ky = 1.30, .66; drehteil("Kanne", [(0, 0), (.095, 0), (.10, .01), (.092, .22), (.075, .235), (.07, .235), (.086, .215), (.09, .02), (0, .02)], (kx, ky, 0), (0, 0, 1), "Stahl", 20); rohr("Tuelle", [(kx + .08, ky, .05), (kx + .20, ky, .16), (kx + .28, ky, .27)], .014, "Stahl"); drehteil("Brause", [(.012, 0), (.036, .035), (0, .04)], (kx + .28, ky, .27), (.6, 0, .8), "Stahl", 14); rohr("Buegel", [(kx + .07, ky, .23), (kx, ky, .35), (kx - .10, ky, .28), (kx - .095, ky, .08)], .009, "Stahl")
        for i in range(0 if tomaten else 26):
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
    l, b, h = RAUM; a, c = l / 2, b / 2; wand, sockel, decke = {"Bar": ("Wandblau", "Taefelholz", "Decke"), "Salon": ("Tapete", "Taefelholz", "Decke"), "Theater": ("Wandrot", "Taefelholz", "Decke"), "Halle": ("Kachelwand", "Kachelgruen", "Decke"), "Turm": ("Wandblau", "Marmor", "Decke"), "Buero": ("Tapete", "Taefelholz", "Decke"), "Kontor": ("Wandocker", "Taefelholz", "Decke"), "Zimmer": ("Wandocker", "Taefelholz", "Putz")}[art]
    kasten("Boden", (0, 0, -.05), (l + .4, b + .4, .1), {"Halle": "Kachel", "Turm": "Marmor"}.get(art, "Dielen"), 0); kasten("Decke", (0, 0, h + .05), (l + .4, b + .4, .1), decke, 0)
    fenster = art in ("Turm", "Halle")  # Fensterfront statt Rueckwand
    for s in (-1, 1): kasten("Wand", (s * (a + .06), 0, h / 2), (.12, b + .24, h), wand, 0)
    if art == "Zimmer": zimmer(); return
    kasten("Wand", (0, c + .06, h / 2), (l, .12, h), wand, 0)
    if not fenster and art not in ("Buero", "Kontor"): kasten("Wand", (0, -c - .06, h / 2), (l, .12, h), wand, 0)
    def taefel(x0, y0, x1, y1, n):
        """Taefelung mit Feldern, Fussleiste und Abschluss zwischen zwei Ecken"""
        d = Vector((x1 - x0, y1 - y0, 0)); lang = d.length; w = math.atan2(d.y, d.x); innen = Vector((-d.y, d.x, 0)) / lang; m = Vector((x0 + x1, y0 + y1, 0)) / 2
        for z, dick, hoch in ((.55, .03, 1.1), (.08, .055, .16), (1.12, .06, .05)): kasten("Taefel", m + innen * dick / 2 + Vector((0, 0, z)), (lang, dick, hoch), sockel, .004 if hoch < .5 else 0, (0, 0, w))
        for i in range(n): kasten("Feld", Vector((x0, y0, .62)) + d * ((i + .5) / n) + innen * .035, (lang / n - .16, .02, .74), sockel, .012, (0, 0, w))
    if art not in ("Buero", "Kontor"): taefel(a, c, -a, c, 9); taefel(-a, c, -a, -c, 8); taefel(a, -c, a, c, 8)  # das Buero hat eine eigene, niedrigere
    if not fenster and art not in ("Buero", "Kontor"): taefel(-a, -c, a, -c, 9)
    for s in (-1, 1): kasten("Stuck", (s * (a - .05), 0, h - .07), (.10, b, .14), decke, .03); kasten("Stuck", (0, s * (c - .05), h - .07), (l, .10, .14), decke, .03)
    def bild(x, y, w, wx, hz):  # gerahmtes Bild an der Wand
        q = Matrix.Rotation(w, 3, "Z"); kasten("Rahmen", (x, y, 1.85), (wx + .12, .05, hz + .12), "Messing", .012, (0, 0, w)); kasten("Leinwand", Vector((x, y, 1.85)) + q @ Vector((0, .03, 0)), (wx, .01, hz), "Gemaelde", 0, (0, 0, w))
    def wandlampe(x, y, w):
        q = Matrix.Rotation(w, 3, "Z"); p = Vector((x, y, 1.95)); rohr("Arm", [p, p + q @ Vector((0, .10, -.02)), p + q @ Vector((0, .14, .06))], .010, "Messing"); drehteil("Teller", [(0, .01), (.05, .008), (.055, 0)], p, q @ Vector((0, 1, 0)), "Messing", 18, sicht=1); drehteil("Schirm", [(.045, .16), (.085, .04), (.083, .04), (.043, .16)], p + q @ Vector((0, .14, .03)), (0, 0, 1), "Lampenschirm", 20)
    def tuer(x, y, w):
        q = Matrix.Rotation(w, 3, "Z"); o = Vector((x, y, 0)); kasten("Tuer", o + q @ Vector((0, .04, 1.09)), (.92, .06, 2.18), "Taefelholz", .01, (0, 0, w))
        for z, g in ((.55, .72), (1.52, .88)):
            for t in (-.21, .21): kasten("Fuellung", o + q @ Vector((t, .075, z)), (.32, .02, g), "Taefelholz", .012, (0, 0, w))
        for t in (-.53, .53): kasten("Zarge", o + q @ Vector((t, .05, 1.08)), (.12, .11, 2.16), "Taefelholz", .012, (0, 0, w))
        kasten("Sturz", o + q @ Vector((0, .05, 2.16)), (1.26, .13, .22), "Taefelholz", .016, (0, 0, w)); drehteil("Knauf", [(0, .05), (.026, .042), (.03, .028), (.012, .012), (.02, 0)], o + q @ Vector((.38, .07, 1.02)), q @ Vector((0, 1, 0)), "Messing", 16)
    if art in ("Buero", "Kontor"): buero(tuer, bild, wandlampe, art == "Buero"); return
    # Lampe ueber der Tischmitte
    rohr("Kabel", [(0, 0, h), (0, 0, 2.18)], .006, "Dunkel", weich=False); drehteil("Haengelampe", [(.03, 2.20), (.05, 2.16), (.06, 2.12), (.24, 1.98), (.25, 1.965), (.236, 1.968), (.055, 2.105), (.03, 2.12)], (0, 0, 0), (0, 0, 1), "Messing" if art != "Halle" else "Gruen", 36); drehteil("Birne", [(0, 2.10), (.03, 2.08), (.042, 2.04), (.03, 2.005), (0, 1.995)], (0, 0, 0), (0, 0, 1), "Gluehbirne", 18)
    if art not in ("Halle", "Turm"): kasten("Teppich", (0, 0, .008), (3.4, 2.5, .014), "Teppich", .004)
    tuer(a, 1.75, math.pi / 2); wandlampe(a - .02, .75, math.pi / 2); wandlampe(-a + .02, -1.6, -math.pi / 2); wandlampe(-a + .02, 1.6, -math.pi / 2); bild(-a + .03, 0, -math.pi / 2, 1.2, .8); bild(-1.6, c - .03, math.pi, .8, 1.0) if art != "Bar" else treppe(); bild(1.7, c - .03, math.pi, .8, 1.0); wandlampe(0, c - .02, math.pi)
    y = -c
    if art == "Bar":
        # Tresen mit Messinglauf, dahinter Regal mit Spiegel und Flaschen
        kasten("Tresen", (0, y + 1.15, .54), (4.6, .55, 1.08), "Taefelholz", .012); kasten("Platte", (0, y + 1.17, 1.10), (4.8, .68, .05), "Marmor", .014); rohr("Lauf", [(-2.2, y + 1.52, .22), (2.2, y + 1.52, .22)], .022, "Messing", weich=False)
        for i in range(7): kasten("Feld", (-1.95 + i * .65, y + 1.435, .56), (.50, .02, .72), "Taefelholz", .012)
        for i in range(5): x = -1.8 + i * .9; drehteil("Hocker", [(0, .80), (.15, .80), (.17, .77), (.165, .73), (.03, .71), (.025, .10), (.16, .04), (.17, 0), (0, 0)], (x, y + 1.72, 0), (0, 0, 1), "Messing", 20); drehteil("Sitz", [(0, .845), (.14, .84), (.175, .81), (.17, .785), (0, .785)], (x, y + 1.72, 0), (0, 0, 1), "Leder", 20)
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
            for x, g in ((2.7, 1.0), (3.2, .7)): drehteil("Vase", [(0, 0), (.10, 0), (.17, .22 * g), (.13, .5 * g), (.06, .66 * g), (.09, .74 * g), (.08, .74 * g), (.055, .68 * g), (0, .67 * g)], (x, y + .7, 0), (0, 0, 1), "Messing", 24)


# --- Friedhof, Bahnhof und Hafen
def gelenkblatt(mitte, laengs, hoch, lang, breit, knick=.35, biegung=.25):
    """Ein Blatt aus sechs Punkten: laengs geknickt, zur Spitze gebogen"""
    l, h = Vector(laengs).normalized(), Vector(hoch); q = l.cross(h).normalized(); h = q.cross(l); m = Vector(mitte); P = lambda u, v: m + l * lang * u + q * breit * v + h * (abs(v) * breit * knick - biegung * lang * u * u)
    return [P(0, 0), P(.42, -.5), P(.42, 0), P(.42, .5), P(1, 0)], [(0, 1, 2), (0, 2, 3), (1, 4, 2), (2, 4, 3)]


class Sammler:
    """Viele kleine Teile in einem Netz, damit das Zusammenbauen schnell bleibt"""
    def __init__(self): self.e, self.f, self.w, self.s = [], [], [], []
    def dazu(self, e, f, stoff):
        if stoff not in self.s: self.s.append(stoff)
        k = len(self.e); self.e += e; self.f += [tuple(i + k for i in q) for q in f]; self.w += [self.s.index(stoff)] * len(f)
    def fertig(self, name, dick=.00025): return roh(name, self.e, self.f, self.s, self.w, dick=dick, rand=False) if self.e else None


def rose(S, ort, richtung, r, stoff, z):
    """Rosenbluete aus drei Kraenzen gewoelbter Blaetter"""
    Q = Vector((0, 0, 1)).rotation_difference(Vector(richtung).normalized()); o = Vector(ort)
    for zahl, rad, hoch, auf in ((3, .28, 1.02, .10), (4, .52, .95, .28), (5, .72, .78, .62)):
        dreh = z.uniform(0, 6)
        for i in range(zahl):
            a = dreh + math.tau * i / zahl; b = math.tau / zahl * .74; e = []
            for j in range(3):
                v = j / 2
                for k in range(4): u = k / 3 * 2 - 1; q = r * (rad * (.35 + .65 * v ** .6) + auf * v * v * .55 * (1 - .25 * u * u)); w = a + b * u * (.75 + .25 * v); e.append(o + Q @ Vector((q * math.cos(w), q * math.sin(w), r * (hoch * v - .12 * u * u * v - .10 * auf * v ** 3))))
            S.dazu(e, [(j * 4 + k, j * 4 + k + 1, j * 4 + k + 5, j * 4 + k + 4) for j in range(2) for k in range(3)], stoff)


def gesteck(a, b, h, mitte, zahl, saat, stoffe=("Weisswand", "Rot", "Weisswand", "Rot", "Weisswand"), blaetter=170, r=.042):
    """Flaches Blumengesteck ueber einer Ellipse a x b, h hoch"""
    z = random.Random(saat); S = Sammler(); m = Vector(mitte); kissen("Moos", m + Vector((0, 0, h * .25)), (a * 1.7, b * 1.7, h * .9), "Laubkern", eck=2.2, dicke=2, n=20, m=8)
    huelle = lambda x, y: h * math.sqrt(max(0, 1 - x * x - y * y))
    for i in range(zahl):  # gleichmaessig verteilt (goldener Winkel)
        q = math.sqrt((i + .5) / zahl) * .90; w = i * 2.39996 + z.uniform(-.12, .12); x, y = q * math.cos(w), q * math.sin(w); n = Vector((x / a * .30, y / b * .30, .55 * math.sqrt(max(.05, 1 - q * q)) + .15)); rose(S, m + Vector((a * x, b * y, huelle(x, y) - .012)), n, r * z.uniform(.85, 1.12), stoffe[i % len(stoffe)], z)
    for i in range(blaetter):
        q = z.uniform(.55, 1.0) if i % 3 else z.uniform(.1, .8); w = i * 2.39996; x, y = q * math.cos(w), q * math.sin(w); d = Vector((x * a, y * b, 0)).normalized() + Vector((z.uniform(-.4, .4), z.uniform(-.4, .4), z.uniform(-.05, .55) + (1 - q)))
        S.dazu(*gelenkblatt(m + Vector((a * x, b * y, huelle(x, y) * .85)), d, (0, 0, 1), z.uniform(.075, .125), z.uniform(.046, .068)), "Gruen")
    for i in range(int(zahl * 1.2)):  # Schleierkraut
        q = math.sqrt(z.random()); w = z.uniform(0, 6.3); x, y = q * math.cos(w), q * math.sin(w); p = m + Vector((a * x, b * y, huelle(x, y) + z.uniform(.02, .045)))
        for k in range(3): v = p + Vector((z.uniform(-.02, .02), z.uniform(-.02, .02), z.uniform(-.01, .012))); g = .0045; S.dazu([v + Vector(q2) * g for q2 in ((1, 0, 0), (0, 1, 0), (-1, 0, 0), (0, -1, 0), (0, 0, 1))], [(0, 1, 4), (1, 2, 4), (2, 3, 4), (3, 0, 4)], "Weisswand")
    S.fertig("Blumen")


def sarg():
    """Sarg aus dunklem poliertem Holz, 2,05 x 0,72 m, liegt laengs X. Ursprung Mitte Unterkante."""
    a, b = .985, .315; ringe("Korpus", a, b, .055, [(.020, 0), (.030, .006), (.030, .045), (.022, .060), (.004, .072), (-.006, .085), (-.004, .30), (.004, .318), (.016, .328), (.024, .340), (.024, .362), (.018, .368)], "Edelholz", n=8, kante=.5)
    ringe("Fuge", a, b, .055, [(.010, .366), (.010, .374)], "Dunkel", n=6)
    deckel = [(.020, .374), (.034, .380), (.036, .404), (.028, .416), (.012, .424), (.006, .432)] + [(.006 - .150 * (1 - math.cos(w)), .432 + .118 * math.sin(w)) for w in (math.pi / 2 * i / 9 for i in range(1, 10))] + [(-.180, .553), (-.186, .560), (-.200, .563), (-.24, .566)]
    ringe("Deckel", a, b, .055, deckel, "Edelholz", n=8, kante=.45)
    ringe("Messingband", a, b, .055, [(.0245, .346), (.0275, .348), (.0275, .356), (.0245, .358)], "Messing", n=8); ringe("Messingband", a, b, .055, [(.0305, .018), (.0335, .020), (.0335, .032), (.0305, .034)], "Messing", n=8)
    for s in (-1, 1):  # Griffstangen: je Seite eine lange Stange an vier Haltern, an den Stirnseiten eine kurze
        def halter(p, aus):
            aus = Vector(aus); p = Vector(p); drehteil("Rosette", [(0, .016), (.012, .015), (.020, .009), (.034, .008), (.040, .003), (.040, -.004)], p, aus, "Messing", 20); rohr("Arm", [p, p + aus * .035 + Vector((0, 0, .004)), p + aus * .060 + Vector((0, 0, -.018)), p + aus * .062 + Vector((0, 0, -.040))], .0085, "Messing", fein=3); drehteil("Oese", [(.0135, -.017), (.0185, -.012), (.0185, .012), (.0135, .017)], p + aus * .062 + Vector((0, 0, -.046)), aus.cross(Vector((0, 0, 1))), "Messing", 16)
        y = s * (b - .006)
        for x in (-.72, -.24, .24, .72): halter((x, y, .235), (0, s, 0))
        rohr("Stange", [(-.86, y + s * .062, .189), (.86, y + s * .062, .189)], .0135, "Messing", weich=False, fein=3)
        for x in (-.86, .86): drehteil("Kappe", [(.0135, -.004), (.020, 0), (.021, .010), (.013, .018), (.017, .028), (.012, .040), (0, .044)], (x, y + s * .062, .189), (math.copysign(1, x), 0, 0), "Messing", 16)
        x = s * (a - .006)
        for y2 in (-.14, .14): halter((x, y2, .235), (s, 0, 0))
        rohr("Stange", [(x + s * .062, -.20, .189), (x + s * .062, .20, .189)], .0135, "Messing", weich=False, fein=3)
        for y2 in (-.20, .20): drehteil("Kappe", [(.0135, -.004), (.020, 0), (.021, .010), (.013, .018), (0, .022)], (x + s * .062, y2, .189), (0, math.copysign(1, y2), 0), "Messing", 16)
        for t in (-1, 1):  # Eckbeschlaege
            c = Vector((s * (a - .055), t * (b - .055), 0)); w0 = math.atan2(t, s)
            for z0, z1, o in ((.075, .135, .058), (.262, .312, .061)):
                p = [(c + Vector((math.cos(w0 + (i / 8 - .5) * 1.5), math.sin(w0 + (i / 8 - .5) * 1.5), 0)) * (.053 + k) + Vector((0, 0, z + (.012 * (1 - abs(i / 8 * 2 - 1)) if z == z1 else -.012 * (1 - abs(i / 8 * 2 - 1)))))) for k in (0, .005) for z in (z0, z1) for i in range(9)]
                netz("Eckbeschlag", p, [(18 + i, 19 + i, 28 + i, 27 + i) for i in range(8)] + [(9 + i, 10 + i, 28 + i, 27 + i) for i in range(8)] + [(i, i + 1, 19 + i, 18 + i) for i in range(8)] + [(0, 9, 27, 18), (8, 17, 35, 26)] + [(i, i + 1, 10 + i, 9 + i) for i in range(8)], ["Messing"], mods=[("EDGE_SPLIT", dict(split_angle=.6))])
    for x in (-.60, .60): drehteil("Schraube", [(0, .022), (.010, .020), (.014, .012), (.006, .006), (.020, .003), (.022, 0)], (x, 0, .565), (0, 0, 1), "Messing", 14)
    gesteck(.44, .185, .115, (0, 0, .555), 40, 12)


def schirm():
    """Aufgespannter schwarzer Regenschirm. Ursprung am Griff, wo die Faust haelt, der Stock zeigt nach +Z."""
    R, zo, zr = .525, .815, .632; bahn = math.tau / 8; ns, nu = 8, 8; hoch = lambda s: zr + (zo - zr) * (1 - s ** 2.1); e, f = [], []
    for k in range(8):
        k0 = len(e)
        for j in range(ns + 1):
            s = j / ns
            for i in range(nu + 1):
                u = i / nu; a0, a1 = k * bahn, (k + 1) * bahn; p = Vector((math.cos(a0), math.sin(a0), 0)).lerp(Vector((math.cos(a1), math.sin(a1), 0)), u); bauch = math.sin(math.pi * u); p *= R * s * (1 - .045 * bauch * s ** 3); e.append((p.x, p.y, hoch(s) - .020 * bauch * s * (1 - .35 * s) + .004 * bauch * s ** 5))
        f += [(k0 + j * (nu + 1) + i, k0 + (j + 1) * (nu + 1) + i, k0 + (j + 1) * (nu + 1) + i + 1, k0 + j * (nu + 1) + i + 1) for j in range(ns) for i in range(nu)]
    roh("Bespannung", e, f, ["Schirmtuch"], dick=.0012)
    for k in range(8):
        d = Vector((math.cos(k * bahn), math.sin(k * bahn), 0)); rohr("Speiche", [d * R * s + Vector((0, 0, hoch(s) - .0045)) for s in [.02] + [i / 8 for i in range(1, 9)]], .0022, "Stahl", fein=1); rohr("Strebe", [d * .016 + Vector((0, 0, .575)), d * R * .47 + Vector((0, 0, hoch(.47) - .006))], .0020, "Stahl", weich=False, fein=1)
        drehteil("Perle", [(0, .012), (.0035, .009), (.0040, .002), (.0025, -.004), (0, -.004)], d * (R + .001) + Vector((0, 0, hoch(1) - .003)), d * .9 + Vector((0, 0, -.4)), "Stahl", 8)
    drehteil("Stock", [(0, .84), (.0062, .84), (.0062, .05), (0, .05)], (0, 0, 0), (0, 0, 1), "Stahl", 14); drehteil("Schieber", [(.0065, .545), (.0105, .545), (.0105, .565), (.016, .570), (.016, .580), (.0065, .582)], (0, 0, 0), (0, 0, 1), "Dunkel", 16); drehteil("Krone", [(.0065, .785), (.013, .790), (.013, .800), (.0065, .803)], (0, 0, 0), (0, 0, 1), "Dunkel", 14)
    drehteil("Rosette", [(.030, .8165), (.028, .8205), (.012, .822), (.0085, .828), (.0080, .870), (.0060, .892), (.0025, .902), (0, .903)], (0, 0, 0), (0, 0, 1), "Stahl", 18)
    r = .034; bogen_ = [(0, 0, .085), (0, 0, .04), (0, 0, -.05)] + [(r - r * math.cos(w), 0, -.05 - r * math.sin(w)) for w in (math.pi * i / 9 for i in range(1, 10))] + [(2 * r, 0, -.030)]; rohr("Griff", bogen_, .0125, "Edelholz", fein=5)
    drehteil("Griffkappe", [(0, .012), (.008, .010), (.0125, .003), (.0130, -.004)], (2 * r, 0, -.030), (0, 0, 1), "Messing", 16); drehteil("Huelse", [(.0130, .078), (.0140, .080), (.0140, .096), (.0100, .102), (.0062, .104)], (0, 0, 0), (0, 0, 1), "Messing", 16)
    rohr("Schlaufe", [(.012, 0, .070), (.022, .004, .030), (.026, .004, -.010), (.020, 0, .020), (.012, -.002, .066)], .0016, "Schirmtuch")


def spaten(ort, grad, neigung):
    """Spaten, steckt mit dem Blatt in der Erde"""
    def teile():
        n = 6; e = []
        for j in range(n + 1):
            v = j / n; b = .095 * (1 if v > .35 else .62 + .38 * math.sin(v / .35 * math.pi / 2))
            for i in range(5): u = i / 2 - 1; e.append((.018 * u * u + .012 * (1 - v) ** 2, b * u, v * .29))
        roh("Blatt", e, [(j * 5 + i, j * 5 + i + 1, j * 5 + i + 6, j * 5 + i + 5) for j in range(n) for i in range(4)], ["Stahl"], dick=.004)
        for s in (-1, 1): kasten("Tritt", (.012, s * .062, .292), (.022, .062, .006), "Stahl", .002)
        drehteil("Tuelle", [(0, .24), (.012, .25), (.019, .32), (.020, .42), (.017, .44)], (.0, 0, 0), (0, 0, 1), "Stahl", 14); rohr("Stiel", [(0, 0, .40), (.006, 0, .70), (0, 0, 1.02)], .0165, "Holz", fein=3)
        rohr("Buegel", [(0, 0, 1.00), (0, -.05, 1.05), (0, -.062, 1.10), (0, -.060, 1.125)], .012, "Holz"); rohr("Buegel", [(0, 0, 1.00), (0, .05, 1.05), (0, .062, 1.10), (0, .060, 1.125)], .012, "Holz"); rohr("Knauf", [(0, -.070, 1.125), (0, .070, 1.125)], .0155, "Holz", weich=False, fein=3)
    vorher = set(bpy.data.objects); teile(); M = Matrix.Translation(ort) @ Matrix.Rotation(grad, 4, "Z") @ Matrix.Rotation(neigung, 4, "Y")
    for o in set(bpy.data.objects) - vorher: o.matrix_world = M @ o.matrix_world


def brocken(name, liste, s, saat=3):
    """Erdklumpen, Steine: unregelmaessige kleine Koerper. liste: [(x, y, z, Groesse)]"""
    z = random.Random(saat); S = Sammler(); g = (1 + 5 ** .5) / 2; ik = [Vector(v).normalized() for v in ((-1, g, 0), (1, g, 0), (-1, -g, 0), (1, -g, 0), (0, -1, g), (0, 1, g), (0, -1, -g), (0, 1, -g), (g, 0, -1), (g, 0, 1), (-g, 0, -1), (-g, 0, 1))]
    fl = [(0, 11, 5), (0, 5, 1), (0, 1, 7), (0, 7, 10), (0, 10, 11), (1, 5, 9), (5, 11, 4), (11, 10, 2), (10, 7, 6), (7, 1, 8), (3, 9, 4), (3, 4, 2), (3, 2, 6), (3, 6, 8), (3, 8, 9), (4, 9, 5), (2, 4, 11), (6, 2, 10), (8, 6, 7), (9, 8, 1)]
    for x, y, h, r in liste:
        D = A.Euler((z.uniform(0, 6), z.uniform(0, 6), z.uniform(0, 6))).to_matrix(); m = Vector((x, y, h)); k = (z.uniform(.7, 1.2), z.uniform(.7, 1.2), z.uniform(.5, .9)); S.dazu([m + D @ Vector([q * u for q, u in zip(v, k)]) * r * z.uniform(.8, 1.15) for v in ik], fl, s if isinstance(s, str) else s[z.randrange(len(s))])
    return S.fertig(name, 0)


def sargoffen():
    """Derselbe Sarg ohne Deckel. Darin liegt niemand, nur Steine. Ursprung Mitte Unterkante."""
    a, b = .985, .315; z = random.Random(12)
    def offen(o):  # oben kein Boden
        b = bmesh.new(); b.from_mesh(o.data); bmesh.ops.delete(b, geom=[f for f in b.faces if len(f.verts) > 8 and f.calc_center_median().z > .3], context="FACES"); b.to_mesh(o.data); b.free()
    offen(ringe("Korpus", a, b, .055, [(.020, 0), (.030, .006), (.030, .045), (.022, .060), (.004, .072), (-.006, .085), (-.004, .30), (.004, .318), (.016, .328), (.024, .340), (.024, .362), (.018, .370), (-.010, .370)], "Edelholz", n=8, kante=.5))
    offen(ringe("Futter", a, b, .055, [(-.010, .370), (-.022, .366), (-.030, .33), (-.034, .12), (-.060, .10), (-.20, .095), (-.26, .095)], "Leinen", n=8))
    offen(ringe("Messingband", a, b, .055, [(.0245, .346), (.0275, .348), (.0275, .356), (.0245, .358)], "Messing", n=8))
    for s in (-1, 1): rohr("Stange", [(-.86, s * (b + .056), .189), (.86, s * (b + .056), .189)], .0135, "Messing", weich=False, fein=3); [rohr("Arm", [(x, s * (b - .01), .235), (x, s * (b + .035), .235), (x, s * (b + .056), .195)], .0085, "Messing", fein=3) for x in (-.72, -.24, .24, .72)]
    lage = [(-.80 + .23 * i + z.uniform(-.03, .03), y + z.uniform(-.03, .03), .17, z.uniform(.085, .125)) for i in range(8) for y in (-.15, .13)] + [(-.70 + .27 * i, z.uniform(-.09, .09), .29, z.uniform(.08, .115)) for i in range(6)]
    for i, (x, y, h, r) in enumerate(lage):
        bpy.ops.mesh.primitive_ico_sphere_add(subdivisions=3, radius=1); o = bpy.context.object; e, f = [v.co.copy() for v in o.data.vertices], [tuple(p.vertices) for p in o.data.polygons]; bpy.data.objects.remove(o); k = (z.uniform(.95, 1.25), z.uniform(.8, 1.05), z.uniform(.62, .85)); w = z.uniform(0, 6)
        for j, p in enumerate(e):
            g = 1 + .22 * rauschen(p.x * 1.3 + i * 7, p.y * 1.3 + p.z, i) + .07 * rauschen(p.x * 4 + p.z * 2, p.y * 4, i + 3); q = Vector((p.x * k[0], p.y * k[1], p.z * k[2])) * r * g
            e[j] = Vector((x + q.x * math.cos(w) - q.y * math.sin(w), y + q.x * math.sin(w) + q.y * math.cos(w), h + q.z))
        netz("Feldstein", e, f, ["Stein" if i % 3 else "Kantenstein"])
def graboffen(tief=False):
    """Offenes Grab, 2,3 x 1,0 m, laengs X. Der Boden im Spiel hat kein Loch: Der Rand liegt 0,18 m hoch, die Waende laufen nach innen, unten ist es schwarz. Ursprung Mitte der Grube, Bodenhoehe.
    tief="flach": wie fuer die Kulisse mit Gestell und Gurten, aber fuer den Boden im Spiel.
    tief=True: fuer die Kulisse Raum_Friedhof, deren Wiese dort wirklich ein Loch hat. Knapp zwei Meter tief, darueber ein Gestell mit Gurten zum Hinablassen."""
    lx, ly = 1.15, .50; z = random.Random(8); innen = lambda x, y: max(abs(x) - lx, abs(y) - ly)
    def wall(x, y):  # aufgeworfener Erdrand
        d = math.hypot(max(0, abs(x) - lx - .03), max(0, abs(y) - ly - .03)); weit = .44 + .12 * rauschen(x * 1.7, y * 1.7, 4); t = min(1, d / weit); h = .166 * (1 - t) ** .55 * (1 - t * t) if d < weit else 0; rau = min(1, d / .20)
        return h * (1 + .22 * rau * rauschen(x * 5, y * 5)) + rau * (.016 * rauschen(x * 14, y * 14, 2) + .010 * rauschen(x * 31, y * 31, 5)) * (1 if t < 1 else 0) - (.03 if t >= 1 else 0)
    # Ring aus vier Streifen, innen an der Kante sauber abgestochen
    e, f = [], []; nr, m = 12, 132; umf = []
    for i in range(m):
        w = i / m * 4; k = int(w); t = w - k; ecken_ = [(lx, -ly), (lx, ly), (-lx, ly), (-lx, -ly)]; a, b = ecken_[k], ecken_[(k + 1) % 4]; umf.append((a[0] + (b[0] - a[0]) * t, a[1] + (b[1] - a[1]) * t))
    for j in range(nr + 1):
        o = .62 * (j / nr) ** 1.25
        for i, (x, y) in enumerate(umf):
            w = i / m * 4; k = int(w); n1 = Vector(((1, 0), (0, 1), (-1, 0), (0, -1))[k]); t = w - k; n0, n2 = Vector(((1, 0), (0, 1), (-1, 0), (0, -1))[k - 1]), Vector(((1, 0), (0, 1), (-1, 0), (0, -1))[(k + 1) % 4]); d = n1 + (n0 * max(0, 1 - t / .16) + n2 * max(0, (t - .84) / .16)) * .5; d = d.normalized() if d.length > 1 else d; q = Vector((x, y)) + d * o; e.append((q.x, q.y, wall(q.x, q.y)))
    f = [(j * m + i, (j + 1) * m + i, (j + 1) * m + (i + 1) % m, j * m + (i + 1) % m) for j in range(nr) for i in range(m)]; roh("Erdrand", e, f, ["Erde"])
    # Innenwaende: oben Erde, darunter immer dunkler, nach innen geneigt, damit die Grube tief wirkt
    st = [(0, .166, None), (.012, .135, "Erde"), (.030, .085, "Erdschatten"), (.075, .040, "Erdschatten"), (.16, .014, "Grube")]
    if tief is True: st = [(0, .166, None), (.006, .10, "Erde"), (.012, -.18, "Erde"), (.018, -.60, "Erde"), (.024, -1.10, "Erdschatten"), (.030, -1.60, "Erdschatten"), (.034, -1.96, "Erdschatten")]
    e = [(x - math.copysign(min(o, abs(x)), x) * (abs(x) > lx - .001) , y - math.copysign(o, y) * (abs(y) > ly - .001), h + (.012 * rauschen(x * 6, y * 6, h * 20) if 0 < k < len(st) - 1 else 0)) for k, (o, h, _) in enumerate(st) for x, y in umf]
    n = len(umf); S = Sammler(); S.e = [Vector(v) for v in e]
    for k in range(1, len(st)):
        s = st[k][2]
        if s not in S.s: S.s.append(s)
        for i in range(n): S.f.append(((k - 1) * n + i, (k - 1) * n + (i + 1) % n, k * n + (i + 1) % n, k * n + i)); S.w.append(S.s.index(s))
    S.f.append(tuple(range((len(st) - 1) * n, len(st) * n))); S.w.append(len(S.s) - 1); S.fertig("Grubenwand", 0)
    # Bohlen am Rand, Kanthoelzer quer, zwei Gurte
    for s in (-1, 1): kasten("Bohle", (.03 * s, s * (ly + .115), .195), (2.72, .21, .042), "Holz", .008, (0, 0, .008 * s)); kasten("Bohle", (s * (lx + .135), 0, .172), (.20, 1.02, .040), "Holz", .008, (0, 0, .012 * s))
    if tief:
        for s in (-1, 1):
            rohr("Gestell", [(-1.30, s * .60, .275), (1.30, s * .60, .275)], .026, "Alu", weich=False); rohr("Gestell", [(s * 1.30, -.60, .275), (s * 1.30, .60, .275)], .020, "Alu", weich=False)
            for x in (-1.30, 1.30): kasten("Getriebe", (x, s * .60, .262), (.13, .11, .11), "Alu", .014); kasten("Fussplatte", (x, s * .60, .212), (.17, .15, .012), "Stahl", .003)
            for x in (-.62, .62): rohr("Rolle", [(x - .06, s * .60, .275), (x + .06, s * .60, .275)], .036, "Leinen", weich=False); roh("Gurt", [(x + q * .036, s * y, h) for y, h in ((.600, .312), (.572, .285), (.452, .10), (.450, -1.90 if tief is True else .02)) for q in (-1, 1)], [(2 * i, 2 * i + 1, 2 * i + 3, 2 * i + 2) for i in range(3)], ["Leinen"], dick=.004)
        rohr("Kurbel", [(1.36, -.60, .275), (1.44, -.60, .275), (1.44, -.60, .45), (1.54, -.60, .45)], .011, "Stahl", weich=False)
    for x in () if tief else (-.62, .62):
        kasten("Kantholz", (x, 0, .246), (.105, 1.62, .072), "Holz", .009, (0, 0, .015 * math.copysign(1, x)))
        q = [(-1.02, .02), (-.95, .10), (-.80, .235), (-.70, .262), (-.52, .235), (-.30, .175), (0, .150), (.30, .175), (.52, .235), (.70, .262), (.80, .235), (.95, .10), (1.05, .03), (1.22, .026)]; dx = x + .16 * math.copysign(1, -x); fein_ = []
        for (a, b), (c, d) in zip(q, q[1:]): fein_ += [(a + (c - a) * i / 4, b + (d - b) * (i / 4) ** 2 * (3 - 2 * i / 4)) for i in range(4)]
        fein_.append(q[-1]); roh("Gurt", [(dx + s * .032 + .010 * math.sin(y * 3), y, h) for y, h in fein_ for s in (-1, 1)], [(2 * i, 2 * i + 1, 2 * i + 3, 2 * i + 2) for i in range(len(fein_) - 1)], ["Leinen"], dick=.005)
    # Erdhaufen daneben (+Y) mit zwei Spaten
    hx, hy = .15, 1.88; haufen = lambda x, y: max(-.04, .74 * max(0, 1 - math.hypot((x - hx) / 1.25, (y - hy) / .80)) ** .85 * (1 + .25 * rauschen(x * 2.2, y * 2.2, 9)) + .05 * rauschen(x * 5, y * 5, 3) + .018 * rauschen(x * 15, y * 15, 1) - .035)
    huegel("Haufen", hx - 1.45, hx + 1.45, hy - .98, hy + .98, 58, 40, haufen, "Erde"); klumpen = []
    for i in range(150):
        w, r = z.uniform(0, 6.3), z.uniform(.2, 1.08) ** .7; x, y = hx + 1.25 * r * math.cos(w), hy + .80 * r * math.sin(w); g = z.choice((.018, .024, .032, .045, .06)); klumpen.append((x, y, max(0, haufen(x, y)) + g * .2, g))
    for i in range(80):
        k = z.randrange(m); x, y = umf[k]; o = z.uniform(.10, .55); x += math.copysign(o, x) * (abs(x) > lx - .01); y += math.copysign(o, y) * (abs(y) > ly - .01); g = z.choice((.012, .018, .026, .034)); klumpen.append((x, y, max(0, wall(x, y)) + g * .2, g))
    brocken("Klumpen", klumpen, ("Erde", "Erde", "Erdschatten")); spaten((-.32, 1.52, haufen(-.32, 1.52) - .17), 1.9, .20); spaten((.72, 1.60, haufen(.72, 1.60) - .15), 1.25, -.16)



def grabzu():
    """Dasselbe Grab nach der Feier: zugeschaufelt, flach gewoelbt, mit Blumen darauf und einem Spaten am Fussende. Laengs X, Ursprung Mitte, Bodenhoehe."""
    z = random.Random(31)
    def hoch(x, y):
        a, b = abs(x) / 1.24, abs(y) / .60; r = (a ** 4 + b ** 4) ** .25; return -.04 if r > 1.22 else .235 * max(0, 1 - r ** 2.6) ** .75 + (.035 * max(0, 1.22 - r) / .22 if r > 1 else .035) * (1 + .5 * rauschen(x * 6, y * 6)) + .020 * rauschen(x * 9, y * 9, 2) + .012 * rauschen(x * 24, y * 24, 5) - .012
    huegel("Huegel", -1.62, 1.62, -.84, .84, 84, 48, hoch, "Erde"); klumpen = []
    for i in range(170): x, y, g = z.uniform(-1.42, 1.42), z.uniform(-.72, .72), z.choice((.012, .016, .022, .030, .040)); klumpen.append((x, y, max(0, hoch(x, y)) + g * .2, g))
    brocken("Klumpen", klumpen, ("Erde", "Erde", "Erdschatten")); S = Sammler()
    for m, (cx, cy, dreh) in enumerate(((-.62, .02, .3), (-.08, -.10, -.5), (.44, .12, .9))):  # drei Straeusse, die Stiele zeigen zum Fussende
        v = Vector((math.cos(dreh), math.sin(dreh), 0)); q = Vector((-v.y, v.x, 0))
        for i in range(26):
            p = Vector((cx, cy, 0)) + v * z.uniform(-.20, .22) + q * z.uniform(-.14, .14); p.z = hoch(p.x, p.y) + z.uniform(.012, .045); S.dazu(*gelenkblatt(p, -v * z.uniform(.5, 1) + q * z.uniform(-.7, .7) + Vector((0, 0, z.uniform(.05, .35))), Vector((0, 0, 1)), z.uniform(.09, .15), z.uniform(.026, .040)), "Gruen")
        for i in range(9):
            p = Vector((cx, cy, 0)) - v * z.uniform(-.02, .20) + q * z.uniform(-.13, .13); p.z = hoch(p.x, p.y) + z.uniform(.050, .085); rose(S, p, (Vector((0, 0, 1)) - v * z.uniform(.1, .6) + q * z.uniform(-.4, .4)).normalized(), z.uniform(.034, .044), "Rot" if (i + m) % 3 == 0 else "Weisswand", z)
    S.fertig("Straeusse")
    for cx, cy, dreh in ((-.62, .02, .3), (-.08, -.10, -.5), (.44, .12, .9)):
        for i in range(5): a = dreh + (i - 2) * .10; p = Vector((cx, cy, 0)); e = p + Vector((math.cos(a), math.sin(a), 0)) * .30; p.z, e.z = hoch(p.x, p.y) + .03, hoch(e.x, e.y) + .022; rohr("Stiel", [p, p.lerp(e, .5) + Vector((0, 0, .012)), e], .0035, "Gruen")
    spaten((1.36, .34, .02 - .15), 1.2, .14)


def sarggurt():
    """Der Sarg, wie er in den beiden Gurten des Gestells haengt"""
    sarg()
    for x in (-.62, .62): roh("Gurt", [(x + q * .036, y, h) for y, h in ((-.448, .34), (-.444, .10), (-.405, -.006), (0, -.012), (.405, -.006), (.444, .10), (.448, .34)) for q in (-1, 1)], [(2 * i, 2 * i + 1, 2 * i + 3, 2 * i + 2) for i in range(6)], ["Leinen"], dick=.004)


def laubhecke(a, b, hoch, dick, blatt=(.24, .36), dichte=9., seiten=(-1, 1), saat=5):
    """Geschnittene Hecke von a nach b: dunkler, leicht unruhiger Kern, davor Karten mit echten Blaettern wie am Baum. seiten: welche Laengsseiten Blaetter tragen (+1 liegt links der Richtung)"""
    z = random.Random(saat + int(abs(a[0] * 31 + a[1] * 17 + b[0] * 7))); p, q = Vector((*a, 0)), Vector((*b, 0)); l = (q - p).length; d = (q - p) / l; s = Vector((-d.y, d.x, 0)); d2 = dick / 2; n = max(2, int(l / .9)); welle = lambda t, h: .10 * d2 * math.sin(t * 1.7 + saat) + .07 * d2 * math.sin(t * 4.1 + h * 3)
    prof = [(-1, 0), (-1, .55), (-.93, .94), (-.6, 1), (.6, 1), (.93, .94), (1, .55), (1, 0)]; m = len(prof); punkt = lambda t, u, h: p + d * t + s * (u * (d2 - .10) + (welle(t, h) if u else 0)) + Vector((0, 0, h * (hoch - .08) + .05 * math.sin(t * 1.1 + saat) * (h > .9)))
    e = [punkt(l * i / n, u, h) for i in range(n + 1) for u, h in prof]; netz("Heckenkern", e, [(i * m + j, i * m + j + 1, (i + 1) * m + j + 1, (i + 1) * m + j) for i in range(n) for j in range(m - 1)] + [tuple(range(m)), tuple(range(n * m, n * m + m))], ["Laubkern"])
    e, f, N = [], [], []
    def karte(v, aus):
        t = z.uniform(*blatt); quer = (aus.cross(Vector((z.gauss(0, 1), z.gauss(0, 1), z.gauss(0, 1)))).normalized() + aus * z.uniform(-.45, .45)).normalized(); lang = (aus.cross(quer).normalized() + aus * z.uniform(-.25, .25)).normalized(); k = len(e)
        ecke = [v - quer * t - lang * t, v + quer * t - lang * t, v + quer * t + lang * t, v - quer * t + lang * t]; e.extend(ecke); f.append((k, k + 1, k + 2, k + 3)); N.extend([(aus * .8 + Vector((0, 0, .35)) + (w - v) * .5).normalized() for w in ecke])
    for u in seiten:
        for i in range(int(l * hoch * dichte)):
            h = ((i * .61803) % 1) * .96 + .03; t = l * (i + z.random()) / (l * hoch * dichte); rund = max(0, h - .86) / .14; karte(p + d * t + s * u * (d2 - .02 - .12 * d2 * rund + z.uniform(-.05, .05)) + s * welle(t, h) + Vector((0, 0, h * hoch)), (s * u + Vector((0, 0, rund))).normalized())
    for i in range(int(l * dick * dichte * .8)): t = l * (i + z.random()) / (l * dick * dichte * .8); karte(p + d * t + s * z.uniform(-.85, .85) * d2 + Vector((0, 0, hoch - .03 + z.uniform(-.04, .05))), Vector((0, 0, 1)))
    for t, r in ((0, -1), (l, 1)):
        for i in range(int(dick * hoch * dichte)): karte(p + d * t + s * z.uniform(-.85, .85) * d2 + Vector((0, 0, z.uniform(.05, .97) * hoch)), d * r)
    o = netz("Laub", e, f, ["Laub"]); me = o.data; u_ = me.uv_layers.new(name="UVMap")
    for w in me.loops: u_.data[w.index].uv = ((0, 0), (1, 0), (1, 1), (0, 1))[w.vertex_index % 4]
    for w in me.polygons:
        if w.normal.dot(N[w.vertices[0]]) < 0: w.flip()
    me.update(); me.normals_split_custom_set([tuple(N[w.vertex_index]) for w in me.loops])


GRUBE = (-8.4, 14.9)  # hier liegt in beiden Filmen das Grab (Blender: Y andersherum als im Spiel)
def friedhofsfeld():
    """Kulisse fuer die beiden Beerdigungen: Wiese mit echtem Loch, Grabreihen, Kiesweg, Gruft, hohe Hecke ringsum. Baeume stellt der Film dazu. Ursprung wie die Blockmitte des Nordfriedhofs, Boden bei 0."""
    z = random.Random(1904); gx, gy = GRUBE; hx, hy = .72, 1.38  # das Grab liegt laengs Y
    welle = lambda x, y: .05 * rauschen(x * .11, y * .11, 3) * min(1, max(0, math.hypot(x - gx, y - gy) - 6) / 8) - .03 * (math.hypot(x - gx, y - gy) > 7)
    xs = sorted({round(-62 + 4 * i, 3) for i in range(30)} | {gx - hx, gx + hx} | {gx - 2.4, gx + 2.4}); ys = sorted({round(-34 + 4 * i, 3) for i in range(30)} | {gy - hy, gy + hy} | {gy - 3, gy + 3}); w = len(xs)
    f = [(j * w + i, j * w + i + 1, j * w + w + i + 1, j * w + w + i) for j in range(len(ys) - 1) for i in range(w - 1) if not (gx - hx - .01 < xs[i] and xs[i + 1] < gx + hx + .01 and gy - hy - .01 < ys[j] and ys[j + 1] < gy + hy + .01)]
    roh("Wiese", [(x, y, welle(x, y)) for y in ys for x in xs], f, ["Rasen"])
    kasten("Weg", (-2.2, 12, .012), (2.2, 90, .03), "Schotter", 0); kasten("Weg", (-20, 27.4, .010), (60, 1.8, .03), "Schotter", 0)
    frei = lambda x, y: math.hypot(x - gx, y - gy) < 4.6 or abs(x + 2.2) < 2.0 or abs(y - 27.4) < 1.7 or math.hypot(x + 17.6, y - 20.1) < 2.6 or math.hypot(x + 21.5, y - 23.8) < 3.4
    def zwischen(x, y):  # freie Sicht vom Versteck zum Grab
        a, b = Vector((-19.2, 21.8)), Vector((gx, gy)); d = b - a; t = max(0, min(1, (Vector((x, y)) - a).dot(d) / d.length_squared)); return (a + d * t - Vector((x, y))).length < 1.1
    KAMERAS = (((-16.5, 18.9), (-9.2, 12.8)), ((-19.3, 21.9), (-9.0, 15.0)), ((-13.1, 18.2), (-10.7, 13.9)), ((-7.4, 11.5), (-.4, 3.2)))  # von, auf: Kameras aus Story/filme.txt, y gespiegelt
    def im_bild(x, y, a, b):  # Stein dicht an einer Sichtlinie, dahinter stoert er nicht
        a, b, p = Vector(a), Vector(b), Vector((x, y)); d = b - a; t = max(-.05, min(1, (p - a).dot(d) / d.length_squared)); return (a + d * t - p).length < 1.25
    for i in range(15):
        for j in range(17):
            x, y = -36.5 + i * 2.9 + z.uniform(-.12, .12), -6 + j * 2.55 + z.uniform(-.1, .1)
            if frei(x, y) or zwischen(x, y) or z.random() < .34: continue
            dreh, gross = z.uniform(-.06, .06), z.uniform(.86, 1.12); art = z.choice(("Rund", "Rund2", "Rund3", "Kreuz", "Kreuz2", "Stele", "Stele2"))
            if any(im_bild(x, y, a, b) for a, b in KAMERAS): continue
            stelle(lambda: grab(art), (x, y, -.03), dreh, gross)
    # Gruft einer alten Familie hinter Lucians Versteck
    def gruft():
        kasten("Stufe", (0, 0, .09), (3.5, 3.5, .20), "Stein", .02); kasten("Mauer", (0, 0, 1.45), (2.8, 2.8, 2.6), "Stein", .02); [kasten("Quaderfuge", (0, 0, .62 + .42 * i), (2.815, 2.815, .022), "Dunkel", 0) for i in range(5)]
        for a in (-1.32, 1.32):
            for b in (-1.32, 1.32): kasten("Pfeiler", (a, b, 1.45), (.34, .34, 2.6), "Stein", .02)
        kasten("Gesims", (0, 0, 2.82), (3.3, 3.3, .18), "Stein", .03); netz("Giebel", [(1.65, -1.65, 2.9), (1.65, 1.65, 2.9), (1.65, 0, 3.75), (-1.65, -1.65, 2.9), (-1.65, 1.65, 2.9), (-1.65, 0, 3.75)], [(0, 1, 2), (4, 3, 5), (1, 4, 5, 2), (3, 0, 2, 5)], ["Schiefer"], glatt=False)
        kasten("Tuer", (1.40, 0, 1.16), (.04, 1.0, 1.95), "Dunkel", .01); [rohr("Gitter_", [(1.44, -.42 + .14 * i, .24), (1.44, -.42 + .14 * i, 2.08)], .014, "Rost", weich=False) for i in range(7)]; [kasten("Riegel_", (1.44, 0, h), (.03, .98, .05), "Rost", 0) for h in (.35, 1.15, 1.95)]; kasten("Kreuz_", (1.60, 0, 4.05), (.10, .10, .80), "Stein", .01); kasten("Kreuz_", (1.60, 0, 4.18), (.10, .46, .10), "Stein", .01); schrift("FAMILIE HOLM", (1.655, 0, 2.82), .14, "Messing", math.pi / 2, .006, 1.05); kasten("Rahmen", (1.41, 0, 2.2), (.10, 1.3, .16), "Stein", .02)
        for y in (-.57, .57): kasten("Rahmen", (1.41, y, 1.16), (.10, .14, 2.0), "Stein", .02)
    stelle(gruft, (-21.5, 23.8, 0), -.45)
    for a, b, s in (((-60, -24.5), (44, -24.5), 1), ((44, 62.5), (-60, 62.5), 1), ((-60, 63), (-60, -25), 1), ((44, -25), (44, 63), 1)): laubhecke(a, b, 2.75, 1.3, (.30, .46), 6.5, (s,))


def kranz():
    """Trauerkranz auf einem Dreibein, 1,2 m hoch, zeigt nach +X. Ursprung am Boden unter der Mitte."""
    z = random.Random(21); R, r = .315, .080; M = Matrix.Translation((.045, 0, .775)) @ Matrix.Rotation(-.17, 4, "Y") @ Matrix.Rotation(math.pi / 2, 4, "Y"); D = M.to_3x3()  # Kranzebene: oertliches Z zeigt nach vorn
    e = [(M @ Vector(((R + r * .82 * math.cos(b)) * math.cos(a), (R + r * .82 * math.cos(b)) * math.sin(a), r * .82 * math.sin(b)))) for a in (math.tau * i / 32 for i in range(32)) for b in (math.tau * j / 10 for j in range(10))]; netz("Ring", e, [(i * 10 + j, ((i + 1) % 32) * 10 + j, ((i + 1) % 32) * 10 + (j + 1) % 10, i * 10 + (j + 1) % 10) for i in range(32) for j in range(10)], ["Laubkern"])
    S = Sammler()
    for i in range(620):
        a = math.tau * i / 620 + z.uniform(-.03, .03); b = z.uniform(-.5, 3.64); aus = Vector((math.cos(b) * math.cos(a), math.cos(b) * math.sin(a), math.sin(b))); lauf = Vector((-math.sin(a), math.cos(a), 0)); p = Vector(((R + r * .80 * math.cos(b)) * math.cos(a), (R + r * .80 * math.cos(b)) * math.sin(a), r * .80 * math.sin(b))); S.dazu(*gelenkblatt(M @ p, D @ (lauf * z.uniform(.7, 1.1) + aus * z.uniform(.30, .75)), D @ aus, z.uniform(.060, .098), z.uniform(.022, .034)), "Gruen")
    def bluete(a, b, g, s): aus = Vector((math.cos(b) * math.cos(a), math.cos(b) * math.sin(a), math.sin(b))); rose(S, M @ Vector(((R + r * .92 * math.cos(b)) * math.cos(a), (R + r * .92 * math.cos(b)) * math.sin(a), r * .92 * math.sin(b))), D @ aus, g, s, z)
    for i in range(27): a = math.tau * i / 27; bluete(a, math.pi / 2 + (.55, -.55, .0)[i % 3], .034 if i % 3 < 2 else .040, "Weisswand" if i % 3 < 2 else "Rot")
    S.fertig("Laub_"); un = lambda a: M @ Vector((R * math.cos(a), R * math.sin(a), r * 1.12))
    # Schleife unten: zwei Schlaufen, Knoten, zwei lange Baender mit Goldrand. Oertlich zeigt +X des Kranzes nach unten.
    k = un(0) + Vector((.022, 0, .03)); band = lambda pkt, breit, s="Samt": roh("Band_", [Vector(p) + Vector(q) * v * breit / 2 for p, q in pkt for v in (-1, 0, 1)], [(3 * i + j, 3 * i + j + 1, 3 * i + j + 4, 3 * i + j + 3) for i in range(len(pkt) - 1) for j in range(2)], [s], dick=.0022)
    for s in (-1, 1):
        band([(k + Vector((.010 + .035 * math.sin(math.pi * t) * (1 if t < .5 else 1) + .012 * math.sin(math.tau * t), s * .115 * math.sin(math.pi * t) ** .8, .028 * math.sin(math.tau * t) + .012 * math.sin(math.pi * t))), (.25 * math.cos(math.pi * t), 0, 1)) for t in (i / 14 for i in range(15))], .062)
        p = [(k + Vector((.012 + .030 * math.sin(2.6 * t) + .012 * math.sin(9 * t), s * (.012 + .105 * t + .010 * math.sin(7 * t + s)), -.40 * t)), Vector((.10, s * .97, .24 + .1 * math.sin(6 * t))).normalized()) for t in (i / 16 for i in range(17))]; band(p, .078)
        for v in (-1, 1): roh("Goldrand", [Vector(a) + Vector(b) * v * (.034 + d) + Vector((.0022, 0, 0)) for a, b in p for d in (-.0035, .0035)], [(2 * i, 2 * i + 1, 2 * i + 3, 2 * i + 2) for i in range(len(p) - 1)], ["Messing"], dick=.0012)
    kissen("Knoten", k + Vector((.022, 0, 0)), (.034, .044, .058), "Samt", eck=2.6, dicke=2.6, n=14, m=8)
    # Dreibein aus dunklem Rundstahl
    kopf_ = Vector((-.085, 0, 1.19))
    for s in (-1, 1): rohr("Bein", [kopf_ + Vector((.01, s * .015, 0)), (.02, s * .15, .55), (.10, s * .27, .008)], .0095, "Geruest", weich=False); drehteil("Fuss", [(0, .02), (.014, .018), (.016, 0), (0, 0)], (.10, s * .27, 0), (0, 0, 1), "Geruest", 10); rohr("Haken", [(.012 + .006, s * .163, .50), (.075, s * .163, .495), (.120, s * .163, .50), (.128, s * .163, .535)], .0065, "Geruest")
    rohr("Bein", [kopf_, (-.42, 0, .008)], .0095, "Geruest", weich=False); rohr("Quer", [(.018, -.163, .505), (.018, .163, .505)], .007, "Geruest", weich=False); drehteil("Kopf_", [(0, .02), (.016, .016), (.020, 0), (.016, -.02), (0, -.022)], kopf_, (0, 0, 1), "Geruest", 14)


def spiegel_x(punkte): return [(-x, z) for x, z in reversed(punkte)]


def zug():
    """Reisezugwagen, 18 x 2,9 m, laengs X. z = 0 ist die Bahnsteigkante, Schienenoberkante z = -0,82. Tuerseite bei y = 0, der Wagen liegt bis y = -2,9. Offene Tuer x -1,2 bis 0."""
    HALB, B, UN, OB = 9.0, 2.9, -.30, 2.10; Z0, Z1 = .74, 1.86; mitte = -B / 2
    # Einteilung laengs: feste Tueren an den Enden, Fenster dazwischen, in der Mitte die offene Tuer
    fen = [(.55 + i * 1.32, .55 + (i + 1) * 1.32) for i in range(5)]; felder = [("wand", -HALB + .12, -8.55), ("tuer", -8.55, -7.75), ("wand", -7.75, -7.60)] + [("fenster", -1.75 - (i + 1) * 1.17, -1.75 - i * 1.17) for i in range(4, -1, -1)] + [("wand", -1.75, -1.2), ("offen", -1.2, 0), ("wand", 0, .55)] + [("fenster", *q) for q in fen] + [("wand", 7.15, 7.75), ("tuer", 7.75, 8.55), ("wand", 8.55, HALB - .12)]
    for s in (1, -1):  # s = 1: Bahnsteigseite
        y = 0 if s == 1 else -B; vorn = (0, s, 0); lage = lambda a, b, y=y: (a, y, b); tief = lambda t: y - s * t
        for art, x0, x1 in felder:
            if art == "offen" and s == -1: art = "tuer2"
            if art in ("wand", "fenster"):
                for a, b, st in ((UN, Z0, "Zuglack"), (Z1, OB, "Zuglack")) + ((() if art == "fenster" else ((Z0, Z1, "Glanz"),))): wand("Haut_", eckig(x0, a, x1, b), [], lage, vorn, st)
                kasten("Zierstreifen", ((x0 + x1) / 2, y + s * .002, .655), (x1 - x0, .008, .045), "Zierlack", 0); kasten("Zierstreifen", ((x0 + x1) / 2, y + s * .002, .595), (x1 - x0, .008, .016), "Zierlack", 0); kasten("Zierstreifen", ((x0 + x1) / 2, y + s * .002, 1.945), (x1 - x0, .008, .022), "Zierlack", 0)
            if art == "fenster":
                loch = eckig(x0 + .07, .84, x1 - .07, 1.77, .09, 5); wand("Band_", eckig(x0, Z0, x1, Z1), [loch], lage, vorn, "Glanz", .05, "Dunkel"); wand("Scheibe_", loch, [], lambda a, b: (a, tief(.018), b), vorn, "Scheibe")
                rohr("Dichtung", [(a, y + s * .001, b) for a, b in loch + loch[:1]], .006, "Gummi", weich=False, fein=0)
                wand("Innenwand", eckig(x0, -.01, x1, 2.26), [loch], lambda a, b: (a, tief(.09), b), (0, -s, 0), "Zuginnen", .045)
                kasten("Klappfuge", ((x0 + x1) / 2, tief(.022), 1.50), (x1 - x0 - .16, .012, .022), "Glanz", 0)
            if art == "wand": wand("Innenwand", eckig(x0, -.01, x1, 2.26), [], lambda a, b: (a, tief(.09), b), (0, -s, 0), "Zuginnen")
            if art in ("tuer", "tuer2", "offen"):
                wand("Schwelle", eckig(x0, UN, x1, -.02), [], lage, vorn, "Zuglack"); wand("Sturz_", eckig(x0, 2.05, x1, OB), [], lage, vorn, "Zuglack"); kasten("Trittkante", ((x0 + x1) / 2, tief(.05), -.012), (x1 - x0, .13, .024), "Alu", .004); breit = x1 - x0; fl = 2 if art != "tuer" else 1
                for i in range(fl):  # Tuerblaetter: zu, oder nach aussen geschwenkt und zur Seite geschoben
                    b = breit / fl; a0 = x0 + i * b; off = art == "offen"; sch = (-(b + .04) if i == 0 else b + .04) if off else 0; ya = y + s * .058 if off else y - s * .022; a0 += sch; loch = eckig(a0 + b * .22, .78, a0 + b * .78, 1.82, .07, 4)
                    blatt_ = eckig(a0 + .006, .0, a0 + b - .006, 2.045, .03, 3); la = lambda a, b2, ya=ya: (a, ya, b2); wand("Blatt_", blatt_, [loch], la, vorn, "Zuglack", .035, "Dunkel"); wand("Blattinnen", blatt_, [loch], lambda a, b2, ya=ya: (a, ya - s * .036, b2), (0, -s, 0), "Zuginnen"); wand("Scheibe_", loch, [], lambda a, b2, ya=ya: (a, ya - s * .015, b2), vorn, "Scheibe")
                    k = len(blatt_); r = [Vector((a, ya, c)) for a, c in blatt_]; netz("Blattrand", r + [q - Vector((0, s * .036, 0)) for q in r], [(j, (j + 1) % k, k + (j + 1) % k, k + j) for j in range(k)], ["Gummi"], glatt=False); kasten("Zierstreifen", (a0 + b / 2, ya + s * .002, .655), (b - .014, .008, .045), "Zierlack", 0); kasten("Zierstreifen", (a0 + b / 2, ya + s * .002, .595), (b - .014, .008, .016), "Zierlack", 0)
                for x in (x0, x1): kasten("Laibung", (x, tief(.045), 1.02), (.018, .10, 2.08), "Gummi", .003)
                kasten("Laibung", ((x0 + x1) / 2, tief(.045), 2.052), (breit, .10, .018), "Gummi", .003)
                wand("Innensturz", eckig(x0, 2.05, x1, 2.26), [], lambda a, b: (a, tief(.092), b), (0, -s, 0), "Zuginnen")
                kn = x1 + .11 if art != "tuer" else x0 - .09; drehteil("Taster", [(0, .012), (.020, .011), (.026, .006), (.032, .006), (.034, 0)], (kn, y, 1.12), vorn, "Alu", 18); drehteil("Tasterlicht", [(0, .014), (.013, .0135), (.016, .011)], (kn, y, 1.12), vorn, "Ampelgruen", 14, sicht=1)
                kasten("Tuerlicht", ((x0 + x1) / 2, y + s * .004, 2.075), (breit * .6, .014, .018), "Laternenlicht", .003)
    # Dach und Kanten: Querschnitt von der Regenrinne bis zum First
    halbprofil = [(1.45, OB), (1.447, 2.17), (1.425, 2.30), (1.36, 2.45), (1.24, 2.58), (1.05, 2.69), (.80, 2.775), (.50, 2.83), (.20, 2.852), (0, 2.855)]; prof = halbprofil + [(-a, b) for a, b in reversed(halbprofil[:-1])]; n = len(prof); st = [(-HALB, .955), (-HALB + .04, .982), (-HALB + .12, 1), (HALB - .12, 1), (HALB - .04, .982), (HALB, .955)]
    sk = lambda a, b, k: (mitte + a * k, 1.0 + (b - 1.0) * k)
    roh("Dach_", [(x, *sk(a, b, k)) for x, k in st for a, b in prof], [(i * n + j, i * n + j + 1, (i + 1) * n + j + 1, (i + 1) * n + j) for i in range(5) for j in range(n - 1)], ["Dachgrau"])
    roh("Schuerze", [(x, *sk(a, b, k)) for x, k in st for a, b in ((-1.45, OB), (-1.45, UN))], [(i * 2 + 0, i * 2 + 1, i * 2 + 3, i * 2 + 2) for i in (0, 1, 3, 4)], ["Zuglack"]); roh("Schuerze", [(x, *sk(a, b, k)) for x, k in st for a, b in ((1.45, UN), (1.45, OB))], [(i * 2 + 0, i * 2 + 1, i * 2 + 3, i * 2 + 2) for i in (0, 1, 3, 4)], ["Zuglack"])
    for s in (-1, 1): rohr("Regenrinne", [(-HALB + .1, mitte + s * 1.452, OB + .01), (HALB - .1, mitte + s * 1.452, OB + .01)], .014, "Dachgrau", weich=False)
    for i in range(12): x = -8.2 + i * 1.49; rohr("Sicke", [(x, mitte + a * 1.0, b + .004) for a, b in prof[3:-3]], .009, "Dachgrau", weich=False, fein=0)
    for x, l in ((-5.4, 2.3), (4.9, 2.3), (-1.2, 1.2)):
        kasten("Klima", (x, mitte, 2.93), (l, 1.35, .24), "Dachgrau", .05)
        for i in range(2 if l > 2 else 1): xx = x + (i - .5) * 1.05 * (l > 2); drehteil("Luefter", [(.30, 0), (.31, .02), (.27, .025), (.26, .005)], (xx, mitte, 3.05), (0, 0, 1), "Dunkel", 24); [kasten("Gitter", (xx, mitte + (j - 3) * .075, 3.058), (.50 - .02 * (j - 3) ** 2, .012, .012), "Alu", 0) for j in range(7)]
    # Stirnseiten: geschlossen, Uebergang mit Faltenbalg, Schlusslichter, Puffer, Kupplung
    um = [(1.45, UN)] + halbprofil + [(-a, b) for a, b in reversed(halbprofil[:-1])] + [(-1.45, UN)]
    for s in (-1, 1):
        x = s * HALB; tuer_ = eckig(-.42 + mitte, .0, .42 + mitte, 2.02, .05, 3); wand("Stirn", [sk(a, b, .955) for a, b in um], [tuer_], lambda a, b: (x, a, b), (s, 0, 0), "Zuglack", .06, "Dunkel"); wand("Stirntuer", tuer_, [eckig(mitte - .24, 1.0, mitte + .24, 1.75, .05, 3)], lambda a, b: (x - s * .06, a, b), (s, 0, 0), "Dunkel"); wand("Scheibe_", eckig(mitte - .24, 1.0, mitte + .24, 1.75, .05, 3), [], lambda a, b: (x - s * .065, a, b), (s, 0, 0), "Glanz")
        wand("Innenstirn", [(-B + .09, 0), (-.09, 0), (-.09, 2.25), (-B + .09, 2.25)], [], lambda a, b: (x - s * .10, a, b), (-s, 0, 0), "Zuginnen")
        for i in range(6):  # Balg aus Gummiwulsten
            o, d = (0, .035)[i % 2], x + s * (.02 + i * .045); r = [(d, a, b) for a, b in eckig(mitte - .56 - o, -.12 - o, mitte + .56 + o, 2.18 + o, .12, 4)]; rohr("Balg", r + r[:1], .034, "Gummi", weich=False, fein=1)
        kasten("Balgrahmen", (x + s * .27, mitte - .60, 1.03), (.05, .07, 2.36), "Dunkel", .01); kasten("Balgrahmen", (x + s * .27, mitte + .60, 1.03), (.05, .07, 2.36), "Dunkel", .01); kasten("Balgrahmen", (x + s * .27, mitte, 2.20), (.05, 1.27, .07), "Dunkel", .01); kasten("Uebergangsblech", (x + s * .15, mitte, -.04), (.34, .92, .025), "Alu", .004)
        for t in (-1, 1):
            q = mitte + t * 1.02; kasten("Lampengehaeuse", (x + s * .012, q, .33), (.05, .34, .15), "Glanz", .02); drehteil("Schlusslicht", [(0, .016), (.045, .012), (.052, 0)], (x + s * .036, q + t * .075, .33), (s, 0, 0), "Ruecklicht", 20); drehteil("Stirnlicht", [(0, .012), (.045, .010), (.052, 0)], (x + s * .036, q - t * .075, .33), (s, 0, 0), "Alu", 20)
            drehteil("Puffer", [(.075, 0), (.075, .20), (.055, .21), (.055, .34), (.19, .36), (.205, .375), (.20, .392), (.10, .405), (0, .408)], (x, mitte + t * .88, -.16), (s, 0, 0), "Dunkel", 22); rohr("Griff", [(x + s * .01, mitte + t * 1.27, .85), (x + s * .065, mitte + t * 1.27, .87), (x + s * .065, mitte + t * 1.27, 1.55), (x + s * .01, mitte + t * 1.27, 1.57)], .013, "Alu", weich=False)
        kasten("Kupplung", (x + s * .16, mitte, -.24), (.40, .16, .17), "Geruest", .03); rohr("Schlauch", [(x, mitte + .32, -.22), (x + s * .16, mitte + .34, -.40), (x + s * .26, mitte + .24, -.36)], .022, "Gummi")
    # Innenraum: Boden, Decke mit Lichtband, Trennwaende, Sitze
    ix = 7.65; kasten("Fussboden", (0, mitte, -.03), (2 * HALB - .3, B - .16, .06), "Zugboden", 0); kasten("Innendecke", (0, mitte, 2.27), (2 * HALB - .3, B - .1, .04), "Zuginnen", 0)
    for s in (-1, 1):
        for x0, x1 in ((-ix, -1.80), (.60, ix)): kasten("Lichtband", ((x0 + x1) / 2, mitte + s * .42, 2.243), (x1 - x0, .11, .014), "Laternenlicht", 0); kasten("Ablage", ((x0 + x1) / 2, mitte + s * 1.14, 1.93), (x1 - x0, .36, .022), "Alu", .006); rohr("Ablagerohr", [(x0, mitte + s * .95, 1.945), (x1, mitte + s * .95, 1.945)], .012, "Alu", weich=False, fein=1)
    for x, nach in ((-1.78, (-1.78, 1)), (.58, (.58, -1)), (-ix - .02, None), (ix + .02, None)):  # Trennwaende mit Durchgang, am Vorraum eine Glastuer
        g = [(mitte - .40, .02), (mitte + .40, .02), (mitte + .40, 2.02), (mitte - .40, 2.02)]
        for v in (-1, 1): wand("Trennwand", [(-B + .09, 0), (-.09, 0), (-.09, 2.25), (-B + .09, 2.25)], [g] if nach else [], lambda a, b: (x + v * .02, a, b), (v, 0, 0), "Zuginnen")
        if nach:
            for t in (-1, 1): kasten("Zarge_", (x, mitte + t * .40, 1.02), (.055, .035, 2.02), "Alu", .004)
            kasten("Zarge_", (x, mitte, 2.03), (.055, .835, .035), "Alu", .004); kasten("Zarge_", (x, mitte, .012), (.055, .835, .026), "Alu", .004); kasten("Glastuer", (x, mitte, 1.02), (.012, .76, 1.96), "Glas", 0); kasten("Tuergriff", (x + nach[1] * .03, mitte + .28, 1.05), (.03, .025, .42), "Alu", .008)
    # Vorraum: Haltestangen, helle Deckenleuchte, Hinweistafel, Abfallklappe, gegenueber die geschlossene Tuer
    kasten("Vorraumlicht", (-.6, mitte + .35, 2.243), (1.5, .30, .014), "Laternenlicht", 0); kasten("Vorraumlicht", (-.6, mitte - .75, 2.243), (1.5, .16, .014), "Laternenlicht", 0)
    for x, v in ((-1.755, 1), (.555, -1)): rohr("Haltestange", [(x, -.30, .72), (x + v * .06, -.30, .75), (x + v * .06, -.30, 1.65), (x, -.30, 1.68)], .015, "Zierlack", weich=False); kasten("Tafel", (x, -.62, 1.48), (.012, .34, .48), "Weisswand", .003); kasten("Tafelkopf", (x + v * .008, -.62, 1.66), (.006, .30, .08), "Blauschild", 0); kasten("Klappsitz", (x + v * .05, -.66, .62), (.07, .42, .40), "Zugsitz", .02)
    rohr("Mittelstange", [(-.6, mitte + .1, .0), (-.6, mitte + .1, 2.26)], .017, "Zierlack", weich=False)
    def sitz(x, y, v):
        kasten("Polster_", (x, y, .43), (.46, .44, .13), "Zugsitz", .035, (0, -.05 * v, 0), stufen=1); kasten("Rueckenteil", (x - v * .235, y, .83), (.11, .44, .74), "Zugsitz", .04, (0, -.14 * v, 0), stufen=1); kasten("Kopfteil", (x - v * .285, y, 1.24), (.10, .30, .17), "Weisswand", .035, (0, -.14 * v, 0), stufen=1); kasten("Sockel_", (x, y, .19), (.30, .30, .38), "Dunkel", 0)
    for x0, zahl, v in ((-7.05, 6, 1), (1.20, 7, -1)):
        for i in range(zahl):
            for y in (-.36, -.82, -2.08, -2.54): sitz(x0 + i * .92, y, v)
    # Unterboden, Drehgestelle, Geraetekaesten
    kasten("Traeger_", (0, mitte, -.20), (2 * HALB - .5, 2.5, .26), "Dunkel", 0)
    for x, l in ((-2.6, 2.0), (0, 1.8), (2.7, 2.2)):
        for t in (-1, 1): kasten("Geraetekasten", (x, mitte + t * .82, -.48), (l, .72, .32), "Geruest", .02); [kasten("Rippe_", (x + (i - 2) * l / 5.5, mitte + t * 1.185, -.48), (.05, .012, .24), "Dunkel", 0) for i in range(5)]
    for bx in (-6.1, 6.1):
        for t in (-1, 1):
            y = mitte + t * 1.02; kasten("Rahmen_", (bx, y, -.36), (2.5, .12, .15), "Geruest", .03); kasten("Rahmen_", (bx, y, -.45), (.9, .12, .14), "Geruest", .03); drehteil("Feder", [(.09, -.12), (.13, -.09), (.10, -.05), (.13, -.01), (.10, .03), (.13, .07), (.09, .10)], (bx, y, -.28), (0, 0, 1), "Gummi", 16)
            for ax in (-1.05, 1.05):
                drehteil("Rad_", [(0, -.05), (.13, -.05), (.15, -.02), (.33, -.02), (.355, -.06), (.385, -.06), (.392, .05), (.425, .055), (.425, .085), (.35, .085), (.33, .03), (.15, .03), (.13, .07), (0, .07)], (bx + ax, mitte + t * .765, -.82 + .39), (0, -t, 0), "Stahl", 32); drehteil("Lager", [(0, .10), (.075, .095), (.095, .07), (.11, -.02)], (bx + ax, y + t * .03, -.43), (0, t, 0), "Geruest", 18); rohr("Schwinge", [(bx + ax, y + t * .06, -.43), (bx + ax * .55, y + t * .06, -.52)], .035, "Geruest", weich=False)
        for ax in (-1.05, 1.05): rohr("Achse", [(bx + ax, mitte - 1.05, -.43), (bx + ax, mitte + 1.05, -.43)], .07, "Stahl", weich=False)


SCHRIFT = os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "Content", "Schriften", "LibreFranklinFett.ttf")


def schrift(text, ort, hoch, s, dreh=0.0, tief=.006, luft=1.0):
    """Buchstaben als Koerper, Mitte bei ort. dreh = 0: lesbar von -Y aus, pi: von +Y aus"""
    c = bpy.data.curves.new("Schrift", "FONT"); c.body = text; c.font = bpy.data.fonts.load(SCHRIFT, check_existing=True); c.size = hoch / .72; c.align_x = "CENTER"; c.align_y = "CENTER"; c.extrude = tief / 2; c.resolution_u = 1; c.space_character = luft; c.materials.append(A.stoff(s))
    o = bpy.data.objects.new("Schrift", c); bpy.context.scene.collection.objects.link(o); o.matrix_world = Matrix.Translation(ort) @ Matrix.Rotation(dreh, 4, "Z") @ Matrix.Rotation(math.pi / 2, 4, "X"); return o


def uhr(ort, vorn, r=.30, zeit=(23, 52)):
    """Bahnhofsuhr, Scheibe von hinten beleuchtet"""
    v = Vector(vorn); o = Vector(ort); re = Vector((0, 0, 1)).cross(v); P = lambda w, q, t: o + (re * math.sin(w) + Vector((0, 0, math.cos(w)))) * q + v * t
    drehteil("Uhrgehaeuse", [(r * .96, .035), (r * 1.02, .040), (r * 1.07, .025), (r * 1.07, -.05), (r * .9, -.07), (0, -.07)], o, v, "Dunkel", 40); drehteil("Zifferblatt", [(0, .026), (r * .97, .026)], o, v, "Zifferblatt", 40, sicht=1)
    def strich(w, q0, q1, b, t, s="Dunkel"): n = (P(w, 1, 0) - P(w, 0, 0)).cross(v) * b / 2; roh("Strich", [P(w, q0, t) - n, P(w, q0, t) + n, P(w, q1, t) + n * .75, P(w, q1, t) - n * .75], [(0, 1, 2, 3)] if (P(w, q1, t) - P(w, q0, t)).cross(n).dot(v) < 0 else [(3, 2, 1, 0)], [s], glatt=False)
    for i in range(12): strich(math.tau * i / 12, r * (.72 if i % 3 == 0 else .78), r * .90, r * (.075 if i % 3 == 0 else .045), .028)
    h, m = zeit; strich(math.tau * (h % 12 + m / 60) / 12, -r * .14, r * .52, r * .085, .031); strich(math.tau * m / 60, -r * .16, r * .80, r * .060, .034); drehteil("Nabe_", [(0, .040), (r * .06, .038), (r * .07, .028)], o, v, "Rot", 16, sicht=1)


def pendellampe(x, y, z, dach):
    """Haengende Emaillelampe, Unterkante des Schirms bei z"""
    rohr("Pendel", [(x, y, dach), (x, y, z + .22)], .010, "Geruest", weich=False); drehteil("Emailleschirm", [(.045, z + .24), (.052, z + .20), (.060, z + .15), (.13, z + .11), (.21, z + .045), (.225, z), (.215, z + .004), (.20, z + .042), (.12, z + .10), (.045, z + .13)], (x, y, 0), (0, 0, 1), "Gruen", 24); drehteil("Birne_", [(.03, z + .12), (.050, z + .075), (.062, z + .035), (.050, z), (.022, z - .018), (0, z - .021)], (x, y, 0), (0, 0, 1), "Laternenlicht", 14)


def bahnsteig():
    """Bahnsteig bei Nacht als Buehne: x -13 bis 13, y 0,1 bis 7, Oberkante z = 0. Davor das Gleis (Mitte y = -1,45, passt zu SM_Zug), gegenueber eine Mauer. Ueber dem Gleis offen."""
    L = 13.0; z = random.Random(4); K = .10
    # Boden: Platten, Kante aus Stein, Leitstreifen, helle Sicherheitslinie
    kasten("Belag", (0, (K + .34 + 7.0) / 2, -.10), (2 * L, 7.0 - K - .34, .20), "Platten", 0)
    for i in range(20): x = -L + 1.3 * (i + .5); kasten("Kantstein", (x, K + .17, -.12), (1.292, .335, .24), "Kantstein", .012)
    kasten("Stuetzmauer", (0, .32, -.66), (2 * L, .16, .90), "Backstein", 0); kasten("Linie", (0, .78, .0), (2 * L, .10, .006), "Weisswand", 0)
    for j in range(4): kasten("Leitstreifen", (0, .92 + j * .055, .001), (2 * L, .026, .010), "Kantstein", .003, stufen=1)
    # Gleis: Schotter, Betonschwellen, Schienen
    gleis = lambda x, y: -1.0 + .045 * rauschen(x * 1.3, y * 1.3) + .022 * rauschen(x * 6, y * 6, 2) + (.05 * math.exp(-((y + 1.45) / 1.6) ** 6)) - .10 * max(0, -y - 3.1); huegel("Schotterbett", -L, L, -4.0, .30, 130, 24, gleis, "Schotter")
    brocken("Schottersteine", [(x, y, gleis(x, y) + .012, z.uniform(.022, .042)) for x, y in ((z.uniform(-L + .1, L - .1), z.uniform(-3.6, .2)) for _ in range(330))], ("Schotter", "Schotter", "Kantstein"))
    for i in range(40): kasten("Schwelle_", (-L + .65 * (i + .5), -1.45, -.985), (.25, 2.5, .10), "Kantstein", .02, stufen=1)
    p = [(-.070, 0), (.070, 0), (.068, .012), (.014, .030), (.010, .045), (.010, .105), (.036, .118), (.037, .148), (.030, .155), (-.030, .155), (-.037, .148), (-.036, .118), (-.010, .105), (-.010, .045), (-.014, .030), (-.068, .012)]; n = len(p)
    for s in (-1, 1):
        y = -1.45 + s * .7525; netz("Schiene_", [(x, y + a, -.975 + b) for x in (-L, L) for a, b in p], [(i, (i + 1) % n, n + (i + 1) % n, n + i) for i in range(n)] + [tuple(range(n)), tuple(range(n, 2 * n))], ["Rost"], glatt=False); kasten("Fahrspiegel", (0, y, -.8185), (2 * L, .052, .003), "Alu", 0)
        for i in range(40):
            for t in (-1, 1): kasten("Klemme", (-L + .65 * (i + .5), y + t * .085, -.93), (.07, .05, .035), "Geruest", 0)
    # Mauer gegenueber mit Pfeilern, Plakaten und Lampen
    kasten("Mauer", (0, -4.20, .75), (2 * L, .40, 3.9), "Backstein", 0); kasten("Mauersockel", (0, -3.97, -.72), (2 * L, .10, .60), "Stein", .02); kasten("Mauerkrone", (0, -4.18, 2.76), (2 * L, .56, .13), "Stein", .025)
    for i in range(6): x = -12.5 + 5.0 * i; kasten("Pfeiler_", (x, -3.96, .75), (.56, .14, 3.7), "Backstein", 0); kasten("Pfeilerkopf", (x, -3.95, 2.56), (.68, .22, .12), "Stein", .02)
    for i, x in enumerate((-10.0, -5.0, 5.0, 10.0)):
        for d in (-.82, .82): kasten("Plakatrahmen", (x + d, -3.985, .92), (1.34, .06, 1.98), "Alu", .012); kasten("Plakatgrund", (x + d, -3.955, .92), (1.24, .02, 1.88), "Dunkel", 0); w, y = .60, -3.942; bogen("Plakat", (x + d + w, y, .02), (x + d - w, y, .02), (x + d - w, y, 1.82), (x + d + w, y, 1.82), (i * 2 + (d > 0)) % 8)
        rohr("Mauerarm", [(x, -4.0, 2.42), (x, -3.75, 2.52), (x, -3.52, 2.46)], .016, "Geruest"); drehteil("Mauerschirm", [(.03, 2.47), (.05, 2.44), (.16, 2.36), (.17, 2.33), (.155, 2.335), (.04, 2.42)], (x, -3.52, 0), (0, 0, 1), "Gruen", 24); drehteil("Birne_", [(.02, 2.42), (.042, 2.38), (.045, 2.35), (.025, 2.32), (0, 2.315)], (x, -3.52, 0), (0, 0, 1), "Laternenlicht", 16)
    kasten("Namenstafel", (0, -3.95, 1.25), (3.7, .05, .74), "Blauschild", .012); kasten("Tafelrand", (0, -3.965, 1.25), (3.80, .05, .84), "Weisswand", .012); schrift("PORT HALDEN", (0, -3.921, 1.25), .36, "Weisswand", math.pi, .010, 1.05)
    # Bahnhofswand: Backstein mit Rundbogenfenstern und Tuer
    hoch = 4.6; bogenloch = lambda x, b, u, o: [(x - b, u), (x + b, u)] + [(x + b * math.cos(w), o + b * .72 * math.sin(w)) for w in (math.pi * i / 14 for i in range(15))]; fx = (-10.6, -7.2, -3.8, 3.8, 7.2, 10.6); tb = 1.02
    fenster_ = [bogenloch(x, .78, .95, 2.35) for x in fx]; tuerloch = bogenloch(0, tb, 0, 2.45); wand("Bahnhofswand", eckig(-L, 0, L, hoch), fenster_ + [tuerloch], lambda a, b: (a, 7.0, b), (0, -1, 0), "Backstein", .24, "Stein")
    for x0, x1 in [(-L, -tb - .16), (tb + .16, L)]: kasten("Sockel_", ((x0 + x1) / 2, 6.955, .24), (x1 - x0, .09, .48), "Stein", .018); kasten("Sockelgesims", ((x0 + x1) / 2, 6.93, .50), (x1 - x0, .14, .05), "Stein", .012)
    kasten("Gurtgesims", (0, 6.94, 3.42), (2 * L, .12, .12), "Stein", .02); kasten("Traufe", (0, 6.90, hoch - .06), (2 * L, .20, .16), "Stein", .03); S = Sammler()
    for x, b, u, o in [(x, .78, .95, 2.35) for x in fx] + [(0, tb, 0, 2.45)]:  # Gewaende und Bogensteine
        for k in range(9):
            w0, w1 = math.pi * k / 9 + .015, math.pi * (k + 1) / 9 - .015; g = .30 if k == 4 else .20; v = [(x + q * math.cos(w), 6.94 if k == 4 else 6.955, o + (q - b * .28) * math.sin(w)) for q, w in ((b, w0), (b, w1), (b + g, w1), (b + g, w0))]; e = v + [(a, 7.01, c) for a, _, c in v]; f_ = [(3, 2, 1, 0), (0, 1, 5, 4), (1, 2, 6, 5), (2, 3, 7, 6), (3, 0, 4, 7)]; netz("Bogenstein", e + [], f_ + [(4, 5, 6, 7)], ["Stein"], glatt=False, mods=[("BEVEL", dict(width=.008, segments=1))])
        for s in (-1, 1): kasten("Gewaende_", (x + s * (b + .08), 6.965, (u + o) / 2), (.16, .09, o - u), "Stein", .012)
        if u: kasten("Fensterbank_", (x, 6.92, u - .045), (2 * b + .42, .22, .09), "Stein", .016)
    for i, x in enumerate(fx):  # Sprossen, dahinter ein heller Raum mit Vorhang oder Rollo
        for a in (-.75, -.26, .26, .75): kasten("Sprosse_", (x + a, 7.13, 1.86 - .09 * (abs(a) > .5)), (.05 if abs(a) > .5 else .032, .05, 1.86 + (0 if abs(a) > .5 else .06) - .25 * (abs(a) > .5)), "Gruen", 0)
        for h in (.98, 1.42, 1.90, 2.36): kasten("Sprosse_", (x, 7.13, h), (1.54, .05, .055 if h in (.98, 2.36) else .032), "Gruen", 0)
        wand("Fensterschein", bogenloch(x, .80, .92, 2.36), [], lambda a, b: (a, 7.20, b), (0, -1, 0), "Fensterlicht")
        if i % 3 != 1: kasten("Rollo", (x, 7.17, 2.62 - .30 * (i % 2)), (1.54, .015, .80 + .3 * (i % 2)), "Leinen", 0)
        else: kasten("Schrankschatten", (x + .35, 7.18, 1.45), (.55, .01, 1.05), "Dunkel", 0); kasten("Tischschatten", (x - .35, 7.18, 1.08), (.7, .01, .30), "Dunkel", 0)
    for s in (-1, 1):  # Fluegeltuer mit Glas
        x = s * .49; wand("Tuerfluegel", eckig(x - .48, .01, x + .48, 2.30), [eckig(x - .33, 1.05, x + .33, 2.14, .02, 2)], lambda a, b: (a, 7.10, b), (0, -1, 0), "Gruen", .04); kasten("Tuerfuellung", (x, 7.095, .55), (.66, .02, .72), "Gruen", .010); kasten("Trittblech", (x, 7.095, .11), (.86, .012, .17), "Messing", .003); wand("Tuerschein", eckig(x - .34, 1.04, x + .34, 2.15), [], lambda a, b: (a, 7.135, b), (0, -1, 0), "Fensterlicht"); rohr("Tuerstange", [(s * .10, 7.10, .95), (s * .10, 7.04, .98), (s * .10, 7.04, 1.32), (s * .10, 7.10, 1.35)], .013, "Messing", weich=False); kasten("Sprosse_", (x, 7.12, 1.60), (.66, .03, .028), "Gruen", 0)
    kasten("Kaempfer", (0, 7.10, 2.37), (2.02, .08, .12), "Gruen", .01); wand("Oberlicht", bogenloch(0, 1.0, 2.42, 2.45), [], lambda a, b: (a, 7.15, b), (0, -1, 0), "Fensterlicht"); [rohr("Strahl_", [(0, 7.12, 2.44), (math.cos(w) * 1.0, 7.12, 2.45 + .72 * math.sin(w))], .014, "Gruen", weich=False) for w in (math.pi * .2, math.pi * .4, math.pi * .6, math.pi * .8)]
    for s in (-1, 1): rohr("Wandarm", [(s * 1.62, 7.0, 2.25), (s * 1.62, 6.82, 2.32), (s * 1.62, 6.76, 2.18)], .013, "Geruest"); drehteil("Kugelleuchte", [(.03, 2.20), (.09, 2.15), (.115, 2.06), (.09, 1.97), (0, 1.94)], (s * 1.62, 6.76, 0), (0, 0, 1), "Lampenschirm", 24)
    kasten("Wartesaalschild", (0, 6.90, 3.62), (2.0, .04, .30), "Blauschild", .008); schrift("WAITING ROOM", (0, 6.877, 3.62), .15, "Weisswand", 0, .006, 1.05)
    # Vordach: Stuetzen, Traeger, Pfetten, Glas und Blech. Unterkante 3,60 m.
    U = 3.60; sx = (-9.6, -3.2, 3.2, 9.6); sy = 4.35; vorn_ = 1.05
    for x in sx:
        drehteil("Stuetze_", [(.0, .0), (.17, 0), (.17, .03), (.125, .05), (.115, .30), (.13, .32), (.13, .35), (.085, .39), (.078, 1.2), (.072, 3.02), (.10, 3.05), (.10, 3.10), (.075, 3.14), (.075, U + .04)], (x, sy, 0), (0, 0, 1), "Gruen", 24)
        for t, l in ((-1, sy - vorn_ - .3), (1, 7.0 - sy - .2)): rohr("Knagge", [(x, sy + t * .06, 2.72), (x, sy + t * min(1.0, l * .35), 3.12), (x, sy + t * min(1.9, l * .7), U + .03)], .030, "Gruen")
        for t in (-1, 1): rohr("Knagge", [(x + t * .06, sy, 2.85), (x + t * .42, sy, 3.25), (x + t * .95, sy, U + .03)], .024, "Gruen")
    for i in range(9): x = -12.8 + 3.2 * i; kasten("Binder", (x, (vorn_ + 7.0) / 2, U + .09), (.075, 7.0 - vorn_, .18), "Gruen", .008); kasten("Gurt_", (x, (vorn_ + 7.0) / 2, U + .008), (.15, 7.0 - vorn_, .016), "Gruen", 0)
    for y in (sy,): kasten("Laengstraeger", (0, y, U + .07), (2 * L, .12, .14), "Gruen", .008)
    for j in range(8): y = vorn_ + .10 + j * (6.8 - vorn_) / 7; kasten("Pfette_", (0, y, U + .20), (2 * L, .045, .06), "Gruen", 0)
    for i in range(32):  # Sprossen des Glasdachs
        if i % 4: kasten("Dachsprosse", (-12.8 + .8 * i, 3.15, U + .235), (.03, 4.0, .03), "Gruen", 0)
    kasten("Glasdach", (0, 3.15, U + .26), (2 * L, 4.05, .012), "Scheibe", 0); kasten("Blechdach", (0, 6.10, U + .27), (2 * L, 1.90, .03), "Dachgrau", 0); kasten("Dachrinne", (0, vorn_ - .03, U + .17), (2 * L, .14, .17), "Dachgrau", .03); kasten("Dachkante_", (0, vorn_ - .105, U + .10), (2 * L, .02, .32), "Gruen", .004)
    for i in range(80): netz("Zackenbrett", [(-L + .325 * i + a, vorn_ - .105 + b, U + c) for b in (-.008, .008) for a, c in ((.01, -.05), (.315, -.05), (.315, -.10), (.1625, -.19), (.01, -.10))], [(0, 1, 2, 3, 4), (5, 6, 7, 8, 9)] + [(k, (k + 1) % 5, 5 + (k + 1) % 5, 5 + k) for k in range(5)], ["Gruen"], glatt=False)
    for x in (-8.2, -4.9, -1.95, 1.95, 4.9, 8.2): pendellampe(x, 2.55, 2.86, U + .03)
    for x in (-6.4, -2.2, 2.2, 6.4): pendellampe(x, 5.55, 2.86, U + .03)
    # Schild, Uhr, Baenke, Muelleimer, Fahrkartenautomat
    for x in (-1.3, 1.3): rohr("Schildkette", [(x, 3.55, U + .03), (x, 3.55, 3.29)], .008, "Geruest", weich=False)
    kasten("Stationsschild", (0, 3.55, 3.05), (3.2, .07, .48), "Blauschild", .015); kasten("Schildrand", (0, 3.55, 3.05), (3.25, .055, .53), "Weisswand", .012); schrift("PORT HALDEN", (0, 3.512, 3.05), .25, "Weisswand", 0, .008, 1.06); schrift("PORT HALDEN", (0, 3.588, 3.05), .25, "Weisswand", math.pi, .008, 1.06)
    for s in (-1, 1): uhr((-5.6 + s * .06, 2.95, 3.02), (s, 0, 0), .27)
    rohr("Uhrhalter", [(-5.6, 2.95, U + .03), (-5.6, 2.95, 3.28)], .018, "Dunkel", weich=False); uhr((5.5, 6.93, 2.72), (0, -1, 0), .33)
    for x in (-5.5, 5.5): stelle(bank, (x, 6.30, 0), -math.pi / 2)
    stelle(tonne, (-3.85, 6.45, 0), .4); stelle(tonne, (3.85, 6.45, 0), 1.4)
    ax, ay = 8.95, 6.55; kasten("Automat_", (ax, ay, .98), (.86, .58, 1.84), "Dunkel", .04); kasten("Automatfuss", (ax, ay, .04), (.90, .62, .08), "Alu", .01); kasten("Automatfront", (ax, ay - .292, 1.02), (.76, .012, 1.60), "Zuglack", .006); kasten("Automatkopf", (ax, ay - .30, 1.74), (.76, .02, .18), "Blauschild", .006); schrift("TICKETS", (ax, ay - .313, 1.74), .095, "Weisswand", 0, .005, 1.05)
    kasten("Bildschirmrand", (ax - .10, ay - .305, 1.36), (.46, .02, .36), "Glanz", .01, (.0, 0, 0)); kasten("Bildschirm", (ax - .10, ay - .3165, 1.36), (.40, .004, .30), "Anzeige", 0); [kasten("Zeile_", (ax - .10 - .02 * (j % 2), ay - .3195, 1.45 - j * .055), (.30 - .05 * (j % 2), .002, .022), "Dunkel", 0) for j in range(4)]
    kasten("Kartenschlitz", (ax + .24, ay - .305, 1.36), (.11, .02, .10), "Alu", .008); kasten("Schlitz_", (ax + .24, ay - .3165, 1.36), (.075, .003, .008), "Dunkel", 0); kasten("Ausgabefach", (ax - .06, ay - .300, .72), (.40, .02, .20), "Alu", .008); kasten("Ausgabeklappe", (ax - .06, ay - .312, .72), (.34, .006, .14), "Glanz", .004)
    for i in range(12): kasten("Taste_", (ax + .20 + (i % 3) * .042, ay - .304, 1.20 - (i // 3) * .042), (.032, .016, .032), "Alu", .003, stufen=1)


def container(m, s, tuer_=False):
    """Seecontainer 6,06 x 2,44 x 2,59 m aus Trapezblech, laengs X. m = Mitte unten"""
    m = Vector(m); a, b, h = 3.03, 1.22, 2.59
    def blech(p, q, n):  # Trapezblech zwischen zwei Ecken, n zeigt nach aussen
        p, q, n = Vector(p), Vector(q), Vector(n); l = (q - p).length; zahl = int(l / .28); e = []
        for i in range(zahl):
            for t, d in ((0, 0), (.25, 0), (.375, -.036), (.875, -.036), (1, 0)): e.append((p + (q - p) * (i + t) / zahl + n * d))
        k = len(e); e2 = [v + Vector((0, 0, z)) for z in (.14, h - .12) for v in e]; f = [(i, i + 1, k + i + 1, k + i) for i in range(k - 1)]; v = (e2[1] - e2[0]).cross(e2[k] - e2[0]); roh("Trapezblech", e2, f if v.dot(n) > 0 else [x[::-1] for x in f], [s], glatt=False)
    for t in (-1, 1): blech(m + Vector((-a + .1, t * (b - .02), 0)), m + Vector((a - .1, t * (b - .02), 0)), (0, t, 0)); blech(m + Vector((t * (a - .02), -b + .1, 0)), m + Vector((t * (a - .02), b - .1, 0)), (t, 0, 0))
    kasten("Containerdach", m + Vector((0, 0, h - .03)), (2 * a - .1, 2 * b - .1, .03), s, 0); kasten("Containerboden", m + Vector((0, 0, .08)), (2 * a - .1, 2 * b - .1, .06), "Dunkel", 0)
    for t in (-1, 1):
        for u in (-1, 1):
            kasten("Eckpfosten", m + Vector((t * (a - .06), u * (b - .06), h / 2)), (.12, .12, h - .05), s, .010, stufen=1)
            for z in (.06, h - .06): kasten("Eckbeschlag_", m + Vector((t * (a - .085), u * (b - .08), z)), (.178, .165, .118), "Geruest", .010, stufen=1); kasten("Loch_", m + Vector((t * (a - .085), u * (b + .0032), z)), (.07, .003, .05), "Dunkel", 0)
        for z, d in ((.08, .15), (h - .06, .11)): kasten("Holm_", m + Vector((0, t * (b - .035), z)), (2 * a - .3, .07, d), s, .008, stufen=1); kasten("Holm_", m + Vector((t * (a - .035), 0, z)), (.07, 2 * b - .3, d), s, .008, stufen=1)


def deck():
    """Achterdeck eines Frachters bei Nacht, x -6 bis 6, y -5 (Heck, Reling) bis 5,6. Ringsum dunkles Wasser, in 55 m Entfernung Port Halden. Sitzkiste bei (0, 0,2), Sitz 0,46 m hoch, Blick nach -Y."""
    z = random.Random(12); H = 5.6; kasten("Planken", (0, .30, -.06), (12.0, 10.6, .12), "Planken", 0)
    for s in (-1, 1): kasten("Wassergang", (s * 5.84, .30, .03), (.32, 10.6, .10), "Schiffslack", .02)
    kasten("Wassergang", (0, -4.86, .03), (12.0, .32, .10), "Schiffslack", .02); kasten("Rumpf", (0, .30, -3.0), (12.3, 10.9, 5.8), "Schiffslack", .10); kasten("Scheuerleiste", (0, -5.20, -.45), (12.3, .16, .22), "Rost", .05)
    # Reling: Stuetzen, Handlauf, drei Durchzuege, am Heck und kurz an den Seiten
    def reling(p, q):
        p, q = Vector(p), Vector(q); n = max(1, round((q - p).length / 1.35)); rohr("Handlauf_", [p + Vector((0, 0, 1.08)), q + Vector((0, 0, 1.08))], .026, "Weisslack", weich=False, fein=4)
        for h in (.32, .58, .84): rohr("Durchzug", [p + Vector((0, 0, h)), q + Vector((0, 0, h))], .012, "Weisslack", weich=False)
        for i in range(n + 1): v = p.lerp(q, i / n); rohr("Relingstuetze", [v + Vector((0, 0, .06)), v + Vector((0, 0, 1.08))], .021, "Weisslack", weich=False); drehteil("Fussplatte", [(0, .10), (.03, .10), (.06, .085), (.06, .07)], v, (0, 0, 1), "Weisslack", 12); drehteil("Kugel_", [(.02, 1.055), (.034, 1.07), (.036, 1.08), (.034, 1.09), (.02, 1.11), (0, 1.112)], v, (0, 0, 1), "Weisslack", 12)
    reling((-5.85, -4.86, 0), (5.85, -4.86, 0)); reling((-5.85, -4.86, 0), (-5.85, 2.6, 0)); reling((5.85, -4.86, 0), (5.85, 2.6, 0))
    M = Matrix.Translation((2.45, -4.80, .62)); e = []  # Rettungsring an der Reling
    for q, st in ((0, "Rot"), (1, "Weisswand")):
        for k in range(4): a0, a1 = math.pi / 2 * k + (.0 if q == 0 else 1.15), math.pi / 2 * k + (1.15 if q == 0 else math.pi / 2); rohr("Ring_", [M @ Vector((.30 * math.cos(w), 0, .30 * math.sin(w))) for w in (a0 + (a1 - a0) * i / 6 for i in range(7))], .062 if q == 0 else .064, st, weich=False, fein=4)
    # Poller mit Tau, Taurolle, Klampen
    for x in (-3.9, 3.9):
        kasten("Pollerplatte", (x, -3.95, .035), (1.05, .46, .07), "Schiffslack", .015)
        for t in (-1, 1): drehteil("Poller", [(.17, .06), (.15, .09), (.135, .14), (.135, .44), (.15, .48), (.19, .50), (.20, .53), (.185, .565), (.10, .585), (0, .59)], (x + t * .30, -3.95, 0), (0, 0, 1), "Schiffslack", 28)
    p = []; w0 = 0  # Tau in Achten um den linken Poller
    for r_ in range(5):
        for i in range(24): w = math.tau * i / 24; p.append((-3.9 + .485 * math.sin(w), -3.95 + .175 * math.sin(2 * w), .15 + .052 * r_ + .052 * i / 24 + .012 * math.sin(3 * w)))
    rohr("Tau", p, .024, "Tauwerk", weich=False, fein=2); rohr("Tau", [p[0], (-3.75, -4.25, .10), (-3.55, -4.60, .16), (-3.45, -4.86, .20), (-3.42, -5.15, .02), (-3.40, -5.35, -1.2), (-3.2, -6.4, -4.4), (-3.1, -6.9, -5.6)], .024, "Tauwerk")
    p = []
    for lage_ in range(4):
        for i in range(5 * 18): t = i / 18; r_ = .22 + .056 * (t if lage_ % 2 == 0 else 5 - t); w = math.tau * t; p.append((-2.35 + r_ * math.cos(w), -2.95 + r_ * math.sin(w), .030 + .050 * lage_ + .004 * math.sin(5 * w)))
    rohr("Taurolle", p + [(-1.80, -2.90, .10), (-1.62, -3.05, .028), (-1.30, -3.02, .026), (-1.05, -3.25, .026)], .027, "Tauwerk", weich=False, fein=1)
    # Sitzkiste: Holzkiste mit Leisten und Seilgriffen
    kasten("Sitzkiste", (0, .20, .225), (.92, .52, .43), "Holz", .006); kasten("Kistendeckel", (0, .20, .447), (.98, .58, .026), "Holz", .006)
    for t in (-1, 1):
        for x in (-.40, 0, .40): kasten("Leiste_", (x, .20 + t * .268, .225), (.075, .022, .41), "Holz", .005)
        for h in (.06, .385): kasten("Leiste_", (0, .20 + t * .272, h), (.90, .018, .070), "Holz", .005)
        for y in (-.21, .21): kasten("Leiste_", (t * .468, .20 + y, .225), (.022, .075, .41), "Holz", .005)
        rohr("Seilgriff", [(t * .475, .09, .33), (t * .53, .11, .27), (t * .54, .20, .235), (t * .53, .29, .27), (t * .475, .31, .33)], .013, "Tauwerk")
    stelle(kisten, (4.55, .55, 0), .5, .9)
    # Containerstapel, Zurrstangen, Mast mit Lampe
    container((-3.12, 4.30, .02), "Rost_Container"); container((-3.05, 4.33, 2.63), "Blauschild"); container((3.12, 4.30, .02), "Gruen"); container((3.05, 4.27, 2.63), "Rost_Container"); container((-3.12, 4.30, 5.24), "Kupfer")
    for x0, x1 in ((-5.95, -3.6), (-.30, -2.6), (.30, 2.6), (5.95, 3.6)): rohr("Zurrstange", [(x0 * 1.0, 3.02, 2.60), (x1, 2.96, .06)], .014, "Stahl", weich=False); kasten("Zurroese", (x1, 2.92, .03), (.14, .12, .06), "Geruest", .01)
    mx, my = 2.35, 1.95; drehteil("Mastfuss", [(.22, 0), (.22, .03), (.11, .05), (.095, .10), (.085, 1.2), (.065, 4.9), (.075, 4.92), (.075, 4.98), (0, 5.0)], (mx, my, 0), (0, 0, 1), "Weisslack", 22); rohr("Mastarm", [(mx, my, 4.10), (mx - .45, my - .35, 4.42), (mx - 1.0, my - .78, 4.40), (mx - 1.10, my - .86, 4.18)], .028, "Weisslack"); rohr("Mastkabel", [(mx - .09, my, .1), (mx - .078, my, 3.9), (mx - .06, my - .02, 4.15)], .010, "Gummi", weich=False)
    lx, ly = mx - 1.10, my - .86; drehteil("Decklampe", [(.03, 4.22), (.055, 4.20), (.065, 4.12), (.15, 4.07), (.24, 3.98), (.25, 3.955), (.235, 3.958), (.14, 4.05), (.05, 4.09)], (lx, ly, 0), (0, 0, 1), "Weisslack", 30); drehteil("Birne_", [(.04, 4.08), (.065, 4.03), (.070, 3.98), (.045, 3.93), (0, 3.915)], (lx, ly, 0), (0, 0, 1), "Laternenlicht", 20)
    for i in range(6): w = math.tau * i / 6; rohr("Lampenkorb", [(lx + .10 * math.cos(w), ly + .10 * math.sin(w), 4.05), (lx + .10 * math.cos(w), ly + .10 * math.sin(w), 3.95), (lx + .04 * math.cos(w), ly + .04 * math.sin(w), 3.885), (lx, ly, 3.88)], .0045, "Geruest", fein=1)
    drehteil("Lueftermast", [(.17, 0), (.17, .04), (.12, .06), (.12, .95)], (-5.1, 1.5, 0), (0, 0, 1), "Weisslack", 20); drehteil("Lueftermund", [(.12, -.30), (.15, -.05), (.24, .12), (.27, .15), (.25, .15), (.12, -.02), (0, -.04)], (-5.1, 1.28, 1.22), (0, -1, .0), "Weisslack", 24); kissen("Luefterbogen", (-5.1, 1.50, 1.08), (.26, .30, .42), "Weisslack", eck=2, dicke=2.4, n=20, m=12)
    nachtstadt(z, H)


def seecontainer(s, zeichen):
    """Container fuer die Kais, laengs X, Mitte unten im Ursprung. Eine Tuerseite mit Fluegeln und Verschlussstangen (+X), Kennung an beiden Laengsseiten."""
    container((0, 0, 0), s); a, b = 3.03, 1.22
    for t in (-1, 1):
        kasten("Tuerfluegel", (a - .012, t * .575, 1.29), (.05, 1.10, 2.30), s, .012, stufen=1)
        for u in (.24, .82): rohr("Stange", [(a + .035, t * u, .20), (a + .035, t * u, 2.40)], .017, "Stahl", weich=False, fein=0); kasten("Griff_", (a + .05, t * u + .10, 1.05), (.02, .24, .035), "Stahl", 0); [kasten("Lager_", (a + .025, t * u, z), (.05, .09, .06), "Geruest", 0) for z in (.35, 1.29, 2.25)]
        for w, x in ((0, -1.1), ) if t < 0 else ((math.pi, 1.1), ): schrift(zeichen, (x, t * (b + .004), 1.98), .34, "Weisswand", w, .004)
        schrift("22G1", (-t * 2.35, t * (b + .004), .62), .20, "Weisswand", 0 if t < 0 else math.pi, .004)


def hafenpoller():
    """Poller an der Kaikante mit zwei Schlaegen Tau, 0,52 m breit"""
    drehteil("Poller", [(.26, 0), (.25, .03), (.16, .07), (.145, .30), (.175, .37), (.25, .42), (.26, .46), (.22, .50), (.10, .52), (0, .525)], (0, 0, 0), (0, 0, 1), "Schiffslack", 20)
    p = []
    for i in range(37): w = math.tau * i / 12; p.append((.172 * math.cos(w), .172 * math.sin(w), .10 + .05 * i / 12))
    rohr("Tau", p, .024, "Tauwerk", weich=False, fein=0)


def kutter():
    """Fischkutter, 15 x 4,8 m, Bug bei +X, Wasserlinie auf Hoehe 0. Rumpf aus Spanten, Steuerhaus achtern der Mitte, Mast mit Ladebaum, Netztrommel, Reling."""
    n, m = 25, 9; ecken = []; halb = lambda u: 2.4 * (1 - max(0, (u - .52) / .48) ** 2.3) * (1 - .22 * max(0, (.22 - u) / .22) ** 2); hoch = lambda u: 1.05 + 1.15 * max(0, (u - .45) / .55) ** 2 + .25 * max(0, (.25 - u) / .25) ** 2
    def punkt(i, j, s, innen=0.0):
        u, q = i / (n - 1), j / (m - 1); h, w = hoch(u), max(.02, halb(u) - innen); z = -1.25 + (h + 1.25) * q; f = min(1, (q / .42)) ** .55 * (.86 + .14 * q); return Vector((-7.5 + 15 * u - (1 - q) * 1.5 * max(0, (u - .7) / .3) ** 1.4, s * w * f, z))
    def innen(i, s): h = hoch(i / (n - 1)); q = (h + .63) / (h + 1.25) * (m - 1); j = min(int(q), m - 2); v = punkt(i, j, s).lerp(punkt(i, j + 1, s), q - j); return Vector((v.x - .04, v.y * .92, v.z))
    for s in (-1, 1):  # Unterwasser und Rumpf getrennt eingefaerbt
        e = [punkt(i, j, s) for i in range(n) for j in range(m)]; f, w = [], []
        for i in range(n - 1):
            for j in range(m - 1): k = i * m + j; q = (k, k + m, k + m + 1, k + 1); f.append(q[::-1] if s > 0 else q); w.append(0 if punkt(i, j + 1, s).z < .12 else 1)
        roh("Rumpf", e, f, ["Rot", "Schiffslack"], w); e = [punkt(i, m - 1, s) for i in range(n)]
        roh("Schanzkleid", [v2 for i, v in enumerate(e) for v2 in (Vector((v.x - .04, v.y * .94, v.z)), innen(i, s))], [((2 * i, 2 * i + 2, 2 * i + 3, 2 * i + 1) if s > 0 else (2 * i + 1, 2 * i + 3, 2 * i + 2, 2 * i)) for i in range(n - 1)], ["Weisslack"], glatt=False)
        rohr("Schandeck", [v - Vector((0, s * .05, -.02)) for v in e], .075, "Holz", fein=1); rohr("Scheuerleiste", [Vector((v.x, v.y * 1.012, v.z - .42)) for v in e], .055, "Holz", fein=1)
        for x in (-4.6, -1.9, .8, 3.0): i = round((x + 7.5) / 15 * (n - 1)); v = punkt(i, m - 1, s); kissen("Reifen_", (v.x, v.y + s * .12, v.z - .62), (.62, .20, .62), "Gummi", eck=2, n=12, m=6)
    spiegel = [punkt(0, j, -1) for j in range(m)] + [punkt(0, j, 1) for j in range(m - 1, -1, -1)]; roh("Spiegel", spiegel, [tuple(range(len(spiegel)))[::-1]], ["Schiffslack"], glatt=False)
    deck_ = [punkt(i, m - 1, s) - Vector((0, s * .08, .60)) for i in range(n) for s in (-1, 1)]; roh("Deck", deck_, [(2 * i, 2 * i + 2, 2 * i + 3, 2 * i + 1) for i in range(n - 1)], ["Planken"], glatt=False)
    # Steuerhaus mit Fenstern ringsum, Dach mit Ueberstand
    hx, hz = -2.6, .45; kasten("Steuerhaus", (hx, 0, hz + 1.15), (2.7, 2.5, 2.3), "Weisslack", .05); kasten("Hausdach", (hx + .1, 0, hz + 2.36), (3.2, 2.9, .11), "Rot", .04); kasten("Sockelband", (hx, 0, hz + .22), (2.74, 2.54, .30), "Schiffslack", .02)
    for y in (-.78, 0, .78): kasten("Rahmen_", (hx + 1.355, y, hz + 1.66), (.03, .70, .74), "Holz", .012); kasten("Fenster_", (hx + 1.372, y, hz + 1.66), (.012, .58, .62), "Fensterlicht", 0)
    for s in (-1, 1):
        for x in (-.55, .55): kasten("Rahmen_", (hx + x, s * 1.255, hz + 1.66), (.82, .03, .74), "Holz", .012); kasten("Fenster_", (hx + x, s * 1.272, hz + 1.66), (.70, .012, .62), "Fensterlicht", 0)
    kasten("Tuer_", (hx - 1.36, .35, hz + 1.0), (.03, .74, 1.86), "Holz", .012); kasten("Bullauge", (hx - 1.38, .35, hz + 1.5), (.012, .34, .34), "Fensterlicht", 0)
    drehteil("Schornstein_", [(.21, 0), (.20, .85), (.23, .87), (.23, .97), (.16, .97), (.15, .80), (0, .80)], (hx - .9, -.75, hz + 2.4), (0, 0, 1), "Schiffslack", 16); drehteil("Ring_", [(.212, .45), (.216, .46), (.214, .62), (.208, .63)], (hx - .9, -.75, hz + 2.4), (0, 0, 1), "Rot", 16)
    for y in (-.55, .55): drehteil("Rettungsring", [(.30, -.05), (.37, -.05), (.40, 0), (.37, .05), (.30, .05), (.27, 0), (.30, -.05)], (hx + .1 + y * 0, (1.32 if y > 0 else -1.32), hz + .95), (0, 1, 0), "Rot", 18)
    # Mast mit Ladebaum, Licht und Wanten
    mx = .15; rohr("Mast_", [(mx, 0, .4), (mx, 0, 7.4)], .085, "Holz", weich=False, fein=2); rohr("Ladebaum", [(mx + .12, 0, 1.9), (mx + 4.6, 0, 4.6)], .055, "Holz", weich=False, fein=1); rohr("Saling", [(mx, -.75, 5.6), (mx, .75, 5.6)], .035, "Holz", weich=False, fein=0)
    for a, b_ in (((mx, 0, 7.3), (7.2, 0, 2.2)), ((mx, 0, 7.3), (-7.2, 0, 1.4)), ((mx, 0, 7.0), (mx + 4.55, 0, 4.6)), ((mx, -.72, 5.6), (mx - .4, -2.2, 1.15)), ((mx, .72, 5.6), (mx - .4, 2.2, 1.15)), ((mx, 0, 7.0), (mx + .9, -2.2, 1.15)), ((mx, 0, 7.0), (mx + .9, 2.2, 1.15)), ((mx + 4.5, 0, 4.5), (mx + 4.2, .1, .8))): rohr("Want_", [a, b_], .012, "Geruest", weich=False, fein=0)
    kissen("Topplicht", (mx, 0, 7.5), (.17, .17, .22), "Laternenlicht", n=10, m=6); kissen("Decklicht", (mx + .14, 0, 4.4), (.24, .24, .20), "Laternenlicht", n=10, m=6)
    # An Deck: Luke, Winde, Netz, Fischkisten, Klampen
    kasten("Luke", (2.0, 0, .62), (1.7, 1.5, .36), "Holz", .03); kasten("Lukendeckel", (2.0, 0, .82), (1.8, 1.6, .06), "Schiffslack", .02); drehteil("Netztrommel", [(0, -.85), (.42, -.85), (.42, -.78), (.12, -.77), (.12, .77), (.42, .78), (.42, .85), (0, .85)], (-5.6, 0, 1.05), (0, 1, 0), "Rost", 18); kissen("Netz_", (-5.6, 0, 1.05), (.62, 1.46, .62), "Gruen", eck=2, dicke=3, n=14, m=8)
    for s in (-1, 1): kasten("Trommelbock", (-5.6, s * .95, .72), (.36, .07, .74), "Rost", .01)
    for i, (x, y, q) in enumerate(((3.6, -.75, 0), (3.6, -.75, .24), (3.65, .05, 0), (3.7, .75, 0), (3.66, .75, .24))): kasten("Fischkiste", (x, y, .76 + q), (.72, .44, .22), ("Blauschild", "Weisslack", "Rot")[i % 3], .015)
    drehteil("Winde_", [(0, -.4), (.20, -.4), (.20, -.33), (.09, -.31), (.09, .31), (.20, .33), (.20, .4), (0, .4)], (5.35, 0, 1.12), (0, 1, 0), "Rost", 14); kasten("Windenbock", (5.35, 0, .93), (.34, .62, .30), "Schiffslack", .02)


# --- Was auf freien Flaechen steht (Tools/stadt/fuellung.py). Ursprung am Boden in der Mitte, lange Seite laengs X.
def _boden(name, umriss, z, s):
    """Flache Flaeche mit Sicht nach oben. umriss gegen den Uhrzeigersinn"""
    roh(name, [(x, y, z) for x, y in umriss], [tuple(range(len(umriss)))], [s], glatt=False)


def _bank(ort, dreh):
    stelle(bank, ort, dreh)


def spielplatz():
    """Spielplatz 16 x 12 m: Sandflaeche mit Balken, Schaukel, Rutschturm, Wippe, Kletterbogen und zwei Baenke"""
    a, b = 7.6, 5.6; _boden("Sand", [(-a, -b), (a, -b), (a, b), (-a, b)], .05, "Stroh")
    for s in (-1, 1): kasten("Balken", (0, s * b, .10), (2 * a + .2, .20, .20), "Holz", .03); kasten("Balken", (s * a, 0, .10), (.20, 2 * b, .20), "Holz", .03)
    for x in (-6.4, -2.4):  # Schaukel
        for s in (-1, 1): rohr("Schaukelbein", [(x, -2.6 + s * 1.05, .02), (x, -2.6, 2.45)], .05, "Rot", weich=False, fein=2)
    rohr("Querholm", [(-6.5, -2.6, 2.45), (-2.3, -2.6, 2.45)], .055, "Rot", weich=False, fein=2)
    for x, v in ((-5.4, .25), (-3.4, -.12)):
        for t in (-.24, .24): rohr("Kette", [(x + t, -2.6, 2.42), (x + t, -2.6 + v, .55)], .012, "Stahl", weich=False, fein=0)
        kasten("Schaukelsitz", (x, -2.6 + v, .53), (.54, .20, .045), "Gummi", .015)
    for x in (1.6, 3.0):  # Turm mit Dach
        for y in (-3.5, -2.1): kasten("Pfosten", (x, y, 1.45), (.12, .12, 2.9), "Holz", .02)
    kasten("Podest", (2.3, -2.8, 1.45), (1.5, 1.5, .08), "Holz", .015); netz("Turmdach", [(1.35, -3.75, 2.85), (3.25, -3.75, 2.85), (3.25, -1.85, 2.85), (1.35, -1.85, 2.85), (2.3, -2.8, 3.7)], [(0, 1, 4), (1, 2, 4), (2, 3, 4), (3, 0, 4), (3, 2, 1, 0)], ["Blauschild"], glatt=False)
    for i in range(5): kasten("Sprosse", (1.2 - .11 * (4 - i), -2.8, .28 + i * .27), (.09, .72, .06), "Holz", .012)
    for s in (-1, 1): kasten("Wange", (.95, -2.8 + s * .38, .80), (.08, .06, 1.75), "Holz", .012, (0, .36, 0)); kasten("Turmgelaender", (2.3, -2.8 + s * .70, 2.0), (1.4, .05, .10), "Holz", .012); kasten("Turmgelaender", (2.3, -2.8 + s * .70, 1.75), (1.4, .05, .10), "Holz", .012)
    p = [(3.05, 1.50), (3.4, 1.42), (4.2, .98), (5.0, .56), (5.6, .36), (6.1, .32)]; roh("Rutsche", [(x, -2.8 + y, z + (0 if abs(y) < .3 else .16)) for x, z in p for y in (-.32, -.27, .27, .32)], [(4 * i + j, 4 * i + 4 + j, 4 * i + 5 + j, 4 * i + 1 + j) for i in range(5) for j in range(3)], ["Alu"], dick=.02)
    rohr("Rutschbein", [(5.6, -2.8, .02), (5.6, -2.8, .34)], .04, "Stahl", weich=False, fein=1)
    kasten("Wippe", (-3.9, 2.9, .62), (3.6, .22, .07), "Holz", .02, (0, .13, 0)); kasten("Wippbock", (-3.9, 2.9, .30), (.30, .34, .60), "Stahl", .03)
    for s in (-1, 1): rohr("Wippgriff", [(-3.9 + s * 1.35, 2.72, .66 - s * .18), (-3.9 + s * 1.35, 2.72, .98 - s * .18), (-3.9 + s * 1.35, 3.08, .98 - s * .18), (-3.9 + s * 1.35, 3.08, .66 - s * .18)], .018, "Rot", weich=False, fein=1)
    for k in range(5):  # Kletterbogen
        y = 1.6 + k * .62; rohr("Kletterbogen", [(3.6 + 1.7 * math.cos(math.pi * i / 10), y, .02 + 1.75 * math.sin(math.pi * i / 10)) for i in range(11)], .028, "Gruen", weich=False, fein=1)
    for i in range(1, 10): rohr("Kletterstange", [(3.6 + 1.7 * math.cos(math.pi * i / 10), 1.6, .02 + 1.75 * math.sin(math.pi * i / 10)), (3.6 + 1.7 * math.cos(math.pi * i / 10), 4.08, .02 + 1.75 * math.sin(math.pi * i / 10))], .022, "Gruen", weich=False, fein=0)
    _bank((-6.7, .4, 0), 0); _bank((0, 5.0, 0), -math.pi / 2); stelle(tonne, (1.7, 5.0, 0))


def bolzplatz():
    """Fussballplatz im Kleinen, 44 x 26 m, auf dem Rasen: Kreidelinien, zwei Tore mit Netz, Ballfangzaun dahinter, zwei Baenke"""
    a, b, t = 19.5, 11.5, .10; strich = lambda x, y, l, w: _boden("Linie", [(x - l / 2, y - w / 2), (x + l / 2, y - w / 2), (x + l / 2, y + w / 2), (x - l / 2, y + w / 2)], .04, "Weisswand")
    for s in (-1, 1):
        strich(0, s * b, 2 * a + t, t); strich(s * a, 0, t, 2 * b); strich(s * (a - 5), 0, t, 12); strich(s * (a - 2.5), 6, 5, t); strich(s * (a - 2.5), -6, 5, t)
    strich(0, 0, t, 2 * b); n = 40; k = [(r * math.cos(math.tau * i / n), r * math.sin(math.tau * i / n), .042) for i in range(n) for r in (3.45, 3.55)]; roh("Kreis", k, [(2 * i, 2 * i + 1, (2 * i + 3) % (2 * n), (2 * i + 2) % (2 * n)) for i in range(n)], ["Weisswand"], glatt=False)
    for s in (-1, 1):
        x = s * a; rohr("Tor", [(x, -2.5, .02), (x, -2.5, 2.05), (x, 2.5, 2.05), (x, 2.5, .02)], .055, "Weisslack", weich=False, fein=2)
        for y in (-2.5, 2.5): rohr("Torbuegel", [(x, y, 2.05), (x + s * .7, y, 2.0), (x + s * 1.6, y, .04), (x, y, .04)], .028, "Weisslack", weich=False, fein=1)
        for i in range(17): y = -2.5 + 5 * i / 16; rohr("Netz", [(x + s * .02, y, 2.04), (x + s * .7, y, 1.98), (x + s * 1.6, y, .05)], .006, "Weisslack", weich=False, fein=0)
        for q, z in ((.35, 2.01), (.7, 1.98), (.88, 1.6), (1.06, 1.21), (1.24, .82), (1.42, .44), (1.6, .05)): rohr("Netz", [(x + s * q, -2.5, z), (x + s * q, 2.5, z)], .006, "Weisslack", weich=False, fein=0)
        u = s * 21.6
        for i in range(7): rohr("Zaunpfosten", [(u, -9 + 3 * i, .0), (u, -9 + 3 * i, 4.0)], .04, "Gruen", weich=False, fein=1)
        for z in (.12, 2.0, 3.96): rohr("Zaunholm", [(u, -9, z), (u, 9, z)], .025, "Gruen", weich=False, fein=0)
        for i in range(60): y = -9 + 18 * i / 60; [rohr("Masche", [(u, max(-9, min(9, y + a0)), z0), (u, max(-9, min(9, y + b0)), z1)], .005, "Geruest", weich=False, fein=0) for a0, z0, b0, z1 in ((0, .12, 3.84, 3.96), (0, .12, -3.84, 3.96)) if -9 <= y + b0 <= 9]
    for x in (-5, 5): _bank((x, 12.5, 0), -math.pi / 2)


def kleingarten():
    """Schrebergarten 12 x 9 m: Hecke ringsum, Tor bei -Y, Laube mit Fenster und Veranda, Beete, Regentonne, Kiesweg"""
    a, b, z = 5.8, 4.3, random.Random(7)
    def hecke(x0, y0, x1, y1):
        laubhecke((x0, y0), (x1, y1), 1.25, .60, (.25, .36), 14.)
    hecke(-a, b, a, b); hecke(-a, -b, -a, b); hecke(a, -b, a, b); hecke(-a, -b, -.9, -b); hecke(.9, -b, a, -b); _boden("Kiesweg", [(-.55, -b - .3), (.55, -b - .3), (.55, 1.0), (-.55, 1.0)], .04, "Schotter")
    for s in (-1, 1): kasten("Torpfosten", (s * .72, -b, .60), (.12, .12, 1.2), "Holz", .02)
    for i in range(7): kasten("Torlatte", (-.54 + .18 * i, -b, .58), (.09, .03, .92), "Weisslack", .01)
    for q in (.30, .85): kasten("Torquer", (0, -b + .03, q), (1.24, .03, .08), "Weisslack", .01)
    kasten("Laube", (1.2, 2.55, 1.10), (3.6, 2.5, 2.2), "Holz", .02); netz("Laubendach", [(-1.0, .55, 2.15), (3.4, .55, 2.15), (3.4, 4.05, 2.15), (-1.0, 4.05, 2.15), (-1.0, 2.3, 3.05), (3.4, 2.3, 3.05)], [(0, 1, 5, 4), (2, 3, 4, 5), (0, 4, 3), (1, 2, 5), (0, 3, 2, 1)], ["Schiefer"], glatt=False)
    kasten("Laubentuer", (0, 1.28, 1.0), (.82, .05, 1.95), "Gruen", .01); kasten("Fensterrahmen", (1.7, 1.28, 1.30), (1.24, .05, .92), "Weisslack", .01); kasten("Laubenfenster", (1.7, 1.25, 1.30), (1.06, .02, .74), "Fensterlicht", 0); kasten("Sprosse", (1.7, 1.235, 1.30), (.05, .02, .74), "Weisslack", 0)
    for x in (-.8, 3.2): kasten("Verandapfosten", (x, .72, 1.08), (.10, .10, 2.16), "Weisslack", .015)
    for x, y, l, w in ((-3.4, 2.4, 3.4, 1.3), (-3.4, .5, 3.4, 1.3), (-3.4, -1.5, 3.4, 1.3), (3.4, -1.7, 3.0, 1.5)):
        kasten("Beet", (x, y, .08), (l, w, .16), "Erde", .04)
        for i in range(int(l / .42)):
            for j in (-.35, .35): g = z.uniform(.22, .42); kissen("Kohl", (x - l / 2 + .28 + i * .42, y + j, .16 + g * .35), (g, g, g * .9), "Hecke" if z.random() < .7 else "Gruen", eck=2, dicke=2, n=8, m=5)
    for i in range(6): x = 2.1 + i * .52; rohr("Bohnenstange", [(x, -2.95, .05), (x + .1, -2.75, 1.9)], .015, "Holz", weich=False, fein=0); kissen("Ranke", (x + .05, -2.85, .95), (.26, .26, 1.6), "Hecke", eck=2, dicke=2.4, n=7, m=6)
    drehteil("Regentonne", [(0, 0), (.30, 0), (.34, .45), (.30, .92), (.27, .92), (.27, .85), (0, .85)], (3.45, 1.55, .02), (0, 0, 1), "Blauschild", 18)


def _rund(a, b, n=44, saat=3):
    z = random.Random(saat); w = [(z.uniform(.02, .07), z.uniform(0, 6.3), k) for k in (2, 3, 5)]; return [((1 + sum(m * math.sin(k * t + p) for m, p, k in w)) * a * math.cos(t), (1 + sum(m * math.sin(k * t + p) for m, p, k in w)) * b * math.sin(t)) for t in (math.tau * i / n for i in range(n))]


def teich():
    """Parkteich 26 x 17 m: Wasser, Findlinge am Rand, Schilf, Seerosen, ein Holzsteg und eine Bank"""
    z = random.Random(11); u = _rund(10.6, 6.6); _boden("Ufer", [(x * 1.07, y * 1.08) for x, y in u], .035, "Erde"); _boden("Teichwasser", u, .07, "Meer")
    for x, y in u:
        for k in range(2): g = z.uniform(.35, .85); f = z.uniform(.99, 1.07); kissen("Findling", (x * f + z.uniform(-.4, .4), y * f + z.uniform(-.4, .4), g * .16), (g, g * z.uniform(.7, 1), g * z.uniform(.45, .7)), "Kaistein" if z.random() < .6 else "Kantenstein", (0, 0, z.uniform(0, 6)), eck=2.6, n=9, m=5)
    for m in (4, 14, 25, 33):
        for i in range(26):
            x, y = u[(m + z.randint(-2, 2)) % 44]; f = z.uniform(.86, .97); x, y = x * f + z.uniform(-.3, .3), y * f + z.uniform(-.3, .3)
            if abs(x) < 1.1 and y < 0: continue
            h = z.uniform(1.0, 1.9); dx, dy = z.uniform(-.25, .25), z.uniform(-.25, .25); w = z.uniform(0, 3.1); c, s = .022 * math.cos(w), .022 * math.sin(w)
            roh("Schilf", [(x - c, y - s, .03), (x + c, y + s, .03), (x + dx * .4 + c, y + dy * .4 + s, h * .6), (x + dx * .4 - c, y + dy * .4 - s, h * .6), (x + dx, y + dy, h)], [(0, 1, 2, 3), (3, 2, 4)], ["Hecke"], dick=.006)
            if i % 4 == 0: rohr("Kolben", [(x + dx * .7, y + dy * .7, h * .92), (x + dx * .8, y + dy * .8, h * .92 + .22)], .03, "Holz", weich=False, fein=1)
    for i in range(16): t = z.uniform(0, 6.28); r = z.uniform(.35, .72); g = z.uniform(.18, .34); drehteil("Seerose", [(g, .078), (g * .5, .086), (0, .082)], (math.cos(t) * 10 * r, math.sin(t) * 6.2 * r, 0), (0, 0, 1), "Gruen", 11); i % 4 == 0 and kissen("Bluete", (math.cos(t) * 10 * r, math.sin(t) * 6.2 * r, .14), (.17, .17, .12), "Weisslack", eck=2, n=8, m=5)
    for i in range(16): kasten("Stegbohle", (0, -7.6 + i * .24, .36), (1.5, .21, .05), "Holz", .01)
    for y in (-7.4, -5.7, -4.1): [kasten("Stegpfahl", (s * .72, y, .28), (.14, .14, .72), "Holz", .02) for s in (-1, 1)]
    _bank((5.2, -7.7, 0), math.pi / 2)


def parkplatz():
    """Parkplatz 16,4 x 16,6 m: gepflasterte Flaeche, zwei Reihen zu sechs Plaetzen laengs Y, Gasse in der Mitte, Radstopper, Schild"""
    a, b = 8.1, 8.2; _boden("Pflaster", [(-a, -b), (a, -b), (a, b), (-a, b)], .035, "Platten")
    for s in (-1, 1):
        kasten("Bordstein", (0, s * b, .06), (2 * a, .14, .16), "Kantenstein", .02)
        for i in range(7): x = -7.8 + 2.6 * i; _boden("Parklinie", [(x - .06, s * 5.6 - 2.5), (x + .06, s * 5.6 - 2.5), (x + .06, s * 5.6 + 2.5), (x - .06, s * 5.6 + 2.5)], .042, "Weisswand")
        for i in range(6): kasten("Radstopper", (-6.5 + 2.6 * i, s * 7.75, .11), (1.7, .16, .14), "Kantenstein", .03)
    for x, d in ((-8.0, 0), (8.0, math.pi)): rohr("Schildmast", [(x, 7.95, 0), (x, 7.95, 2.7)], .035, "Alu", weich=False, fein=1)
    kasten("Schild", (-8.0, 7.95, 2.45), (.60, .03, .60), "Blauschild", .01); schrift("P", (-8.0, 7.932, 2.45), .40, "Weisswand", 0, .006); schrift("P", (-8.0, 7.968, 2.45), .40, "Weisswand", math.pi, .006)
    kasten("Schild", (8.0, 7.95, 2.45), (.60, .03, .60), "Blauschild", .01); schrift("P", (8.0, 7.932, 2.45), .40, "Weisswand", 0, .006); schrift("P", (8.0, 7.968, 2.45), .40, "Weisswand", math.pi, .006)


def marktstand():
    """Marktstand 3,6 x 2,6 m, Verkauf nach -Y: gestreifte Plane, Tisch mit Kisten voll Obst und Gemuese, Lampe"""
    z = random.Random(5)
    for x in (-1.7, 1.7):
        for y, h in ((-1.15, 2.15), (1.15, 2.55)): rohr("Standpfosten", [(x, y, 0), (x, y, h)], .035, "Holz", weich=False, fein=1)
    for i in range(12): x0 = -1.86 + .31 * i; s = "Markise" if i % 2 else "Leinen"; roh("Plane", [(x0, -1.55, 2.02), (x0 + .31, -1.55, 2.02), (x0 + .31, 1.3, 2.62), (x0, 1.3, 2.62), (x0, -1.57, 1.78), (x0 + .155, -1.57, 1.70), (x0 + .31, -1.57, 1.78)], [(0, 1, 2, 3), (4, 5, 6, 1, 0)], [s], dick=.012)
    kasten("Tisch", (0, -.75, .80), (3.5, 1.05, .05), "Holz", .012); kasten("Tischtuch", (0, -1.28, .45), (3.5, .02, .70), "Gruen", 0)
    for x in (-1.6, 1.6): kasten("Tischbock", (x, -.72, .40), (.07, .95, .78), "Holz", .01)
    for i in range(5):
        for j in range(2):
            x, y = -1.36 + .68 * i, -1.02 + .52 * j; kasten("Kiste", (x, y, .88 + j * .10), (.62, .46, .14), "Holz", .01, (.16, 0, 0)); s = ("Rot", "Stroh", "Hecke", "Bernstein", "Gruen")[(i + 2 * j) % 5]
            for k in range(12): g = z.uniform(.11, .15); kissen("Ware", (x - .22 + .147 * (k % 4), y - .14 + .14 * (k // 4), .97 + j * .10 - .02 * (k // 4 == 0) + .02 * (k // 4 == 2)), (g, g, g), s, eck=2, dicke=2, n=8, m=5)
    rohr("Lampenkabel", [(0, -.4, 2.26), (0, -.4, 1.98)], .008, "Geruest", weich=False, fein=0); kissen("Lampe", (0, -.4, 1.93), (.13, .13, .15), "Laternenlicht", eck=2, n=10, m=6)
    for x, y in ((-1.2, .7), (-.6, .85), (1.3, .75)): kasten("Vorrat", (x, y, .20), (.62, .44, .38), "Holz", .012)


def pavillon():
    """Gartenpavillon, 7 m breit, achteckig: Sockel mit Stufe, weisse Pfosten, Gelaender, Kupferdach, Lampe, zwei Baenke"""
    e = lambda r, i: (r * math.cos(math.tau * (i + .5) / 8), r * math.sin(math.tau * (i + .5) / 8)); netz("Podium", [(*e(3.4, i), z) for z in (0, .30) for i in range(8)], [(i, (i + 1) % 8, 8 + (i + 1) % 8, 8 + i) for i in range(8)] + [tuple(range(8, 16)), tuple(range(7, -1, -1))], ["Kantenstein"], glatt=False)
    kasten("Stufe", (0, -3.35, .08), (1.9, .60, .16), "Kantenstein", .02); kasten("Stufe", (0, 3.35, .08), (1.9, .60, .16), "Kantenstein", .02)
    for i in range(8):
        x, y = e(3.1, i); drehteil("Saeule", [(.11, .30), (.11, .42), (.075, .46), (.065, 2.65), (.10, 2.72), (.12, 2.80), (0, 2.80)], (x, y, 0), (0, 0, 1), "Weisslack", 12); x1, y1 = e(3.1, i + 1); m = ((x + x1) / 2, (y + y1) / 2); w = math.atan2(y1 - y, x1 - x); l = math.hypot(x1 - x, y1 - y); kasten("Gebaelk", (*m, 2.86), (l + .1, .14, .16), "Weisslack", .01, (0, 0, w))
        if i in (1, 5): continue
        for z in (.50, 1.22): kasten("Gelaender", (*m, z), (l - .1, .07, .06), "Weisslack", .01, (0, 0, w))
        for k in range(1, 12): t = k / 12; rohr("Stab", [(x + (x1 - x) * t, y + (y1 - y) * t, .50), (x + (x1 - x) * t, y + (y1 - y) * t, 1.2)], .014, "Weisslack", weich=False, fein=0)
    r = [(3.65, 2.92), (2.7, 3.35), (1.6, 3.95), (.5, 4.65), (.06, 4.95)]; netz("Dach", [(*e(q, i), z) for q, z in r for i in range(8)], [(8 * j + i, 8 * j + (i + 1) % 8, 8 * j + 8 + (i + 1) % 8, 8 * j + 8 + i) for j in range(4) for i in range(8)] + [tuple(range(7, -1, -1))], ["Kupfer"], glatt=False)
    drehteil("Spitze", [(.10, 4.9), (.05, 5.05), (.11, 5.18), (.05, 5.32), (0, 5.62)], (0, 0, 0), (0, 0, 1), "Messing", 14); rohr("Kabel", [(0, 0, 2.95), (0, 0, 2.55)], .01, "Geruest", weich=False, fein=0); kissen("Lampe", (0, 0, 2.45), (.24, .24, .28), "Laternenlicht", eck=2, n=12, m=8)
    _bank((-2.25, 0, .30), 0); _bank((2.25, 0, .30), math.pi)


def beet():
    """Blumenbeet 6 x 3 m: Steinrand, Erde, Rosen und Buchs"""
    z = random.Random(21); u = [(2.95 * math.copysign(abs(math.cos(t)) ** .6, math.cos(t)), 1.45 * math.copysign(abs(math.sin(t)) ** .6, math.sin(t))) for t in (math.tau * i / 32 for i in range(32))]; rohr("Beetrand", [(x, y, .10) for x, y in u + u[:1]], .13, "Kantenstein", weich=False, fein=1); _boden("Beeterde", u, .14, "Erde")
    for i in range(3): kissen("Buchs", (-1.7 + 1.7 * i, 0, .50), (.85, .85, .85), "Hecke", eck=2, dicke=2, n=14, m=8)
    for i in range(130):
        t, r = z.uniform(0, 6.28), math.sqrt(z.uniform(.05, .8)); x, y = 2.6 * r * math.cos(t), 1.15 * r * math.sin(t)
        if any(math.hypot(x + 1.7 - 1.7 * k, y) < .48 for k in range(3)): continue
        h = z.uniform(.26, .48); kissen("Blatt", (x, y, .14 + h * .4), (.22, .22, h * .8), "Hecke", eck=2, dicke=2, n=6, m=4); kissen("Bluete", (x + z.uniform(-.05, .05), y, .14 + h), (.13, .13, .09), ("Rot", "Weisslack", "Bernstein", "Rot")[int((x + 3) * 1.1) % 4], (z.uniform(-.4, .4), z.uniform(-.4, .4), 0), eck=2, n=8, m=5)


def pool():
    """Pool einer Villa, 13 x 9 m: Terrasse aus Platten, Becken mit hellem Rand, Leiter, vier Liegen, zwei Schirme"""
    _boden("Terrasse", [(-6.4, -4.4), (6.4, -4.4), (6.4, 4.4), (-6.4, 4.4)], .035, "Platten"); a, b = 4.2, 2.1; _boden("Poolwasser", [(-a, -b - .7), (a, -b - .7), (a, b - .7), (-a, b - .7)], .065, "Poolwasser")
    for s in (-1, 1): kasten("Beckenrand", (0, -.7 + s * (b + .16), .08), (2 * a + .64, .34, .13), "Kachel", .03); kasten("Beckenrand", (s * (a + .16), -.7, .08), (.34, 2 * b, .13), "Kachel", .03); kasten("Beckenlicht", (s * 2.2, -.7 + b - .02, .085), (.32, .03, .04), "Laternenlicht", 0)
    for y in (-.95, -.45): rohr("Leiter", [(4.0, y, .07), (4.0, y, .80), (4.25, y, .95), (4.55, y, .80), (4.55, y, .05)], .022, "Stahl", weich=False, fein=1)
    for x in (-4.4, -2.5, 2.0, 3.9):
        kasten("Liege", (x, 2.65, .30), (.68, 1.30, .06), "Holz", .015); kasten("Lehne", (x, 3.52, .50), (.68, .62, .05), "Holz", .015, (.72, 0, 0)); kissen("Auflage", (x, 2.65, .37), (.62, 1.26, .11), "Leinen", eck=8, n=16, m=6); kissen("Auflage", (x, 3.49, .57), (.62, .62, .10), "Leinen", (.72, 0, 0), eck=8, n=16, m=6)
        for u in (-.28, .28): [kasten("Liegenfuss", (x + u, y, .15), (.05, .05, .28), "Holz", .008) for y in (2.1, 3.2)]
    for x in (-3.45, 2.95): rohr("Schirmmast", [(x, 3.3, .02), (x, 3.3, 2.5)], .03, "Holz", weich=False, fein=1); drehteil("Schirm", [(1.55, 2.08), (1.0, 2.32), (.4, 2.52), (0, 2.60), (0, 2.57), (.4, 2.49), (1.0, 2.29), (1.55, 2.05)], (x, 3.3, 0), (0, 0, 1), "Markise", 8); drehteil("Schirmfuss", [(.30, .03), (.30, .10), (.05, .14), (0, .14)], (x, 3.3, 0), (0, 0, 1), "Kaistein", 16)
    kasten("Tischchen", (-3.45, 2.5, .40), (.45, .45, .04), "Holz", .01); kasten("Tischbein", (-3.45, 2.5, .20), (.08, .08, .38), "Holz", 0)


def ufer(H):
    """Alles, was die Stadt am Wasser einrahmt: Wasser bis zum Horizont, Vororte links und rechts, Huegel ringsum, Lichter, die sich im Wasser spiegeln. Nirgends hoert das Bild einfach auf."""
    z = random.Random(97); W = 340; n = 48; ring = lambda r, h, i: (r * math.cos(math.tau * i / n), r * math.sin(math.tau * i / n), h)
    roh("Wasser_", [(0, 0, -H)] + [ring(W, -H, i) for i in range(n)], [(0, 1 + i, 1 + (i + 1) % n) for i in range(n)], ["Meer"], glatt=False)
    for r, stoff, a, b in ((W - 6, "Nachtberg", 15, 11), (W - 40, "Nachtferne", 5, 5)):  # Huegel als Ring, Blick von innen
        m = 180; hoch = [-H + a + b * (.5 * math.sin(3 * w + r) + .32 * math.sin(7 * w + 2) + .18 * math.sin(17 * w)) + z.uniform(0, 1.2) for w in (math.tau * i / m for i in range(m))]
        e = [(r * math.cos(math.tau * i / m), r * math.sin(math.tau * i / m), h) for i in range(m) for h in (-H - 1, hoch[i])]; roh("Huegel", e, [(2 * i, 2 * i + 1, 2 * ((i + 1) % m) + 1, 2 * ((i + 1) % m)) for i in range(m)], [stoff], glatt=False)
    S = Sammler()
    def licht(x, y, h, w, g, stoff):  # Viereck, das zur Mitte schaut
        q = Vector((-y, x, 0)).normalized() * w; m = Vector((x, y, h)); S.dazu([m - q - Vector((0, 0, g)), m + q - Vector((0, 0, g)), m + q + Vector((0, 0, g)), m - q + Vector((0, 0, g))], [(0, 1, 2, 3), (3, 2, 1, 0)], stoff)
    for i in range(170):  # Doerfer am Fuss der Huegel, in Haufen
        w = math.radians(z.choice((8, 24, 41, 66, 95, 128, 152, 171, 196, 338, 352)) + z.gauss(0, 4.5)); r = W - 44; licht(r * math.cos(w), r * math.sin(w), -H + 1.2 + abs(z.gauss(0, 1.6)), .32, .26, z.choice(("Fensterlicht", "Nachtschein", "Nachtschein")))
    for s in (-1, 1):  # Vororte: das Ufer laeuft weiter und wird niedriger
        x = 95.0
        while x < 262:
            t = (x - 95) / 167; y = -62 - 58 * t; b = z.uniform(7, 15); h = z.uniform(5, 13) * (1.25 - .7 * t); kasten("Haus_", (s * (x + b / 2), y, -H + h / 2), (b, 2.0, h), "Haeuserzeile", 0)
            if z.random() < .4: kasten("Haus_", (s * (x + b * .4), y - .2, -H + h + .9), (b * .45, 1.4, 2.2), "Haeuserzeile", 0)
            for i in range(int(b / 1.1)):
                for j in range(int(h / 1.6)):
                    if z.random() < .17: q = Vector((s * (x + .8 + i * 1.1), y + 1.05, -H + 1.6 + j * 1.5)); S.dazu([q + Vector(v) for v in ((-.2, 0, -.28), (.2, 0, -.28), (.2, 0, .28), (-.2, 0, .28))], [(3, 2, 1, 0)], z.choice(("Fensterlicht", "Nachtschein")))
            x += b + z.uniform(-.5, 3.5)
        kasten("Kai", (s * 178, -93, -H + .5), (178, 2.0, 1.8), "Haeuserzeile", 0, (0, 0, -s * math.atan2(58, 167)))
    def spiegel(x, y, lang, breit, stoff):  # Lichtstrasse: kurze Striche auf dem Wasser, zur Mitte hin schmaler und seltener
        p = Vector((x, y, 0)); d = -p.normalized(); q = Vector((-d.y, d.x, 0)); t = .6
        while t < lang:
            l = z.uniform(.25, .8); b = breit * (1 - .6 * t / lang) * z.uniform(.5, 1.2); m = p + d * t + q * z.uniform(-.12, .12) * (1 + t * .06); m.z = -H + .03; S.dazu([m - q * b, m + d * l - q * b * .7, m + d * l + q * b * .7, m + q * b], [(3, 2, 1, 0)], stoff); t += l + z.uniform(.1, .5) * (1 + 3 * t / lang)
    for i in range(25): spiegel(-90 + i * 7.5, -60.4, z.uniform(13, 24), .22, "Nachtschein")
    for i in range(46): spiegel(z.uniform(-88, 88), -60.4, z.uniform(5, 13), .12, "Nachtschein")
    for s in (-1, 1):
        for i in range(12): x = s * (102 + i * 13); y = -60.5 - 58 * (abs(x) - 95) / 167; kissen("Kailicht", (x, y, -H + 3.6), (.34, .34, .28), "Laternenlicht", n=6, m=4); spiegel(x, y + 1, z.uniform(9, 18), .26, "Nachtschein")
    S.fertig("Uferlicht", 0)


def nachtstadt(z, H):
    # Wasser bis zum Ufer, Kai mit Lichtern, Stadt als flache Silhouette
    ufer(H); kasten("Kai", (0, -61.5, -H + .8), (190, 2.0, 2.6), "Haeuserzeile", 0); S = Sammler(); eigen = random.Random(5)
    fenster_ = lambda x, y, h, w, g: S.dazu([Vector((x - w, y, h - g)), Vector((x + w, y, h - g)), Vector((x + w, y, h + g)), Vector((x - w, y, h + g))], [(3, 2, 1, 0)], "Fensterlicht" if eigen.random() < .55 else "Nachtschein")
    for reihe, (y, b0, h0) in enumerate(((-61.8, 6.5, 6.5), (-64, 8.0, 13.0), (-67, 9.0, 21.0))):
        x = -94
        while x < 94:
            nah = math.exp(-((x + 12) / 42) ** 2); b1 = b0 * z.uniform(.6, 1.35); h1 = h0 * z.uniform(.45, 1.05) * (.55 + .75 * nah); oben = -H + 2 + h1; kasten("Haus_", (x + b1 / 2, y - .5, (oben - H) / 2), (b1, 1.0, oben + H), "Haeuserzeile", 0); art = z.random()
            if art < .40: g = h1 * z.uniform(.12, .3); kasten("Haus_", (x + b1 / 2, y - .6, oben + g / 2), (b1 * z.uniform(.4, .7), .8, g), "Haeuserzeile", 0); oben2 = oben + g
            elif art < .55: netz("Giebel", [(x, y, oben), (x + b1, y, oben), (x + b1 / 2, y, oben + b1 * .30), (x, y - 1, oben), (x + b1, y - 1, oben), (x + b1 / 2, y - 1, oben + b1 * .30)], [(0, 1, 2), (3, 4, 5), (0, 2, 5, 3), (1, 2, 5, 4)], ["Haeuserzeile"], glatt=False); oben2 = oben + b1 * .3
            else: oben2 = oben
            if reihe == 2 and art < .3: rohr("Mast_", [(x + b1 / 2, y - .5, oben2), (x + b1 / 2, y - .5, oben2 + 3.2)], .07, "Haeuserzeile", weich=False, fein=0); kissen("Warnlicht_", (x + b1 / 2, y - .5, oben2 + 3.3), (.22, .22, .22), "Ruecklicht", n=6, m=4)
            sp = .78; ganz = z.random() * .22 + .10
            for i in range(int((b1 - .5) / sp)):
                for j in range(int(h1 / 1.05)):
                    hz = oben - .7 - j * 1.05
                    if hz > -H + 3.0 and z.random() < ganz: fenster_(x + .55 + i * sp, y + .03, hz, .15, .24)
            x += b1 + z.uniform(-.4, .8)
    S.fertig("Fensterlicht", 0)
    for i in range(25): x = -90 + i * 7.5; rohr("Kaimast", [(x, -60.9, -H + 2), (x, -60.9, -H + 4.3)], .05, "Haeuserzeile", weich=False, fein=0); kissen("Kailicht", (x, -60.8, -H + 4.35), (.26, .26, .20), "Laternenlicht", n=6, m=4)
    for x, h in ((-48, 15), (-39, 15), (46, 13)):  # Hafenkraene
        for d in (-1.6, 1.6): rohr("Kranbein", [(x + d, -61.2, -H + 2), (x + d * .8, -61.2, h * .62 - H)], .16, "Haeuserzeile", weich=False, fein=0)
        rohr("Kranarm", [(x - 7.5, -61.2, h * .62 - H + 1.2), (x, -61.2, h * .62 - H), (x + 4.2, -61.2, h * .62 - H)], .20, "Haeuserzeile", weich=False, fein=0); rohr("Kranturm", [(x, -61.2, h * .62 - H), (x, -61.2, h - H)], .16, "Haeuserzeile", weich=False, fein=0); rohr("Kranseil", [(x - 7.3, -61.2, h * .62 - H + 1.2), (x, -61.2, h - H), (x + 4.1, -61.2, h * .62 - H)], .06, "Haeuserzeile", weich=False, fein=0); kissen("Warnlicht_", (x, -61.1, h - H + .15), (.28, .28, .28), "Ruecklicht", n=6, m=4)


def hafenrand(H):
    """Der Kai geht nach beiden Seiten und nach hinten weiter: Lagerhallen mit Licht ueber den Toren, zwei festgemachte Kutter, Zaun, Laternen in der Tiefe"""
    z = random.Random(8)
    for s in (-1, 1):
        kasten("Pflaster_", (s * 77.5, 20, -.10), (85, 39.2, .20), "Kaistein", 0); kasten("Kaimauer", (s * 77.5, .35, -H / 2 - .6), (85, .7, H + 1.0), "Kaistein", 0); kasten("Kantenstein", (s * 77.5, .26, -.03), (85, .52, .22), "Kantenstein", 0)
        for i in range(5):
            x = s * (36 + i * 16); rohr("Mast", [(x, 10.6, 0), (x, 10.6, 5.6), (x, 10.2, 6.05), (x, 9.3, 6.15)], .055, "Geruest", fein=0); kissen("Birne_", (x, 9.25, 5.98), (.20, .20, .16), "Laternenlicht", n=8, m=6)
        for x in (42, 60, 78): container((s * x, 15 + z.uniform(-.5, .5), .02), z.choice(("Rost_Container", "Blauschild", "Gruen", "Kupfer"))); container((s * x + .1, 15, 2.63), z.choice(("Rost_Container", "Blauschild", "Kupfer")))
    kasten("Pflaster_", (0, 32, -.10), (70, 15.4, .20), "Kaistein", 0)
    for i, x in enumerate((-100, -72, -44, -16, 12, 40, 68, 96)):  # Lagerhallen, Tore nach vorn
        b, h, y = 25.5, 7.2 + (i * 7 % 4) * .7, 27.0; kasten("Halle_", (x, y + 6, h / 2), (b, 12, h), "Backstein", 0); netz("Hallendach", [(x - b / 2 - .3, y - .3, h), (x + b / 2 + .3, y - .3, h), (x + b / 2 + .3, y + 12.3, h), (x - b / 2 - .3, y + 12.3, h), (x - b / 2 - .3, y + 6, h + 2.6), (x + b / 2 + .3, y + 6, h + 2.6)], [(0, 1, 5, 4), (2, 3, 4, 5), (0, 4, 3), (1, 2, 5)], ["Dunkel"], glatt=False)
        [kasten("Hallensockel", (x + (p + q) / 2, y - .06, .45), (q - p, .14, .9), "Kaistein", 0) for p, q in ((-12.75, -10.95), (-7.45, -4.85), (-1.35, 1.35), (4.85, 7.45), (10.95, 12.75))]; kasten("Gesims", (x, y - .10, h - .18), (b + .2, .26, .30), "Kantenstein", 0)
        for k in range(5): kasten("Pfeiler_", (x - b / 2 + .4 + k * (b - .8) / 4, y - .10, h / 2), (.55, .24, h - .3), "Backstein", 0)
        for k, u in enumerate((-9.2, -3.1, 3.1, 9.2)):
            offen = (i * 3 + k) % 7 == 0; spalt = .95 if offen else 0; kasten("Tor_", (x + u, y - .05, 1.75 + spalt / 2), (3.4, .12, 3.5 - spalt), ("Schiffslack", "Gruen")[(i + k) % 2], 0)
            if offen: kasten("Lichtspalt", (x + u, y - .02, .48), (3.3, .04, .94), "Nachtschein", 0); [kasten("Kiste_", (x + u + d, y - .05, g / 2), (g, .05, g), "Dunkel", 0) for d, g in ((-1.1, .7), (-.35, .5), (1.0, .82))]
            for q in range(1 if offen else 0, 4): kasten("Torleiste", (x + u, y - .12, .5 + q * .9), (3.4, .05, .10), "Geruest", 0)
            kasten("Sturz", (x + u, y - .10, 3.65), (3.9, .22, .30), "Kantenstein", 0)
            for q in (-1.0, 0, 1.0): kasten("Oberlicht", (x + u + q, y - .03, 5.1), (.72, .08, 1.0), "Fensterlicht" if z.random() < .16 else "Dunkel", 0)
            if k % 2 == 0: rohr("Wandarm", [(x + u, y - .05, 4.35), (x + u, y - .6, 4.5), (x + u, y - .75, 4.3)], .03, "Geruest", weich=False, fein=0); kissen("Birne_", (x + u, y - .75, 4.2), (.20, .20, .16), "Laternenlicht", n=8, m=6)
    stelle(kutter, (-24, -3.6, -H), 0); stelle(kutter, (33, -3.7, -H), math.pi)
    for x in (-30, -18, 27, 39): rohr("Tau", [(x, .9, .2), (x, -.2, .0), (x + (2 if x in (-30, 27) else -2), -1.6, -H + 1.5)], .026, "Tauwerk", weich=False, fein=0)


def kai():
    """Hafenbecken bei Nacht: Kaimauer laengs X, Kante bei y = 0, Land nach +Y (bis 24), Wasser 3,2 m tiefer. Gegenueber Port Halden."""
    z = random.Random(31); H = 3.2; kasten("Pflaster_", (0, 12.4, -.10), (70, 24.0, .20), "Kaistein", 0); kasten("Kaimauer", (0, .35, -H / 2 - .6), (70, .7, H + 1.0), "Kaistein", .03); hafenrand(H)
    for i in range(35): kasten("Kantenstein", (-34 + i * 2.0, .26, -.03), (1.97, .52, .22), "Kantenstein", .035, stufen=2)
    for i in range(24): x = -34.5 + i * 3.0; kasten("Reibholz", (x, -.10, -1.5), (.24, .20, 2.6), "Holz", .02)
    for y in (6.6, 8.1): kasten("Kranschiene", (0, y, .012), (70, .075, .03), "Stahl", 0); kasten("Schienenrille", (0, y + .075, .004), (70, .06, .012), "Dunkel", 0)
    for x in (-15, -7.4, 7.4, 15, 24):  # Poller an der Kante
        drehteil("Poller", [(.24, 0), (.22, .03), (.15, .07), (.14, .30), (.17, .37), (.25, .42), (.26, .46), (.22, .50), (.10, .52), (0, .525)], (x, .95, 0), (0, 0, 1), "Schiffslack", 28)
    p = []
    for i in range(70): w = math.tau * i / 18; p.append((7.4 + (.165 + .02 * (i % 18) / 18) * math.cos(w), .95 + (.165 + .02 * (i % 18) / 18) * math.sin(w), .09 + .05 * i / 18))
    rohr("Tau", p + [(7.7, .5, .22), (8.1, -.1, .06), (9.0, -1.4, -1.6), (9.8, -2.6, -H)], .026, "Tauwerk", weich=False, fein=2)
    for x, y, h, st in ((-17, 14.5, 0, "Rost_Container"), (-17, 14.6, 2.62, "Blauschild"), (-10.4, 14.5, 0, "Gruen"), (12.5, 13.8, 0, "Blauschild"), (12.6, 13.8, 2.62, "Rost_Container"), (19.2, 14.0, 0, "Kupfer"), (19.0, 14.0, 2.62, "Gruen"), (25.8, 14.2, 0, "Rost_Container")): container((x, y, h + .02), st)
    stelle(kisten, (-5.4, 11.6, 0), .4, 1.0); stelle(kisten, (6.2, 12.6, 0), 1.9, .9)
    for x in (-12, 0, 12, 24):  # Kailaternen
        rohr("Mast", [(x, 10.6, 0), (x, 10.6, 5.6), (x, 10.2, 6.05), (x, 9.3, 6.15)], .055, "Geruest"); drehteil("Mastfuss", [(.16, 0), (.16, .05), (.09, .12), (.075, .5), (0, .5)], (x, 10.6, 0), (0, 0, 1), "Geruest", 20)
        drehteil("Schirm_", [(.04, .16), (.10, .14), (.26, .02), (.27, 0), (.25, 0), (.08, .11)], (x, 9.25, 6.0), (0, 0, 1), "Geruest", 28); drehteil("Birne_", [(.05, .10), (.10, .04), (.10, 0), (.05, -.04), (0, -.05)], (x, 9.25, 6.0), (0, 0, 1), "Laternenlicht", 18)
    for i in range(26):  # Pfuetzen
        x, y, r = z.uniform(-20, 20), z.uniform(1.4, 12), z.uniform(.25, .95); n = 22; e = [(x + r * (1.5 + .3 * math.sin(3 * w + i)) * math.cos(w), y + r * (.8 + .22 * math.sin(2 * w + i)) * math.sin(w), .004) for w in (math.tau * k / n for k in range(n))]; roh("Pfuetze_", e, [tuple(range(n))], ["Meer"], glatt=False)
    nachtstadt(z, H)


def fahrt():
    """Nachtlandschaft vor dem Zugfenster (Film zug): Gegengleis, Oberleitung, Hecken, Landstrasse, Doerfer, Windraeder, Huegel. Alles bei y < -4, Bahnsteigkante z = 0 wie SM_Zug.
    Wiederholt sich alle 800 m in x. Das Spiel schiebt sie gleichmaessig vorbei und springt nach 800 m unbemerkt zurueck (ReelPlace in CallowayFilm.cpp)."""
    z = random.Random(77); P = 800; stuecke = []; G = -1.35
    def wdh(x, r, tu):  # was in den Anfang ragt, steht am Ende noch einmal
        for k in (-1, 0, 1):
            if -260 < x + k * P + r and x + k * P - r < P + 260: tu(x + k * P)
    def karte(name, xs, unten, oben, y, stoff):
        e = []; [e.extend([(x, y, u), (x, y, o)]) for x, u, o in zip(xs, unten, oben)]; roh(name, e, [(2 * i + 1, 2 * i + 3, 2 * i + 2, 2 * i) for i in range(len(xs) - 1)], [stoff], glatt=False)
    def welle(x, saat, teile): return sum(a * math.sin(math.tau * n * x / P + z0) for (n, a), z0 in zip(teile, [saat * 1.7 + i * 2.1 for i in range(len(teile))]))
    lang = [-260 + 5 * i for i in range((P + 520) // 5 + 1)]
    # Boden in Streifen nach hinten: Bahndamm, Wiese, Acker
    tiefen = [(-2.9, -1.05), (-8.5, -1.05), (-11, -2.0), (-34, -2.2), (-44, -2.2), (-95, -1.2), (-190, 1.5), (-300, 4)]
    roh("Feld", [(x, y, h) for y, h in tiefen for x in (-260, P / 2, P + 260)], [(3 * i + j, 3 * i + 3 + j, 3 * i + 4 + j, 3 * i + 1 + j) for i in range(len(tiefen) - 1) for j in range(2)], ["Nachtfeld"], glatt=False)
    for y in (-5.0, -6.45): kasten("Schiene", (P / 2, y, -.86), (P + 520, .07, .15), "Nachtglanz", 0)
    # Huegel und Waldkaemme
    karte("Huegel", lang, [0] * len(lang), [21 + welle(x, 1, ((1, 9), (3, 5), (7, 2.2), (19, .7))) for x in lang], -285, "Nachtberg")
    karte("Kamm", lang, [-1] * len(lang), [10 + welle(x, 2, ((2, 5), (5, 2.6), (11, 1.2))) + 1.5 * z.random() for x in lang[:-1]] + [10], -205, "Nachtferne")
    # Baeume als Scherenschnitt
    def baum_(x, y, h, stoff):
        b = h * z.uniform(.26, .42); n = 34 if stoff == "Nachtwald" else 15; s = z.random() * 9; top = []; bot = []
        for i in range(n + 1):
            u = -1 + 2 * i / n; r = math.sqrt(max(0, 1 - u * u)); r1 = r * (1 + .16 * math.sin(7 * u + s) + .10 * math.sin(17 * u + 2 * s)); top.append(h * .62 + h * .38 * r1 + h * .05 * z.random() * r); bot.append(h * .62 - h * .34 * r * (1 + .30 * math.sin(11 * u + s)) - h * .05 * z.random() * r)
        def tu(q): karte("Krone", [q + b * (-1 + 2 * i / n) for i in range(n + 1)], [G - .8 + v for v in bot], [G - .8 + v for v in top], y, stoff); karte("Stamm", [q - .02 * h, q + .02 * h], [G - 1] * 2, [G + h * .5] * 2, y + .02, stoff)
        wdh(x, b, tu)
    for i in range(46):
        if (x := z.uniform(0, P)) and not 300 < x < 345: baum_(x, z.uniform(-15, -32), z.uniform(4.5, 11), "Nachtwald")
    for i in range(90): baum_(z.uniform(0, P), z.uniform(-60, -165), z.uniform(7, 15), "Nachtferne")
    for a, b in ((30, 95), (150, 260), (380, 470), (560, 640), (700, 770)):  # Hecken am Damm
        n = int((b - a) / 1.2); o = [G + .9 + .7 * z.random() + .5 * math.sin(i * .7) for i in range(n + 1)]; o[0] = o[-1] = G; wdh((a + b) / 2, (b - a) / 2, lambda q: karte("Hecke_", [q - (b - a) / 2 + (b - a) * i / n for i in range(n + 1)], [G - 1.2] * (n + 1), o, -12.5, "Nachtwald"))
    for i in range(20):  # Oberleitung
        def mast(q): kasten("Mast", (q, -8.4, 2.6), (.22, .22, 7.6), "Nachtwald", 0); rohr("Ausleger", [(q, -8.4, 5.6), (q, -5.7, 5.9)], .05, "Nachtwald", weich=False, fein=0)
        wdh(i * 40 + 11, 1, mast)
    rohr("Draht", [(-260, -5.7, 5.35), (P + 260, -5.7, 5.35)], .02, "Nachtwald", weich=False, fein=0)
    # Landstrasse mit Laternen und Lichtkegeln, zwei Wagen, ein Bahnuebergang mit wartendem Wagen
    kasten("Strasse_", (P / 2, -39, -2.17), (P + 520, 6.4, .06), "Nachtglanz", 0)
    for i in range(16):
        def laterne_(q):
            rohr("Lampenmast", [(q, -43, -2.2), (q, -43, 4.6), (q, -41.6, 5.0)], .07, "Nachtwald", weich=False, fein=0); kasten("Lampenkopf", (q, -41.4, 4.95), (.7, .5, .14), "Laternenlicht", 0)
            n = 18; roh("Lichtfleck", [(q + 6.0 * math.cos(math.tau * k / n), -39.6 + 2.6 * math.sin(math.tau * k / n), -2.12) for k in range(n)], [tuple(range(n))], ["Nachtschein"], glatt=False)
        if i % 8 not in (3, 4): wdh(i * 50 + 20, 6, laterne_)
    def wagen_(q, y, v, dreh=False):
        def tu(q=q):
            kasten("Wagen_", (q, y, -1.45), (1.8, 4.3, .75) if dreh else (4.3, 1.8, .75), "Nachtwald", .1); kasten("Dach_", (q, y - .2 if dreh else y, -.9), (1.5, 2.2, .55) if dreh else (2.3, 1.5, .55), "Nachtwald", .15)
            for s in (-.62, .62): kasten("Licht_", (q + s, y + 2.17, -1.42) if dreh else (q + v * 2.17, y + s, -1.42), (.34, .05, .18) if dreh else (.05, .34, .18), "Laternenlicht", 0); (dreh or kasten("Schluss", (q - v * 2.17, y + s, -1.38), (.05, .34, .14), "NeonRot", 0))
        wdh(q, 3, tu)
    wagen_(120, -40.6, 1); wagen_(505, -37.4, -1); wagen_(322, -17.5, 1, True)
    def uebergang(q):
        kasten("Querstrasse", (q, -25, -2.0), (5.6, 34, .12), "Nachtglanz", 0); rohr("Schranke", [(q - 3.2, -12.0, -.2), (q + 3.4, -12.0, -.15)], .06, "Weisswand", weich=False, fein=0); kasten("Schrankenbock", (q - 3.4, -12.0, -1.0), (.4, .4, 2.0), "Nachtwald", 0)
        kasten("Andreas", (q + 3.9, -12.2, .2), (.12, .12, 4.0), "Nachtwald", 0); drehteil("Rotlicht", [(0, .06), (.16, .05), (.16, 0), (0, 0)], (q + 3.9, -12.1, 1.7), (0, 1, 0), "NeonRot", 14); drehteil("Rotlicht", [(0, .05), (.10, .04), (.10, 0), (0, 0)], (q - .1, -11.9, -.1), (0, 1, 0), "NeonRot", 12)
    wdh(322, 5, uebergang)
    # Doerfer und Hoefe: dunkle Giebel mit warmen Fenstern, eine Kirche
    def haus_(x, y, b, h, licht):
        w = [(z.uniform(-.40, .40) * b, 1.0 + 2.7 * z.randrange(max(1, int(h / 2.8))), z.uniform(.7, 1.1)) for _ in range(licht)]
        def tu(q):
            dachh = b * .42; karte("Haus_", [q - b / 2, q, q + b / 2], [-3] * 3, [h - 1.5, h - 1.5 + dachh, h - 1.5], y, "Nachtferne")
            for dx, hz, br in w: karte("Fenster_", [q + dx - br / 2, q + dx + br / 2], [hz - 1.3] * 2, [hz - .1] * 2, y + .06, "Fensterlicht")
        wdh(x, b, tu)
    for mitte_, zahl, weit in ((70, 9, 45), (420, 16, 70), (650, 7, 35)):
        for i in range(zahl): haus_(mitte_ + z.uniform(-weit, weit), z.uniform(-52, -120), z.uniform(8, 14), z.choice((3.4, 6.0, 6.2)), z.choice((1, 2, 3, 4)))
    def kirche(q): karte("Turm", [q - 2.6, q - 2.59, q, q + 2.59, q + 2.6], [-3] * 5, [0, 17, 30, 17, 0], -112, "Nachtferne"); karte("Schiff_", [q + 2.6, q + 9, q + 18], [-3] * 3, [9, 13, 9], -112, "Nachtferne"); [karte("Fenster_", [q + d, q + d + .9], [1.5] * 2, [5.0] * 2, -111.9, "Fensterlicht") for d in (5, 8.4, 11.8)]
    wdh(430, 20, kirche)
    for i, (x, y) in enumerate(((190, -235), (235, -250), (285, -228), (560, -240), (610, -225))):  # Windraeder mit rotem Licht
        w0 = i * .9
        def rad(q):
            n = Vector((q, y, 52)); karte("Mast_", [q - .9, q + .9], [0] * 2, [52] * 2, y, "Nachtferne"); kasten("Gondel", tuple(n), (1.6, 3, 1.6), "Nachtferne", 0); kasten("Warnlicht", (q, y + 1.6, 53.4), (.9, .4, .9), "NeonRot", 0)
            for k in range(3): w = w0 + math.tau * k / 3; d = Vector((math.cos(w), 0, math.sin(w))); t = Vector((-d.z, 0, d.x)); roh("Blatt_", [n + t * .9, n - t * .9, n + d * 23 - t * .15, n + d * 23 + t * .15], [(0, 1, 2, 3)], ["Nachtferne"], glatt=False, dick=.1)
        wdh(x, 25, rad)
    for i in range(60):  # einzelne Lichter in der Weite
        x, y, h = z.uniform(0, P), z.uniform(-130, -200), z.uniform(1.8, 6); s = z.choice(("Fensterlicht", "Fensterlicht", "Laternenlicht")); wdh(x, 1, lambda q: karte("Funke", [q - .35, q + .35], [h - .35] * 2, [h + .35] * 2, y, s))


def nachthimmel():
    """Wolkendecke hinter der Nachtlandschaft, steht still. Die Farbe rechnet M_Nachthimmel aus der Hoehe (Bildlage in Metern)."""
    n = 24; e = [(330 * math.sin(w) , -330 * math.cos(w), h) for w in (math.radians(-80 + 160 * i / n) for i in range(n + 1)) for h in (-20, 190)]
    roh("Himmel", e, [(2 * i + 1, 2 * i + 3, 2 * i + 2, 2 * i) for i in range(n)], ["Nachthimmel"], glatt=False)



def silhouetten(z, xs, y0, tief, unten, hoch, quer=False, dicht=.24, nase=1):
    """Haeuserreihe als Schattenriss mit brennenden Fenstern, Front bei y0. quer: laengs Y statt X. nase: wohin die Front zeigt."""
    S = Sammler(); a, ende = xs; P = (lambda u, v, h: Vector((v, u, h))) if quer else (lambda u, v, h: Vector((u, v, h)))
    while a < ende:
        b = z.uniform(7, 15); h = hoch * z.uniform(.45, 1.1); q = P(a + b / 2, y0 - nase * tief / 2, (h + unten) / 2); kasten("Haus_", q, (tief, b, h - unten) if quer else (b, tief, h - unten), "Haeuserzeile", 0); art = z.random()
        if art < .3: g = h * z.uniform(.12, .3); q = P(a + b / 2, y0 - nase * tief / 2, h + g / 2); kasten("Haus_", q, (tief * .6, b * .5, g) if quer else (b * .5, tief * .6, g), "Haeuserzeile", 0)
        elif art < .5: q = P(a + b * .3, y0 - nase * tief / 2, h + 1.2); kasten("Schlot", q, (1.1, 1.1, 3.4), "Haeuserzeile", 0)
        elif art < .62: rohr("Mast_", [P(a + b / 2, y0 - nase, h), P(a + b / 2, y0 - nase, h + 5)], .07, "Haeuserzeile", weich=False, fein=0); kissen("Warnlicht_", P(a + b / 2, y0 - nase, h + 5.1), (.25, .25, .25), "Ruecklicht", n=6, m=4)
        ganz = z.random() * dicht
        for i in range(int((b - 1) / 1.5)):
            hell = z.random() < .10
            for j in range(int((h - unten - 3) / 2.9)):
                if z.random() < (.8 if hell else ganz):
                    u, t, w, g = a + 1.1 + i * 1.5, h - 1.8 - j * 2.9, .34, .62; e = [P(u + s * w, y0 + nase * .04, t + r * g) for s, r in ((-1, -1), (1, -1), (1, 1), (-1, 1))]; S.dazu(e, [(0, 1, 2, 3) if (nase > 0) == quer else (3, 2, 1, 0)], "Fensterlicht")
        a += b + z.choice((0, 0, .4, 3.5))
    if S.e: roh("Fenster_", S.e, S.f, S.s, S.w, glatt=False)


def bahnhofsnacht():
    """Alles rund um die Buehne Raum_Bahnsteig, damit keine Kamera ins Schwarze schaut: Bahnsteig, Dach und Gebaeude gehen weiter, dahinter Gleisfeld mit abgestellten Wagen, Masten, Signalen und Stellwerk, ringsum die Stadt und der Nachthimmel.
    Leuchtet selbst, wirft keine Schatten. Das Spiel stellt es von allein dazu (StartReel in CallowayFilm.cpp)."""
    z = random.Random(8); L = 13.0; n = 48; e = [(330 * math.sin(w), -330 * math.cos(w), h) for w in (math.tau * i / n for i in range(n + 1)) for h in (-20, 190)]
    roh("Himmel", e, [(2 * i + 1, 2 * i + 3, 2 * i + 2, 2 * i) for i in range(n)], ["Nachthimmel"], glatt=False)
    for x0, x1, y0, y1 in ((-330, -L, -330, 330), (L, 330, -330, 330), (-L, L, -330, -4.35), (-L, L, 7.3, 330)): roh("Feld", [(x0, y0, -1.08), (x1, y0, -1.08), (x1, y1, -1.08), (x0, y1, -1.08)], [(0, 1, 2, 3)], ["Nachtfeld"], glatt=False)
    for s in (-1, 1):
        m = lambda a, b: (s * (a + b) / 2, abs(b - a))
        for a, b, y0, y1, u, o, st in ((L, 46, .44, 7.0, -.20, 0, "Platten"), (L, 46, .10, .44, -.24, 0, "Kantstein"), (L, 46, .24, .40, -1.1, -.2, "Backstein"), (L, 46, .73, .83, 0, .003, "Weisswand"), (L, 34, 7.0, 16.0, -1.1, 4.6, "Backstein"), (L, 34, 6.9, 7.0, 4.46, 4.62, "Stein"), (L, 34, 6.9, 7.0, 0, .48, "Stein"),
                                   (L, 27, 1.05, 7.0, 3.84, 3.90, "Dachgrau"), (L, 27, .95, 1.09, 3.68, 3.86, "Dachgrau"), (L, 27, 4.29, 4.41, 3.60, 3.74, "Gruen"), (L, 24, -4.40, -4.00, -1.2, 2.7, "Backstein"), (L, 24, -4.46, -3.90, 2.70, 2.83, "Stein"), (L, 24, -4.02, -3.92, -1.02, -.42, "Stein")):
            x, br = m(a, b); kasten("Weiter", (x, (y0 + y1) / 2, (u + o) / 2), (br, y1 - y0, o - u), st, 0)
        kasten("Rampe", (s * 48.5, 3.5, -.62), (6, 6.6, .16), "Kantstein", 0, (0, s * .20, 0))
        for x in (16.0, 22.4): drehteil("Stuetze_", [(0, 0), (.17, 0), (.13, .05), (.12, .30), (.08, .39), (.072, 3.05), (.10, 3.10), (.075, 3.64)], (s * x, 4.35, 0), (0, 0, 1), "Gruen", 14)
        for x in range(14, 27, 3): kasten("Binder", (s * x, 4.0, 3.69), (.075, 5.9, .18), "Gruen", 0)
        for x in (15.0, 19.0, 23.0): kissen("Lampe_", (s * x, 2.55, 2.90), (.17, .17, .10), "Laternenlicht", n=10, m=6); drehteil("Schirm_", [(.03, 3.16), (.06, 3.10), (.25, 2.97), (.24, 2.95), (.05, 3.06)], (s * x, 2.55, 0), (0, 0, 1), "Gruen", 18); rohr("Pendel", [(s * x, 2.55, 3.12), (s * x, 2.55, 3.66)], .012, "Dunkel", weich=False)
        for x in range(15, 34, 3): kasten("Fenster", (s * (x + .3), 6.985, 1.75), (1.5, .03, 1.9), "Fensterlicht" if z.random() < .7 else "Dunkel", 0); [kasten("Sprosse_", (s * (x + .3) + q, 6.96, 1.75), (.05, .04, 1.95), "Gruen", 0) for q in (-.75, 0, .75)]; [kasten("Sprosse_", (s * (x + .3), 6.96, h), (1.55, .04, .05), "Gruen", 0) for h in (.8, 1.9, 2.7)]
        for x in (30.0, 39.0, 45.0): rohr("Mast", [(s * x, 5.2, 0), (s * x, 5.2, 4.4), (s * x, 4.6, 4.7)], .055, "Geruest"); kissen("Lampe_", (s * x, 4.5, 4.62), (.26, .16, .07), "Laternenlicht", n=10, m=6)
        # Gleise: das eigene laeuft gerade weiter, daneben faechert sich das Vorfeld auf
        for y1, x0 in ((-1.45, L), (-6.4, 26), (-11.0, 26), (-15.6, 34), (-20.2, 42)):
            w = lambda x: y1; kasten("Schotter_", (s * (x0 + 290) / 2, y1, -1.06), (290 - x0, 3.3, .10), "Schotter", 0)
            for t in (-.7525, .7525): kasten("Schiene_", (s * (x0 + 290) / 2, y1 + t, -.90), (290 - x0, .07, .155), "Stahl", 0)
            for i in range(int(min(46, 80 - x0) / .65)): kasten("Schwelle_", (s * (x0 + .3 + i * .65), y1, -.985), (.25, 2.5, .10), "Kantstein", 0)
        for y1, a, k_ in ((-6.4, 36, 3), (-11.0, 58, 4), (-15.6, 40, 2), (-20.2, 66, 3)):  # abgestellte Wagen, manche mit Licht
            for i in range(k_):
                x = s * (a + 9 + i * 18.4); an = z.random() < .45; kasten("Wagen", (x, y1, 1.25), (17.6, 2.9, 2.9), "Zuglack", .15); kasten("Wagendach", (x, y1, 2.80), (17.4, 2.5, .30), "Dachgrau", .12); kasten("Rahmen_", (x, y1, -.35), (16.8, 2.3, .40), "Dunkel", 0)
                for t in (-1, 1): [kasten("Wagenfenster", (x - 7.4 + j * 1.85, y1 + t * 1.455, 1.75), (1.25, .02, .85), "Fensterlicht" if an else "Glanz", 0) for j in range(9)]
                for t in (-6, 6): kasten("Drehgestell", (x + t, y1, -.62), (2.6, 2.0, .50), "Dunkel", .05)
        for i in range(9):  # Oberleitung und Signale
            x = s * (30 + i * 27); kasten("Fahrmast", (x, 1.55 if i > 1 else -3.6, 2.8), (.26, .26, 7.8), "Geruest", 0); kasten("Fahrmast", (x, -23.2, 2.8), (.26, .26, 7.8), "Geruest", 0); kasten("Querseil", (x, -10.8, 6.4), (.12, 25, .22), "Geruest", 0)
            if i % 2 == 0:
                for y1 in (-3.75, -8.7, -13.3): rohr("Signalmast", [(x + s * 6, y1, -1), (x + s * 6, y1, 3.6)], .06, "Geruest", weich=False); kasten("Signalschirm", (x + s * 6, y1, 3.3), (.10, .46, 1.05), "Dunkel", .03); kissen("Signallicht", (x + s * 5.93, y1, 3.3 + z.choice((-.28, .28))), (.06, .12, .12), z.choice(("Ruecklicht", "Ampelgruen", "Ruecklicht")), n=8, m=5)
        for y1 in (-1.45, -6.4, -11.0, -15.6, -20.2):
            for h in (5.0, 6.1): rohr("Fahrdraht", [(s * 13, y1, h), (s * 270, y1, h)], .018, "Dunkel", weich=False, fein=0)
        # Stellwerk mit hellem Fensterband
        sx = s * 62; kasten("Stellwerk", (sx, 6.5, 1.4), (7, 4.6, 5.0), "Backstein", 0); kasten("Kanzel", (sx, 6.4, 4.95), (7.8, 5.4, 2.1), "Dachgrau", .05); kasten("Stellwerkdach", (sx, 6.3, 6.2), (9.0, 6.6, .35), "Dunkel", .05)
        for t in range(6): kasten("Kanzellicht", (sx - 3.2 + t * 1.28, 3.68, 5.1), (1.12, .04, 1.1), "Fensterlicht", 0)
        for t in range(4): kasten("Kanzellicht", (sx - s * 3.92, 4.4 + t * 1.25, 5.1), (.04, 1.08, 1.1), "Fensterlicht", 0)
        # Hallen am Vorfeld und die Stadt an beiden Enden
        silhouetten(z, (-150, -26), s * 285, 16, -2, 34, True, .20, -s); silhouetten(z, (12, 170), s * 270, 14, -2, 26, True, .20, -s); silhouetten(z, (12, 95), s * 210, 12, -2, 15, True, .26, -s)
    silhouetten(z, (-260, 260), -44, 14, -2, 15); silhouetten(z, (-290, 290), -74, 16, -2, 30, dicht=.20); silhouetten(z, (-300, 300), -120, 18, -2, 58, dicht=.16)
    silhouetten(z, (-280, 280), 34, 14, -2, 17, nase=-1); silhouetten(z, (-290, 290), 70, 14, -2, 34, dicht=.18, nase=-1)
    drehteil("Mond", [(0, 0), (6.5, 0)], (-150, -262, 118), Vector((150, 262, -118)).normalized(), "Zifferblatt", 40, sicht=1)


def treppe():
    """Schmale Holztreppe in der Bar, hinten an der Wand bei +Y: Antritt bei x = -0,90, Lauf nach -X. Nach sechs Stufen verschwindet sie in einem Treppenhaus (x -3,8 bis -2,42)."""
    x0, stieg, tritt, y0, y1 = -.90, .185, .25, 2.40, 3.30; m, b = (y0 + y1) / 2, y1 - y0; wx = -2.42
    for i in range(13):
        x, z = x0 - tritt * i, stieg * (i + 1)
        if x < -3.75: break
        kasten("Tritt", (x - tritt / 2 + .012, m, z - .018), (tritt + .035, b - .07, .036), "Dielen", .010); kasten("Setz", (x - .008, m, z - .036 - (stieg - .036) / 2), (.016, b - .08, stieg - .036), "Taefelholz", 0)
    n = 6; ende = wx  # Wange zum Raum hin, darunter geschlossen und getaefelt
    netz("Wange", [(x, y, z) for y in (y0, y0 + .035) for x, z in ((x0 + .04, 0), (x0 + .04, .13), (ende, .13 + stieg / tritt * (x0 + .04 - ende)), (ende, 0))], [(0, 1, 2, 3), (4, 5, 6, 7), (0, 1, 5, 4), (1, 2, 6, 5), (2, 3, 7, 6), (3, 0, 4, 7)], ["Taefelholz"], glatt=False, mods=[("BEVEL", dict(width=.004, segments=1))])
    steil = stieg / tritt; oben = lambda x, d: d + steil * (x0 + .04 - x); w = math.atan(steil); l = math.hypot(x0 + .04 - ende, steil * (x0 + .04 - ende))
    kasten("Deckleiste", ((x0 + .04 + ende) / 2, y0 + .012, (oben(x0 + .04, .14) + oben(ende, .14)) / 2), (l, .062, .030), "Taefelholz", .006, (0, w, 0))
    for i in range(3):  # Fuellungen in der Wange
        a, e = x0 - .22 - i * .44, x0 - .22 - i * .44 - .34; netz("Fuellung", [(x, y, z) for y in (y0 - .012, y0 + .01) for x, z in ((a, .10), (a, oben(a, 0)), (e, oben(e, 0)), (e, .10))], [(0, 1, 2, 3), (4, 5, 6, 7), (0, 1, 5, 4), (1, 2, 6, 5), (2, 3, 7, 6), (3, 0, 4, 7)], ["Taefelholz"], glatt=False, mods=[("BEVEL", dict(width=.008, segments=2))])
    # Antrittspfosten, gedrechselte Staebe, Handlauf
    kasten("Pfosten", (x0 + .075, y0 + .012, .14), (.105, .105, .28), "Taefelholz", .010); drehteil("Pfosten", [(.044, .28), (.050, .30), (.034, .34), (.030, .42), (.040, .58), (.036, .74), (.028, .84), (.044, .88), (.044, .90)], (x0 + .075, y0 + .012, 0), (0, 0, 1), "Taefelholz", 18); kasten("Pfosten", (x0 + .075, y0 + .012, .98), (.10, .10, .17), "Taefelholz", .010)
    drehteil("Knauf", [(.030, 1.06), (.024, 1.08), (.046, 1.12), (.050, 1.15), (.038, 1.185), (0, 1.20)], (x0 + .075, y0 + .012, 0), (0, 0, 1), "Messing", 20)
    for i in range(2 * n):
        x = x0 - .03 - i * tritt / 2; z = oben(x, .15); drehteil("Stab", [(.016, z), (.016, z + .10), (.011, z + .13), (.019, z + .34), (.012, z + .58), (.015, z + .62), (.015, z + .80)], (x, y0 + .012, 0), (0, 0, 1), "Taefelholz", 10)
    p = [Vector((x, y0 + .012, oben(x, .96))) for x in (x0 + .06, ende)]; m1 = (p[0] + p[1]) / 2; kasten("Handlauf", m1, ((p[1] - p[0]).length, .062, .050), "Taefelholz", .018, (0, w, 0))
    # Treppenhaus: Wand mit Durchgang, innen ein warmes Licht
    hoch = RAUM[2]; z0 = oben(wx, 0); q = [(y0 + .06, 0), (y0 + .06, 2.62)] + [(m - (m - y0 - .06) * math.cos(math.pi * i / 12), 2.62 + .36 * math.sin(math.pi * i / 12)) for i in range(1, 12)] + [(y1 - .02, 2.62), (y1 - .02, 0)]
    wand("Treppenhaus", [(y0 - .06, 0), (y1, 0), (y1, hoch), (y0 - .06, hoch)], [[(y, max(z, .01)) for y, z in q]], lambda a, z: (wx, a, z), (1, 0, 0), "Wandblau", .10, "Taefelholz")
    kasten("Seite", ((wx - 3.8) / 2, y0 - .03, hoch / 2), (3.8 + wx, .06, hoch), "Wandblau", 0); kasten("Fussleiste", ((wx - 3.8) / 2, y0 - .072, .55), (3.8 + wx, .024, 1.1), "Taefelholz", .004); kasten("Leiste", ((wx - 3.8) / 2, y0 - .08, 1.12), (3.8 + wx, .045, .05), "Taefelholz", .006); kasten("Sockel", ((wx - 3.8) / 2, y0 - .08, .08), (3.8 + wx, .045, .16), "Taefelholz", .006)
    for i in range(2): kasten("Feld", (wx - .36 - i * .68, y0 - .09, .62), (.54, .016, .74), "Taefelholz", .008)
    kasten("Zarge", (wx + .012, y0 + .022, 1.31), (.05, .07, 2.62), "Taefelholz", .008); rohr("Zarge", [(wx + .014, a, z) for a, z in q[1:-1]], .030, "Taefelholz", weich=False)
    drehteil("Lampe", [(0, .10), (.05, .10), (.055, .08), (.02, .06), (.02, 0)], (-3.15, y1 - .02, 2.72), (0, -1, 0), "Messing", 16); drehteil("Birne", [(0, .22), (.04, .19), (.055, .15), (.04, .11), (.015, .10)], (-3.15, y1 - .02, 2.72), (0, -1, 0), "Lampenschirm", 16)


def tuerschild(x, y, z, w):
    """Kleines Messingschild an einer Tuer, vorn zeigt nach +Y und dann um w gedreht"""
    q = Matrix.Rotation(w, 3, "Z"); o = Vector((x, y, z)); kasten("Schild", o + q @ Vector((0, .012, 0)), (.26, .014, .09), "Messing", .005, (0, 0, w)); kasten("Schildfeld", o + q @ Vector((0, .021, 0)), (.22, .004, .055), "Dunkel", 0, (0, 0, w))
    for i, b in enumerate((.030, .022, .028, .024, .030)): kasten("Schrift", o + q @ Vector((-.07 + i * .035, .025, 0)), (b * .8, .004, .026), "Messing", 0, (0, 0, w))


def chefsessel():
    """Hoher Ledersessel auf Rollen, blickt nach +X. Ursprung am Boden unter der Mitte der Sitzflaeche, Sitz 0,46 m hoch."""
    kissen("Sitz", (.02, 0, .395), (.58, .56, .15), "Leder", eck=7, dicke=3.4, n=32); kasten("Schale", (-.01, 0, .315), (.50, .50, .035), "Edelholz", .012)
    M = Matrix.Translation((-.29, 0, .44)) @ Matrix.Rotation(-.17, 4, "Y"); unten, oben = M @ Vector((0, 0, .30)), M @ Vector((.03, 0, .70))
    kissen("Ruecken", unten, (.13, .54, .62), "Leder", (0, -.17, 0), eck=6, dicke=3.2, n=32); kissen("Kopf", oben, (.13, .46, .25), "Leder", (0, -.17, 0), eck=5, dicke=3.0, n=28); kissen("Schale", M @ Vector((-.055, 0, .40)), (.05, .52, .84), "Edelholz", (0, -.17, 0), eck=7, dicke=4, n=28)
    for z in (.16, .32, .48):
        for y in (-.15, 0, .15): drehteil("Knopf", [(0, .012), (.009, .009), (.012, 0)], M @ Vector((.062, y, z)), M.to_3x3() @ Vector((1, 0, 0)), "Leder", 10)
    for s in (-1, 1): rohr("Lehne", [(-.24, s * .30, .40), (-.20, s * .325, .62), (.02, s * .33, .655), (.22, s * .325, .64), (.24, s * .31, .50), (.18, s * .28, .36)], .016, "Edelholz"); kissen("Armpolster", (.02, s * .33, .672), (.36, .075, .05), "Leder", eck=4, dicke=3, n=20)
    drehteil("Saeule", [(.032, .30), (.032, .17), (.045, .15), (.045, .11), (0, .11)], (0, 0, 0), (0, 0, 1), "Messing", 20)
    for i in range(5): w = math.tau * i / 5 + .3; d = Vector((math.cos(w), math.sin(w), 0)); rohr("Fuss", [Vector((0, 0, .135)), d * .16 + Vector((0, 0, .115)), d * .31 + Vector((0, 0, .075))], .019, "Edelholz"); drehteil("Rolle", [(0, .018), (.028, .016), (.030, 0), (.028, -.016), (0, -.018)], d * .31 + Vector((0, 0, .030)), d.cross(Vector((0, 0, 1))), "Dunkel", 14)


def ledersofa(breit=2.10):
    """Chesterfield, blickt nach +X, laengs Y. Ursprung am Boden in der Mitte."""
    b = breit / 2; kasten("Rahmen", (0, 0, .22), (.80, breit - .10, .20), "Leder", .04)
    for i in range(3): kissen("Sitz", (.06, (i - 1) * (breit - .42) / 3, .385), (.62, (breit - .42) / 3 - .006, .17), "Leder", eck=8, dicke=3.6, n=28)
    kissen("Ruecken", (-.30, 0, .56), (.20, breit - .30, .46), "Leder", (0, -.10, 0), eck=8, dicke=3.4, n=32); rohr("Wulst", [(-.36, -b + .12, .745), (-.36, 0, .745), (-.36, b - .12, .745)], .078, "Leder", weich=False, fein=5)
    for s in (-1, 1): kissen("Arm", (-.01, s * (b - .11), .46), (.76, .17, .48), "Leder", eck=8, dicke=5, n=28); rohr("Rolle", [(-.38, s * (b - .10), .70), (.0, s * (b - .10), .70), (.37, s * (b - .10), .70)], .085, "Leder", weich=False, fein=5); drehteil("Schnecke", [(0, .014), (.050, .012), (.072, .003), (.080, -.004)], (.37, s * (b - .10), .70), (1, 0, 0), "Leder", 24)
    for z, n, v in ((.52, 8, 0), (.64, 9, .5)):
        for i in range(n): y = (i - (n - 1) / 2) * (breit - .44) / 9; drehteil("Knopf", [(0, .012), (.010, .008), (.014, 0)], (-.196 - (z - .56) * .10, y, z), (1, 0, .1), "Leder", 10)
    for i in range(21): drehteil("Nagel", [(0, .004), (.006, .003), (.008, 0)], (.401, (i - 10) * (breit - .24) / 20, .15), (1, 0, 0), "Messing", 6)
    for x in (-.32, .32):
        for s in (-1, 1): drehteil("Bein", [(.018, 0), (.030, .03), (.034, .08), (.026, .13)], (x, s * (b - .14), 0), (0, 0, 1), "Edelholz", 14)


def tresor():
    """Alter Geldschrank, Tuer nach +X, steht weit offen: Geldbuendel, Mappen und eine Kassette. Ursprung am Boden in der Mitte, 0,66 tief, 0,82 breit, 1,42 hoch."""
    t, b, h = .66, .82, 1.42; d = .07
    for x, y, z, l, q, k in ((-t / 2 + d / 2, 0, h / 2, d, b, h - .10), (0, -b / 2 + d / 2, h / 2, t, d, h - .10), (0, b / 2 - d / 2, h / 2, t, d, h - .10), (0, 0, .05 + d / 2, t, b, d), (0, 0, h - .05 - d / 2, t, b, d)): kasten("Schrank", (x, y, z), (l, q, k), "Zuglack", .012)
    kasten("Sockel", (0, 0, .035), (t - .04, b - .04, .07), "Dunkel", .01); kasten("Kappe", (0, 0, h - .035), (t + .03, b + .03, .05), "Zuglack", .014)
    for z in (.50, .92): kasten("Boden", (-.02, 0, z), (t - .12, b - 2 * d, .018), "Stahl", 0)
    kasten("Innen", (-t / 2 + d + .004, 0, h / 2), (.006, b - 2 * d, h - .22), "Buchrot", 0); z1 = random.Random(8)
    for i in range(11): x, y = .10 - .11 * (i % 2), -.24 + .085 * (i // 2); kasten("Geld", (x, y, .530 + .024 * (i % 3)), (.155, .072, .030), "Buchgruen", .003, (0, 0, z1.uniform(-.1, .1))); kasten("Band", (x, y, .530 + .024 * (i % 3)), (.030, .074, .032), "Papier", 0)
    for i in range(6): kasten("Mappe", (.04, -.27 + i * .055, 1.075), (.30, .040, .28 - .02 * (i % 3)), ("Buchrot", "Leder", "Buchhell", "Buchgruen")[i % 4], .003)
    kasten("Kassette", (.05, .17, .99), (.24, .20, .13), "Rot", .012); kasten("Griff", (.05, .17, 1.065), (.03, .10, .02), "Messing", .004); kasten("Karton", (.02, 0, .22), (.34, .44, .18), "Buchhell", .006)
    M = Matrix.Translation((t / 2, -b / 2, 0)) @ Matrix.Rotation(math.radians(-100), 4, "Z"); vor = set(bpy.data.objects); m, hz = b / 2, h / 2
    kasten("Tuer", (.045, m, hz), (.09, b, h - .14), "Zuglack", .012); kasten("Zapfenplatte", (-.018, m, hz), (.05, b - .17, h - .30), "Stahl", .008)
    for z in (.34, .71, 1.08): drehteil("Bolzen", [(0, .055), (.018, .052), (.020, .046), (.020, 0)], (-.018, b - .085, z), (0, 1, 0), "Messing", 14)
    for z in (.16, h - .16): kasten("Zier", (.092, m, z), (.004, b - .16, .010), "Messing", 0)
    for y in (.08, b - .08): kasten("Zier", (.092, y, hz), (.004, .010, h - .32), "Messing", 0)
    drehteil("Scheibe", [(0, .034), (.020, .034), (.024, .026), (.058, .022), (.066, .010), (.066, 0)], (.09, m, .92), (1, 0, 0), "Messing", 40); drehteil("Mitte", [(0, .012), (.030, .010), (.032, 0)], (.118, m, .92), (1, 0, 0), "Dunkel", 24)
    drehteil("Nabe", [(0, .085), (.026, .080), (.030, .060), (.018, .04), (.022, 0)], (.09, m, .66), (1, 0, 0), "Messing", 24)
    for i in range(5): w = math.tau * i / 5 + .3; e = Vector((.155, m + .13 * math.sin(w), .66 + .13 * math.cos(w))); rohr("Speiche", [(.155, m, .66), tuple(e)], .010, "Messing", weich=False); drehteil("Kugel", [(0, .020), (.016, .012), (.020, 0), (.016, -.012), (0, -.020)], e, (1, 0, 0), "Messing", 14)
    for z in (.30, 1.12): drehteil("Angel", [(0, .16), (.022, .155), (.022, .005), (0, 0)], (.03, -.012, z - .08), (0, 0, 1), "Stahl", 14)
    kasten("Schild", (.093, m, 1.16), (.006, .20, .07), "Messing", .003)
    bpy.context.view_layer.update()
    for o in set(bpy.data.objects) - vor: o.matrix_world = M @ o.matrix_world


def buero(tuer, bild, wandlampe, eigen=True):
    """Lucians Buero hinter der Bar. Aufruf nur ueber raum("Buero"). Schreibtisch vor der Wand bei -Y mit dem Stadtplan dahinter, links Tresor und Buecher, rechts Hausbar und Sessel, gegenueber das Sofa. Die Mitte bleibt frei."""
    l, b, h = RAUM; a, c = l / 2, b / 2; fz0, fz1 = .84, 2.56; fenster = ((-2.95, -1.65), (1.65, 2.95)); yy = -c - .10
    # Wand mit zwei Fenstern, draussen die Stadt
    for x0, x1, z0, z1 in ((-a, -2.95, 0, h), (-1.65, 1.65, 0, h), (2.95, a, 0, h)) + tuple(q for x0, x1 in fenster for q in ((x0, x1, 0, fz0), (x0, x1, fz1, h))): kasten("Wand", ((x0 + x1) / 2, -c - .09, (z0 + z1) / 2), (x1 - x0, .18, z1 - z0), "Tapete" if eigen else "Wandocker", 0)
    skyline(-c - .3, 1.2)
    for x0, x1 in fenster:
        m, w = (x0 + x1) / 2, x1 - x0
        for x in (x0 + .03, m, x1 - .03): kasten("Rahmen", (x, yy, (fz0 + fz1) / 2), (.06, .07, fz1 - fz0), "Taefelholz", .008)
        for z in (fz0 + .03, fz1 - .03, 2.02): kasten("Rahmen", (m, yy, z), (w, .07, .06), "Taefelholz", .008)
        kasten("Glas_", (m, yy - .012, (fz0 + fz1) / 2), (w, .006, fz1 - fz0), "Glas", 0); kasten("Bank", (m, -c + .04, fz0 - .02), (w + .22, .22, .045), "Taefelholz", .012); kasten("Schuerze", (m, -c + .035, fz0 - .08), (w + .12, .05, .09), "Taefelholz", .010)
        for x in (x0 - .06, x1 + .06): kasten("Futter", (x, -c + .02, (fz0 + fz1) / 2), (.12, .05, fz1 - fz0 + .20), "Taefelholz", .010)
        kasten("Futter", (m, -c + .02, fz1 + .06), (w + .24, .05, .12), "Taefelholz", .010); rohr("Stange", [(x0 - .26, -c + .14, 2.76), (x1 + .26, -c + .14, 2.76)], .014, "Messing", weich=False)
        for x in (x0 - .28, x1 + .28): drehteil("Endknauf", [(0, .035), (.022, .022), (.026, 0), (.014, -.018)], (x, -c + .14, 2.76), (math.copysign(1, x - m), 0, 0), "Messing", 14)
        for p, q in ((x0 - .25, x0 + .12), (x1 - .12, x1 + .25)): stelle(lambda: vorhang(p, q, 0, 2.70), (0, -c + .14, .04))
    # Taefelung rundum, Leisten, Stuck
    def taefel(x0, y0, x1, y1, n):
        d = Vector((x1 - x0, y1 - y0, 0)); lang = d.length; w = math.atan2(d.y, d.x); innen = Vector((-d.y, d.x, 0)) / lang; m = Vector((x0 + x1, y0 + y1, 0)) / 2
        for z, dick, hoch in ((.40, .03, .80), (.08, .055, .16), (.80, .05, .05)): kasten("Taefel", m + innen * dick / 2 + Vector((0, 0, z)), (lang, dick, hoch), "Taefelholz", .004 if hoch < .5 else 0, (0, 0, w))
        for i in range(n): kasten("Feld", Vector((x0, y0, .47)) + d * ((i + .5) / n) + innen * .035, (lang / n - .16, .02, .46), "Taefelholz", .012, (0, 0, w))
    taefel(a, c, -a, c, 9); taefel(-a, c, -a, -c, 8); taefel(a, -c, a, c, 8); taefel(-a, -c, a, -c, 9)
    for x in (-2.5, 0, 2.5): kasten("Balken", (x, 0, h - .07), (.16, b, .14), "Taefelholz", .014)
    tuer(a, 1.75, math.pi / 2); eigen and tuerschild(a - .10, 1.75, 1.62, math.pi / 2); tuer(-2.75, c, math.pi); wandlampe(a - .02, .75, math.pi / 2); wandlampe(-1.62, c - .02, math.pi); wandlampe(1.98, c - .02, math.pi)
    # Der Stadtplan hinter dem Schreibtisch, mit Nadeln und Faeden
    mz, bx, hz = 1.86, 1.62, 1.08; kasten("Rahmen", (0, -c + .03, mz), (bx + .16, .06, hz + .16), "Edelholz", .016); kasten("Zierrand", (0, -c + .055, mz), (bx + .05, .02, hz + .05), "Messing", .006)
    if eigen:
        q = roh("Stadtplan", [(bx / 2, -c + .068, mz - hz / 2), (-bx / 2, -c + .068, mz - hz / 2), (-bx / 2, -c + .068, mz + hz / 2), (bx / 2, -c + .068, mz + hz / 2)], [(0, 1, 2, 3)], ["Stadtplan"], glatt=False); u = q.data.uv_layers.new(name="UVMap")
        for i in q.data.loops: u.data[i.index].uv = ((0, .1667), (1, .1667), (1, .8333), (0, .8333))[i.vertex_index]
        nadeln = [(-.42, .22), (.18, .30), (.46, -.08), (-.12, -.20), (.30, -.32), (-.55, -.12)]
        for x, z in nadeln: drehteil("Nadel", [(0, .022), (.009, .018), (.011, .010), (.006, .002), (.002, 0)], (x, -c + .068, mz + z), (0, 1, 0), "Rot", 10)
        for i, j in ((0, 3), (3, 4), (3, 1), (1, 2), (5, 3)): rohr("Faden", [(nadeln[i][0], -c + .080, mz + nadeln[i][1]), (nadeln[j][0], -c + .080, mz + nadeln[j][1])], .0018, "Rot", weich=False)
        rohr("Bildlampe", [(0, -c + .02, mz + .70), (0, -c + .20, mz + .74), (0, -c + .24, mz + .70)], .009, "Messing"); rohr("Lampenrohr", [(-.30, -c + .24, mz + .69), (.30, -c + .24, mz + .69)], .028, "Messing", weich=False); kasten("Licht", (0, -c + .235, mz + .664), (.54, .024, .010), "Gluehbirne", 0)
    else: kasten("Leinwand", (0, -c + .070, mz), (bx, .01, hz), "Gemaelde", 0)
    # Schreibtisch: zwei Schraenke, Lederauflage, Platz fuer die Knie zur Wand hin
    dy, f, hinten = -1.55, "Edelholz", -1
    kasten("Platte", (0, dy, .765), (2.02, .94, .045), f, .014); kasten("Kante", (0, dy, .735), (1.96, .88, .022), f, .008); kasten("Leder", (0, dy - .02, .7885), (1.30, .62, .003), "Gruen", 0)
    for s in (-1, 1):
        kasten("Schrank", (s * .74, dy, .40), (.48, .82, .66), f, .010); kasten("Sockel", (s * .74, dy, .045), (.52, .86, .09), f, .010)
        for i in range(3): kasten("Schub", (s * .74, dy + hinten * .415, .19 + i * .205), (.42, .018, .185), f, .006); drehteil("Griff", [(0, .022), (.014, .016), (.006, 0)], (s * .74, dy + hinten * .424, .19 + i * .205), (0, hinten, 0), "Messing", 12)
        kasten("Fuellung", (s * .74, dy + .415, .40), (.36, .018, .50), f, .010)
        for x in (-.245, .245): kasten("Eckleiste", (s * .74 + x, dy + .415, .40), (.034, .024, .66), f, .006)
    kasten("Blende", (0, dy + .36, .42), (1.04, .03, .60), f, .006)
    for x in (-.26, .26): kasten("Fuellung", (x, dy + .378, .42), (.40, .016, .44), f, .010)
    # Darauf: Bankierlampe, Papiere, Buch, Whisky, Telefon, Aschenbecher, Feder
    t = .790; stelle(lambda: tischlampe(True), (.66, dy + .20, t - .002), math.radians(-90)); kasten("Unterlage", (0, dy - .22, t + .002), (.56, .40, .006), "Leder", .002)
    for x, y, w in ((.02, -.22, .06), (-.05, -.21, -.10), (.0, -.22, .0)): kasten("Papier", (x, dy + y, t + .007 + .0015 * abs(w * 10)), (.21, .297, .0015), "Papier", 0, (0, 0, w))
    for i in range(6): kasten("Zeile", (0, dy - .13 - i * .032, t + .0092), (.15 if i % 3 else .10, .004, .0006), "Dunkel", 0)
    rohr("Fueller", [(.14, dy - .26, t + .012), (.24, dy - .16, t + .014)], .006, "Dunkel", weich=False); kasten("Buch", (-.46, dy - .18, t + .020), (.24, .32, .038), "Leder", .006, (0, 0, .16)); kasten("Schnitt", (-.455, dy - .18, t + .020), (.236, .306, .028), "Papier", 0, (0, 0, .16)); kasten("Beschlag", (-.46, dy - .18, t + .0395), (.09, .09, .002), "Messing", 0, (0, 0, .16))
    for i in range(3): kasten("Mappe", (-.70, dy + .16, t + .010 + i * .016), (.24, .32, .013), ("Buchhell", "Buchrot", "Buchhell")[i], .002, (0, 0, .10 * i - .12))
    drehteil("Trinkglas", [(0, .008), (.032, .008), (.036, .082), (.0385, .082), (.0355, .001), (0, .001)], (.36, dy - .10, t), (0, 0, 1), "Glas", 22); drehteil("Whisky", [(0, .010), (.0315, .010), (.0330, .034), (0, .034)], (.36, dy - .10, t), (0, 0, 1), "Bernstein", 22)
    drehteil("Aschenbecher", [(0, .010), (.050, .010), (.062, .032), (.072, .032), (.064, .004), (0, .002)], (-.34, dy + .20, t), (0, 0, 1), "Marmor", 28); rohr("Zigarre", [(-.36, dy + .19, t + .034), (-.26, dy + .23, t + .040)], .008, "Leder", weich=False)
    # Sessel und Teppich
    stelle(chefsessel, (0, -2.42, 0), math.radians(90)); kasten("Teppich", (0, -.10, .008), (3.7, 2.7, .014), "Teppich", .004); kasten("Borte", (0, -.10, .0158), (3.40, 2.40, .0012), "Zierlack", 0); kasten("Feld_", (0, -.10, .0168), (3.34, 2.34, .0012), "Teppich", 0)
    for s in (-1, 1): kasten("Fransen", (s * 1.88, -.10, .006), (.06, 2.66, .006), "Leinen", 0)
    # Links: Tresor in der Ecke, Buecherwand
    stelle(tresor, (-3.42, -2.02, 0)); stelle(lambda: buecherwand(0, 0, 2.60, 2.62), (-a + .22, .62, 0), -math.pi / 2)
    drehteil("Globusfuss", [(0, 0), (.055, 0), (.050, .012), (.012, .03), (.010, .07), (0, .07)], (-3.44, -2.06, 1.42), (0, 0, 1), "Messing", 20); drehteil("Globus", [(0, .24), (.050, .230), (.085, .195), (.098, .15), (.085, .105), (.050, .070), (0, .06)], (-3.44, -2.06, 1.42), (0, 0, 1), "Buchgruen", 28); rohr("Meridian", [(-3.44, -2.06 + .11 * math.sin(w), 1.57 + .11 * math.cos(w)) for w in (math.pi * i / 10 for i in range(11))], .005, "Messing")
    # Rechts: Hausbar mit Karaffe, darueber ein Bild, Sessel mit Stehlampe unter dem Fenster
    sx, sy = 3.52, -.38; kasten("Anrichte", (sx, sy, .44), (.44, 1.36, .74), f, .012); kasten("Deckplatte", (sx - .01, sy, .83), (.50, 1.44, .035), "Marmor", .010)
    for i in (-1, 1): kasten("Tuer_", (sx - .226, sy + i * .335, .45), (.018, .62, .64), f, .010); kasten("Fuellung", (sx - .236, sy + i * .335, .45), (.014, .46, .48), f, .010); drehteil("Knopf", [(0, .024), (.014, .018), (.006, 0)], (sx - .236, sy + i * .06, .50), (-1, 0, 0), "Messing", 12)
    kasten("Tablett", (sx - .02, sy - .30, .853), (.30, .46, .010), "Messing", .004)
    drehteil("Karaffe", [(0, .003), (.052, .003), (.056, .02), (.054, .10), (.032, .135), (.018, .155), (.017, .195), (.023, .205), (.021, .206), (.015, .196)], (sx + .02, sy - .40, .859), (0, 0, 1), "Glas", 26); drehteil("Cognac", [(0, .006), (.049, .006), (.051, .02), (.050, .085), (0, .085)], (sx + .02, sy - .40, .859), (0, 0, 1), "Bernstein", 26); drehteil("Stopfen", [(0, .245), (.018, .238), (.022, .222), (.012, .205)], (sx + .02, sy - .40, .859), (0, 0, 1), "Glas", 18)
    for x, y in ((-.08, -.22), (.03, -.18), (-.10, -.36)): drehteil("Glas", [(0, .008), (.030, .008), (.034, .082), (.0365, .082), (.0335, .001), (0, .001)], (sx + x, sy + y, .859), (0, 0, 1), "Glas", 20)
    for y, r, g, s in ((.12, .036, .30, "Flaschengruen"), (.23, .038, .27, "Bernstein"), (.34, .034, .31, "Dunkel"), (.46, .040, .25, "Bernstein")): drehteil("Flasche", [(0, 0), (r, 0), (r, g * .58), (r * .4, g * .74), (r * .36, g), (0, g)], (sx + .06, sy + y, .848), (0, 0, 1), s, 18); drehteil("Etikett", [(r * 1.02, g * .16), (r * 1.02, g * .44)], (sx + .06, sy + y, .848), (0, 0, 1), "Papier", 18)
    bild(a - .03, sy, math.pi / 2, .95, .66); stelle(ohrensessel, (2.42, -2.02, 0), math.radians(140)); stelle(stehlampe, (3.34, -2.86, 0))
    # Gegenueber: Sofa mit niedrigem Tisch, darueber ein grosses Bild, Hutstaender an der Tuer
    stelle(ledersofa, (.18, c - .50, 0), -math.pi / 2); bild(.18, c - .03, math.pi, 1.30, .78); kasten("Couchtisch", (.18, 1.86, .40), (1.0, .50, .035), "Marmor", .010)
    for x in (-.44, .44):
        for y in (-.20, .20): kasten("Bein", (.18 + x, 1.86 + y, .19), (.035, .035, .38), "Messing", .004)
    for i in range(2): kasten("Zeitung", (.04 + i * .02, 1.86, .421 + i * .006), (.30, .22, .006), ("Papier", "Buchhell")[i], 0, (0, 0, .2 - i * .3))
    hx, hy = 3.36, 2.86; drehteil("Staender", [(0, 1.86), (.018, 1.85), (.026, 1.82), (.016, 1.79), (.018, .30), (.030, .27), (.030, .20), (.016, .16)], (hx, hy, 0), (0, 0, 1), "Taefelholz", 14)
    for i in range(4): w = math.tau * (i + .5) / 4; d = Vector((math.cos(w), math.sin(w), 0)); rohr("Fuss", [Vector((hx, hy, .24)) + d * .01, Vector((hx, hy, .20)) + d * .12, Vector((hx, hy, .02)) + d * .24], .014, "Taefelholz"); rohr("Haken", [Vector((hx, hy, 1.70)), Vector((hx, hy, 1.69)) + d * .10, Vector((hx, hy, 1.78)) + d * .15], .009, "Messing")
    stelle(lambda: hut("Fedora"), (hx - .10, hy - .10, 1.77), 2.4)
    # Leuchter: hoch genug, um darunter durchzugehen
    rohr("Kette", [(0, .10, h - .14), (0, .10, 2.80)], .008, "Messing", weich=False); drehteil("Nabe", [(0, 2.66), (.030, 2.67), (.045, 2.71), (.030, 2.78), (.012, 2.82)], (0, .10, 0), (0, 0, 1), "Messing", 20)
    for i in range(5):
        w = math.tau * i / 5; d = Vector((math.cos(w), math.sin(w), 0)); p = Vector((0, .10, 0)) + d * .36; rohr("Arm", [Vector((0, .10, 2.71)) + d * .03, Vector((0, .10, 2.64)) + d * .20, p + Vector((0, 0, 2.70))], .009, "Messing")
        drehteil("Schirm", [(.040, 2.84), (.085, 2.73), (.083, 2.73), (.038, 2.84)], p, (0, 0, 1), "Lampenschirm", 20); drehteil("Birne", [(0, 2.80), (.020, 2.78), (.024, 2.75), (.012, 2.71)], p, (0, 0, 1), "Gluehbirne", 12)


def ohrensessel():
    """Ohrensessel aus Leder, blickt nach +X. Ursprung am Boden unter der Mitte der Sitzflaeche, Sitz 0,46 m hoch, 0,60 tief."""
    kasten("Rahmen", (-.02, 0, .235), (.66, .74, .17), "Leder", .035); kissen("Sitzkissen", (.015, 0, .385), (.64, .56, .155), "Leder", eck=7, dicke=3.4, n=32); rohr("Keder", [(.335 - .02 * abs(q) ** 3, q * .27, .385) for q in (-1, -.6, 0, .6, 1)], .006, "Taefelholz")
    # Ruecken: nach hinten geneigt, oben sanft gewoelbt
    e = []; nu, nv = 14, 12; M = Matrix.Translation((-.30, 0, .30)) @ Matrix.Rotation(-.20, 4, "Y")
    for seite in (0, 1):
        for j in range(nv + 1):
            v = j / nv
            for i in range(nu + 1):
                u = i / nu * 2 - 1; oben = .90 - .10 * abs(u) ** 2.6; z = v * oben; b = .30 + .035 * v; bauch = .055 * (1 - abs(u) ** 4) * (.55 + .45 * math.sin(math.pi * min(1, v * 1.1))) * (1 - v ** 9)
                knopf = sum(math.exp(-(((u * b - ky) ** 2 + (z - kz) ** 2) / .0011)) for kz, kk in ((.36, (-.14, 0, .14)), (.50, (-.07, .07)), (.64, (-.14, 0, .14))) for ky in kk) if not seite else 0
                e.append(M @ Vector((bauch + .045 - .026 * knopf if not seite else -.055 - .02 * (1 - u * u) * (1 - v ** 6), u * b, z)))
    w = nu + 1; k = w * (nv + 1); f = [(s * k + j * w + i, s * k + j * w + i + 1, s * k + j * w + w + i + 1, s * k + j * w + w + i) for s in (0, 1) for j in range(nv) for i in range(nu)]; rand = [i for i in range(w)] + [j * w + nu for j in range(1, nv + 1)] + [nv * w + i for i in range(nu - 1, -1, -1)] + [j * w for j in range(nv - 1, 0, -1)]
    netz("Ruecken", e, f + [(rand[i], rand[(i + 1) % len(rand)], k + rand[(i + 1) % len(rand)], k + rand[i]) for i in range(len(rand))], ["Leder"], mods=[("BEVEL", dict(width=.012, segments=2, limit_method="ANGLE", angle_limit=1.0))])
    for kz, kk in ((.36, (-.14, 0, .14)), (.50, (-.07, .07)), (.64, (-.14, 0, .14))):
        for ky in kk: drehteil("Knopf", [(0, .012), (.008, .009), (.011, 0)], M @ Vector((.072, ky, kz)), M.to_3x3() @ Vector((1, 0, 0)), "Leder", 10)
    for s in (-1, 1):
        # Ohren: geschwungene Backen, oben am breitesten; Armlehnen mit Rolle vorn
        ohr = [(-.02, .16), (.13, .20), (.20, .36), (.235, .56), (.20, .74), (.10, .845), (-.03, .83)]; q = [M @ Vector((x, s * (.315 + .028 * (z - .2)), z)) for x, z in ohr]; q2 = [M @ Vector((x, s * (.375 + .035 * (z - .2)), z)) for x, z in ohr]; n = len(ohr)
        netz("Ohr", q + q2, [tuple(range(n)), tuple(range(n, 2 * n))] + [(i, (i + 1) % n, n + (i + 1) % n, n + i) for i in range(n)], ["Leder"], mods=[("BEVEL", dict(width=.026, segments=4, affect="EDGES")), ("WEIGHTED_NORMAL", dict())])
        kissen("Armlehne", (.02, s * .345, .44), (.68, .125, .36), "Leder", eck=7, dicke=5, n=28); rohr("Rolle", [(-.27, s * .352, .620), (.10, s * .354, .612), (.345, s * .352, .600)], .062, "Leder", weich=False, fein=4)
        drehteil("Schnecke", [(0, .012), (.040, .010), (.052, .002), (.056, -.004)], (.345, s * .352, .600), (1, 0, 0), "Leder", 20)
        for i in range(7): drehteil("Nagel", [(0, .004), (.005, .003), (.007, 0)], (.348, s * .352 + .046 * math.cos(math.tau * i / 7), .600 + .046 * math.sin(math.tau * i / 7)), (1, 0, 0), "Messing", 6)
        for i in range(8): drehteil("Nagel", [(0, .004), (.005, .003), (.007, 0)], (.311, s * (.03 + i * .044), .172), (1, 0, 0), "Messing", 6)
        drehteil("Bein", [(.018, 0), (.022, .012), (.016, .03), (.026, .10), (.032, .16)], (.25, s * .29, 0), (0, 0, 1), "Taefelholz", 14); rohr("Bein", [(-.36, s * .27, 0), (-.31, s * .28, .08), (-.27, s * .29, .17)], .022, "Taefelholz")


def stehlampe():
    drehteil("Fuss", [(0, .035), (.03, .035), (.05, .025), (.14, .018), (.15, .008), (.15, 0), (0, 0)], (0, 0, 0), (0, 0, 1), "Messing", 32); drehteil("Stange", [(.011, .03), (.011, .55), (.020, .57), (.020, .60), (.011, .62), (.011, 1.42), (.022, 1.44), (0, 1.46)], (0, 0, 0), (0, 0, 1), "Messing", 14)
    drehteil("Schirm", [(.235, 1.36), (.232, 1.36), (.142, 1.66), (.145, 1.66), (.235, 1.36)], (0, 0, 0), (0, 0, 1), "Lampenschirm", 36); drehteil("Birne", [(0, 1.56), (.028, 1.54), (.032, 1.51), (.018, 1.46)], (0, 0, 0), (0, 0, 1), "Gluehbirne", 14); rohr("Kette", [(.06, 0, 1.44), (.065, 0, 1.36), (.065, 0, 1.28)], .0022, "Messing"); drehteil("Perle", [(0, .012), (.008, .006), (0, -.004)], (.065, 0, 1.27), (0, 0, 1), "Messing", 8)


def tischlampe(gruen=False):
    if gruen:  # Bankierlampe
        drehteil("Fuss", [(0, .03), (.02, .03), (.075, .018), (.085, .008), (.085, 0), (0, 0)], (0, 0, 0), (0, 0, 1), "Messing", 24); rohr("Arm", [(0, 0, .02), (0, 0, .28), (.03, 0, .34)], .007, "Messing"); n = 10
        e = [(.03 + .062 * math.cos(math.pi * i / n), y * (.13 - .012 * (1 - math.sin(math.pi * i / n))), .325 + .062 * math.sin(math.pi * i / n)) for y in (-1, 1) for i in range(n + 1)]; roh("Schirm", e, [(i, i + 1, n + 2 + i, n + 1 + i) for i in range(n)][::1], ["Flaschengruen"], dick=.003); rohr("Roehre", [(.03, -.09, .335), (.03, .09, .335)], .012, "Gluehbirne", weich=False)
    else: drehteil("Fuss", [(0, 0), (.055, 0), (.06, .01), (.03, .03), (.045, .08), (.05, .12), (.025, .17), (.008, .19), (.008, .23)], (0, 0, 0), (0, 0, 1), "Messing", 20); drehteil("Schirm", [(.115, .20), (.112, .20), (.070, .33), (.073, .33), (.115, .20)], (0, 0, 0), (0, 0, 1), "Lampenschirm", 28)


def bett():
    """Messingbett 1,40 x 2,05 m, Kopf bei -X, Ursprung am Boden in der Mitte. Seit Jahren gemacht, eine Decke liegt am Fussende."""
    l, b = 2.05, 1.40
    for x, h in ((-l / 2, 1.22), (l / 2, .86)):
        for y in (-b / 2, b / 2): drehteil("Pfosten", [(0, 0), (.030, 0), (.034, .02), (.022, .05), (.022, h - .02), (.030, h - .01), (.030, h + .01), (.018, h + .025), (.036, h + .055), (.034, h + .085), (.014, h + .105), (0, h + .11)], (x, y, 0), (0, 0, 1), "Messing", 18)
        rohr("Bogen", [(x, -b / 2, h - .08), (x, -b * .30, h + .02), (x, 0, h + .07), (x, b * .30, h + .02), (x, b / 2, h - .08)], .017, "Messing"); rohr("Holm", [(x, -b / 2, .46), (x, b / 2, .46)], .015, "Messing", weich=False); rohr("Holm", [(x, -b / 2, h - .24), (x, b / 2, h - .24)], .012, "Messing", weich=False)
        for i in range(9): y = (i - 4) * b / 10; rohr("Stab", [(x, y, .46), (x, y, h - .24)], .008, "Messing", weich=False); drehteil("Perle", [(0, .02), (.016, .006), (.016, -.006), (0, -.02)], (x, y, (.46 + h - .24) / 2), (0, 0, 1), "Messing", 10)
    for s in (-1, 1): kasten("Seite", (0, s * (b / 2 - .02), .33), (l - .04, .035, .14), "Taefelholz", .008)
    kissen("Matratze", (0, 0, .45), (l - .06, b - .06, .24), "Leinen", eck=16, dicke=5, n=40)
    def tuch(name, x0, x1, h, s, saat, tief):  # Decke: liegt auf, faellt seitlich in Falten herab
        nx, ny = 26, 34; e = []
        for j in range(ny + 1):
            v = j / ny * 2 - 1; weit = b / 2 + .015 + (h - .60) * 1.6; bogen = abs(v) * (weit + tief)
            for i in range(nx + 1):
                x = x0 + (x1 - x0) * i / nx; falte = rauschen(x * 5 + saat, v * 3, saat)
                if bogen < weit: y, z = bogen, h - .035 * (bogen / weit) ** 8 + .010 * falte + .006 * rauschen(x * 14, v * 9, saat)
                else: d = bogen - weit; y, z = weit + .012 + .013 * math.sin(x * 21 + 2 * rauschen(x * 5, v)) * min(1, d / .15), h - .035 - d
                if i in (0, nx): z -= .012
                e.append((x, math.copysign(y, v), z))
        w = nx + 1; roh(name, e, [(j * w + i, j * w + i + 1, j * w + w + i + 1, j * w + w + i) for j in range(ny) for i in range(nx)], [s], dick=.006)
    tuch("Laken", -.40, l / 2 - .05, .600, "Leinen", 1.3, .24); tuch("Wolldecke", .18, l / 2 - .06, .622, "Decke_Wolle", 4.1, .30); kissen("Umschlag", (-.38, 0, .598), (.20, b - .02, .045), "Leinen", eck=9, dicke=2.4, n=32)
    for s in (-1, 1): kissen("Kopfkissen", (-.76, s * .33, .655), (.44, .60, .17), "Leinen", (0, -.26, s * .05), eck=3.6, dicke=2.1, n=32)


def zimmer():
    """Lucians altes Zimmer ueber der Bar, seit zwoelf Jahren unberuehrt. Aufruf nur ueber raum("Zimmer"). Moebel stehen an den Waenden, die Mitte bleibt frei."""
    l, b, h = RAUM; a, c = l / 2, b / 2; fx0, fx1, fz0, fz1 = -.55, 1.75, .62, 2.62; hell = lambda f, *x: stelle(f, *x)
    # Waende: hinten das grosse Fenster, links die Dachschraege
    kasten("Wand", (0, c + .06, h / 2), (l, .12, h), "Wandocker", 0)
    for x0, x1, z0, z1 in ((-a, fx0, 0, h), (fx1, a, 0, h), (fx0, fx1, 0, fz0), (fx0, fx1, fz1, h)): kasten("Wand", ((x0 + x1) / 2, -c - .09, (z0 + z1) / 2), (x1 - x0, .18, z1 - z0), "Wandocker", 0)
    sx, sz = -2.45, 2.05; w = math.atan2(h - sz, sx + a); lang = math.hypot(sx + a, h - sz); q = Vector((math.cos(w), 0, math.sin(w))); n = Vector((math.sin(w), 0, -math.cos(w))); m = Vector(((-a + sx) / 2, 0, (sz + h) / 2))
    kasten("Schraege", m - n * .06, (lang + .1, b, .12), "Putz", 0, (0, -w, 0)); kasten("Pfette", (sx + .02, 0, h - .08), (.17, b, .17), "Taefelholz", .015); kasten("Kniestock", (-a + .05, 0, sz), (.10, b, .12), "Taefelholz", .012)
    for y in (-2.45, -.82, .82, 2.45):
        kasten("Balken", ((sx + a) / 2, y, h - .075), (a - sx, .13, .15), "Taefelholz", .014); kasten("Sparren", m + n * .045 + Vector((0, y, 0)), (lang, .12, .11), "Taefelholz", .014, (0, -w, 0))
    for x0, y0, x1, y1 in ((a, c, -a, c), (-a, -c, a, -c)): kasten("Fussleiste", ((x0 + x1) / 2, (y0 + y1) / 2 - math.copysign(.012, y0), .08), (l, .024, .16), "Taefelholz", .006); kasten("Bilderleiste", ((x0 + x1) / 2, y0 - math.copysign(.012, y0), 2.72), (l, .024, .05), "Taefelholz", .008)
    for s in (-1, 1): kasten("Fussleiste", (s * (a - .012), 0, .08), (.024, b, .16), "Taefelholz", .006)
    # Tuer, genau wie in den anderen Raeumen
    y = 1.75; kasten("Tuer", (a - .04, y, 1.05), (.06, .92, 2.1), "Taefelholz", .01); kasten("Sturz", (a - .05, y, 2.16), (.13, 1.266, .22), "Taefelholz", .016); drehteil("Knauf", [(0, .05), (.026, .042), (.03, .028), (.012, .012), (.02, 0)], (a - .07, y + .38, 1.02), (-1, 0, 0), "Messing", 16); kasten("Riegel", (a - .078, y + .40, 1.30), (.018, .11, .05), "Messing", .004)
    for z, g in ((.55, .72), (1.52, .88)):
        for t in (-.21, .21): kasten("Fuellung", (a - .075, y + t, z), (.02, .32, g), "Taefelholz", .012)
    for t in (-.53, .53): kasten("Zarge", (a - .05, y + t, 1.08), (.11, .12, 2.16), "Taefelholz", .012)
    # Sprossenfenster, Vorhaenge, Heizkoerper, draussen die Stadt und das Neonschild der Bar
    skyline(-c - .3, 2.2, (fx0 + fx1) / 2 + .15); fw = fx1 - fx0; yy = -c - .10; mx = (fx0 + fx1) / 2
    for x in (fx0 + .035, mx, fx1 - .035): kasten("Rahmen", (x, yy, (fz0 + fz1) / 2), (.07, .07, fz1 - fz0), "Weisswand", .008)
    for z in (fz0 + .035, fz1 - .035, 2.02): kasten("Rahmen", (mx, yy, z), (fw, .07, .07), "Weisswand", .008)
    for i in range(1, 6):
        if i != 3: kasten("Sprosse", (fx0 + fw * i / 6, yy, (fz0 + fz1) / 2), (.026, .04, fz1 - fz0), "Weisswand", .005)
    for z in (1.10, 1.56): kasten("Sprosse", (mx, yy, z), (fw, .04, .026), "Weisswand", .005)
    kasten("Glas_", (mx, yy - .012, (fz0 + fz1) / 2), (fw, .006, fz1 - fz0), "Glas", 0); kasten("Fensterbank", (mx, -c + .05, fz0 - .02), (fw + .24, .26, .045), "Weisswand", .012); kasten("Griff", (mx + .05, yy + .05, 1.35), (.02, .03, .13), "Messing", .006)
    for s, x in ((-1, fx0 - .06), (1, fx1 + .06)): kasten("Futter", (x, -c + .018, (fz0 + fz1) / 2), (.12, .036, fz1 - fz0 + .24), "Weisswand", .010)
    kasten("Futter", (mx, -c + .018, fz1 + .06), (fw + .24, .036, .12), "Weisswand", .010); rohr("Stange", [(fx0 - .42, -c + .13, 2.78), (fx1 + .42, -c + .13, 2.78)], .014, "Messing", weich=False)
    for x in (fx0 - .44, fx1 + .44): drehteil("Endknauf", [(0, .035), (.022, .022), (.026, 0), (.014, -.018)], (x, -c + .13, 2.78), (math.copysign(1, x - mx), 0, 0), "Messing", 14)
    for x0, x1 in ((fx0 - .40, fx0 + .02), (fx1 - .02, fx1 + .40)): stelle(lambda: vorhang(x0, x1, 0, 2.70), (0, -c + .13, .05))
    for i in range(12): kissen("Rippe", (mx - .50 + i * .092, -c + .115, .31), (.078, .13, .50), "Weisswand", eck=3, dicke=5, n=12, m=8)
    rohr("Ventil", [(mx + .56, -c + .11, .12), (mx + .66, -c + .11, .12), (mx + .66, -c + .11, 0)], .013, "Messing"); kasten("Traeger", (mx, -c + .115, .06), (1.05, .05, .03), "Weisswand", .006)
    # Neonschild der Bar: haengt links am Haus, vom Zimmer aus sieht man es ganz. Ein Cocktailglas im Rahmen.
    sx0, sy, sz0 = -.78, -c - 1.25, 1.62; kasten("Schildkasten", (sx0, sy, sz0), (.10, .74, .94), "Dunkel", .02); kasten("Ausleger", (sx0, sy + .60, sz0 + .30), (.03, .60, .03), "Dunkel", .004)
    for s in (-1, 1):
        r = lambda u, v: (sx0 + s * .07, sy + u, sz0 + v); rohr("Neon", [r(-.33, -.43), r(-.33, .43), r(.33, .43), r(.33, -.43), r(-.33, -.43)], .013, "NeonRot", weich=False)
        rohr("Neon", [r(-.20, .26), r(0, .02), r(.20, .26), r(-.20, .26)], .012, "NeonBlau", weich=False); rohr("Neon", [r(0, .02), r(0, -.26)], .012, "NeonBlau", weich=False); rohr("Neon", [r(-.12, -.27), r(.12, -.27)], .012, "NeonBlau", weich=False); rohr("Neon", [r(-.02, .10), r(.15, .36)], .009, "NeonRot", weich=False)
    allee(mx + .15, -c - .3)
    # Moebel
    stelle(bett, (-2.72, -2.52, 0)); stelle(ohrensessel, (2.42, -2.20, 0), math.radians(150)); stelle(stehlampe, (3.32, -2.88, 0))
    kasten("Nachttisch", (-3.52, -1.52, .30), (.42, .40, .52), "Holz", .012); kasten("Platte", (-3.52, -1.52, .575), (.46, .44, .028), "Holz", .010); kasten("Schub", (-3.304, -1.52, .44), (.016, .33, .16), "Holz", .006); drehteil("Knopf", [(0, .022), (.012, .016), (.006, 0)], (-3.298, -1.52, .44), (1, 0, 0), "Messing", 12)
    stelle(tischlampe, (-3.60, -1.58, .589)); drehteil("Wecker", [(0, .022), (.042, .022), (.045, .016), (.045, -.016), (0, -.02)], (-3.42, -1.42, .642), (1, .2, 0), "Messing", 20); drehteil("Blatt", [(0, .0235), (.037, .0235)], (-3.42, -1.42, .642), (1, .2, 0), "Papier", 20, sicht=1)
    tx, ty = 1.62, -2.72; drehteil("Beistelltisch", [(0, .56), (.215, .56), (.225, .553), (.222, .54), (.20, .532), (.03, .53), (.022, .50), (.030, .34), (.020, .20), (.034, .14), (.03, .12), (0, .12)], (tx, ty, 0), (0, 0, 1), "Holz", 32)
    for i in range(3): w = math.tau * i / 3; rohr("Fuss", [(tx, ty, .15), (tx + .09 * math.cos(w), ty + .09 * math.sin(w), .12), (tx + .17 * math.cos(w), ty + .17 * math.sin(w), .012)], .013, "Holz")
    drehteil("Trinkglas", [(0, .008), (.030, .008), (.034, .082), (.0365, .082), (.0335, .001), (0, .001)], (tx + .08, ty + .05, .561), (0, 0, 1), "Glas", 20); drehteil("Aschenbecher", [(0, .008), (.045, .008), (.055, .028), (.062, .028), (.055, 0), (0, 0)], (tx + .02, ty + .14, .561), (0, 0, 1), "Messing", 20); kasten("Zeitung", (tx - .02, ty - .09, .568), (.26, .17, .012), "Papier", .004, (0, 0, .3))
    # Schreibtisch an der linken Wand, alter Stuhl davor
    dx, dy = -3.42, .95; kasten("Tischplatte", (dx, dy, .755), (.72, 1.50, .040), "Holz", .012); kasten("Leder", (dx + .02, dy, .777), (.50, 1.0, .004), "Leder", 0)
    for s in (-1, 1):
        kasten("Schrank", (dx, dy + s * .53, .39), (.62, .38, .69), "Holz", .010)
        for i in range(3): kasten("Schub", (dx + .315, dy + s * .53, .17 + i * .215), (.018, .33, .19), "Holz", .006); drehteil("Griff", [(0, .022), (.013, .016), (.006, 0)], (dx + .324, dy + s * .53, .17 + i * .215), (1, 0, 0), "Messing", 12)
    kasten("Rueckwand", (dx - .30, dy, .50), (.02, .72, .46), "Holz", 0); stelle(lambda: tischlampe(True), (dx - .12, dy + .45, .775)); stelle(stuhl, (-2.80, dy - .06, 0), math.radians(172))
    stelle(lambda: (kasten("Papier", (0, 0, .004), (.21, .297, .008), "Papier", 0), kasten("Papier", (.01, .02, .011), (.21, .297, .004), "Papier", 0, (0, 0, .2))), (dx + .06, dy, .779), .1); rohr("Stift", [(dx + .20, dy + .10, .800), (dx + .10, dy + .17, .800)], .004, "Messing", weich=False); drehteil("Becher", [(0, 0), (.036, 0), (.038, .09), (.034, .09), (.032, .01), (0, .01)], (dx - .20, dy - .52, .775), (0, 0, 1), "Kupfer", 18)
    for i in range(3): kasten("Buch", (dx - .16, dy - .24, .795 + i * .034), (.16, .235, .032), ("Buchrot", "Leder", "Buchgruen")[i], .003, (0, 0, .12 * i - .1))
    def foto(x, y, z, dreh, bx, hz, kipp=0.0, stand=False):  # altes Foto im Rahmen
        M = Matrix.Translation((x, y, z)) @ Matrix.Rotation(dreh, 4, "Z") @ Matrix.Rotation(kipp, 4, "X"); vor = set(bpy.data.objects)
        kasten("Rahmen", (0, 0, 0), (bx, .018, hz), "Holz" if (int(bx * 100) % 2) else "Messing", .004); kasten("Passe", (0, .0095, 0), (bx - .03, .003, hz - .03), "Papier", 0); kasten("Bild", (0, .0115, 0), (bx - .075, .002, hz - .075), "Gemaelde", 0)
        for o in set(bpy.data.objects) - vor: o.matrix_world = M @ o.matrix_world
    for y, z, bx, hz in ((.45, 1.42, .25, .31), (.80, 1.52, .32, .24), (1.20, 1.40, .24, .32), (1.55, 1.55, .27, .21), (.78, 1.20, .21, .17)): foto(-a + .012, y, z, -math.pi / 2, bx, hz)
    # Kleiderschrank mit Spiegeltuer, Buecherregal, beides an der Wand bei +Y (Vorderseite nach -Y)
    kx, ky = -1.75, c - .32; ringe("Schrank", .66, .29, .02, [(.03, 0), (.03, .10), (0, .12), (0, 2.02), (.02, 2.04), (.05, 2.10), (.055, 2.13), (0, 2.14)], "Taefelholz", (kx, ky, 0), 3)
    for s in (-1, 1):
        kasten("Schranktuer", (kx + s * .325, ky - .295, 1.13), (.61, .028, 1.66), "Taefelholz", .008); kasten("Schublade", (kx + s * .325, ky - .295, .21), (.61, .026, .15), "Taefelholz", .008); drehteil("Knopf", [(0, .024), (.014, .018), (.007, 0)], (kx + s * .325, ky - .308, .21), (0, -1, 0), "Messing", 12); rohr("Griff", [(kx + s * .05, ky - .308, 1.02), (kx + s * .05, ky - .335, 1.04), (kx + s * .05, ky - .335, 1.12), (kx + s * .05, ky - .308, 1.14)], .005, "Messing")
    kasten("Spiegelrahmen", (kx + .325, ky - .312, 1.16), (.47, .014, 1.46), "Messing", .005); kasten("Spiegelglas", (kx + .325, ky - .320, 1.16), (.44, .004, 1.43), "Spiegel", 0); kasten("Fuellung", (kx - .325, ky - .312, 1.16), (.44, .014, 1.43), "Taefelholz", .012); kasten("Koffer", (kx - .15, ky, 2.24), (.62, .40, .19), "Leder", .025); rohr("Koffergriff", [(kx - .22, ky - .20, 2.24), (kx - .20, ky - .23, 2.25), (kx - .10, ky - .23, 2.25), (kx - .08, ky - .20, 2.24)], .008, "Dunkel")
    for x in (-.32, .02): kasten("Schnalle", (kx + x, ky - .203, 2.25), (.035, .012, .05), "Messing", .003)
    stelle(lambda: buecherwand(0, 0, 1.45, 2.15), (.55, c - .18, 0), math.pi)
    for x, z in ((.02, 1.55), (1.02, .86), (.62, 1.20)): foto(x, c - .34, z, math.pi + .15, .15, .19, .0)
    # Hutstaender neben der Tuer, ein Hut und ein Schal sind geblieben
    hx, hy = 3.40, 2.86; drehteil("Staender", [(0, 1.86), (.018, 1.85), (.026, 1.82), (.016, 1.79), (.018, .30), (.030, .27), (.030, .20), (.016, .16)], (hx, hy, 0), (0, 0, 1), "Taefelholz", 14)
    for i in range(4): w = math.tau * (i + .5) / 4; d = Vector((math.cos(w), math.sin(w), 0)); rohr("Fuss", [Vector((hx, hy, .24)) + d * .01, Vector((hx, hy, .20)) + d * .12, Vector((hx, hy, .02)) + d * .24], .014, "Taefelholz"); rohr("Haken", [Vector((hx, hy, 1.64)) + d * .01, Vector((hx, hy, 1.60)) + d * .10, Vector((hx, hy, 1.68)) + d * .17, Vector((hx, hy, 1.78)) + d * .15], .010, "Taefelholz"); drehteil("Perle", [(0, .016), (.015, 0), (0, -.016)], Vector((hx, hy, 1.79)) + d * .15, (0, 0, 1), "Taefelholz", 10)
    stelle(lambda: hut("Fedora"), (hx - .10, hy - .10, 1.77), 2.4)
    # Licht: Deckenlampe hoch genug zum Durchgehen, dazu Bilder und Teppich
    rohr("Kabel", [(.2, 0, h - .1), (.2, 0, 2.86)], .006, "Dunkel", weich=False); drehteil("Deckenlampe", [(.03, 2.88), (.05, 2.86), (.21, 2.74), (.22, 2.72), (.208, 2.72), (.05, 2.83), (.03, 2.84)], (.2, 0, 0), (0, 0, 1), "Messing", 32); drehteil("Birne", [(0, 2.83), (.03, 2.81), (.042, 2.77), (.03, 2.735), (0, 2.725)], (.2, 0, 0), (0, 0, 1), "Gluehbirne", 16)
    kasten("Teppich", (.25, -.15, .008), (3.0, 2.1, .014), "Teppich", .004)
    for y in (-1.20, .90): kasten("Fransen", (.25, y, .006), (2.96, .05, .006), "Leinen", 0)
    y = -.45; kasten("Tuer", (a - .04, y, 1.05), (.06, .82, 2.1), "Taefelholz", .01); kasten("Sturz", (a - .05, y, 2.16), (.13, 1.166, .22), "Taefelholz", .016); drehteil("Knauf", [(0, .05), (.026, .042), (.03, .028), (.012, .012), (.02, 0)], (a - .07, y - .33, 1.02), (-1, 0, 0), "Messing", 16)  # Hintertreppe ins Buero
    for z, g in ((.55, .72), (1.52, .88)): kasten("Fuellung", (a - .075, y, z), (.02, .60, g), "Taefelholz", .012)
    for t in (-.48, .48): kasten("Zarge", (a - .05, y + t, 1.08), (.11, .12, 2.16), "Taefelholz", .012)
    tuerschild(a - .078, y, 1.62, math.pi / 2); foto(2.05, c - .012, 1.62, math.pi, .30, .38); foto(2.48, c - .012, 1.55, math.pi, .23, .29); kasten("Kalender", (2.80, c - .008, 1.60), (.20, .012, .30), "Papier", .002); kasten("Kalenderkopf", (2.80, c - .016, 1.71), (.18, .004, .07), "Buchrot", 0)


def skyline(y, hoch, gasse=None):
    """Port Halden bei Nacht vor dem Fenster: Haeuser in drei Reihen, einzelne Fenster brennen"""
    import random; z1 = random.Random(31); e, f = [], []
    kasten("Nacht", (0, y - 26, 2), (90, .1, 50), "Stadtnacht", 0); kasten("Dunst", (0, y - 14, -hoch - 5), (90, 24, .1), "Stadtnacht", 0)
    for weit, breite, oben in ((5, 2.2, 1.2), (10, 3.2, 4.2), (18, 4.6, 8.5)):
        x = -weit * 1.5 - 5
        while x < weit * 1.5 + 5:
            b1, h1 = breite * z1.uniform(.7, 1.3), oben * z1.uniform(.35, 1.2) - hoch * .35; v = y - weit
            if gasse is not None and weit < 18 and abs(x - gasse) < b1 / 2 + 2.9: x += b1 + .2; continue  # hier laeuft die Strasse durch
            kasten("Haus", (x, v - 1, h1 / 2 - 12), (b1, 2, h1 + 24), "Haeuserzeile", 0); q = b1 * z1.uniform(.55, .75); g = b1 * z1.uniform(.25, .6); kasten("Stufe", (x, v - 1.2, h1 + g / 2), (q, 1.5, g), "Haeuserzeile", 0); spitz = z1.random()
            if spitz < .45: kasten("Turm", (x, v - 1.2, h1 + g * 1.5), (q * .5, 1.0, g), "Haeuserzeile", 0); rohr("Mast", [(x, v - 1.2, h1 + g * 2), (x, v - 1.2, h1 + g * 2 + b1 * .5)], .02 + weit * .002, "Haeuserzeile", weich=False)
            s = .24 + weit * .010
            for i in range(int(b1 / s) - 1):
                for j in range(int(9 / (s * 1.35))):
                    if z1.random() < .30:
                        a, c = x - b1 / 2 + s * (i + .75), h1 - s * 1.35 * (j + .8); k = len(e); w, g = s * .26, s * .40; e += [(a - w, v + .02, c - g), (a + w, v + .02, c - g), (a + w, v + .02, c + g), (a - w, v + .02, c + g)]; f.append((k + 3, k + 2, k + 1, k))
            x += b1 + z1.uniform(.05, .5)
    roh("Fensterlicht", e, f, ["Fensterlicht"], glatt=False)


def allee(x, y):
    """Blick die Strasse hinunter, im halben Massstab: Haeuser links und rechts, Laternen, Autos, Leuchtschriften, nasser Asphalt. x: Mitte der Strasse, y: Hauswand."""
    import random; z1 = random.Random(12); boden, weit = -2.7, 25; licht = {n: ([], []) for n in ("Fensterlicht", "Laternenlicht", "Nachtschein", "NeonRot", "NeonBlau")}
    def fleck(stoff, *e): f, g = licht[stoff]; k = len(f); f += e; g += [(k, k + 1, k + 2, k + 3), (k + 3, k + 2, k + 1, k)]
    kasten("Asphalt", (x, y - weit / 2 - 1, boden - .05), (5.2, weit, .1), "Haeuserzeile", 0)
    for s in (-1, 1):
        v = y - 2.0
        while v > y - weit:
            tief, h = z1.uniform(2.0, 3.4), z1.uniform(3.2, 7.4); wand = x + s * 2.6; kasten("Haus", (wand + s * 1.5, v - tief / 2, boden + h / 2), (3, tief - .04, h), "Haeuserzeile", 0); kasten("Gesims", (wand + s * 1.45, v - tief / 2, boden + h), (3.1, tief + .04, .10), "Haeuserzeile", 0)
            voll = z1.choice((.22, .35, .6)); q = lambda d, z, w, g: ((wand - s * .02, v - d - w, z - g), (wand - s * .02, v - d + w, z - g), (wand - s * .02, v - d + w, z + g), (wand - s * .02, v - d - w, z + g))
            for i in range(int(tief / .42)):
                for j in range(int((h - 1.2) / .62)):
                    if z1.random() < voll: fleck("Fensterlicht", *q(.24 + i * .42, boden + 1.35 + j * .62, .10, .19))
            if z1.random() < .75: fleck("Fensterlicht", *q(tief / 2, boden + .48, tief * .36, .26))  # Ladenfenster
            if z1.random() < .55:  # Leuchtschrift steht in die Strasse hinein, zu uns gedreht
                n = z1.choice(("NeonRot", "NeonBlau")); m, z, g = v - .3, boden + z1.uniform(1.6, 2.6), z1.uniform(.25, .55); fleck(n, *((wand - s * o, m, z + u) for o, u in ((.08, -g), (.20, -g), (.20, g), (.08, g))))
            v -= tief
        for i in range(9):  # Laternen
            v = y - 2.4 - i * 2.7; k = x + s * 2.05; rohr("Mast", [(k, v, boden), (k, v, boden + 2.25), (k - s * .30, v, boden + 2.38)], .018, "Haeuserzeile", weich=False)
            fleck("Laternenlicht", *((k - s * .30 + o, v, boden + 2.33 + u) for o, u in ((-.07, -.035), (.07, -.035), (.07, .035), (-.07, .035))))
        for i in range(6):  # Autos: Rechtsverkehr, vom Fenster aus fahren sie rechts weg (rot) und kommen links entgegen (weiss)
            v = y - 3.2 - i * 3.6 - z1.uniform(0, 1.2); k = x + s * .85; kasten("Auto", (k, v - 1.0, boden + .28), (.82, 1.9, .32), "Dunkel", .10); kasten("Dach", (k, v - 1.05, boden + .52), (.66, .95, .24), "Dunkel", .10)
            for o in (-.28, .28): n = "NeonRot" if s < 0 else "Laternenlicht"; fleck(n, *((k + o + d, v - .03, boden + .30 + u) for d, u in ((-.07, -.035), (.07, -.035), (.07, .035), (-.07, .035)))); (s > 0) and fleck("Nachtschein", *((k + o + d, v + u, boden + .008) for d, u in ((-.05, .1), (.05, .1), (.09, 1.2), (-.09, 1.2))))
    for n, (e, f) in licht.items(): roh("Stadtlicht_" + n, e, f, [n], glatt=False)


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
    """Mitte und Radius der Laubwolken des Strassenbaums: viele kleine, ungleich grosse, oben schmaler als in der Mitte"""
    z = random.Random(77); b = []
    for hoch, weit, n, g in ((2.95, 1.75, 6, .74), (3.55, 2.25, 8, .84), (4.35, 1.95, 7, .86), (5.05, 1.25, 5, .80), (5.65, .50, 2, .66), (3.95, .85, 3, .95)):
        for i in range(n): w = (i + z.uniform(-.28, .28)) * math.tau / n + hoch * 2.1; r = weit * z.uniform(.80, 1.12); b.append((Vector((math.cos(w) * r, math.sin(w) * r, hoch + z.uniform(-.24, .24))), g * z.uniform(.80, 1.16)))
    return b


def ast(p, r):
    """Ast aus fuenfeckigen Ringen, nach aussen duenner"""
    p = [Vector(q) for q in p]; e = []
    for i, q in enumerate(p):
        t = (p[min(i + 1, len(p) - 1)] - p[max(i - 1, 0)]).normalized(); a = t.orthogonal().normalized(); b = t.cross(a); k = r * (1 - .62 * i / (len(p) - 1)); e += [q + (a * math.cos(j * math.tau / 5) + b * math.sin(j * math.tau / 5)) * k for j in range(5)]
    netz("Ast", e, [(i * 5 + j, i * 5 + (j + 1) % 5, i * 5 + 5 + (j + 1) % 5, i * 5 + 5 + j) for i in range(len(p) - 1) for j in range(5)], ["Rinde"])


def baum():
    """Strassenbaum, gut 6 m hoch: Stamm, Aeste bis in jede Laubwolke und Karten mit einem Blattbueschel (Tools/laub_malen.py).
    Kein Kern: Von unten sieht man Aeste und Himmel durch. Die ganze Zahl im Bild-U sagt, wie tief eine Karte sitzt (0 aussen, 3 innen), LAUB macht sie dann dunkler."""
    z = random.Random(1931); alle = ballen()
    rohr("Stamm", [(0, 0, 0), (.03, .02, .9), (-.02, .05, 1.8), (.04, 0, 2.7)], .13, "Rinde"); ast([(.04, 0, 2.5), (-.03, .05, 3.6), (.05, -.03, 4.6), (0, 0, 5.5)], .13); drehteil("Fuss", [(.25, 0), (.18, .12), (.14, .35), (.125, .6), (0, .6)], (0, 0, 0), (0, 0, 1), "Rinde", 10)
    for i, (q, _) in enumerate(alle[:-3]):
        ab = max(1.75, min(4.6, q.z - 1.15 - .1 * (i % 3))); ast([(0, 0, ab), (q.x * .45 + z.uniform(-.1, .1), q.y * .45 + z.uniform(-.1, .1), ab + (q.z - ab) * .38), (q.x * .9, q.y * .9, q.z)], .062 if i < 14 else .045)
    e, f, tief = [], [], []
    for m, g in alle:
        n = int((62 if m.z > 3.3 else 46) * g * g)
        for i in range(n):
            h = 1 - 2 * (i + .5) / n; w = i * 2.39996 + z.uniform(-.4, .4); d = Vector((math.sqrt(1 - h * h) * math.cos(w), math.sqrt(1 - h * h) * math.sin(w), h)); v = m + Vector((d.x, d.y, d.z * .82)) * g * (z.uniform(.45, 1.04) + .08 * max(0, z.gauss(0, .6)))
            innen = sum(1 for q, r in alle if (v - q).length < r * .80)
            if innen > 1: continue
            # Blaetter haengen eher flach und zeigen nach aussen, dazu etwas Zufall
            n0 = (d * .55 + Vector((z.gauss(0, .55), z.gauss(0, .55), .55 + z.gauss(0, .35)))).normalized(); quer = n0.cross(Vector((z.gauss(0, 1), z.gauss(0, 1), z.gauss(0, 1)))).normalized(); lang = n0.cross(quer).normalized(); t = z.uniform(.27, .42); k = len(e)
            e += [v - quer * t - lang * t, v + quer * t - lang * t, v + quer * t + lang * t, v - quer * t + lang * t]; f.append((k, k + 1, k + 2, k + 3)); aussen = max((v - Vector((0, 0, 4.1))).length / 2.6, 0); tief.append(min(3, max(0, int((1.02 - aussen) * 3.2) + (innen > 1))))
    o = netz("Laub", e, f, ["Laub"]); u = o.data.uv_layers.new(name="UVMap")
    for l in o.data.loops: a, b = ((.004, .004), (.996, .004), (.996, .996), (.004, .996))[l.vertex_index % 4]; u.data[l.index].uv = (a + tief[l.vertex_index // 4], b)


def laubnormalen(o):
    """Blaetter leuchten wie die Rundung ihrer Wolke, nicht jedes fuer sich. Sonst wirkt die Krone wie Konfetti. Alle neigen sich etwas nach oben, damit die Unterseite nicht schwarz wird."""
    me, alle, mitte = o.data, ballen(), Vector((0, 0, 3.6)); laub = {i for i, m in enumerate(me.materials) if m.name == "Laub"}
    def rund(v): m, g = min(alle, key=lambda b: (v - b[0]).length / b[1]); return ((v - m).normalized() * .60 + (v - mitte).normalized() * .45 + Vector((0, 0, .42))).normalized()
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
         **{"Grab_" + a: (lambda a=a: grab(a)) for a in GRABNAMEN}, "Zaun": zaun, "Friedhofstor": friedhofstor,
         "Fenster": fenster, "Lisene": lisene, "Brunnen": brunnen, "Denkmal": denkmal, "Feuertreppe": feuertreppe, "Eingang": eingang, "Markise": markise, "Wasserturm": wasserturm, "Schornstein": schornstein,
         "Sarg": sarg, "SargOffen": sargoffen, "Schirm": schirm, "GrabOffen": graboffen, "GrabTief": lambda: graboffen(True), "GrabBereit": lambda: graboffen("flach"), "GrabZu": grabzu, "SargGurt": sarggurt, "Raum_Friedhof": friedhofsfeld, "Kranz": kranz, "Zug": zug, "Fahrt": fahrt, "Nachthimmel": nachthimmel, "Raum_Bahnsteig": bahnsteig, "Bahnhofsnacht": bahnhofsnacht, "Raum_Deck": deck, "Raum_Kai": kai,
         "Container_Rot": lambda: seecontainer("Rost_Container", "HALDEN"), "Container_Blau": lambda: seecontainer("Blauschild", "NORDLINE"), "Container_Gruen": lambda: seecontainer("Gruen", "KORMORAN"), "Poller": hafenpoller, "Kutter": kutter, "Spielplatz": spielplatz, "Bolzplatz": bolzplatz, "Kleingarten": kleingarten, "Teich": teich, "Parkplatz": parkplatz, "Marktstand": marktstand, "Pavillon": pavillon, "Beet": beet, "Pool": pool,
         "Maske_Eule": maske, "Hut_Krone": krone, "Hut_Narr": narrenkappe, "Tisch": tisch, "Stuhl": stuhl, "Glaeser": glaeser, **{"Raum_" + n: (lambda n=n: raum(n)) for n in ("Bar", "Salon", "Theater", "Halle", "Turm", "Zimmer", "Buero", "Kontor")}}


def bilder_merken():
    """Merkt sich die Bildlage (UV) aller Teile. Das Zusammenbauen in autos_bauen.zusammen kennt sie nicht."""
    bpy.context.view_layer.update(); alle = {}
    for o in bpy.data.objects:
        if o.type != "MESH" or not o.data.uv_layers: continue
        me = o.data; me.calc_loop_triangles(); uv = me.uv_layers[0].data
        for t in me.loop_triangles:
            e = [o.matrix_world @ me.vertices[i].co for i in t.vertices]; m = sum(e, Vector()) / 3; alle.setdefault(me.materials[t.material_index].name, []).extend((m * .9 + v * .1, uv[l].uv.copy()) for v, l in zip(e, t.loops))
    return alle


def bilder_legen(o, alle):
    """Legt die gemerkten Bilder wieder auf. Alles andere bekommt eine schlichte Lage nach der Hauptrichtung (1 m = 1), damit Unreal saubere Tangenten rechnet."""
    from mathutils.kdtree import KDTree
    me = o.data; u = me.uv_layers.new(name="UVMap").data; achsen = ((1, 2), (0, 2), (0, 1))
    for p in me.polygons:
        a, b = achsen[max(range(3), key=lambda k: abs(p.normal[k]))]
        for l in p.loop_indices: v = me.vertices[me.loops[l].vertex_index].co; u[l].uv = (v[a], v[b])
    for i, m in enumerate(me.materials):
        if m.name not in alle: continue
        baum_ = KDTree(len(alle[m.name])); [baum_.insert(v, k) for k, (v, _) in enumerate(alle[m.name])]; baum_.balance()
        for p in me.polygons:
            if p.material_index == i:
                c = sum((me.vertices[k].co for k in p.vertices), Vector()) / len(p.vertices)
                for l in p.loop_indices:
                    _, k, weit = baum_.find(c * .9 + me.vertices[me.loops[l].vertex_index].co * .1)
                    if weit < 1e-3: u[l].uv = alle[m.name][k][1]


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
        A.MAT.clear(); TEILE[name](); uv = bilder_merken(); o = zusammen("SM_" + name, blech=False); bilder_legen(o, uv); laubnormalen(o) if name == "Baum" else None; print("##", name, len(o.data.polygons), [round(x, 2) for x in o.dimensions], [m.name for m in o.data.materials])
        if "bild" in sys.argv: schnappschuss(o, f"{ordner}/{name}.png")
        ausgeben(o, ordner); bpy.context.scene.unit_settings.scale_length = 1
        for x in list(bpy.data.objects): bpy.data.objects.remove(x)
        for x in list(bpy.data.materials): bpy.data.materials.remove(x)
