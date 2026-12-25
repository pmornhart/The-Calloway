"""Modelliert die Schaufenster-Auslagen in Blender (Modul bpy) und rendert sie in zwei Schichten:
vorn die Ware mit Durchsicht, hinten der Laden mit Regalen. Im Spiel verschieben sich beide gegeneinander, so wirkt das Fenster tief.

Aufruf: python Tools/auslagen_bauen.py [zwischenordner] [nur-diese-Namen ...]
Ergebnis: Rohdaten/Texturen/T_Auslage_Vorn.png und T_Auslage_Hinten.jpg, je 4 x 4 Felder zu 1024 x 512, Reihenfolge wie NAMEN."""
import math
import os
import random
import sys
import bpy
from mathutils import Vector

NAMEN = ["essen", "kiosk", "apotheke", "herren", "schuhe", "hut", "barbier", "blumen", "pfand", "auto", "bar", "halle", "baeckerei", "radio", "buecher", "schmuck"]
B, H = 4.4, 2.2
ZWISCHEN = sys.argv[1] if len(sys.argv) > 1 else "/tmp/auslagen"
D = bpy.data


def mat(farbe, rau=.5, metall=0., leucht=0., glas=False):
    name = repr((farbe, rau, metall, leucht, glas))
    if name in D.materials:
        return D.materials[name]
    m = D.materials.new(name); m.use_nodes = True
    b = m.node_tree.nodes["Principled BSDF"]
    b.inputs["Base Color"].default_value = (*farbe, 1); b.inputs["Roughness"].default_value = rau; b.inputs["Metallic"].default_value = metall
    if leucht:
        b.inputs["Emission Color"].default_value = (*farbe, 1); b.inputs["Emission Strength"].default_value = leucht
    if glas:
        b.inputs["Coat Weight"].default_value = 1.; b.inputs["Specular IOR Level"].default_value = 1.
    return m


def holz(farbe=(.16, .07, .03)):
    name = "holz%r" % (farbe,)
    if name in D.materials:
        return D.materials[name]
    m = D.materials.new(name); m.use_nodes = True; n = m.node_tree.nodes; l = m.node_tree.links
    t = n.new("ShaderNodeTexNoise"); k = n.new("ShaderNodeMapping"); c = n.new("ShaderNodeTexCoord"); r = n.new("ShaderNodeValToRGB")
    k.inputs["Scale"].default_value = (2, 2, 26); t.inputs["Scale"].default_value = 3
    r.color_ramp.elements[0].color = (*[x * .45 for x in farbe], 1); r.color_ramp.elements[1].color = (*[x * 1.5 for x in farbe], 1)
    r.color_ramp.elements[0].position = .3; r.color_ramp.elements[1].position = .7
    l.new(c.outputs["Object"], k.inputs[0]); l.new(k.outputs[0], t.inputs[0]); l.new(t.outputs[0], r.inputs[0]); l.new(r.outputs[0], n["Principled BSDF"].inputs["Base Color"])
    n["Principled BSDF"].inputs["Roughness"].default_value = .32
    return m


def fertig(o, m, glatt=True):
    o.data.materials.append(m)
    if glatt:
        for p in o.data.polygons:
            p.use_smooth = True
    return o


def netz(verts, faces, m, ort=(0, 0, 0), glatt=True, dreh=(0, 0, 0)):
    me = D.meshes.new("n"); me.from_pydata(verts, [], faces); me.update()
    o = D.objects.new("n", me); bpy.context.scene.collection.objects.link(o); o.location = ort; o.rotation_euler = dreh
    return fertig(o, m, glatt)


def quader(x, y, z, sx, sy, sz, m, rund=.006, dreh=(0, 0, 0)):
    v = [(a * sx / 2, b * sy / 2, c * sz / 2) for a in (-1, 1) for b in (-1, 1) for c in (-1, 1)]
    o = netz(v, [(0, 1, 3, 2), (4, 6, 7, 5), (0, 4, 5, 1), (2, 3, 7, 6), (0, 2, 6, 4), (1, 5, 7, 3)], m, (x, y, z), False, dreh)
    if rund:
        k = o.modifiers.new("b", "BEVEL"); k.width = rund; k.segments = 2
    return o


def dreh(x, y, z, profil, m, breit=1., tief=1., n=40, neig=(0, 0, 0), deckel=True):
    """Drehkoerper aus (Radius, Hoehe)"""
    v, f = [], []
    for r, h in profil:
        for i in range(n):
            a = 2 * math.pi * i / n; v.append((r * math.cos(a) * breit, r * math.sin(a) * tief, h))
    for k in range(len(profil) - 1):
        for i in range(n):
            j = (i + 1) % n; f.append((k * n + i, k * n + j, (k + 1) * n + j, (k + 1) * n + i))
    if deckel:
        f.append(tuple(range(n))[::-1]); f.append(tuple((len(profil) - 1) * n + i for i in range(n)))
    return netz(v, f, m, (x, y, z), True, neig)


def kugel(x, y, z, r, m, breit=1., tief=1., hoch=1., dr=(0, 0, 0)):
    return dreh(x, y, z, [(r * math.sin(math.pi * i / 14) + 1e-4, -r * math.cos(math.pi * i / 14) * hoch) for i in range(15)], m, breit, tief, 28, dr)


