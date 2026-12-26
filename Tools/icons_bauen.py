#!/usr/bin/env python3
"""Baut die App-Icons des Telefons als kleine 3D-Szenen und rendert sie. Alles selbst modelliert, keine fremden Vorlagen und keine Marken.
Aufruf: python3 Tools/icons_bauen.py [Name ...]   (braucht bpy und Pillow) -> Rohdaten/Bilder/App_<Name>.png"""
import math
import os
import sys
import tempfile

import bpy
from mathutils import Vector
from PIL import Image, ImageDraw, ImageFilter

WURZEL = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
ZIEL = os.path.join(WURZEL, "Rohdaten", "Bilder")
PX = 256


def hexa(h):
    return tuple(((int(h[i:i + 2], 16) / 255) ** 2.2) for i in (0, 2, 4))


def stoff(name, farbe, rau=.35, metall=0., lack=0., leucht=0.):
    m = bpy.data.materials.new(name)
    m.use_nodes = True
    b = m.node_tree.nodes["Principled BSDF"]
    b.inputs["Base Color"].default_value = (*farbe, 1)
    b.inputs["Roughness"].default_value = rau
    b.inputs["Metallic"].default_value = metall
    b.inputs["Coat Weight"].default_value = lack
    b.inputs["Coat Roughness"].default_value = .08
    if leucht:
        b.inputs["Emission Color"].default_value = (*farbe, 1)
        b.inputs["Emission Strength"].default_value = leucht
    return m


def leder(farbe):
    m = stoff("Leder", farbe, .42, 0, .15)
    n = m.node_tree.nodes
    v, h = n.new("ShaderNodeTexVoronoi"), n.new("ShaderNodeBump")
    v.inputs["Scale"].default_value = 34
    h.inputs["Strength"].default_value = .25
    h.inputs["Distance"].default_value = .02
    m.node_tree.links.new(v.outputs["Distance"], h.inputs["Height"])
    m.node_tree.links.new(h.outputs["Normal"], n["Principled BSDF"].inputs["Normal"])
    return m


def teil(o, m, fase=.0, glatt=True):
    o.data.materials.clear()
    o.data.materials.append(m)
    if fase:
        f = o.modifiers.new("f", "BEVEL")
        f.width, f.segments, f.limit_method = fase, 5, "ANGLE"
    if glatt and o.type == "MESH":
        for p in o.data.polygons:
            p.use_smooth = True
        w = o.modifiers.new("n", "WEIGHTED_NORMAL")
        w.keep_sharp = True
    return o


def kasten(m, ort, mass, fase=.03, dreh=(0, 0, 0)):
    bpy.ops.mesh.primitive_cube_add(size=1, location=ort, rotation=dreh)
    o = bpy.context.object
    o.scale = mass
    bpy.ops.object.transform_apply(location=False, rotation=False, scale=True)
    return teil(o, m, fase)


def rolle(m, ort, r, tief, dreh=(math.pi / 2, 0, 0), fase=.02, r2=None):
    bpy.ops.mesh.primitive_cone_add(vertices=96, radius1=r, radius2=r if r2 is None else r2, depth=tief, location=ort, rotation=dreh)
    return teil(bpy.context.object, m, fase)


def kugel(m, ort, r, mass=(1, 1, 1)):
    bpy.ops.mesh.primitive_uv_sphere_add(segments=64, ring_count=32, radius=r, location=ort)
    bpy.context.object.scale = mass
    return teil(bpy.context.object, m)


def ring(m, ort, r, d, dreh=(math.pi / 2, 0, 0)):
    bpy.ops.mesh.primitive_torus_add(major_radius=r, minor_radius=d, major_segments=96, minor_segments=24, location=ort, rotation=dreh)
    return teil(bpy.context.object, m)


