"""Baut die Wagen des Spiels im Stil der Dreissiger, vollstaendig eigene Modelle, mit Blender (bpy).

Aufruf: python Tools/autos_bauen.py zielordner wagen [bild|nurbild]
Front zeigt nach +X, die Raeder stehen auf Hoehe 0, Masse in Metern. Das Rad ist ein eigenes Modell, damit es sich drehen kann.
"""
import math, os, sys
import bpy, bmesh
from mathutils import Vector, Matrix

STOFFE = {  # Name: Grundfarbe, Metall, Rauheit (nur fuer die Vorschau, im Spiel kommen die Materialien aus calloway_einrichten.py)
    "Lack": ((.012, .014, .02), .3, .16), "Lack2": ((.55, .54, .5), .1, .2), "Chrom": ((.75, .75, .77), 1, .12), "Gummi": ((.012, .012, .012), 0, .75),
    "Weisswand": ((.62, .6, .55), 0, .6), "Scheibe": ((.01, .013, .016), 0, .03), "Leder": ((.16, .05, .025), 0, .5), "Dunkel": ((.01, .01, .011), 0, .7),
    "Lampe": ((1, .85, .6), 0, .1), "Ruecklicht": ((.5, .005, .01), 0, .2), "Holz": ((.14, .06, .025), 0, .35), "Blaulicht": ((.02, .08, .6), 0, .15), "Taxischild": ((.9, .6, .12), 0, .4), "Innen": ((.13, .105, .08), 0, .9),
}
# Achsen, Hauben- und Dachmasse je Form
WAGEN = {
    "Limousine": dict(vorn=1.62, hinten=-1.50, dach=1.70, dachv=.36, dachh=-1.18, heck=-2.36, tueren=2),
    "Coupe": dict(vorn=1.62, hinten=-1.45, dach=1.60, dachv=.02, dachh=-.86, heck=-2.42, tueren=1),
    "Roadster": dict(vorn=1.55, hinten=-1.35, dach=0, dachv=.05, dachh=-.9, heck=-2.25, tueren=1),
    "Lieferwagen": dict(vorn=1.55, hinten=-1.50, dach=1.78, dachv=.42, dachh=-.42, heck=-2.45, tueren=1, kasten=True),
    "Staatskarosse": dict(vorn=1.95, hinten=-1.85, dach=1.74, dachv=.42, dachh=-1.70, heck=-2.80, tueren=2, ersatzrad=True),
    "Polizei": dict(vorn=1.62, hinten=-1.50, dach=1.70, dachv=.36, dachh=-1.18, heck=-2.36, tueren=2, polizei=True),
    "Taxi": dict(vorn=1.62, hinten=-1.50, dach=1.72, dachv=.36, dachh=-1.22, heck=-2.36, tueren=2, taxi=True),
}
R, SPUR = .375, .74
MAT = {}


def stoff(n):
    if n not in MAT:
        m = MAT[n] = bpy.data.materials.new(n); m.use_nodes = True
        b = next(k for k in m.node_tree.nodes if k.type == "BSDF_PRINCIPLED"); f, me, ra = STOFFE[n]
        b.inputs["Base Color"].default_value = (*f, 1); b.inputs["Metallic"].default_value = me; b.inputs["Roughness"].default_value = ra
        if n == "Scheibe": b.inputs["Alpha"].default_value = .62
        if n.startswith("Lack"): b.inputs["Coat Weight"].default_value = 1
        if n in ("Lampe", "Ruecklicht", "Taxischild"): b.inputs["Emission Color"].default_value = (*f, 1); b.inputs["Emission Strength"].default_value = 1.2
    return MAT[n]


def netz(name, ecken, flaechen, stoffe, wahl=None, glatt=True, mods=()):
    me = bpy.data.meshes.new(name); me.from_pydata([tuple(v) for v in ecken], [], flaechen)
    for s in stoffe: me.materials.append(stoff(s))
    if wahl: me.polygons.foreach_set("material_index", wahl)
    me.update(); o = bpy.data.objects.new(name, me); bpy.context.scene.collection.objects.link(o)
    b = bmesh.new(); b.from_mesh(me); bmesh.ops.recalc_face_normals(b, faces=b.faces); b.to_mesh(me); b.free()
    for p in me.polygons: p.use_smooth = glatt
    for typ, werte in mods:
        m = o.modifiers.new(typ, typ)
        for k, v in werte.items(): setattr(m, k, v)
    return o