def rolle(x, y, z, r, lang, m, dr=(0, math.pi / 2, 0)):
    return dreh(x, y, z, [(r * .9, -lang / 2), (r, -lang / 2 + .01), (r, lang / 2 - .01), (r * .9, lang / 2)], m, 1, 1, 32, dr)


def text(t, x, y, z, hoehe, m, dick=.004):
    c = D.curves.new("t", "FONT"); c.body = t; c.size = hoehe; c.align_x = "CENTER"; c.extrude = dick
    c.font = D.fonts.get("zier") or lade_schrift()
    o = D.objects.new("t", c); bpy.context.scene.collection.objects.link(o); o.location = (x, y, z); o.rotation_euler = (math.pi / 2, 0, 0); c.materials.append(m); return o


def lade_schrift():
    f = D.fonts.load(os.path.join(os.path.dirname(os.path.dirname(os.path.abspath(__file__))), "Launcher/cmd/setup/schriften/zier.ttf")); f.name = "zier"; return f


ROT, GRUEN, BLAU, CREME, GOLD, SCHWARZ = (.32, .012, .015), (.02, .1, .05), (.02, .05, .16), (.62, .5, .34), (.75, .45, .13), (.012, .012, .014)
Zf = random.Random(1912)


def flasche(x, y, z, farbe, h=.3, etikett=CREME):
    r = h * .13
    dreh(x, y, z, [(r * .95, 0), (r, .01), (r, h * .55), (r * .8, h * .66), (r * .32, h * .76), (r * .3, h * .95), (r * .38, h * .96), (r * .38, h)], mat(farbe, .06, 0, 0, True))
    dreh(x, y, z + h * .15, [(r * 1.02, 0), (r * 1.02, h * .27)], mat(etikett, .7))


def dose(x, y, z, farbe, r=.05, h=.13):
    dreh(x, y, z, [(r * .94, 0), (r, .004), (r, h - .004), (r * .94, h)], mat(farbe, .35, .3)); dreh(x, y, z + h * .3, [(r * 1.01, 0), (r * 1.01, h * .4)], mat(CREME, .6))


def pyramide(x, y, z, farbe, unten=5):
    for k in range(unten):
        for i in range(unten - k):
            dose(x + (i - (unten - k - 1) / 2) * .108, y, z + k * .131, farbe)


def tisch(x, y, breit, tief, hoch, stoff=ROT):
    quader(x, y, hoch / 2, breit, tief, hoch, mat(stoff, .85), .015); quader(x, y - .005, hoch + .008, breit + .03, tief + .03, .02, holz(), .005)


def staender(x, y, z, h):
    dreh(x, y, z, [(.07, 0), (.07, .012), (.012, .03), (.012, h - .02), (.05, h)], mat(GOLD, .25, 1))


def hut(x, y, z, farbe, band=SCHWARZ, art=0, s=1.):
    m = mat(farbe, .9); dr = (Zf.uniform(-.08, .12), Zf.uniform(-.1, .1), Zf.uniform(-.5, .5))
    if art == 0:     # Fedora
        o = dreh(x, y, z, [(.02, .105), (.06, .125), (.085, .115), (.098, .06), (.106, .012), (.13, .004), (.175, .012), (.18, .017), (.13, .0), (.1, -.004)], m, .88 * s, 1.1 * s, 48, dr)
        for v in o.data.vertices:
            if v.co.z > .05 and abs(v.co.x) < .05 * s:
                v.co.z -= .03 * (1 - abs(v.co.x) / (.05 * s))
    elif art == 1:   # Melone
        o = dreh(x, y, z, [(.01, .15), (.05, .143), (.082, .115), (.1, .07), (.104, .01), (.13, .002), (.155, .02), (.158, .024), (.13, -.004)], m, .9 * s, 1.1 * s, 48, dr)
    else:            # Zylinder
        o = dreh(x, y, z, [(.01, .2), (.1, .2), (.103, .195), (.096, .1), (.1, .01), (.13, .002), (.155, .02), (.158, .024), (.13, -.004)], mat(farbe, .35), .9 * s, 1.1 * s, 48, dr)
    b = dreh(x, y, z + .008, [(.108, 0), (.106, .032)], mat(band, .5), .885 * s, 1.105 * s, 48, dr)
    return o, b


def bueste(x, y, z, farbe, hemd=(.7, .68, .62), krawatte=ROT, s=1.):
    """Schneiderbueste im Sakko mit Hemd, Revers und Krawatte"""
    m = mat(farbe, .88)
    dreh(x, y, z, [(.15 * s, 0), (.02, .02), (.016, .5 * s)], holz())
    dreh(x, y, z + .45 * s, [(.17, 0), (.178, .1), (.165, .25), (.185, .42), (.215, .55), (.2, .62), (.12, .68), (.062, .7)], m, 1.12 * s, .66 * s)
    dreh(x, y - .004, z + 1.13 * s, [(.066, 0), (.062, .06), (.05, .09), (.01, .1)], mat(hemd, .8), s, s * .95)
    v = [(-.062, 0, .69), (.062, 0, .69), (0, -.02, .36)]
    netz([(a * s, -.118 * s + b * s, c * s) for a, b, c in v], [(0, 1, 2)], mat(hemd, .8), (x, y - .012, z + .45 * s), False)
    netz([(a * s, -.132 * s, c * s) for a, c in ((-.016, .67), (.016, .67), (.026, .43), (0, .39), (-.026, .43))], [(0, 1, 2, 3, 4)], mat(krawatte, .4), (x, y - .014, z + .45 * s), False)
    for k in (-1, 1):
        netz([(k * a * s, b * s, c * s) for a, b, c in ((.062, -.07, .7), (.12, -.115, .6), (.085, -.136, .52), (.004, -.139, .34))], [(0, 1, 2, 3)], mat(tuple(f * .8 for f in farbe), .8), (x, y - .014, z + .45 * s), False)
        kugel(x + k * .185 * s, y, z + .965 * s, .05 * s, m, .9, 1.1, 1.5, (0, -k * .35, 0))
    for h in (.12, .22, .32):
        kugel(x + .012, y - .125 * s, z + (.45 + h) * s, .008, mat(SCHWARZ, .3))