def form(m, linien, tief, y=0., fase=.03, dreh=0.):
    """Umriss in x/z, nach vorn und hinten dick gemacht und rundum gefast. Weitere Linien sind Loecher."""
    c = bpy.data.curves.new("form", "CURVE")
    c.dimensions, c.fill_mode = "2D", "BOTH"
    c.extrude, c.bevel_depth, c.bevel_resolution = max(tief / 2 - fase, .001), fase, 5
    for punkte in linien:
        s = c.splines.new("POLY")
        s.points.add(len(punkte) - 1)
        for p, (x, z) in zip(s.points, punkte):
            p.co = (x, z, 0, 1)
        s.use_cyclic_u = True
    o = bpy.data.objects.new("form", c)
    bpy.context.collection.objects.link(o)
    o.rotation_euler = (math.pi / 2, 0, 0)
    o.location = (0, y, 0)
    if dreh:
        o.rotation_euler = (math.pi / 2, -dreh, 0)
    o.data.materials.append(m)
    return o


def linie(m, punkte, dicke, y=0.):
    c = bpy.data.curves.new("linie", "CURVE")
    c.dimensions, c.bevel_depth, c.bevel_resolution, c.use_fill_caps = "3D", dicke, 8, True
    s = c.splines.new("POLY")
    s.points.add(len(punkte) - 1)
    for p, q in zip(s.points, punkte):
        p.co = (q[0], q[2] if len(q) > 2 else y, q[1], 1)
    o = bpy.data.objects.new("linie", c)
    bpy.context.collection.objects.link(o)
    c.materials.append(m)
    return o


def bogen(mx, mz, r, a, b, n=24, rz=None):
    return [(mx + r * math.cos(math.radians(a + (b - a) * i / n)), mz + (rz or r) * math.sin(math.radians(a + (b - a) * i / n))) for i in range(n + 1)]


def eckig(x0, z0, x1, z1, r):
    return bogen(x1 - r, z1 - r, r, 0, 90, 10) + bogen(x0 + r, z1 - r, r, 90, 180, 10) + bogen(x0 + r, z0 + r, r, 180, 270, 10) + bogen(x1 - r, z0 + r, r, 270, 360, 10)


GOLD = lambda: stoff("Gold", (.90, .58, .20), .20, 1)
STAHL = lambda: stoff("Stahl", (.72, .74, .78), .22, 1)
WEISS = lambda: stoff("Weiss", (.96, .95, .93), .28, 0, .6)
SCHWARZ = lambda: stoff("Schwarz", (.012, .012, .015), .30, 0, .5)


def auftraege():
    l, g = leder(hexa("6b2f16")), GOLD()
    kasten(l, (0, 0, -.12), (1.36, .42, .92), .09)
    kasten(leder(hexa("54230f")), (0, -.05, .08), (1.40, .42, .46), .08)
    linie(l, [(-.30, .32), (-.30, .52)] + [(x, z) for x, z in bogen(-.20, .52, .10, 180, 90, 8)] + bogen(.20, .52, .10, 90, 0, 8) + [(.30, .32)], .055)
    for x in (-.38, .38):
        kasten(g, (x, -.28, -.12), (.17, .07, .22), .02)
        rolle(SCHWARZ(), (x, -.325, -.14), .022, .02)
    for x in (-.30, .30):
        ring(g, (x, 0, .33), .07, .018, (0, 0, 0))


def nachrichten():
    w = WEISS()
    form(w, [bogen(-.08, .10, .74, 230, -106 + 0, 60, .58)[:0] + bogen(-.06, .12, .74, -112, 224, 70, .58) + [(-.74, -.62)]], .26, 0, .09)
    p = stoff("Punkt", hexa("1f8a55"), .3, 0, .5)
    for x in (-.40, -.06, .28):
        kugel(p, (x, -.14, .12), .098, (1, .6, 1))