def kasten(name, mitte, mass, s, rund=.02, dreh=(0, 0, 0)):
    x, y, z = (k / 2 for k in mass); M = Matrix.Translation(mitte) @ __import__("mathutils").Euler(dreh).to_matrix().to_4x4()
    e = [M @ Vector((a, b, c)) for a in (-x, x) for b in (-y, y) for c in (-z, z)]
    return netz(name, e, [(0, 1, 3, 2), (4, 6, 7, 5), (0, 4, 5, 1), (2, 3, 7, 6), (0, 2, 6, 4), (1, 5, 7, 3)], [s], glatt=bool(rund), mods=[("BEVEL", dict(width=min(rund, min(mass) * .45), segments=2))] if rund else ())


def drehteil(name, profil, mitte, achse, s, n=28, wahl=None, stoffe=None):
    """Profil [(Radius, Hoehe)] um eine Achse drehen"""
    q = Vector((0, 0, 1)).rotation_difference(Vector(achse).normalized()); e, f, w = [], [], []
    for i in range(n):
        a = 2 * math.pi * i / n
        e += [q @ Vector((r * math.cos(a), r * math.sin(a), h)) + Vector(mitte) for r, h in profil]
    k = len(profil)
    for i in range(n):
        for j in range(k - 1):
            f.append((i * k + j, ((i + 1) % n) * k + j, ((i + 1) % n) * k + j + 1, i * k + j + 1)); w.append(wahl[j] if wahl else 0)
    o = netz(name, e, f, stoffe or [s], w)
    b = bmesh.new(); b.from_mesh(o.data); bmesh.ops.remove_doubles(b, verts=b.verts, dist=1e-5); b.to_mesh(o.data); b.free()
    return o


def rohr(name, punkte, r, s, flach=1.0, weich=True):
    c = bpy.data.curves.new(name, "CURVE"); c.dimensions = "3D"; c.bevel_depth = r; c.bevel_resolution = 2; c.resolution_u = 4
    p = c.splines.new("NURBS" if weich and len(punkte) > 2 else "POLY"); p.points.add(len(punkte) - 1)
    for a, b in zip(p.points, punkte): a.co = (*b, 1)
    if p.type == "NURBS": p.order_u = 3; p.use_endpoint_u = True
    c.use_fill_caps = True
    o = bpy.data.objects.new(name, c); bpy.context.scene.collection.objects.link(o); c.materials.append(stoff(s))
    return o


def rad():
    """Reifen mit Weisswand, Felge mit Speichen, Chromkappe. Achse Y, aussen +Y."""
    b = .078
    p = [(.255, -b * .8), (.30, -b), (.345, -b * .95), (.368, -b * .7), (R, -b * .35), (R, b * .35), (.368, b * .7), (.352, b * .95), (.345, b * .99), (.275, b * 1.02), (.262, b * .9), (.25, b * .7)]
    drehteil("Reifen", p, (0, 0, 0), (0, 1, 0), None, 40, [0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0], ["Gummi", "Weisswand"])
    drehteil("Felge", [(.252, -b * .8), (.262, b * .8), (.25, b * .95), (.236, b * .7), (.232, -b * .6)], (0, 0, 0), (0, 1, 0), "Chrom", 40)
    drehteil("Trommel", [(0, -b * .3), (.17, -b * .3), (.17, -b * .8), (0, -b * .8)], (0, 0, 0), (0, 1, 0), "Dunkel", 24)
    drehteil("Kappe", [(0, b * 1.15), (.045, b * 1.1), (.075, b * .9), (.09, b * .4), (.09, -b * .2)], (0, 0, 0), (0, 1, 0), "Chrom", 24)
    for i in range(20):
        a, d = 2 * math.pi * i / 20, .16 * (1 if i % 2 else -1)
        rohr("Speiche", [(.08 * math.cos(a), b * .35, .08 * math.sin(a)), (.245 * math.cos(a + d), b * .1, .245 * math.sin(a + d))], .0055, "Chrom")