def schuh(x, y, z, farbe, r=0.):
    m, d = mat(farbe, .16, 0, 0, True), []
    n, v, f = 26, [], []
    for i in range(15):       # Laengsschnitte von der Ferse zur Spitze
        t = i / 14; b = .036 + .012 * math.sin(t * 3.1) - (.018 * max(0, t - .8) / .2); h = .075 - .035 * min(1, t * 1.6) + .012 * math.sin(max(0, t - .55) / .45 * math.pi)
        if t < .02 or t > .98: b *= .45; h *= .6
        for k in range(n):
            a = 2 * math.pi * k / n; v.append((b * math.cos(a), t * .27 - .13, .02 + max(0, math.sin(a)) * h))
    for i in range(14):
        for k in range(n):
            j = (k + 1) % n; f.append((i * n + k, i * n + j, (i + 1) * n + j, (i + 1) * n + k))
    f += [tuple(range(n)), tuple(14 * n + k for k in range(n))]
    o = netz(v, f, m, (x, y, z), True, (0, 0, r)); o.modifiers.new("s", "SUBSURF").render_levels = 1
    a = Vector((0, -.09, .012)); a.rotate(o.rotation_euler); quader(x + a.x, y + a.y, z + .01, .07, .075, .024, mat(SCHWARZ, .5), .004, (0, 0, r))


def uhr(x, y, z, r, rahmen=GOLD):
    rolle(x, y, z, r, .05, mat(rahmen, .25, 1), (math.pi / 2, 0, 0)); rolle(x, y - .02, z, r * .86, .03, mat((.8, .74, .6), .5), (math.pi / 2, 0, 0))
    for i in range(12):
        a = i * math.pi / 6; quader(x + math.sin(a) * r * .72, y - .037, z + math.cos(a) * r * .72, r * .04, .004, r * .13, mat(SCHWARZ), 0, (0, a, 0))
    for a, l in ((.9, .5), (-1.2, .68)):
        quader(x + math.sin(a) * r * l / 2, y - .04, z + math.cos(a) * r * l / 2, r * .045, .004, r * l, mat(SCHWARZ), 0, (0, a, 0))


def geraet(x, y, z, s=1.):
    """Roehrenradio mit rundem Dach, Stoff und leuchtender Skala"""
    v, n = [], 18
    kante = [(-.19, 0), (.19, 0)] + [(.19 * math.cos(math.pi * i / n), .2 + .17 * math.sin(math.pi * i / n)) for i in range(n + 1)]
    for q in (-.1, .1): v += [(a * s, q * s, b * s) for a, b in kante]
    k = len(kante); f = [tuple(range(k)), tuple(range(2 * k - 1, k - 1, -1))] + [(i, i + k, (i + 1) % k + k, (i + 1) % k) for i in range(k)]
    netz(v, f, holz((.24, .1, .035)), (x, y, z), False)
    rolle(x, y - .1 * s, z + .225 * s, .105 * s, .012, mat((.4, .28, .14), .95), (math.pi / 2, 0, 0))
    for i in (-1, 0, 1): quader(x + i * .06 * s, y - .108 * s, z + .225 * s, .014 * s, .012, .2 * s, holz((.24, .1, .035)), .002)
    quader(x, y - .103 * s, z + .085 * s, .17 * s, .01, .04 * s, mat((1, .55, .18), .4, 0, 3.), .002)
    for i in (-1, 1): rolle(x + i * .13 * s, y - .108 * s, z + .05 * s, .021 * s, .03, mat(SCHWARZ, .25), (math.pi / 2, 0, 0))


def strauss(x, y, z, farbe, n=34, r=.13, vase=(.05, .07, .1)):
    dreh(x, y, z, [(.05, 0), (.075, .04), (.082, .14), (.055, .22), (.066, .25)], mat(vase, .12, 0, 0, True))
    for i in range(n):
        a, b = Zf.uniform(0, 6.28), Zf.uniform(0, 1) ** .6; p = Vector((math.cos(a) * r * b, math.sin(a) * r * b * .8, .30 + .14 * math.sqrt(max(0, 1 - b * b)) + Zf.uniform(-.02, .02)))
        for k in range(3): kugel(x + p.x, y + p.y, z + p.z, .026 - k * .006, mat(tuple(min(1, c * (1 + .35 * k)) for c in farbe), .7), 1, 1, .6 + .35 * k, (Zf.uniform(-.7, .7), Zf.uniform(-.7, .7), 0))
        s = Vector((p.x * .75, p.y * .75, p.z - .22)); rolle(x + p.x * .62, y + p.y * .62, z + .22 + (p.z - .22) / 2, .004, s.length, mat((.025, .1, .03), .6), s.to_track_quat("Z", "Y").to_euler())
        if i % 2: kugel(x + p.x * 1.25, y + p.y, z + p.z - .07, .045, mat((.025, .1, .03), .6), .4, 1, .2, (Zf.uniform(-1, 1), Zf.uniform(-1, 1), a))