def hafenblick():
    w, r, d = WEISS(), stoff("Rot", hexa("b3202c"), .32, 0, .5), SCHWARZ()
    h = [(-.62, .30), (-.36, .205)]
    z0, r0, r1 = -.56, .30, .19
    for i in range(5):
        a, b = i / 5, (i + 1) / 5
        rolle(r if i % 2 == 0 else w, (0, 0, z0 + (a + b) / 2 * .92), r0 + (r1 - r0) * a, .92 / 5, (0, 0, 0), .006, r0 + (r1 - r0) * b)
    rolle(d, (0, 0, .39), .27, .06, (0, 0, 0))
    rolle(stoff("Licht", (1, .72, .30), .2, 0, 0, 9), (0, 0, .52), .13, .20, (0, 0, 0))
    for a in range(8):
        linie(d, [(.165 * math.cos(a * .785), .42, .165 * math.sin(a * .785)), (.165 * math.cos(a * .785), .63, .165 * math.sin(a * .785))], .012)
    rolle(r, (0, 0, .72), .235, .19, (0, 0, 0), .01, .02)
    kugel(GOLD(), (0, 0, .83), .032)
    see = stoff("See", hexa("0d3a55"), .12, 0, .8)
    for i, (y, z) in enumerate(((.15, -.50), (-.12, -.60), (-.36, -.72))):
        oben = [(x / 20, z + .045 * math.sin(x * .62 + i * 2)) for x in range(24, -25, -1)]
        form(see, [oben + [(-1.2, -1.3), (1.2, -1.3)]], .16, y, .03)
    for s in (1, -1):
        form(stoff("Strahl", (1, .78, .42), .5, 0, 0, 1.5), [[(s * .20, .535), (s * 1.3, .74), (s * 1.3, .34)][::s]], .01, .34, .002)


def radio():
    holz, g = stoff("Holz", hexa("7a3b16"), .30, 0, .8), GOLD()
    n = holz.node_tree.nodes
    t, ra = n.new("ShaderNodeTexNoise"), n.new("ShaderNodeValToRGB")
    k, mp = n.new("ShaderNodeTexCoord"), n.new("ShaderNodeMapping")
    mp.inputs["Scale"].default_value = (18, 18, 1.2)
    t.inputs["Scale"].default_value, t.inputs["Detail"].default_value = 1.6, 6
    ra.color_ramp.elements[0].position, ra.color_ramp.elements[1].position = .35, .68
    ra.color_ramp.elements[0].color, ra.color_ramp.elements[1].color = (*hexa("4a200b"), 1), (*hexa("a35a25"), 1)
    v = holz.node_tree.links
    v.new(k.outputs["Object"], mp.inputs["Vector"]), v.new(mp.outputs["Vector"], t.inputs["Vector"]), v.new(t.outputs["Fac"], ra.inputs["Fac"]), v.new(ra.outputs["Color"], n["Principled BSDF"].inputs["Base Color"])
    aussen = [(.62, -.66), (.62, .10)] + bogen(0, .10, .62, 0, 180, 40)[1:] + [(-.62, -.66)]
    form(holz, [aussen], .52, 0, .06)
    form(stoff("Tuch", hexa("c79a5a"), .9), [[(.44, -.02), (.44, .10)] + bogen(0, .10, .44, 0, 180, 40)[1:] + [(-.44, -.02)]], .05, -.26, .01)
    for x in (-.30, -.15, 0, .15, .30):
        z = .10 + math.sqrt(max(0, .46 ** 2 - x * x))
        kasten(holz, (x, -.30, (z - .03) / 2), (.045, .06, z + .05), .015)
    form(stoff("Skala", (1, .66, .28), .3, 0, .5, 1.6), [eckig(-.42, -.30, .42, -.12, .04)], .04, -.28, .01)
    for i in range(9):
        kasten(SCHWARZ(), (-.34 + i * .085, -.31, -.20 + (.02 if i % 2 else 0)), (.010, .01, .07 if i % 2 else .10), .0)
    kasten(stoff("Zeiger", (.8, .02, .02), .3), (.13, -.315, -.21), (.014, .012, .16), .002)
    for x in (-.32, 0, .32):
        rolle(g, (x, -.33, -.47), .095 if x else .07, .12)
        rolle(SCHWARZ(), (x, -.36, -.47), .066 if x else .046, .12)