def karosserie(k):
    """Kaefig aus Querschnitten: 10 Punkte je Schnitt von unten Mitte bis oben Mitte, dann gespiegelt und geglaettet"""
    v, h, dach, dv, dh, heck = (k[x] for x in ("vorn", "hinten", "dach", "dachv", "dachh", "heck"))
    zb, gurt = .40, 1.10
    def haube(x, w, z):
        return x, [(0, zb), (w * .8, zb), (w, zb + .14), (w * 1.0, z - .28), (w * .97, z - .15), (w * .86, z - .065), (w * .66, z - .02), (w * .42, z - .004), (w * .2, z + .008), (0, z + .014)]
    def kabine(x, w, z, e=1.0, b=gurt):
        t = w - .115 * e
        return x, [(0, zb), (w * .9, zb), (w, zb + .13), (w + .012, .82), (w, b), (w - .012, b + .045), (t, z - .16), (t - .045, z - .055), (t * .58, z - .008), (0, z + .006)]
    def stirn(x, w, z):
        """Schnitt am Fuss der Frontscheibe"""
        return x, [(0, zb), (w * .88, zb), (w, zb + .13), (w + .01, .80), (w, z - .06), (w - .015, z - .01), (w - .06, z + .012), (w * .62, z + .026), (w * .3, z + .034), (0, z + .036)]
    s = [haube(v + .24, .235, 1.02), haube(v + .16, .265, 1.045), haube(v - .35, .34, 1.075), haube(dv + .55, .50, 1.105)]
    if k.get("kasten"): s += [stirn(dv + .20, .655, 1.125), kabine(dv, .695, dach), kabine(dv - .055, .705, dach + .012), kabine(dh + .08, .74, dach + .02), kabine(dh - .06, .75, dach + .02), kabine(heck + .1, .75, dach + .0), kabine(heck, .73, dach - .03)]
    elif dach:
        s += [stirn(dv + .20, .655, 1.125), kabine(dv, .70, dach - .025), kabine(dv - .055, .71, dach - .005)]
        t = k["tueren"]
        if t == 2:
            m = (dv + dh) / 2 - .02
            s += [kabine(m + .035, .755, dach + .012), kabine(m - .035, .755, dach + .012)]
        s += [kabine(dh + .1, .745, dach), kabine(dh - .12, .72, dach - .035)]
        z1 = dach - .20 if t == 2 else dach - .28
        s += [kabine(dh - .42, .66, z1, 1.2, gurt - .03), kabine((dh - .42) * .45 + heck * .55, .57, (z1 + .85) / 2 + .02, .6, gurt - .2)]
        x, p = s[-1]; s[-1] = x, [(a, min(z, .98 + .03 * i - (.0 if i < 4 else 0))) if i == 4 else (a, z) for i, (a, z) in enumerate(p)]
        s += [haube(heck + .1, .48, .93), haube(heck, .36, .80)]
    else:
        s += [haube(dv + .36, .60, 1.12), haube(dv + .2, .66, 1.13)]
    ecken, fl, wahl = [], [], []
    n = 10
    for x, p in s: ecken += [(x, y, z) for y, z in p]
    fenster = []
    for i in range(len(s) - 1):
        for j in range(n - 1):
            fl.append((i * n + j, (i + 1) * n + j, (i + 1) * n + j + 1, i * n + j + 1)); wahl.append(0)
    fl.append(tuple(range(n))); fl.append(tuple(range((len(s) - 1) * n, len(s) * n)))
    if k.get("polizei"):  # weisse Tueren und weisses Dach
        for i in range(len(s) - 1):
            for j in range(n - 1):
                if s[i][0] <= dv + .01 and s[i + 1][0] >= dh - .13 and (j in (1, 2, 3) or j >= 6): wahl[i * (n - 1) + j] = 3
    me = bpy.data.meshes.new("Karosserie"); me.from_pydata(ecken, [], fl)
    for q in ("Lack", "Scheibe", "Chrom", "Lack2", "Dunkel"): me.materials.append(stoff(q))
    me.polygons.foreach_set("material_index", wahl + [0, 0])
    b = bmesh.new(); b.from_mesh(me); b.faces.ensure_lookup_table(); b.verts.ensure_lookup_table()
    cr = b.edges.layers.float.new("crease_edge")
    if dach:
        xs = [q[0] for q in s]; iv = xs.index(dv)
        paare = [((iv - 1), j) for j in (6, 7, 8)]                       # Windschutzscheibe
        frei = [i for i in range(iv, len(s) - 1) if xs[i] - xs[i + 1] > .3 and xs[i + 1] >= dh - .13 and not (k.get("kasten") and xs[i] < dh + .07)]
        paare_seite = [(i, 5) for i in frei]
        kaefig = [[b.faces[i * (n - 1) + j] for i, j in paare]] + [[b.faces[i * (n - 1) + j]] for i, j in paare_seite]
        if not k.get("kasten"):
            ih = next(i for i in range(len(s) - 1) if xs[i] <= dh - .11); kaefig.append([b.faces[ih * (n - 1) + 8]])
        fertig = set()
        for nr, g in enumerate(kaefig):
            r = bmesh.ops.inset_region(b, faces=g, thickness=.02 if nr else .024, depth=0, use_even_offset=True)
            for f in g: f.material_index = 1  # Raster hineinlegen: so werden die Fenster Rechtecke mit runden Ecken statt Bullaugen
            bmesh.ops.subdivide_edges(b, edges=list({e for f in g for e in f.edges}), cuts=3, use_grid_fill=True); alle = {f for f in b.faces if f.material_index == 1}; g = [f for f in alle if f not in fertig]
            r2 = bmesh.ops.inset_region(b, faces=g, thickness=.008, depth=-.014, use_even_offset=True)
            for f in r2["faces"]:
                f.material_index = 4
            for f in r2["faces"]:  # nur die beiden Ringe scharf, nicht die Stege dazwischen: sonst stehen an den Ecken Zacken heraus
                for e in f.edges:
                    if any(x.material_index != 4 for x in e.link_faces): e[cr] = max(e[cr], .9)
            for f in g:
                f.material_index = 1
                for e in f.edges:
                    if any(x not in g for x in e.link_faces): e[cr] = .9
            fertig |= set(g)
    # Gurtlinie und Unterkante scharf halten
    b.to_mesh(me); b.free()
    o = bpy.data.objects.new("Karosserie", me); bpy.context.scene.collection.objects.link(o)
    m = o.modifiers.new("Spiegel", "MIRROR"); m.use_axis = (False, True, False); m.use_clip = True; m.merge_threshold = .002
    m = o.modifiers.new("Glatt", "SUBSURF"); m.levels = m.render_levels = 2
    for p in me.polygons: p.use_smooth = True
    return o