def brot(x, y, z, l=.3, r=.07, farbe=(.42, .19, .06), dr=0.):
    kugel(x, y, z + r * .75, r, mat(farbe, .8), l / r / 2, 1.1, .85, (0, 0, dr))
    for i in (-1, 0, 1): kugel(x + i * l * .22 * math.cos(dr), y - r * .35, z + r * 1.45, r * .3, mat((.68, .42, .2), .9), 1.6, .8, .5, (0, 0, dr + .5))


def torte(x, y, z, farbe, r=.13):
    staender(x, y, z, .12); dreh(x, y, z + .12, [(r + .04, 0), (r + .045, .008), (r, .01)], mat((.8, .78, .72), .2)); dreh(x, y, z + .13, [(r, 0), (r, .1), (r - .012, .115), (.01, .118)], mat(farbe, .5))
    for i in range(12):
        a = i * math.pi / 6; kugel(x + math.cos(a) * r * .82, y + math.sin(a) * r * .82, z + .252, .02, mat((.8, .74, .64), .5), 1, 1, .8); kugel(x + math.cos(a) * r * .82, y + math.sin(a) * r * .82, z + .27, .011, mat(ROT, .2))


def reifen(x, y, z, r=.33):
    kreis = [(r - .07 + .07 * math.cos(a), .085 * math.sin(a)) for a in [2 * math.pi * i / 16 for i in range(17)]]
    dreh(x, y, z + r, kreis, mat((.015, .015, .016), .75), 1, 1, 56, (math.pi / 2, 0, 0), False); rolle(x, y, z + r, .055, .12, mat((.6, .6, .62), .15, 1), (math.pi / 2, 0, 0))
    for i in range(14):
        a = i * math.pi / 7; quader(x + math.cos(a) * r * .42, y - .02, z + r + math.sin(a) * r * .42, .012, .012, r * .68, mat((.5, .02, .02), .3), 0, (0, math.pi / 2 - a, 0))
    dreh(x, y - .02, z + r, [(r * .76, -.03), (r * .8, 0), (r * .76, .03)], mat((.6, .6, .62), .15, 1), 1, 1, 48, (math.pi / 2, 0, 0), False)


def buch(x, y, z, h, d, farbe, dr=0.):
    quader(x, y, z + h / 2, d, .16, h, mat(farbe, .6), .003, (0, dr, 0))
    for q in (.8, .72, .2): quader(x, y - .081, z + h * q, d * .9, .002, h * .02, mat(GOLD, .3, 1), 0)


def lampe(x, y, z, farbe=(1, .62, .28), staerke=16.):
    quader(x, y, (z + H + .4) / 2 + .05, .01, .01, H + .4 - z, mat(SCHWARZ), 0); dreh(x, y, z, [(.17, 0), (.15, .05), (.05, .13), (.02, .15)], mat((.02, .09, .05), .2)); kugel(x, y, z - .01, .05, mat(farbe, .5, 0, staerke))
    l = D.lights.new("l", "POINT"); l.energy = 22; l.color = farbe; l.shadow_soft_size = .1; o = D.objects.new("l", l); bpy.context.scene.collection.objects.link(o); o.location = (x, y, z - .1)


def wand(farbe, taefel=(.13, .055, .025)):
    y = 1.6; quader(B / 2, y + .05, H / 2, B + 1, .1, H + 1, mat(farbe, .85), 0); quader(B / 2, y - .02, .4, B + 1, .05, .85, holz(taefel), 0); quader(B / 2, y - .04, .84, B + 1, .06, .05, holz(taefel))
    for i in range(9): quader(i * .55, y - .05, .42, .05, .03, .75, holz(tuple(c * 1.3 for c in taefel)))
    quader(B / 2, .9, -.03, B + 1, 1.8, .06, holz((.12, .06, .03)), 0); quader(B / 2, .9, H + .06, B + 1, 1.8, .1, mat((.3, .25, .18), .9), 0)


def regal(x, z0, breit, boeden, abstand, fuelle, y=1.42):
    for k in (-1, 1): quader(x + k * breit / 2, y, z0 + boeden * abstand / 2, .04, .26, boeden * abstand + .06, holz())
    for i in range(boeden + 1): quader(x, y, z0 + i * abstand, breit, .26, .03, holz())
    for i in range(boeden):
        q = x - breit / 2 + .09
        while q < x + breit / 2 - .07: q += fuelle(q, y - .02, z0 + i * abstand + .015)


def f_flaschen(x, y, z): flasche(x, y, z, Zf.choice([(.03, .09, .03), (.16, .05, .01), (.1, .02, .015), (.25, .2, .1)]), Zf.uniform(.24, .33), Zf.choice([CREME, (.6, .3, .1), (.5, .05, .05)])); return .1
def f_dosen(x, y, z):
    c = Zf.choice([ROT, GRUEN, BLAU, (.4, .22, .04)])
    for k in range(Zf.randint(1, 2)): dose(x, y, z + k * .132, c)
    return .115