def immobilien():
    w, d, g = WEISS(), stoff("Dach", hexa("7d2a20"), .5, 0, .2), stoff("Fenster", (1, .62, .22), .2, 0, .4, 3.2)
    kasten(w, (0, 0, -.20), (1.02, .60, .80), .03)
    form(w, [[(-.51, .18), (.51, .18), (0, .60)]], .58, 0, .01)
    for s in (1, -1):
        kasten(d, (s * .325, -.03, .43), (.86, .84, .09), .03, (0, s * math.atan2(.42, .51), 0))
    kasten(w, (.33, .10, .62), (.15, .17, .36), .02)
    kasten(d, (.33, .10, .80), (.20, .22, .05), .015)
    kasten(stoff("Tuer", hexa("1d3b5c"), .3, 0, .6), (0, -.31, -.34), (.24, .05, .50), .02)
    kugel(GOLD(), (.07, -.35, -.34), .024)
    for x in (-.32, .32):
        kasten(SCHWARZ(), (x, -.30, -.18), (.27, .03, .34), .01)
        for ix in (-.06, .06):
            for iz in (-.075, .075):
                kasten(g, (x + ix, -.315, -.18 + iz), (.10, .03, .13), .006)
    rolle(g, (0, -.30, .32), .09, .04)
    kasten(stoff("Stufe", (.4, .4, .4), .6), (0, -.38, -.60), (.42, .24, .06), .02)
    kasten(stoff("Rasen", hexa("2f5a2a"), .9), (0, 0, -.67), (1.5, 1.0, .10), .05)


def karte():
    papier = [stoff("P%d" % i, f, .7) for i, f in enumerate((hexa("efe3c4"), hexa("dccda8")))]
    fluss, weg, park = stoff("Fluss", hexa("3f8fb5"), .5), stoff("Weg", hexa("d98a2b"), .5), stoff("Park", hexa("7da35a"), .6)
    b, w = .44, .42
    for i in range(3):
        s = 1 if i % 2 else -1
        x = (i - 1) * b * math.cos(w)
        kasten(papier[i % 2], (x, 0, -.14), (b, .03, .98), .006, (0, 0, s * w))
    def auf(m, x0, x1, z0, z1, d=.02):
        n = 14
        def y(x):
            u = (x / math.cos(w) + 1.5 * b) / b
            i = min(2, max(0, int(u)))
            return -.045 + (1 if i % 2 else -1) * (u - i - .5) * b * math.sin(w)
        linie(m, [(x0 + (x1 - x0) * k / n, z0 + (z1 - z0) * k / n + .03 * math.sin(k), y(x0 + (x1 - x0) * k / n)) for k in range(n + 1)], d)
    auf(fluss, -.58, .58, -.50, -.22, .045)
    auf(weg, -.58, .58, .14, -.02)
    auf(weg, -.30, -.12, -.58, .30)
    auf(park, .30, .52, .18, .24, .06)
    r = stoff("Nadel", hexa("d0202c"), .18, 0, 1)
    kugel(r, (.14, -.26, .46), .25)
    rolle(r, (.14, -.26, .14), .225, .50, (math.pi, 0, 0), 0, .012).location.z = .125
    kugel(WEISS(), (.14, -.44, .48), .10)


def schild(k=1., z=0.):
    return [(-.60 * k, .52 * k + z), (-.30 * k, .56 * k + z), (0, .70 * k + z), (.30 * k, .56 * k + z), (.60 * k, .52 * k + z), (.60 * k, .02 * k + z), (.52 * k, -.24 * k + z), (.34 * k, -.48 * k + z), (0, -.74 * k + z), (-.34 * k, -.48 * k + z), (-.52 * k, -.24 * k + z), (-.60 * k, .02 * k + z)][::-1]


def bodyguards():
    form(STAHL(), [schild()], .22, 0, .07)
    form(stoff("Blau", hexa("14263f"), .28, .4, .8), [schild(.80, .0)], .10, -.10, .03)
    st = [(math.sin(i * math.pi / 5) * (.34 if i % 2 == 0 else .14), .02 + math.cos(i * math.pi / 5) * (.34 if i % 2 == 0 else .14)) for i in range(10)][::-1]
    form(GOLD(), [st], .12, -.18, .035)