def kotfluegel(ax, vor, zur, hoch, yi, ya, name="Kotfluegel"):
    """Geschwungene Schale ueber dem Rad; vor und zur sind die Endpunkte (x, z)"""
    weg = [vor, (vor[0] * .55 + (ax + .44) * .45, vor[1] * .5 + .40), (ax + .40, .60), (ax + .22, hoch - .045), (ax, hoch), (ax - .24, hoch - .05), (ax - .46, .64), (zur[0] * .6 + (ax - .46) * .4, .47), zur]
    if vor[0] < ax: weg = weg[::-1]
    quer = [(0, -.02, 0), (.18, .012, 0), (.5, .02, 0), (.8, -.012, 0), (.95, -.055, 0), (1.0, -.115, 0), (.99, -.16, 0)]
    e, f = [], []
    for i, (x, z) in enumerate(weg):
        a, b = weg[max(0, i - 1)], weg[min(len(weg) - 1, i + 1)]; t = Vector((b[0] - a[0], 0, b[1] - a[1])).normalized(); no = Vector((-t.z, 0, t.x)); no = no if no.z >= 0 or abs(no.z) < .3 and (no.x * (x - ax) > 0) else -no
        if abs(no.z) < .3 and no.x * (x - ax) < 0: no = -no
        s = .55 if i in (0, len(weg) - 1) else 1
        breit = ya - yi - (.05 if i == 0 else 0)
        e += [(x + no.x * d * s, yi + q * breit, z + no.z * d * s) for q, d, _ in quer]
    n = len(quer)
    f = [(i * n + j, (i + 1) * n + j, (i + 1) * n + j + 1, i * n + j + 1) for i in range(len(weg) - 1) for j in range(n - 1)]
    return netz(name, e, f, ["Lack"], mods=[("MIRROR", dict(use_axis=(False, True, False))), ("SOLIDIFY", dict(thickness=.014)), ("SUBSURF", dict(levels=2, render_levels=2))])


def linie(baum, xz, s, r, aus=.002):
    """Linie von der Seite auf die Karosserie legen, beide Seiten"""
    for seite in (1, -1):
        p = []
        for x, z in xz:
            t = baum.ray_cast(Vector((x, seite * 2, z)), Vector((0, -seite, 0)))
            if t[0]: p.append(tuple(t[0] + t[1] * aus))
        if len(p) > 1: rohr("Linie", p, r, s, weich=False)