def f_buecher(x, y, z): d = Zf.uniform(.025, .055); buch(x - .03, y, z, Zf.uniform(.2, .3), d, Zf.choice([ROT, GRUEN, BLAU, (.2, .1, .04), (.3, .2, .08), SCHWARZ])); return d + .004
def f_kisten(x, y, z): h = Zf.uniform(.1, .2); quader(x + .06, y, z + h / 2, .24, .2, h, mat(Zf.choice([CREME, (.3, .22, .14), ROT, (.1, .12, .16)]), .8)); return .27
def f_huete(x, y, z): hut(x + .1, y, z + .01, Zf.choice([(.1, .06, .035), (.05, .05, .055), (.18, .13, .08)]), SCHWARZ, Zf.choice([0, 0, 1]), .9); return .36
def f_brote(x, y, z): brot(x + .1, y, z, .28, .065, Zf.choice([(.42, .19, .06), (.3, .12, .04), (.52, .28, .1)])); return .33
def f_tiegel(x, y, z): h = Zf.uniform(.12, .2); dreh(x, y, z, [(.045, 0), (.05, .01), (.05, h * .7), (.035, h * .8), (.045, h * .82), (.02, h)], mat(Zf.choice([(.7, .68, .6), (.12, .2, .3), (.2, .09, .03)]), .15, 0, 0, True)); quader(x, y - .05, z + h * .35, .05, .004, .04, mat(CREME), 0); return .118
def f_stoffe(x, y, z): c = Zf.choice([(.03, .035, .06), (.08, .07, .06), (.12, .02, .025), (.05, .06, .04), (.2, .17, .13)]); [rolle(x + .1, y, z + .05 + k * .085, .045, .24, mat(c, .9), (math.pi / 2, 0, 0)) for k in range(3)]; return .13