def imperium():
    g = GOLD()
    n, r = 5, .56
    c = 160
    v, f = [], []
    for i in range(c):
        a = 2 * math.pi * i / c
        t = abs(((a / (2 * math.pi) * n + .25) % 1) * 2 - 1)
        h = .02 + .52 * t ** 1.25
        for z, rr in ((-.44, r), (h, r + .13 * (h + .44))):
            v.append((rr * math.cos(a), rr * math.sin(a), z))
        j = (i + 1) % c
        f.append((2 * i, 2 * j, 2 * j + 1, 2 * i + 1))
    m = bpy.data.meshes.new("k")
    m.from_pydata(v, [], f)
    o = bpy.data.objects.new("k", m)
    bpy.context.collection.objects.link(o)
    d = o.modifiers.new("d", "SOLIDIFY")
    d.thickness = .06
    teil(o, g, .012)
    ring(g, (0, 0, -.44), r + .01, .055, (0, 0, 0))
    ring(g, (0, 0, -.24), r + .035, .03, (0, 0, 0))
    farben = [stoff("Rubin", (.65, .01, .03), .06, 0, 1), stoff("Saphir", (.01, .07, .55), .06, 0, 1)]
    for i in range(n):
        a = 2 * math.pi * (i + .75) / n
        rr = r + .13 * .98 + .0
        kugel(g, (rr * math.cos(a), rr * math.sin(a), .57), .075)
    for i in range(10):
        a = 2 * math.pi * (i + .5) / 10
        kugel(farben[i % 2], ((r + .04) * math.cos(a), (r + .04) * math.sin(a), -.34), .066, (1, 1, .85))
    kugel(stoff("Samt", hexa("6d1022"), .8), (0, 0, -.18), .50, (1, 1, .72))


def schneider():
    tuch, kragen, hemd, kraw = stoff("Tuch", hexa("222a3a"), .75), stoff("Kragen", hexa("2f3a50"), .6), WEISS(), stoff("Krawatte", hexa("9c1428"), .38, 0, .4)
    form(hemd, [[(-.34, .60), (-.34, -.8), (.34, -.8), (.34, .60)]], .12, .10, .03)
    for s in (1, -1):
        form(tuch, [[(s * .20, .66), (s * .62, .50), (s * 1.5, .16), (s * 1.5, -1.6), (s * -.02, -1.6), (s * .02, -.52)][::-s]], .20, 0, .05)
        form(kragen, [[(s * .20, .67), (s * .42, .50), (s * .50, .20), (s * .36, .16), (s * .44, .06), (s * .03, -.52)][::-s]], .09, -.13, .03)
        form(hemd, [[(s * .02, .50), (s * .24, .74), (s * .30, .56), (s * .17, .32)][::-s]], .10, -.12, .025)
    form(kraw, [[(-.10, .50), (.10, .50), (.065, .33), (-.065, .33)][::-1]], .13, -.12, .03)
    form(kraw, [[(-.06, .34), (.06, .34), (.13, -.30), (0, -.52), (-.13, -.30)][::-1]], .10, -.07, .03)
    form(stoff("Tuechlein", (.85, .82, .76), .6), [[(.60, .06), (.68, .20), (.74, .10), (.82, .19), (.86, .04)][::-1]], .05, -.14, .015)
    kasten(kragen, (.73, -.13, .02), (.32, .04, .06), .012)
    for z in (-.66, -.86):
        rolle(SCHWARZ(), (.09, -.13, z), .045, .04)