def baue(name):
    k = WAGEN[name]; v, h, dach, dv, dh, heck = (k[x] for x in ("vorn", "hinten", "dach", "dachv", "dachh", "heck"))
    body = karosserie(k); bpy.context.view_layer.update()
    from mathutils.bvhtree import BVHTree
    dg = bpy.context.evaluated_depsgraph_get(); baum = BVHTree.FromObject(body, dg)
    # Kotfluegel, Trittbrett, Rahmen
    kotfluegel(v, (v + .47, .36), (v - 1.02, .345), .80, .30, .92)
    kotfluegel(h, (h + .60, .345), (h - .72, .40), .80, .56, .92)
    a, z = v - .98, h + .57
    for s in (1, -1):
        kasten("Trittbrett", ((a + z) / 2, s * .80, .335), (a - z + .06, .25, .035), "Dunkel", .012)
        kasten("Trittleiste", ((a + z) / 2, s * .925, .338), (a - z + .06, .012, .045), "Chrom", .005)
        for i in range(4): kasten("Rippe", ((a + z) / 2, s * (.72 + i * .05), .356), (a - z - .1, .008, .008), "Chrom", 0)
    kasten("Rahmen", ((v + heck) / 2 + .1, 0, .37), (v - heck, 1.0, .12), "Dunkel", .02)
    if not dach or k.get("kasten"): kasten("Schweller", ((a + z) / 2, 0, .42), (a - z + .2, 1.36, .08), "Lack", .02)
    # Grill: hoher Chromrahmen mit senkrechten Staeben
    xg = v + .262
    um = [(-.0, .40), (.13, .41), (.20, .52), (.225, .75), (.215, .93), (.15, 1.02), (0, 1.055)]
    ring = [(xg + .012 - .05 * (z - .4), y, z) for y, z in um] + [(xg + .012 - .05 * (z - .4), -y, z) for y, z in um[-2:0:-1]]
    rohr("Grillrahmen", ring + ring[:2], .021, "Chrom")
    kasten("Grillgrund", (xg - .03, 0, .72), (.02, .40, .58), "Dunkel", .05)
    for i in range(-8, 9):
        y = i * .0235; o = 1.05 - .55 * y * y / .05 * .5 - (.05 if abs(i) > 6 else 0); u = .42 + (.10 if abs(i) > 7 else .03 if abs(i) > 5 else 0)
        rohr("Stab", [(xg + .012 - .05 * (u - .4), y, u), (xg + .012 - .05 * (o - .4), y, o)], .0052, "Chrom")
    rohr("Figur", [(xg - .03, 0, 1.05), (xg - .01, 0, 1.10), (xg - .10, 0, 1.135)], .011, "Chrom")
    linie_oben = [(x, 0, 0) for x in (xg - .1, v - .3, dv + .5)]
    p = []
    for x, _, _ in linie_oben:
        t = baum.ray_cast(Vector((x, .001, 2)), Vector((0, 0, -1)))
        if t[0]: p.append((x, 0, t[0].z + .002))
    if len(p) > 1: rohr("Haubenleiste", p, .006, "Chrom")
    # Lampen
    for s in (1, -1):
        m = (v + .20, s * .425, .83)
        drehteil("Lampentopf", [(0, -.17), (.04, -.165), (.085, -.12), (.112, -.05), (.118, .0), (.118, .03)], m, (1, 0, 0), "Lack" if name != "Staatskarosse" else "Chrom", 28)
        drehteil("Lampenring", [(.118, .012), (.126, .02), (.124, .04), (.108, .046)], m, (1, 0, 0), "Chrom", 28)
        drehteil("Lampenglas", [(0, .062), (.05, .058), (.09, .048), (.108, .04)], m, (1, 0, 0), "Lampe", 28)
        rohr("Lampenfuss", [(v + .12, s * .30, .74), (v + .15, s * .40, .76)], .02, "Chrom")
        # Ruecklicht am Kotfluegel
        r = (h - .50, s * .76, .70)
        drehteil("Ruecktopf", [(0, -.07), (.03, -.06), (.042, -.02), (.044, .0)], r, (-1, 0, 0), "Chrom", 18)
        drehteil("Ruecklicht", [(0, .016), (.025, .012), (.04, 0)], r, (-1, 0, 0), "Ruecklicht", 18)
        # Tueren: Fugen, Griffe, Lueftungsschlitze
        if k["tueren"] == 2: mitte = (dv + dh) / 2 - .02; fugen = [(dv + .13, mitte), (mitte, dh - .02)]
        else: fugen = [(dv + .13, max(dv - .82, dh + .0) if not k.get("kasten") else dh + .02)]
    hoch = (dach - .12) if dach else 1.08
    for l, r in fugen:
        for x, o in ((l, 1.10 if l == dv + .13 else hoch), (r, hoch)): linie(baum, [(x, .46 + i * (o - .46) / 14) for i in range(15)], "Dunkel", .0035, .0)
        linie(baum, [(l + i * (r - l) / 8, .47) for i in range(9)], "Dunkel", .0035, .0)
        t = baum.ray_cast(Vector((r + .10, 2, .96)), Vector((0, -1, 0)))
        for s in (1, -1):
            if t[0]: rohr("Griff", [(r + .05, s * (t[0].y + .008), .96), (r + .055, s * (t[0].y + .035), .962), (r + .17, s * (t[0].y + .03), .955)], .0085, "Chrom")
    linie(baum, [(v + .14 + i * (heck + .3 - v - .14) / 40, 1.02 + (.045 * min(1, i / 14)) - (.10 * max(0, (i - 30) / 10) ** 2 if not k.get("kasten") else 0)) for i in range(41)], "Chrom", .0065)
    linie(baum, [(dv + .60, .48 + i * .05) for i in range(12)], "Dunkel", .003, .0)
    for i in range(12): linie(baum, [(v - .12 - i * .055, .62), (v - .145 - i * .055, .88)], "Chrom" if i % 12 == 0 else "Dunkel", .006, .001)
    # Stossstangen
    for x, d in ((v + .60, 1), (heck - .10, -1)):
        for z in (.44, .52): rohr("Stange", [(x - d * .22, -.93, z), (x - d * .05, -.72, z), (x, -.3, z), (x, .3, z), (x - d * .05, .72, z), (x - d * .22, .93, z)], .021, "Chrom")
        for s in (1, -1):
            kasten("Horn", (x + d * .01, s * .30, .485), (.035, .045, .19), "Chrom", .014)
            rohr("Halter", [(x - d * .02, s * .34, .47), (x - d * .42, s * .38, .42)], .017, "Dunkel")
    kasten("Kennzeichen", (heck - .085, 0, .66), (.012, .34, .12), "Lack2", .008); kasten("Kennzeichenlicht", (heck - .09, 0, .735), (.03, .07, .02), "Chrom", .006)
    # Innenraum: Boden, Baenke, Armaturenbrett, Lenkrad
    sitz = [dv - .62] + ([dh + .12] if k["tueren"] == 2 else [])
    for x in sitz:
        kasten("Sitz", (x + .10, 0, .66), (.52, 1.18, .2), "Leder", .07); kasten("Lehne", (x - .19, 0, .93), (.17, 1.18, .56), "Leder", .07, (0, -.18, 0))
    if name == "Staatskarosse": kasten("Klappsitz", (dv - 1.15, 0, .62), (.36, 1.0, .12), "Leder", .05)
    kasten("Brett", (dv + .16, 0, 1.01), (.16, 1.16, .19), "Holz", .05)
    for y in (.18, .30, .42): drehteil("Uhr", [(0, .004), (.036, .004), (.044, .0)], (dv + .075, y, 1.03), (-1, 0, .15), "Lack2", 18)
    c, n = Vector((dv - .16, .34, 1.02)), Vector((-.86, 0, .5)).normalized(); q = Vector((0, 0, 1)).rotation_difference(n)
    kreis = [tuple(c + q @ Vector((.205 * math.cos(i * math.pi / 12), .205 * math.sin(i * math.pi / 12), 0))) for i in range(25)]
    rohr("Lenkrad", kreis, .012, "Dunkel", weich=False)
    for i in range(3): rohr("Lenkspeiche", [tuple(c), tuple(c + q @ Vector((.2 * math.cos(i * 2.094 + .5), .2 * math.sin(i * 2.094 + .5), 0)))], .007, "Chrom")
    rohr("Lenksaeule", [tuple(c), tuple(c - n * .42)], .02, "Dunkel")
    if dach: himmel(body, dg, k)
    else: offen(k)
    if k.get("kasten"): pass
    if k.get("ersatzrad"):
        for s in (1, -1):
            alt = set(bpy.data.objects); rad(); M = Matrix.Translation((v - .66, s * .68, .74)) @ Matrix.Rotation(0 if s > 0 else math.pi, 4, "Z")
            for o in set(bpy.data.objects) - alt: o.matrix_world = M @ o.matrix_world
    if k.get("polizei"):
        oben = baum.ray_cast(Vector((-.35, .001, 3)), Vector((0, 0, -1)))[0].z
        drehteil("Blaulicht", [(0, .16), (.05, .15), (.08, .1), (.085, .0)], (-.3, 0, oben + .03), (0, 0, 1), "Blaulicht", 24); drehteil("Blausockel", [(.085, .0), (.1, 0), (.11, -.05)], (-.3, 0, oben + .03), (0, 0, 1), "Chrom", 24)
        rohr("Sirene", [(v + .26, .30, .62), (v + .40, .30, .62)], .06, "Chrom")
        for s in (1, -1):
            c = bpy.data.curves.new("Schrift", "FONT"); c.body = "POLIZEI"; c.size = .17; c.align_x = "CENTER"; c.extrude = .002; c.materials.append(stoff("Dunkel"))
            o = bpy.data.objects.new("Schrift", c); bpy.context.scene.collection.objects.link(o); o.location = ((dv + dh) / 2 + .32, s * .775, .72); o.rotation_euler = (math.pi / 2, 0, 0 if s < 0 else math.pi)
    if k.get("taxi"):
        oben = baum.ray_cast(Vector((0, .001, 3)), Vector((0, 0, -1)))[0].z
        kasten("Schildfuss", (-.02, 0, oben + .02), (.12, .4, .04), "Chrom", .01); kasten("Taxischild", (-.02, 0, oben + .10), (.1, .46, .14), "Taxischild", .03)
    return k