def vorn(n):
    r = Zf
    if n == "essen":
        tisch(1.1, .25, 1.7, .4, .5, (.5, .46, .38)); tisch(3.2, .28, 1.6, .4, .32, ROT)
        for i, c in enumerate(((.5, .3, .14), (.62, .56, .46), (.26, .09, .03))): torte(.5 + i * .55, .22, .52, c)
        for i in range(5): flasche(2.6 + i * .13, .34, .34, (.03, .09, .03), .34)
        dreh(3.6, .25, .34, [(.2, 0), (.24, .02), (.21, .03)], mat((.8, .78, .7), .15)); [brot(3.5 + .1 * k, .25 - .05 * (k % 2), .36 + .04 * (k // 2), .24, .05) for k in range(4)]
        for k in range(4): rolle(1.95 + k * .1, .1, 1.62, .03, .5, mat((.3, .06, .03), .6), (0, .04 * k, 0)); quader(1.95 + k * .1, .1, 2.05, .006, .006, .4, mat(CREME), 0)
    elif n == "kiosk":
        for i in range(7):
            x = .35 + i * .6; quader(x, .15, .55 + .2 * (i % 2), .42, .012, .56, mat((.62, .57, .46), .9), 0, (-.18, 0, 0)); z = .73 + .2 * (i % 2)
            text(r.choice(["ABENDBLATT", "HALDEN POST", "DER BOTE", "NACHTAUSGABE"]), x, .1, z, .062, mat(SCHWARZ)); quader(x, .12, z - .16, .34, .008, .16, mat(tuple([r.uniform(.05, .2)] * 3), .9), 0, (-.18, 0, 0))
            for k in range(5): quader(x, .165, z - .29 - k * .025, .34, .006, .008, mat((.15, .14, .13)), 0, (-.18, 0, 0))
        tisch(2.2, .4, 4.1, .3, .34, GRUEN); [quader(.4 + i * .2, .3, .4, .15, .1, .05 + .02 * (i % 3), mat(r.choice([ROT, GOLD, CREME, BLAU]), .5)) for i in range(18)]
    elif n == "apotheke":
        tisch(.9, .3, 1.3, .4, .5, (.5, .48, .42)); tisch(3.4, .3, 1.4, .4, .5, (.5, .48, .42)); tisch(2.2, .3, .7, .4, .75, GRUEN)
        for x, c in ((2.05, (.25, .02, .02)), (2.4, (.02, .16, .08))): dreh(x, .3, .77, [(.09, 0), (.03, .05), (.12, .18), (.14, .3), (.05, .46), (.06, .5), (.02, .56), (.03, .62), (.002, .66)], mat(c, .04, 0, .35, True))
        for i in range(8): f_tiegel(.4 + i * .145, .25 + .1 * (i % 2), .52)
        dreh(3.1, .28, .52, [(.08, 0), (.05, .03), (.09, .1), (.115, .19), (.105, .19), (.05, .08)], mat((.7, .68, .62), .3)); rolle(3.2, .26, .74, .017, .26, mat((.7, .68, .62), .3), (0, .7, 0)); pyramide(3.75, .3, .52, BLAU, 4)
    elif n == "herren":
        for i, c in enumerate(((.02, .025, .05), (.11, .1, .09), (.02, .02, .022), (.13, .07, .035))): bueste(.65 + i * 1.03, .3, .22, c, (.72, .7, .64), (ROT, BLAU, GOLD, GRUEN)[i], 1.18)
        tisch(2.2, .3, 4.2, .5, .2, (.05, .04, .045)); [hut(1.17 + i * 1.03, .15, .24, (.05, .04, .035), SCHWARZ, 0, 1.1) for i in range(3)]
    elif n == "schuhe":
        for k, (h, y) in enumerate(((.28, .1), (.62, .32), (.98, .5))):
            quader(2.2, y, h / 2, 4.2 - k * .5, .24, h, mat((.16, .015, .025), .8), .01)
            for i in range(8 - k):
                x = 2.2 + (i - (7 - k) / 2) * .5; c = r.choice([(.02, .012, .01), (.16, .05, .015), (.09, .02, .012), (.55, .5, .42), (.012, .012, .014)]); schuh(x - .06, y, h, c, math.pi - .5); schuh(x + .07, y, h, c, math.pi - .15)
    elif n == "hut":
        tisch(2.2, .32, 4.2, .5, .22, (.04, .06, .05))
        for i in range(8):
            h = (.35, .75, .5, 1.02)[i % 4]; x = .36 + i * .525; staender(x, .22 + .12 * (i % 2), .24, h); hut(x, .22 + .12 * (i % 2), .25 + h, r.choice([(.12, .07, .04), (.035, .035, .04), (.2, .15, .1), (.08, .015, .02), (.06, .08, .07)]), SCHWARZ, (0, 0, 1, 0, 0, 2, 0, 1)[i], 1.25)
    elif n == "barbier":
        for x in (.4, 4.0):
            dreh(x, .2, .1, [(.12, 0), (.12, .05), (.08, .1), (.08, .16)], mat(GOLD, .2, 1)); s = 90
            for k in range(3): netz([(.085 * math.cos(a) , .085 * math.sin(a), .16 + z) for j in range(s) for a, z in ((j * .14 + k * 2.094, j * .0135), (j * .14 + k * 2.094, j * .0135 + .1))], [(2 * j, 2 * j + 2, 2 * j + 3, 2 * j + 1) for j in range(s - 1)], mat(((.6, .02, .03), (.8, .78, .72), (.03, .06, .4))[k], .2, 0, .5), (x, .2, .1))
            dreh(x, .2, .26, [(.08, 0), (.08, 1.2)], mat((.7, .68, .62), .2)); dreh(x, .2, 1.46, [(.1, 0), (.12, .04), (.06, .1), (.05, .16), (.002, .2)], mat(GOLD, .2, 1))
        tisch(2.2, .3, 2.6, .4, .5, (.5, .47, .4)); [f_tiegel(1.1 + i * .16, .3, .52) for i in range(7)]; dreh(2.7, .28, .52, [(.07, 0), (.1, .06), (.105, .1)], mat((.75, .73, .68), .2)); rolle(3.0, .28, .62, .03, .2, holz(), (0, 0, 0)); [quader(3.15 + k * .1, .28, .55, .02, .16, .05, mat((.6, .6, .6), .1, 1)) for k in range(3)]
    elif n == "blumen":
        for i, c in enumerate(((.45, .012, .03), (.7, .62, .5), (.55, .16, .3), (.75, .38, .04), (.3, .06, .4), (.5, .01, .02), (.7, .66, .6))): h = (.18, .5, .3)[i % 3]; tisch(.45 + i * .585, .3, .42, .4, h, GRUEN); strauss(.45 + i * .585, .28, h + .02, c, 40, .19)
    elif n == "pfand":
        tisch(2.2, .3, 4.2, .5, .4, (.09, .02, .02)); uhr(.6, .3, .72, .27, GOLD); geraet(3.75, .28, .42, 1.25)
        for i in range(9): x = 1.15 + i * .1; rolle(x, .12, .44, .032, .012, mat(GOLD, .15, 1), (.9, 0, 0))
        m = mat((.35, .1, .025), .15, 0, 0, True); x = 2.45       # Geige
        for a, b, s in ((.52, .15, 1.), (.8, .12, .95), (.66, .09, 1.)): rolle(x, .25, a + .06, b, .07, m, (math.pi / 2, 0, 0))
        quader(x, .2, 1.15, .035, .03, .5, mat(SCHWARZ, .3)); quader(x, .19, .75, .01, .01, .5, mat(CREME), 0); kugel(x, .2, 1.42, .03, holz())
        quader(1.55, .32, .56, .55, .3, .28, holz((.2, .08, .03)), .02); quader(1.55, .165, .56, .56, .012, .03, mat(GOLD, .2, 1)); uhr(3.15, .3, .62, .17, (.5, .5, .52)); [dreh(2.95 + k * .16, .12, .42, [(.03, 0), (.008, .02), (.008, .1), (.02, .12)], mat((.7, .7, .7), .12, 1)) for k in range(4)]
    elif n == "auto":
        reifen(.55, .3, .02, .4); reifen(1.35, .42, .02, .36); reifen(3.85, .3, .02, .4); tisch(2.6, .3, 1.5, .4, .42, SCHWARZ)
        for k in range(5): dose(2.1 + k * .16, .25, .44, ROT, .065, .2)
        rolle(2.95, .28, .62, .15, .1, mat((.7, .7, .7), .08, 1), (math.pi / 2, 0, 0)); rolle(2.95, .21, .62, .125, .03, mat((1, .85, .5), .1, 0, 1.2), (math.pi / 2, 0, 0)); rolle(3.25, .28, .62, .12, .1, mat((.7, .7, .7), .08, 1), (math.pi / 2, 0, 0))
    elif n == "bar":
        for x in (.5, 1.9, 3.4):
            dreh(x, .3, 0, [(.2, 0), (.2, .02), (.03, .05), (.03, .62), (.3, .64), (.3, .67)], holz()); dreh(x, .3, .67, [(.035, 0), (.05, .03), (.03, .06)], mat(GOLD, .2, 1)); kugel(x, .3, .8, .055, mat((1, .5, .16), .4, 0, 7), 1, 1, 1.5)
            for k in (-1, 1): dreh(x + k * .16, .24, .67, [(.03, 0), (.005, .01), (.005, .07), (.035, .1), (.04, .15)], mat((.5, .3, .1), .05, 0, 0, True))
    elif n == "halle":
        for x in (.35, 4.05):
            dreh(x, .3, 0, [(.16, 0), (.2, .3), (.17, .33)], mat(GOLD, .2, 1))
            for k in range(13): a = k * .483; netz([(0, 0, 0), (.035, 0, .3), (.03, 0, .6), (0, 0, .95), (-.03, 0, .6), (-.035, 0, .3)], [(0, 1, 2, 3, 4, 5)], mat((.02, .09, .035), .5), (x, .3, .3), False, (.35 + .3 * (k % 3), 0, a))
        for x in (1.45, 2.95): quader(x, .35, .28, .75, .5, .2, mat((.2, .015, .03), .7), .07); quader(x, .55, .58, .8, .14, .65, mat((.2, .015, .03), .7), .08); [quader(x + k * .4, .35, .42, .12, .5, .34, mat((.17, .012, .025), .7), .05) for k in (-1, 1)]
        dreh(2.2, .35, 0, [(.14, 0), (.02, .03), (.02, .4), (.24, .42), (.24, .45)], holz())
    elif n == "baeckerei":
        tisch(2.2, .28, 4.2, .5, .34, (.55, .5, .42))
        for i in range(8): brot(.4 + i * .5, .2, .36, .36, .085, r.choice([(.42, .19, .06), (.3, .12, .04), (.52, .28, .1)]), r.uniform(-.4, .4))
        for i in range(3): torte(.9 + i * 1.3, .42, .5, ((.5, .3, .14), (.62, .56, .46), (.26, .09, .03))[i], .15)
        for i in range(6): dreh(.65 + i * .62, .38, .36, [(.1, 0), (.13, .12), (.125, .13)], mat((.3, .17, .07), .9)); [kugel(.65 + i * .62 + .05 * math.cos(k * 2.1), .38 + .05 * math.sin(k * 2.1), .5, .05, mat((.5, .25, .08), .7), 1, 1, .7) for k in range(3)]
    elif n == "radio":
        for x, h, s in ((.5, .25, 1.5), (1.25, .6, 1.25), (2.2, .35, 1.9), (3.15, .6, 1.25), (3.9, .25, 1.5)): tisch(x, .32, .62, .45, h, (.03, .05, .1)); geraet(x, .28, h + .02, s)
    elif n == "buecher":
        for i in range(7):
            x = .4 + i * .6; h = (.25, .5)[i % 2]; tisch(x, .3, .5, .4, h, GRUEN)
            if i % 2: quader(x, .2, h + .22, .26, .04, .36, mat(r.choice([ROT, BLAU, (.25, .14, .04)]), .5), .004, (-.2, 0, 0)); quader(x, .165, h + .24, .18, .01, .05, mat(GOLD, .3, 1), 0, (-.2, 0, 0))
            else: [quader(x + r.uniform(-.02, .02), .28, h + .045 + k * .05, .3, .22, .045, mat(r.choice([ROT, BLAU, GRUEN, (.25, .14, .04)]), .6), .004, (0, 0, r.uniform(-.2, .2))) for k in range(4)]
    else:   # schmuck
        for i in range(6):
            x = .42 + i * .71; h = (.35, .62, .48)[i % 3]; tisch(x, .3, .55, .4, h, (.015, .02, .06)); dreh(x, .28, h + .02, [(.1, 0), (.1, .03), (.045, .1), (.045, .22), (.09, .3), (.1, .4), (.05, .47), (.05, .55)], mat((.02, .02, .03), .85), 1.2, .7)
            for k in range(17): a = math.pi * (k / 16) + math.pi; kugel(x + .095 * math.cos(a), .2, h + .42 + .12 * math.sin(a), .012, mat((.85, .8, .72), .1), 1, 1, 1)
            kugel(x, .195, h + .285, .02, mat((.4, .01, .03), .02, 0, .5, True))


def hinten(n):
    W = {"apotheke": (.3, .34, .28), "barbier": (.34, .32, .27), "blumen": (.14, .2, .13), "halle": (.3, .2, .12), "bar": (.1, .03, .03), "schmuck": (.05, .06, .13), "radio": (.13, .16, .2)}.get(n, (.32, .22, .12))
    wand(W)
    fuell = {"essen": f_flaschen, "kiosk": f_kisten, "apotheke": f_tiegel, "herren": f_stoffe, "schuhe": f_kisten, "hut": f_huete, "barbier": f_tiegel, "pfand": f_kisten, "auto": f_dosen, "bar": f_flaschen, "baeckerei": f_brote, "buecher": f_buecher}.get(n)
    if n == "halle":
        for x in (.8, 2.2, 3.6): quader(x, 1.5, 1.4, .6, .04, .8, mat(GOLD, .3, 1)); quader(x, 1.47, 1.4, .52, .03, .72, mat(Zf.choice([(.06, .09, .07), (.12, .06, .04), (.04, .06, .12)]), .6))
        [dreh(x, 1.3, 0, [(.16, 0), (.16, .1), (.12, .14), (.12, 2.0), (.17, 2.1), (.17, 2.2)], mat((.3, .27, .22), .25)) for x in (.15, 1.5, 2.9, 4.25)]
    elif n == "blumen":
        for i in range(6): tisch(.4 + i * .72, 1.3, .5, .3, .7, (.1, .06, .03)); strauss(.4 + i * .72, 1.25, .72, Zf.choice([(.45, .012, .03), (.7, .62, .5), (.55, .16, .3), (.75, .38, .04)]), 26, .17)
    elif n == "schmuck":
        for x in (.8, 2.2, 3.6): quader(x, 1.5, 1.45, .8, .05, .9, holz()); quader(x, 1.46, 1.45, .7, .02, .8, mat((.4, .42, .45), .05, 1))
    elif n == "radio": [tisch(.45 + i * .7, 1.35, .55, .3, .9, (.1, .05, .02)) for i in range(6)]; [geraet(.45 + i * .7, 1.32, .92, 1.1) for i in range(6)]
    else: regal(.95, .88, 1.6, 3, .4, fuell); regal(3.45, .88, 1.6, 3, .4, fuell); uhr(2.2, 1.52, 1.75, .17); quader(2.2, 1.45, .95, .75, .3, 1.0, holz()); quader(2.2, 1.44, 1.46, .82, .36, .04, holz())
    if n == "bar": quader(B / 2, 1.0, .5, B, .3, 1.0, holz()); quader(B / 2, .97, 1.02, B, .42, .05, holz((.2, .08, .03)))
    for x in (.8, 2.2, 3.6): lampe(x, 1.05, 1.88)


def licht(ort, kraft, farbe, gross, ziel):
    l = D.lights.new("f", "AREA"); l.energy = kraft; l.color = farbe; l.size = gross; o = D.objects.new("f", l); bpy.context.scene.collection.objects.link(o); o.location = ort; o.rotation_euler = (Vector(ziel) - Vector(ort)).to_track_quat("-Z", "Y").to_euler()


def rendere(name, schicht):
    bpy.ops.wm.read_factory_settings(use_empty=True); Zf.seed(name)
    s = bpy.context.scene; s.render.engine = "CYCLES"; s.cycles.samples = 20; s.cycles.use_denoising = True; s.cycles.max_bounces = 5
    s.render.resolution_x, s.render.resolution_y, s.render.film_transparent = 1024, 512, schicht == "vorn"; s.view_settings.view_transform = "Standard"
    s.world = D.worlds.new("w"); s.world.use_nodes = True; s.world.node_tree.nodes["Background"].inputs[0].default_value = (.6, .5, .4, 1); s.world.node_tree.nodes["Background"].inputs[1].default_value = .12
    c = D.cameras.new("c"); c.type = "ORTHO"; c.ortho_scale = B; o = D.objects.new("c", c); s.collection.objects.link(o); s.camera = o
    o.location = (B / 2, -6, H / 2 + (.6 if schicht == "vorn" else 0)); o.rotation_euler = (Vector((B / 2, .3, H / 2)) - o.location).to_track_quat("-Z", "Y").to_euler()
    if schicht == "vorn":
        vorn(name)
        for x in (.7, 2.2, 3.7): licht((x, -.35, H + .3), 26, (1, .8, .58), .25, (x, .3, .5))
        licht((B / 2, 1.4, 1.8), 20, (1, .6, .3), 1.5, (B / 2, .2, .8))
    else:
        hinten(name)
    s.render.filepath = os.path.join(ZWISCHEN, "%s_%s.png" % (name, schicht)); s.render.image_settings.file_format = "PNG"; s.render.image_settings.color_mode = "RGBA"
    bpy.ops.render.render(write_still=True)


def blatt():
    from PIL import Image
    ziel = os.path.join(os.path.dirname(os.path.dirname(os.path.abspath(__file__))), "Rohdaten", "Texturen"); a, b = Image.new("RGBA", (4096, 2048)), Image.new("RGB", (4096, 2048))
    for i, n in enumerate(NAMEN):
        p = (i % 4 * 1024, i // 4 * 512); a.paste(Image.open(os.path.join(ZWISCHEN, n + "_vorn.png")).convert("RGBA"), p); b.paste(Image.open(os.path.join(ZWISCHEN, n + "_hinten.png")).convert("RGB"), p)
    a.save(os.path.join(ziel, "T_Auslage_Vorn.png"), optimize=True); b.save(os.path.join(ziel, "T_Auslage_Hinten.jpg"), quality=90)


if __name__ == "__main__":
    os.makedirs(ZWISCHEN, exist_ok=True)
    for n in sys.argv[2:] or NAMEN:
        for t in ("vorn", "hinten"):
            rendere(n, t)
    if all(os.path.exists(os.path.join(ZWISCHEN, "%s_%s.png" % (n, t))) for n in NAMEN for t in ("vorn", "hinten")):
        blatt()