def garage():
    vorher = set(bpy.data.objects)
    modelle = os.path.join(WURZEL, "Rohdaten", "Modelle")
    with open(os.path.join(WURZEL, "Source", "TheCalloway", "Core", "WagenData.inl"), encoding="utf-8") as d:
        mass = next([float(x) / 100 for x in q.split(",")[1:12]] for q in d if q.startswith('{"SM_Staatskarosse"'))
    bpy.ops.import_scene.fbx(filepath=os.path.join(modelle, "SM_Staatskarosse.fbx"))
    bpy.context.view_layer.update()
    # Die Raeder sitzen dort, wo sie auch im Spiel sitzen (CallowayCar.cpp)
    eins = 1. if max(max(o.matrix_world @ Vector(c)) for o in bpy.data.objects if o.type == "MESH" for c in o.bound_box) < 20 else 100.
    for datei, seite in (("Tuer", -1), ("Tuer2", 1)):
        da = set(bpy.data.objects)
        bpy.ops.import_scene.fbx(filepath=os.path.join(modelle, f"SM_Staatskarosse_{datei}.fbx"))
        for o in set(bpy.data.objects) - da:
            if o.parent is None:
                o.location = Vector((mass[6], seite * mass[7], mass[8])) * eins
    for x in mass[3:5]:
        for y in (-.74, .74):
            da = set(bpy.data.objects)
            bpy.ops.import_scene.fbx(filepath=os.path.join(modelle, "SM_Rad.fbx"))
            for o in set(bpy.data.objects) - da:
                if o.parent is None:
                    o.location = Vector((x, y, .375)) * eins
                    if y < 0:
                        o.rotation_mode = "XYZ"
                        o.rotation_euler.z += math.pi
    neu = [o for o in bpy.data.objects if o not in vorher]
    wahl = {"Lack": stoff("L", hexa("7c0f1c"), .12, .3, 1), "Lack2": stoff("L2", hexa("16181d"), .15, .3, 1), "Chrom": STAHL(), "Glas": stoff("G", (.02, .03, .04), .04, 0, 1), "Reifen": stoff("R", (.012, .012, .012), .8),
            "Scheibe": stoff("G2", (.02, .03, .04), .04, 0, 1), "Felge": STAHL(), "Led": stoff("S3", (1, .95, .85), .2, 0, 0, 8), "Lampe": stoff("S4", (1, .95, .85), .2, 0, 0, 5), "Ruecklicht": stoff("R2", (1, .02, .01), .2, 0, 0, 2), "Scheinwerfer": stoff("S", (1, .85, .6), .2, 0, 0, 5), "Licht": stoff("S2", (1, .85, .6), .2, 0, 0, 5)}
    for o in neu:
        for s in o.material_slots:
            n = s.material.name.split(".")[0]
            s.material = wahl.get(n) or next((m for k, m in wahl.items() if k.lower() in n.lower()), SCHWARZ())
    leer = bpy.data.objects.new("leer", None)
    bpy.context.collection.objects.link(leer)
    bpy.context.view_layer.update()
    e = [o.matrix_world @ Vector(c) for o in neu if o.type == "MESH" for c in o.bound_box]
    lo, hi = Vector([min(p[i] for p in e) for i in range(3)]), Vector([max(p[i] for p in e) for i in range(3)])
    for o in neu:
        if o.parent is None:
            o.parent = leer
    s = 2.0 / max(hi - lo)
    mitte = (lo + hi) / 2
    laengs = (hi - lo).x > (hi - lo).y
    leer.scale = (s, s, s)
    w = math.radians(-52 if laengs else 38)
    leer.rotation_euler = (0, 0, w)
    m = Vector((mitte.x * math.cos(w) - mitte.y * math.sin(w), mitte.x * math.sin(w) + mitte.y * math.cos(w), mitte.z)) * s
    leer.location = -m + Vector((0, .1, -.08))


def stadt():
    g = stoff("F", (1, .62, .24), .3, 0, .2, 3.0)
    haus = [stoff("H%d" % i, hexa(f), .55, 0, .2) for i, f in enumerate(("3a4a66", "4d3c4a", "2c3850", "5a4a44"))]
    for i, (x, y, b, h) in enumerate(((-.62, .22, .36, .86), (-.24, .30, .34, 1.16), (.20, .16, .40, 1.44), (.62, .28, .36, 1.00), (-.42, -.12, .34, .58), (.50, -.14, .34, .66), (.04, -.20, .32, .46))):
        kasten(haus[i % 4], (x, y, -.72 + h / 2), (b, b * .8, h), .015)
        kasten(haus[(i + 1) % 4], (x, y, -.72 + h + .02), (b * 1.06, b * .86, .05), .012)
        for a in range(3):
            for z in range(int(h / .145) - 1):
                if (a * 7 + z * 5 + i * 3) % 4:
                    kasten(g, (x + (a - 1) * b * .28, y - b * .4, -.58 + z * .145), (b * .15, .02, .08), .0)
    kasten(haus[2], (.20, .16, .80), (.24, .2, .12), .012)
    linie(STAHL(), [(.20, .84, .16), (.20, 1.02, .16)], .012)
    kugel(stoff("Warn", (1, .03, .03), .3, 0, 0, 8), (.20, .16, .94), .032)
    kasten(stoff("Platz", hexa("15181f"), .25, 0, .8), (0, 0, -.77), (4.0, 1.6, .10), .02)