def himmel(body, dg, k):
    """Innenverkleidung der Kabine: die Schale von innen, mit denselben Fensterloechern. Ohne sie schaut man durch das Blech hindurch."""
    me = bpy.data.meshes.new_from_object(body.evaluated_get(dg), depsgraph=dg); mitte = Vector(((k["dachv"] + k["dachh"]) / 2, 0, 1.25)); b = bmesh.new(); b.from_mesh(me); b.verts.ensure_lookup_table()
    hin = [i for i, m in enumerate(me.materials) if m.name in ("Scheibe", "Dunkel")]
    weg = [f for f in b.faces if f.material_index in hin or f.calc_center_median().z < .60 or not (k["dachh"] - .75 if not k.get("kasten") else k["heck"] + .02) < f.calc_center_median().x < k["dachv"] + .10]
    for v in b.verts: v.co = mitte + Vector((v.co.x - mitte.x, v.co.y, v.co.z - mitte.z)) * .962
    bmesh.ops.delete(b, geom=weg, context="FACES"); bmesh.ops.reverse_faces(b, faces=b.faces); b.to_mesh(me); b.free()
    me.materials.clear(); me.materials.append(stoff("Innen"))
    for p in me.polygons: p.material_index = 0; p.use_smooth = True
    bpy.context.scene.collection.objects.link(bpy.data.objects.new("Himmel", me))


def offen(k):
    """Roadster: offene Wanne, flache Scheibe, rundes Bootsheck"""
    dv, heck = k["dachv"], k["heck"]
    def s(x, w, z, i=.05): return x, [(0, .40), (w * .9, .40), (w, .53), (w + .01, .8), (w, z), (w - i, z + .012), (w - i - .03, z - .05)]
    st = [s(dv + .34, .615, 1.07), s(dv + .2, .672, 1.09), s(dv, .70, 1.08), s(dv - .3, .725, 1.0), s(dv - .65, .73, 1.0), s(dv - .95, .72, 1.06), s(dv - 1.08, .70, 1.06)]
    e, f = [], []; n = 7
    for x, p in st: e += [(x, y, z) for y, z in p]
    f = [(i * n + j, (i + 1) * n + j, (i + 1) * n + j + 1, i * n + j + 1) for i in range(len(st) - 1) for j in range(n - 1)]
    netz("Wanne", e, f, ["Lack"], mods=[("MIRROR", dict(use_axis=(False, True, False))), ("SUBSURF", dict(levels=2, render_levels=2))])
    h = [(dv - .82, .70, 1.03), (dv - .97, .715, 1.06), (dv - 1.2, .68, 1.05), (dv - 1.6, .58, .98), ((dv - 1.6 + heck) / 2, .45, .88), (heck, .26, .72)]
    e = [(x, y, z) for x, w, t in h for y, z in [(0, .40), (w * .9, .40), (w, .53), (w + .01, t - .24), (w * .95, t - .1), (w * .72, t - .02), (0, t + .03)]]
    f = [(i * n + j, (i + 1) * n + j, (i + 1) * n + j + 1, i * n + j + 1) for i in range(len(h) - 1) for j in range(n - 1)] + [tuple(range(n)), tuple(range(len(h) * n - n, len(h) * n))]
    netz("Bootsheck", e, f, ["Lack"], mods=[("MIRROR", dict(use_axis=(False, True, False), use_clip=True, merge_threshold=.002)), ("SUBSURF", dict(levels=2, render_levels=2))])
    x = dv + .24; ob = [(x, -.60, 1.09), (x - .09, -.58, 1.40), (x - .09, .58, 1.40), (x, .60, 1.09)]
    rohr("Rahmen", ob, .014, "Chrom", weich=False); rohr("Mitte", [(x, 0, 1.12), (x - .09, 0, 1.40)], .009, "Chrom"); netz("Scheibe", ob, [(0, 1, 2, 3)], ["Scheibe"])
    kasten("Verdeck", (dv - 1.02, 0, 1.10), (.26, 1.30, .16), "Leder", .07)