def system():
    def rad(z, r1, r2, loch):
        p = []
        for i in range(z):
            for d, r in ((-.32, r1), (-.20, r2), (.20, r2), (.32, r1)):
                a = 2 * math.pi * (i + d) / z
                p.append((r * math.cos(a), r * math.sin(a)))
        return [p, bogen(0, 0, loch, 360, 0, 48)[:-1]]
    form(STAHL(), rad(10, .56, .74, .30), .24, 0, .04)
    ring(stoff("Dunkel", (.10, .11, .13), .3, 1), (0, -.12, 0), .42, .022)
    form(GOLD(), [bogen(0, 0, .22, 0, 360, 48)[:-1], bogen(0, 0, .10, 360, 0, 32)[:-1]], .20, -.03, .035)


APPS = {
    "Auftraege": (auftraege, "e9b45a", "8a4a14", (14, -16)), "Nachrichten": (nachrichten, "4fd68c", "0d7a45", (6, -10)), "Hafenblick": (hafenblick, "f59a5b", "7a2350", (4, 0)), "Radio": (radio, "f0a24c", "8c2d12", (8, -14)),
    "Immobilien": (immobilien, "7fb6e8", "1d4f8f", (16, -26)), "Karte": (karte, "8fd3c9", "1c6b78", (14, -8), 3.5), "Bodyguards": (bodyguards, "56627a", "12161f", (4, -14)), "Imperium": (imperium, "8d2a45", "2c0716", (16, 0)),
    "Schneider": (schneider, "d6c2a0", "7c6546", (0, -6)), "Garage": (garage, "a9b6c6", "3b4757", (14, 0), 3.95), "Stadt": (stadt, "f0885a", "2b1c4d", (12, -10)), "System": (system, "aab2bf", "3d4552", (8, -18))}


def rendere(name):
    bau, hell, dunkel, (hoch, seit), *nah = APPS[name]
    bpy.ops.wm.read_factory_settings(use_empty=True)
    sz = bpy.context.scene
    bau()
    bpy.context.view_layer.update()
    ziel = Vector((0, 0, 0))
    k = bpy.data.objects.new("k", bpy.data.cameras.new("k"))
    sz.collection.objects.link(k)
    k.data.lens, k.data.sensor_width = 70, 36
    a, b = math.radians(hoch), math.radians(seit)
    k.location = Vector((math.sin(b) * math.cos(a), -math.cos(b) * math.cos(a), math.sin(a))) * (nah[0] if nah else 4.3)
    k.rotation_euler = (ziel - k.location).to_track_quat("-Z", "Y").to_euler()
    sz.camera = k
    for ort, groesse, kraft, ton in (((-2.4, -2.6, 3.2), 2.2, 190, (1, .95, .88)), ((3.0, -1.6, 1.0), 1.6, 55, (.75, .86, 1)), ((.8, 2.6, 2.4), 1.8, 170, (1, .92, .82)), ((0, -3.4, -.6), 3.0, 26, (1, 1, 1))):
        l = bpy.data.objects.new("l", bpy.data.lights.new("l", "AREA"))
        sz.collection.objects.link(l)
        l.data.size, l.data.energy, l.data.color, l.location = groesse, kraft, ton, ort
        l.rotation_euler = (-Vector(ort)).to_track_quat("-Z", "Y").to_euler()
    welt = bpy.data.worlds.new("w")
    sz.world = welt
    welt.use_nodes = True
    n = welt.node_tree
    hg = n.nodes["Background"]
    # Studiohimmel: oben hell, unten dunkel. Das gibt Metall und Lack etwas zum Spiegeln.
    ko, tr, ra = n.nodes.new("ShaderNodeTexCoord"), n.nodes.new("ShaderNodeSeparateXYZ"), n.nodes.new("ShaderNodeValToRGB")
    n.links.new(ko.outputs["Generated"], tr.inputs[0]), n.links.new(tr.outputs["Z"], ra.inputs[0]), n.links.new(ra.outputs[0], hg.inputs[0])
    for e, (p, f) in zip([ra.color_ramp.elements[0], ra.color_ramp.elements[1], ra.color_ramp.elements.new(.45), ra.color_ramp.elements.new(.62)], ((0, .10), (1, .9), (.45, .25), (.62, 1.1))):
        e.position, e.color = p, (f, f, f, 1)
    hg.inputs[1].default_value = .55
    sz.render.engine, sz.cycles.samples, sz.cycles.use_denoising = "CYCLES", 72, True
    sz.render.resolution_x = sz.render.resolution_y = PX * 2
    sz.render.film_transparent = True
    sz.view_settings.view_transform = "AgX"
    sz.view_settings.look = "AgX - Medium High Contrast"
    sz.render.image_settings.file_format, sz.render.image_settings.color_mode = "PNG", "RGBA"
    with tempfile.TemporaryDirectory() as t:
        sz.render.filepath = os.path.join(t, "a.png")
        bpy.ops.render.render(write_still=True)
        ding = Image.open(sz.render.filepath).convert("RGBA")
    kachel(ding, hell, dunkel).save(os.path.join(ZIEL, f"App_{name}.png"), optimize=True)
    print("ICON", name, flush=True)