def zusammen(name):
    dg = bpy.context.evaluated_depsgraph_get(); teile = []
    for o in list(bpy.data.objects):
        if o.type not in ("MESH", "CURVE", "FONT"): continue
        me = bpy.data.meshes.new_from_object(o.evaluated_get(dg), depsgraph=dg); me.transform(o.matrix_world); teile.append(me)
    stoffe = [s for s in STOFFE if any(m and m.name == s for me in teile for m in me.materials)]
    ziel = bpy.data.meshes.new(name)
    for s in stoffe: ziel.materials.append(stoff(s))
    b = bmesh.new()
    for me in teile:
        slot = [stoffe.index(m.name) for m in me.materials]
        for p in me.polygons: p.material_index = slot[min(p.material_index, len(slot) - 1)]
        b.from_mesh(me)
    bmesh.ops.triangulate(b, faces=b.faces); b.to_mesh(ziel); b.free()
    for o in list(bpy.data.objects): bpy.data.objects.remove(o)
    o = bpy.data.objects.new(name, ziel); bpy.context.scene.collection.objects.link(o)
    return o


def raeder(k, o):
    for x in (k["vorn"], k["hinten"]):
        for s in (1, -1):
            r = o.copy(); bpy.context.scene.collection.objects.link(r); r.location = (x, s * SPUR, R); r.rotation_euler[2] = 0 if s > 0 else math.pi


def bild(pfad, von=(5.6, -5.2, 1.75), breit=900, hoch=520):
    s = bpy.context.scene; w = bpy.data.worlds.new("w"); s.world = w; w.use_nodes = True; w.node_tree.nodes["Background"].inputs[0].default_value = (.32, .37, .46, 1)
    bpy.ops.mesh.primitive_plane_add(size=60); bpy.context.object.data.materials.append(stoff("Dunkel"))
    for p, e, g in (((2, -5, 5), 700, 4), ((-5, 3, 4), 500, 3), ((6, 4, 3), 300, 2)):
        l = bpy.data.lights.new("l", "AREA"); l.energy = e; l.size = g; q = bpy.data.objects.new("l", l); s.collection.objects.link(q); q.location = p; q.rotation_euler = (Vector((0, 0, .6)) - q.location).to_track_quat("-Z", "Y").to_euler()
    c = bpy.data.objects.new("c", bpy.data.cameras.new("c")); s.collection.objects.link(c); s.camera = c; c.location = von; c.rotation_euler = (Vector((-.1, 0, .72)) - c.location).to_track_quat("-Z", "Y").to_euler(); c.data.lens = 46
    s.render.engine = "CYCLES"; s.cycles.samples = 14; s.cycles.use_denoising = True; s.render.resolution_x, s.render.resolution_y = breit, hoch; s.view_settings.view_transform = "AgX"
    s.render.filepath = pfad; bpy.ops.render.render(write_still=True)


def ausgeben(o, ordner):
    s = bpy.context.scene; s.unit_settings.system = "METRIC"; s.unit_settings.scale_length = .01
    o.data.transform(Matrix.Scale(100, 4)); bpy.ops.object.select_all(action="DESELECT"); o.select_set(True); bpy.context.view_layer.objects.active = o
    bpy.ops.export_scene.fbx(filepath=f"{ordner}/{o.name}.fbx", use_selection=True, object_types={"MESH"}, mesh_smooth_type="FACE", add_leaf_bones=False, bake_anim=False, axis_forward="-Y", axis_up="Z")
    o.data.transform(Matrix.Scale(.01, 4))


if __name__ == "__main__":
    bpy.ops.wm.read_factory_settings(use_empty=True); bpy.context.preferences.view.use_translate_new_dataname = False
    ordner, name = os.path.abspath(sys.argv[1]), sys.argv[2]; art = sys.argv[3] if len(sys.argv) > 3 else ""
    if name == "Rad": rad(); o = zusammen("SM_Rad"); k = None
    else: k = baue(name); o = zusammen("SM_" + name)
    print("##", name, "Dreiecke", len(o.data.polygons), [round(x, 2) for x in o.dimensions])
    if art != "nurbild": ausgeben(o, ordner)
    if art:
        bpy.context.scene.unit_settings.scale_length = 1
        if k: alt = o; rad(); alt2 = [x for x in bpy.data.objects if x is not alt]; ko = bpy.data.collections.new("k")
        if k:
            for x in (k["vorn"], k["hinten"]):
                for s in (1, -1):
                    for t in alt2: c = t.copy(); bpy.context.scene.collection.objects.link(c); c.matrix_world = Matrix.Translation((x, s * SPUR, R)) @ Matrix.Rotation(0 if s > 0 else math.pi, 4, "Z")
            for t in alt2: bpy.data.objects.remove(t)
        bild(f"{ordner}/{name}.png", *(((5.2, -5.4, 1.7),) if "hinten" not in sys.argv else ((-5.4, -5.0, 1.9),)))