def kachel(ding, hell, dunkel):
    g = ding.width
    oben, unten = [tuple(int(h[i:i + 2], 16) for i in (0, 2, 4)) for h in (hell, dunkel)]
    grund = Image.new("RGB", (g, g))
    grund.putdata([tuple(int(o + (u - o) * min(1, max(0, (y * .82 + x * .18) / g)) ** .9) for o, u in zip(oben, unten)) for y in range(g) for x in range(g)])
    grund = grund.convert("RGBA")
    glanz = Image.new("L", (g, g), 0)
    ImageDraw.Draw(glanz).ellipse((-g * .3, -g * .75, g * 1.05, g * .42), fill=62)
    grund.paste((255, 255, 255, 255), (0, 0), glanz.filter(ImageFilter.GaussianBlur(g * .10)))
    # Schlagschatten des Gegenstands auf der Kachel
    schatten = Image.new("L", (g, g), 0)
    schatten.paste(ding.getchannel("A"), (int(g * .020), int(g * .045)))
    grund.paste((0, 0, 0, 255), (0, 0), schatten.filter(ImageFilter.GaussianBlur(g * .030)).point(lambda v: int(v * .50)))
    grund.alpha_composite(ding)
    # Runde Ecke mit weichem Uebergang (Superellipse) und feiner Lichtkante oben
    gross = g * 2
    maske = Image.new("L", (gross, gross), 0)
    r = gross / 2
    pk = [(r + (r - 2) * math.copysign(abs(math.cos(w)) ** .42, math.cos(w)), r + (r - 2) * math.copysign(abs(math.sin(w)) ** .42, math.sin(w))) for w in (i * math.pi / 360 for i in range(720))]
    ImageDraw.Draw(maske).polygon(pk, fill=255)
    maske = maske.resize((g, g), Image.LANCZOS)
    kante = Image.new("L", (g, g), 0)
    ImageDraw.Draw(kante).line([(x / 2, y / 2) for x, y in pk + pk[:1]], fill=150, width=max(2, g // 110))
    kante = Image.composite(kante, Image.new("L", (g, g), 0), Image.linear_gradient("L").resize((g, g)).point(lambda v: 255 - v))
    grund.paste((255, 255, 255, 255), (0, 0), kante.filter(ImageFilter.GaussianBlur(1)).point(lambda v: int(v * .7)))
    grund.putalpha(maske)
    return grund.resize((PX, PX), Image.LANCZOS)


if __name__ == "__main__":
    os.makedirs(ZIEL, exist_ok=True)
    for x in sys.argv[1:] or APPS:
        rendere(x)
