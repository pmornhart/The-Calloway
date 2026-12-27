"""Baut die angezogenen Menschen fuer das Spiel aus MakeHuman-Teilen (alle CC0) mit Blender (bpy) und dem Zusatz MPFB.

Aufruf: python Tools/menschen_bauen.py zielordner figur [bild]
Schreibt <figur>.fbx, <figur>_<teil>.jpg/png und auf Wunsch <figur>_bild.png.
Ein Meter sind im FBX 100 Einheiten, die Figur blickt in Unreal nach +Y wie Manny.
"""
import glob, math, os, sys
import bpy
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import haare_bauen as HA
import bmesh
import numpy as np
from mathutils import Matrix, Vector, Quaternion

HERREN = dict(gender=1, age=.65, muscle=.55, weight=.5, proportions=.62, height=.55)
DAMEN = dict(gender=0, age=.55, muscle=.45, weight=.45, proportions=.72, height=.5, cupsize=.5, firmness=.6)
# Name: Koerper, Haut, Haar, Kleider, Gesicht, Haarfarbe, Stofffarbe (None = Originalfarbe)
GRAUHAAR, DUNKELBRAUN, SCHWARZ, BRAUN, BLOND, ROT, WEISS = (.090, .088, .087), (.026, .0175, .0125), (.010, .0085, .008), (.042, .023, .014), (.150, .100, .056), (.105, .032, .014), (.30, .295, .285)
FIGUREN = {
    # Koerper, Haut, Haar, Kleider, Gesicht, Haarfarbe, Farbe des Stoffs (None = wie gemalt, sonst entsaettigt und getoent), Extra
    "Lucian": (dict(HERREN, age=.655, muscle=.62, weight=.48, height=.57), "young_caucasian_male2", "scheitel", ["toigo_male_suit_tie_and_jacket", "shoes04"], {"head-rectangular": .35, "nose-hump-incr": .25, "chin-jaw-drop-incr": .25, "eye-scale-decr": .2}, DUNKELBRAUN, None),
    "Leib1": (dict(HERREN, muscle=.88, weight=.66, height=.74, rasse=dict(african=1, caucasian=0)), "middleage_african_male", "kraus", ["toigo_male_double-breasted_suit", "shoes04"], {"head-square": .7, "chin-width-incr": .6, "neck-scale-horiz-incr": .4, "forehead-nubian-incr": .3, "cheek-bones-incr": .3, "mouth-scale-horiz-incr": .3, "eye-scale-decr": .15}, SCHWARZ, (.55, .56, .62)),
    "Leib2": (dict(HERREN, muscle=.85, weight=.68, height=.70), "young_caucasian_male", "kurz", ["toigo_male_suit_3", "shoes04"], {"head-square": .6, "chin-width-incr": .5, "chin-prominent-incr": .5, "nose-scale-horiz-incr": .3, "nose-curve-concave": .3, "eye-height2-decr": .4, "eye-scale-decr": .2}, BRAUN, None),
    "LeibF": (dict(DAMEN, muscle=.62, height=.62), "young_asian_female", "dutt", ["toigo_female_double-breasted_suit", "toigo_ankle_boots_female"], {"head-oval": .4, "cheek-bones-incr": .5, "chin-triangle": .3}, SCHWARZ, (.7, .7, .75)),
    "Gang1": (dict(HERREN, age=.5, muscle=.6, weight=.45), "young_caucasian_male2", "zurueck", ["male_worksuit01", "shoes01"], {"head-invertedtriangular": .5, "head-scale-horiz-decr": .35, "nose-hump-incr": .6, "nose-scale-vert-incr": .3, "cheek-volume-decr": .7, "ear-wing-incr": .5, "eye-scale-decr": .2}, SCHWARZ, (.75, .68, .58)),
    "Gang2": (dict(HERREN, muscle=.75, weight=.66), "old_caucasian_male", "kurz", ["toigo_male_double-breasted_suit", "shoes01"], {"head-square": .6, "head-fat-incr": .4, "nose-point-width-incr": .6, "nose-scale-horiz-incr": .5, "neck-double-incr": .4, "chin-height-decr": .3, "eye-trans-in": .3, "eye-scale-decr": .25}, ROT, (1.5, 1.15, .85)),
    "Gang3": (dict(HERREN, age=.55, muscle=.6, rasse=dict(asian=1, caucasian=0)), "young_asian_male", "zurueck", ["toigo_suit_with_dinner_jacket", "shoes04"], {"head-diamond": .6, "cheek-bones-incr": .5, "chin-triangle": .4}, SCHWARZ, None),
    "Mann1": (dict(HERREN, age=.95, muscle=.4, weight=.6, height=.48), "old_caucasian_male", "scheitel", ["male_elegantsuit01", "shoes04"], {"head-rectangular": .5, "nose-hump-incr": .5, "nose-point-down": .4, "cheek-volume-decr": .5, "ear-scale-incr": .5, "ear-lobe-incr": .5, "eye-bag-incr": .5}, WEISS, (1.5, 1.4, 1.25)),
    "Mann2": (dict(HERREN, age=.6, rasse=dict(african=1, caucasian=0)), "young_african_male", "kraus", ["toigo_suit_with_jacket_and_bowtie", "shoes04"], {"head-oval": .6, "head-scale-vert-incr": .25, "chin-height-incr": .3, "nose-width3-decr": .3}, SCHWARZ, None),
    "Mann3": (dict(HERREN, age=.7, weight=.72, height=.5), "middleage_caucasian_male", "zurueck", ["toigo_male_suit_3", "shoes01"], {"head-round": .8, "cheek-volume-incr": .6, "neck-double-incr": .4, "nose-point-up": .4, "nose-scale-vert-decr": .3}, BRAUN, (1.9, 1.5, 1.1)),
    "Mann4": (dict(HERREN, age=.75, height=.46, rasse=dict(asian=1, caucasian=0)), "middleage_asian_male", "scheitel", ["male_casualsuit05", "shoes01"], {"head-rectangular": .4, "eye-bag-incr": .4, "cheek-inner-decr": .4}, SCHWARZ, (.8, .72, .6)),
    "Frau1": (dict(DAMEN), "young_caucasian_female", "wellen", ["female_casualsuit01", "toigo_flats"], {"head-round": .4, "nose-point-up": .3}, BRAUN, None),
    "Frau2": (dict(DAMEN, rasse=dict(african=1, caucasian=0)), "young_african_female", "wellen", ["toigo_female_double-breasted_suit", "toigo_ankle_boots_female"], {"head-oval": .4, "cheek-bones-incr": .5, "chin-triangle": .3}, SCHWARZ, (.42, .62, .58)),
    "Frau3": (dict(DAMEN, age=.72, weight=.55), "middleage_caucasian_female", "dutt", ["toigo_female_suit_2", "toigo_flats"], {"head-rectangular": .3, "chin-width-incr": .2, "nose-hump-incr": .2}, ROT, (.62, .2, .24)),
    "Frau4": (dict(DAMEN, age=.5, height=.58), "young_caucasian_female2", "wellen", ["toigo_female_suit_2", "toigo_ankle_boots_female"], {"head-oval": .3, "cheek-bones-incr": .4, "chin-triangle": .3, "mouth-upperlip-volume-incr": .3}, BLOND, (.36, .42, .52)),
    "Frau5": (dict(DAMEN, age=.9, weight=.58, height=.44), "old_asian_female", "dutt", ["toigo_female_suit_2", "toigo_flats"], {"head-round": .4, "cheek-volume-decr": .4, "eye-bag-incr": .4}, GRAUHAAR, (.95, .78, .58)),
}

bpy.ops.wm.read_factory_settings(use_empty=True)
bpy.ops.preferences.addon_enable(module="bl_ext.user_default.mpfb")
from bl_ext.user_default.mpfb.services.humanservice import HumanService as HS
from bl_ext.user_default.mpfb.services.targetservice import TargetService as TS
from bl_ext.user_default.mpfb.services.locationservice import LocationService as LS
D, T = LS.get_user_data(), LS.get_mpfb_data("targets")


def datei(art, name, end):
    f = sorted(glob.glob(f"{D}/{art}/{name}/*.{end}"))
    assert f, (art, name)
    kopf = open(f[0], encoding="utf-8", errors="replace").read(3000).lower().replace("-", "").replace(" ", "")
    assert "cc0" in kopf or art in ("eyes", "eyebrows", "eyelashes", "teeth", "tongue"), f"Lizenz nicht CC0: {f[0]}"
    return f[0]


def farbbild(m):
    """Farbtextur eines Materials, egal wie tief sie haengt"""
    knoten = [n for n in m.node_tree.nodes if n.type == "TEX_IMAGE" and n.image]
    for w in ("diffuse", "albedo", "color"):
        for n in knoten:
            if w in (n.label + n.name + n.image.name).lower():
                return n.image
    return knoten[0].image if knoten else None


def baue(name):
    koerper, haut, haar, kleider, gesicht, haarfarbe, ton = FIGUREN[name]
    k = dict(koerper)
    k["race"] = dict(dict(asian=0, caucasian=1, african=0), **k.pop("rasse", {}))
    k.setdefault("cupsize", .5)
    k.setdefault("firmness", .5)
    b = HS.create_human(macro_detail_dict=k, scale=.1)
    for n, w in gesicht.items():
        for s in (("l-", "r-") if n.startswith(("eye-", "cheek-", "ear-")) else ("",)):
            f = glob.glob(f"{T}/*/{s + n}.target.gz")
            assert f, n
            TS.load_target(b, f[0], weight=w)
    HS.set_character_skin(datei("skins", haut, "mhmat"), b, skin_type="MAKESKIN")
    vorlage = b.copy(); vorlage.data = b.data.copy(); bpy.context.scene.collection.objects.link(vorlage)
    rig = HS.add_builtin_rig(b, "game_engine"); gesichtsknochen(b, rig, vorlage)
    teile = {"Haut": b}
    for teil, art, was, typ in (("Augen", "eyes", "high-poly", "Eyes"), ("Brauen", "eyebrows", "eyebrow001" if koerper["gender"] else "eyebrow009", "Eyebrows"), ("Wimpern", "eyelashes", "eyelashes01", "Eyelashes")):
        teile[teil] = HS.add_mhclo_asset(datei(art, was, "mhclo"), b, asset_type=typ, subdiv_levels=0, material_type="MAKESKIN")
    for teil, art, was, typ in (("Zaehne", "teeth", "teeth_shape01", "Teeth"), ("Zunge", "tongue", "tongue01", "Tongue")):
        teile[teil] = HS.add_mhclo_asset(datei(art, was, "mhclo"), b, asset_type=typ, subdiv_levels=0, material_type="MAKESKIN")
    if not koerper["gender"]:  # Damen: schmalere Brauen
        w = teile["Brauen"]; q = np.array([v.co for v in w.data.vertices])
        for s in (1, -1):
            u = q[:, 0] * s > 0; bahn = np.polyval(np.polyfit(q[u, 0], q[u, 2], 2), q[u, 0]); q[u, 2] = bahn + (q[u, 2] - bahn) * .62
        for v, k in zip(w.data.vertices, q): v.co = k
        w.data.update()
    w = teile["Wimpern"]; q = np.array([v.co for v in w.data.vertices]); aa = np.array([v.co for v in teile["Augen"].data.vertices])
    for s in (1, -1):  # untere Wimpern sind im echten Leben kurz und fein, die der Vorlage standen wie Striche unter dem Auge
        g = aa[aa[:, 0] * s > 0]; m = (g.min(0) + g.max(0)) / 2; r = np.linalg.norm(q - m, axis=1); u = (q[:, 0] * s > 0) & (q[:, 2] < m[2] - .02 * w.dimensions.z)
        if u.any(): innen = np.percentile(r[u], 8); nah = np.minimum(r[u], innen + (r[u] - innen) * .42); q[u] = m + (q[u] - m) * (nah / r[u])[:, None]
    for v, k in zip(w.data.vertices, q): v.co = k
    w.data.update()
    fest_im_kopf(teile)
    for i, kl in enumerate(kleider):
        teile["Schuhe" if i else "Stoff"] = HS.add_mhclo_asset(datei("clothes", kl, "mhclo"), b, asset_type="Clothes", subdiv_levels=0)
    faerbe(teile["Brauen"], [c * .8 for c in haarfarbe], 1.0)
    if kleider[1] in ("toigo_ankle_boots_female", "toigo_flats"): faerbe(teile["Schuhe"], (.03, .02, .018), 1.0)
    bpy.context.view_layer.update(); teile["Haar"] = HA.baue(b, rig, haar, haarfarbe, .28 if "fahrer" in sys.argv else 1. if name in ("Lucian", "Leib1", "Leib2", "LeibF") else .45)  # Passanten laufen zu Dutzenden herum: weniger, dafuer breitere Straehnen
    import gesicht_malen; hautbild = farbbild(b.data.materials[0]); neu = gesicht_malen.male(b, teile["Augen"], rig, HA.FRISUR[0], name, haarfarbe, bildkopie(hautbild), bool(koerper["gender"]), koerper["age"])
    for m in b.data.materials:
        for n in m.node_tree.nodes if m else ():
            if n.type == "TEX_IMAGE" and n.image == hautbild: n.image = neu; n.label = "diffuse"
    if name == "Lucian":  # bunte Krawatte wird dunkles Weinrot, der Anzug bleibt
        i = farbbild(teile["Stoff"].data.materials[0]); p = np.empty(len(i.pixels), np.float32); i.pixels.foreach_get(p); p = p.reshape(-1, 4); c = p[:, :3]
        xy = np.indices((i.size[1], i.size[0])).reshape(2, -1) // 24; feld = xy[0] * 4096 + xy[1]; satt = (c.max(1) - c.min(1) > .18).astype(np.float32); _, nr = np.unique(feld, return_inverse=True); krawatte = (np.bincount(nr, satt) / np.bincount(nr) > .30)[nr]
        h = c @ np.array((.3, .59, .11), np.float32); c[krawatte] = np.clip(np.array((.42, .055, .09), np.float32) * (.55 + .7 * h[krawatte])[:, None], 0, 1); i.pixels.foreach_set(p.ravel()); i.update()
    if name == "Frau1": schlicht(teile["Stoff"], rig, (.105, .02, .03))
    if ton: faerbe(teile["Stoff"], ton, .85, mal=True)
    achseln([teile["Stoff"]], rig)
    schoesse(teile["Stoff"], rig)
    if (q := aermel(teile["Stoff"], rig, b)): teile["Manschetten"] = q
    if koerper["gender"] and kleider[0] not in ("male_worksuit01", "male_casualsuit05"): schultern(teile["Stoff"], rig)  # duenne Arbeitskleidung liegt schon an, da kaeme Haut durch
    return b, rig, teile


GESICHT = {  # Knochen: (Eltern, Muskelgruppen aus dem ausfuehrlichen MakeHuman-Skelett, Drehpunkt = Kopf dieses Knochens oder None = Mitte der Gruppe)
    "jaw": ("head", ["jaw", "special04", "tongue"], "jaw"), "lip_up": ("head", ["oris05", "oris03"], None), "lip_low": ("jaw", ["oris01", "oris07"], None),
    "mouth_l": ("head", ["risorius03.L"], None), "mouth_r": ("head", ["risorius03.R"], None), "brow_l": ("head", ["oculi01.L"], None), "brow_r": ("head", ["oculi01.R"], None),
    "lid_l": ("head", ["orbicularis03.L"], "eye.L"), "lid_r": ("head", ["orbicularis03.R"], "eye.R"), "lidlow_l": ("head", ["orbicularis04.L"], "eye.L"), "lidlow_r": ("head", ["orbicularis04.R"], "eye.R"),
    "eye_l": ("head", ["eye.L"], "eye.L"), "eye_r": ("head", ["eye.R"], "eye.R")}


def gesichtsknochen(b, rig, vorlage):
    """Kiefer, Lippen, Lider, Brauen und Augen als Knochen. Die Gewichte kommen aus dem ausfuehrlichen MakeHuman-Skelett."""
    fein = HS.add_builtin_rig(vorlage, "default"); bpy.context.view_layer.update(); namen = {g.index: g.name for g in vorlage.vertex_groups}; anteil = {}; punkt = {}
    for k, (_, gruppen, dreh) in GESICHT.items():
        nr = {i for i, n in namen.items() if any(n == g or n.startswith(g) and g in ("tongue", "oris05", "oris03", "oris01", "oris07") for g in gruppen)}; w = {}
        for v in vorlage.data.vertices:
            s = sum(g.weight for g in v.groups if g.group in nr)
            if s > .001: w[v.index] = s
        anteil[k] = w
        if dreh: punkt[k] = fein.matrix_world @ fein.data.bones[dreh].head_local
    keys = b.data.shape_keys; orte = [v.co.copy() for v in b.data.vertices]
    if keys:
        basis = keys.key_blocks[0]
        for kb in keys.key_blocks[1:]:
            if kb.value:
                for i, d in enumerate(kb.data): orte[i] += (d.co - basis.data[i].co) * kb.value
    for k, w in anteil.items():
        if k not in punkt: s = sum(w.values()); punkt[k] = b.matrix_world @ (sum((orte[i] * g for i, g in w.items()), Vector((0, 0, 0))) / s)
    bpy.context.view_layer.objects.active = rig; bpy.ops.object.mode_set(mode="EDIT"); inv = rig.matrix_world.inverted()
    for k, (eltern, _, _) in GESICHT.items():
        e = rig.data.edit_bones.new(k); e.head = inv @ punkt[k]; e.tail = e.head + (inv.to_3x3() @ Vector((0, -.02, 0))); e.parent = rig.data.edit_bones[eltern]; e.use_deform = True
    bpy.ops.object.mode_set(mode="OBJECT"); summe = {}
    for w in anteil.values():
        for i, g in w.items(): summe[i] = summe.get(i, 0) + g
    for v in b.data.vertices:
        f = min(1, summe.get(v.index, 0))
        if f <= 0: continue
        for g in v.groups:
            if b.vertex_groups[g.group].name in rig.data.bones: g.weight *= 1 - f
    for k, w in anteil.items():
        vg = b.vertex_groups.new(name=k)
        for i, g in w.items(): vg.add([i], g / max(1, summe[i]), "REPLACE")
    bpy.data.objects.remove(vorlage); bpy.data.objects.remove(fein)


def fest_im_kopf(teile):
    """Augaepfel, Zaehne und Zunge haengen starr an ihrem Knochen"""
    def setze(o, wohin):
        for g in list(o.vertex_groups): o.vertex_groups.remove(g)
        for k in set(wohin.values()): o.vertex_groups.new(name=k).add([i for i, x in wohin.items() if x == k], 1, "REPLACE")
    setze(teile["Augen"], {v.index: "eye_l" if v.co.x > 0 else "eye_r" for v in teile["Augen"].data.vertices})
    setze(teile["Zunge"], {v.index: "jaw" for v in teile["Zunge"].data.vertices})
    o = teile["Zaehne"]; bm = bmesh.new(); bm.from_mesh(o.data); offen = set(bm.verts); wohin = {}; inseln = []
    while offen:
        q = [offen.pop()]; insel = [q[0]]
        while q:
            for e in q.pop().link_edges:
                for v in e.verts:
                    if v in offen: offen.discard(v); q.append(v); insel.append(v)
        inseln.append(insel)
    # Beide Zahnreihen steigen nach hinten an: Die Linie dazwischen trennt oben und unten, auch beim Zahnfleisch
    zahn = [i for i in inseln if len(i) < 400]; m = np.array([[1, sum(v.co.y for v in i) / len(i), sum(v.co.z for v in i) / len(i)] for i in zahn]); k = np.linalg.lstsq(m[:, :2], m[:, 2], rcond=None)[0]
    for insel in inseln:
        ganz = sum(v.co.z - k[0] - k[1] * v.co.y for v in insel) / len(insel)
        for v in insel: wohin[v.index] = "head" if (ganz if len(insel) < 400 else v.co.z - k[0] - k[1] * v.co.y) > 0 else "jaw"
    print("ZAEHNE", len(zahn), "Zaehne", sum(1 for i in zahn if wohin[i[0].index] == "jaw"), "unten", list(wohin.values()).count("jaw")); bm.free(); setze(o, wohin)
    # Die Vorlage setzt beide Reihen hinter die Oberlippe, beim Sprechen waeren nur untere Zaehne zu sehen. Beim Menschen schauen vor allem die oberen hervor.
    M = o.matrix_world; tief = max(abs((M @ v.co).x) for v in o.data.vertices) / .0325; inv = M.inverted().to_3x3()
    oben, unten = inv @ Vector((0, -.0006, -.0058 * tief)), inv @ Vector((0, .0006, -.0062 * tief))
    for ding in (o, teile["Zunge"]):
        for v in ding.data.vertices: v.co += oben if ding is o and wohin[v.index] == "head" else unten


def achseln(stoffe, rig, nur=None):
    """Weicher Uebergang vom Aermel zur Jacke. In der Vorlage springen die Gewichte unter der Achsel von Punkt zu Punkt, bei gehobenem Arm reisst der Stoff dort in Zacken auf."""
    B = rig.matrix_world
    for o in stoffe:
        M = o.matrix_world; me = o.data; nr = {i for i, m in enumerate(me.materials) if nur and m.name.split(".")[0] == nur}; frei = {v for p in me.polygons if p.material_index in nr for v in p.vertices} if nur else set(range(len(me.vertices)))
        # Doppelte Punkte an Naehten zusammen behandeln, sonst klafft dort ein Spalt
        ort = {i: M @ me.vertices[i].co for i in frei}; platz = {}; haupt = {i: platz.setdefault(tuple(round(x, 4) for x in p), i) for i, p in ort.items()}; nah = {i: set() for i in set(haupt.values())}
        for e in me.edges:
            a, b = e.vertices
            if a in frei and b in frei and haupt[a] != haupt[b]: nah[haupt[a]].add(haupt[b]); nah[haupt[b]].add(haupt[a])
        for s in "lr":
            a, c = (B @ rig.pose.bones[k + s].head for k in ("upperarm_", "lowerarm_")); mitte = a + (c - a) * .22 + Vector((0, 0, -.075)); stark = {}
            for i in nah:
                t = 1 - max(0, (ort[i] - mitte).length - .075) / .085
                if t > 0: stark[i] = min(1, t) ** 2 * (3 - 2 * min(1, t)) * .85
            g = {i: {x.group: x.weight for x in me.vertices[i].groups} for i in set(stark) | {n for i in stark for n in nah[i]}}
            for _ in range(40):
                neu = {}
                for i, f in stark.items():
                    if not nah[i]: continue
                    m = {}
                    for n in nah[i]:
                        for k, x in g[n].items(): m[k] = m.get(k, 0) + x / len(nah[i])
                    neu[i] = {k: y for k in set(m) | set(g[i]) if (y := g[i].get(k, 0) * (1 - f) + m.get(k, 0) * f) > .002}
                g.update(neu)
            for i, h in haupt.items():
                if h not in stark: continue
                viele = sorted(g[h].items(), key=lambda x: -x[1])[:8]; summe = sum(x for _, x in viele)
                for x in [x.group for x in me.vertices[i].groups]: o.vertex_groups[x].remove([i])
                for k, x in viele: o.vertex_groups[k].add([i], x / summe, "REPLACE")


def schlicht(o, rig, farbe):
    """Oberteil ohne Aufdruck: alles ueber dem Hosenbund einfarbig, im Bild eingefaerbt."""
    from PIL import Image, ImageDraw
    i = farbbild(o.data.materials[0]); b, h = i.size; maske = Image.new("L", (b, h)); stift = ImageDraw.Draw(maske); uv = o.data.uv_layers.active.data
    # Hose und Oberteil sind getrennte Stuecke: das Stueck, dessen Mitte ueber der Huefte liegt, ist das Oberteil
    vater = list(range(len(o.data.vertices)))
    def wurzel(v):
        while vater[v] != v: vater[v] = vater[vater[v]]; v = vater[v]
        return v
    for e in o.data.edges: vater[wurzel(e.vertices[0])] = wurzel(e.vertices[1])
    hoehe = {}; bund = (rig.matrix_world @ rig.pose.bones["pelvis"].head).z + .05
    for v in o.data.vertices: hoehe.setdefault(wurzel(v.index), []).append((o.matrix_world @ v.co).z)
    oben = {k for k, z in hoehe.items() if sum(z) / len(z) > bund}
    for p in o.data.polygons:
        if wurzel(p.vertices[0]) in oben: ecken = [(uv[l].uv.x * b, uv[l].uv.y * h) for l in p.loop_indices]; stift.polygon(ecken, fill=255, outline=255); stift.line(ecken + ecken[:1], fill=255, width=5)
    w = np.empty(b * h * 4, np.float32); i.pixels.foreach_get(w); w = w.reshape(h, b, 4); m = np.asarray(maske) > 0; w[m, :3] = np.array(farbe, np.float32) ** (1 / 2.2); i.pixels.foreach_set(w.ravel()); i.update()


def schoesse(o, rig, breit=.10, oben=.05, voll=.92):
    """Unterer Teil des Sakkos: Von der Huefte bis zum Saum folgt er rundherum gleich stark den Beinen, links und rechts gehen ueber die Mitte weich ineinander ueber.
    In der Vorlage springen die Gewichte vorn in der Mitte, beim Gehen riss der Saum dort auf."""
    M = o.matrix_world; me = o.data; g = o.vertex_groups; mitte = rig.matrix_world @ rig.pose.bones["pelvis"].head; bein = {q.index for q in g if q.name.startswith("thigh") or q.name.startswith("calf")}
    welt = [M @ v.co for v in me.vertices]; nachbar = [[] for _ in welt]; naht = {}; gesehen = [False] * len(welt)
    for e in me.edges: a, b = e.vertices; nachbar[a].append(b); nachbar[b].append(a)
    for i, p in enumerate(welt): naht.setdefault(tuple(round(c, 4) for c in p), []).append(i)
    for start in range(len(welt)):
        if gesehen[start]: continue
        teil, offen = [], [start]; gesehen[start] = True
        while offen:
            v = offen.pop(); teil.append(v)
            for u in nachbar[v] + naht[tuple(round(c, 4) for c in welt[v])]:
                if not gesehen[u]: gesehen[u] = True; offen.append(u)
        tief, hoch = min(welt[v].z for v in teil) - mitte.z, max(welt[v].z for v in teil) - mitte.z
        if hoch < .30 or not -.45 < tief < -.02: continue  # nur Teile von der Brust bis unter die Huefte, keine Hose und kein Kleid
        print("SCHOSS", o.name, len(teil), round(tief, 3), round(hoch, 3))
        for v in teil:
            w = {q.group: q.weight for q in me.vertices[v].groups if q.weight > 0}; q = min(1, max(0, (mitte.z + oben - welt[v].z) / (oben - tief))); stark = voll * q * q * (3 - 2 * q)
            if stark < 1e-4 and not bein & set(w): continue
            rest = {i: x for i, x in w.items() if i not in bein} or {g["pelvis"].index: 1.}; summe = sum(rest.values()); t = min(1, max(0, .5 + (welt[v].x - mitte.x) / (2 * breit))); t = t * t * (3 - 2 * t)
            for i in bein & set(w): g[i].remove([v])
            for i, x in rest.items(): g[i].add([v], x / summe * (1 - stark), "REPLACE")
            if stark > 1e-4: g["thigh_l"].add([v], stark * t, "REPLACE"); g["thigh_r"].add([v], stark * (1 - t), "REPLACE")


def aermel(o, rig, haut):
    """Macht die Aermel schmaler und setzt weisse Hemdmanschetten darunter. Ihre Farbe holt sie sich vom Hemd im Bild des Stoffs."""
    if o.data.shape_keys:
        with bpy.context.temp_override(object=o, active_object=o): bpy.ops.object.shape_key_remove(all=True, apply_mix=True)
    M = o.matrix_world; inv = M.inverted(); B = rig.matrix_world; namen = {g.index: g.name for g in o.vertex_groups}; ort = [M @ v.co for v in o.data.vertices]
    i = farbbild(o.data.materials[0]); p = np.empty(len(i.pixels), np.float32); i.pixels.foreach_get(p); p = p.reshape(i.size[1], i.size[0], -1)[..., :3]; weiss = (p.min(2) > .62) & (p.max(2) - p.min(2) < .12); uvs = o.data.uv_layers.active.data; hemd = None
    for f in o.data.polygons:  # nur Bildstellen nehmen, die wirklich zum Hemd gehoeren
        u = sum((Vector(uvs[l].uv) for l in f.loop_indices), Vector((0, 0))) / f.loop_total; x, y = int(u.x * i.size[0]) % i.size[0], int(u.y * i.size[1]) % i.size[1]
        if weiss[max(0, y - 6):y + 7, max(0, x - 6):x + 7].all(): hemd = u; break
    arm = [haut.matrix_world @ v.co for v in haut.evaluated_get(bpy.context.evaluated_depsgraph_get()).data.vertices]; neu = []
    for s in "lr":
        a, b, c = (B @ rig.pose.bones[k + s].head for k in ("upperarm_", "lowerarm_", "hand_")); enden = []
        for v in o.data.vertices:
            g = {namen[x.group]: x.weight for x in v.groups}; w1, w2 = sum(x for k, x in g.items() if k.startswith("upperarm_") and k.endswith(s)), sum(x for k, x in g.items() if k.startswith("lowerarm_") and k.endswith(s))
            if w1 + w2 < .5: continue
            q = ort[v.index]; e, f = (a, b) if (q - b).dot((b - a).normalized() + (c - b).normalized()) < 0 else (b, c); d = (f - e).normalized(); t = (q - e).dot(d); quer = q - e - d * t; r = quer.length; t /= (f - e).length
            stark = .17 * min(1, max(0, (t - .36) / .3)) if e is a else .17 - .07 * min(1, max(0, t))
            q = q - quer * (stark * min(1, w1 + w2)); ort[v.index] = q; v.co = inv @ q
            for x in [x for x in v.groups if namen[x.group] == "hand_" + s]:  # der Aermel folgt dem Unterarm, sonst klappt er am Handgelenk auf
                anteil = x.weight; o.vertex_groups[x.group].remove([v.index]); o.vertex_groups["lowerarm_" + s].add([v.index], anteil, "ADD")
            if e is b and r < .08: enden.append((t * (c - b).length, q))  # weiter weg ist es nicht mehr der Aermel, sondern der Jackensaum
        if hemd is None or not enden: continue
        d = (c - b).normalized(); ende = max(x for x, _ in enden)
        if ende < (c - b).length * .8: continue
        # Je Richtung: wo der Aermel aufhoert, wie weit er dort ist und wie dick der Arm darunter
        ring = [(x, q - b - d * x) for x, q in enden if x > ende - .035]; haut = [(x, q - b - d * x) for q in arm if ende - .02 < (x := (q - b).dot(d)) < ende - .002 and (q - b - d * x).length < .06]; mitte = sum((q for _, q in haut), Vector()) / len(haut); u = d.orthogonal().normalized(); w = d.cross(u); saum = []
        for k in range(28):
            z = u * math.cos(k * math.tau / 28) + w * math.sin(k * math.tau / 28); nah = lambda l, eng: [(x, (q - mitte).length) for x, q in l if (q - mitte).normalized().dot(z) > eng]
            r = nah(ring, .93) or nah(ring, .75) or nah(ring, .3) or [(x, (q - mitte).length) for x, q in ring]; x1 = max(x for x, _ in r); saum.append((z, x1, min(y for x, y in r if x > x1 - .006), max([y for _, y in nah(haut, .93)] or [.022])))
        rund = lambda n, k: sum(saum[(k + j) % 28][n] for j in (-3, -2, -1, 0, 1, 2, 3)) / 7
        reihen = ((-.016, -.0095), (-.002, -.0022), (.0090, -.0012), (.0103, -.0024), (.0090, -.004), (-.015, -.005)); e = [b + d * (rund(1, k) + h) + mitte + saum[k][0] * (min(saum[k][2], rund(2, k), rund(3, k) + .0045) + r) for h, r in reihen for k in range(28)]; neu.append((s, e))
    if neu:
        m = bpy.data.meshes.new("Manschetten"); e = [inv @ q for _, l in neu for q in l]; f = [(z + r * 28 + k, z + r * 28 + (k + 1) % 28, z + (r + 1) * 28 + (k + 1) % 28, z + (r + 1) * 28 + k) for n in range(len(neu)) for z in (n * 168,) for r in range(5) for k in range(28)]
        m.from_pydata(e, [], f); m.materials.append(o.data.materials[0]); l = m.uv_layers.new(name=o.data.uv_layers.active.name)
        for x in l.data: x.uv = hemd
        bm = bmesh.new(); bm.from_mesh(m); bmesh.ops.recalc_face_normals(bm, faces=bm.faces); bm.to_mesh(m); bm.free()
        q = bpy.data.objects.new("Manschetten", m); bpy.context.scene.collection.objects.link(q); q.matrix_world = M.copy(); q.parent = o.parent; q.matrix_parent_inverse = o.matrix_parent_inverse.copy(); q.matrix_basis = o.matrix_basis.copy()
        for n, (s, _) in enumerate(neu): q.vertex_groups.new(name="lowerarm_" + s).add(list(range(n * 168, n * 168 + 168)), 1, "REPLACE")
        q.modifiers.new("Armature", "ARMATURE").object = rig; print("MANSCHETTEN", len(neu), [round(x, 2) for x in hemd]); return q
    print("MANSCHETTEN keine")


def schultern(o, rig, knapp=.42):
    """Nimmt dem Sakko die aufgeblasenen Schultern und Oberarme. Geformt wird bei haengendem Arm, so steht die Figur im Spiel fast immer, danach zurueckgerechnet in die Grundhaltung."""
    M = o.matrix_world; inv = M.inverted(); B = rig.matrix_world; namen = {g.index: g.name for g in o.vertex_groups}; weich = lambda x: (x := max(0, min(1, x))) * x * (3 - 2 * x)
    for s, aus in (("l", 1), ("r", -1)):
        a, c = (B @ rig.pose.bones[k + s].head for k in ("upperarm_", "lowerarm_")); hals = B @ rig.pose.bones["neck_01"].head
        if (a.x - hals.x) * aus < 0: aus = -aus
        unten = Vector((aus * .16, 0, -1)).normalized(); R = (c - a).rotation_difference(unten).to_matrix(); innen = Vector((-aus, 0, .10)).normalized(); schraeg = Vector((aus * .8, 0, .6))
        for v in o.data.vertices:
            w = min(1, sum(x.weight for x in v.groups if namen[x.group].endswith("_" + s) and namen[x.group].split("_")[0] in ("upperarm", "lowerarm", "hand", "thumb", "index", "middle", "ring", "pinky")))
            p = M @ v.co - a
            if w < .01 and p.length > .22: continue
            L = Matrix.Identity(3) * (1 - w) + R * w; q = L @ p
            t = q.dot(unten); u = q.dot(innen); n = unten * max(0, t) if q.dot(unten) > 0 and max(0, t) * 1.0 >= max(0, u) * .5 else innen * max(0, min(.12, u)); r = q - n; l = r.length
            if l < 1e-5: continue
            stark = max(weich((w - .35) / .5), weich(r.dot(schraeg) / l / .6) * weich((.11 - u) / .09)) * weich((.34 - t) / .14)
            r0 = .050
            if l > r0 and stark > 0: q -= r / l * ((l - r0) * (1 - knapp) * stark); v.co = inv @ (a + L.inverted() @ q)


def unterm_hut(o, rig, m):
    """Schneidet Haar und Haut glatt in Hoehe der Krempe durch und nennt die Flaechen darueber. Die verschwinden, sobald ein Hut sitzt."""
    k = rig.matrix_world @ rig.pose.bones["head"].head; w = o.matrix_world.inverted(); ort = w @ (k + Vector((0, -m[0], m[1] + .004))); n = (w.to_3x3() @ Vector((0, .13, 1))).normalized()
    bm = bmesh.new(); bm.from_mesh(o.data); bmesh.ops.bisect_plane(bm, geom=bm.verts[:] + bm.edges[:] + bm.faces[:], dist=1e-6, plane_co=ort, plane_no=n); bm.to_mesh(o.data); bm.free()
    return {p.index for p in o.data.polygons if (p.center - ort).dot(n) > 0}


def bildkopie(i):
    """Kopie mit den umgefaerbten Bildpunkten. i.copy() laedt sonst wieder die Originaldatei."""
    k = bpy.data.images.new(i.name + "_k", i.size[0], i.size[1], alpha=True); p = np.empty(len(k.pixels), np.float32)
    if i.channels == 4: i.pixels.foreach_get(p)
    else: q = np.empty(len(i.pixels), np.float32); i.pixels.foreach_get(q); q = q.reshape(-1, i.channels); p = np.ones((len(q), 4), np.float32); p[:, :3] = q[:, :3]; p = p.ravel()
    k.pixels.foreach_set(p); k.update(); return k


def ausgeben(rig, teile, ordner, name):
    """Ein Netz mit benannten Fachern, dazu die Farbtexturen mit hoechstens 1024 Punkten"""
    fach = {"Brauen": "Haarkarte", "Wimpern": "Haarkarte2", "Haar": "Haar", "Straehnen": "Straehnen", "Manschetten": "Stoff"}; neu = {}; mass = hutmass(teile["Haut"], rig)
    for t, o in teile.items():
        bpy.context.view_layer.objects.active = o
        zahl = sum(len(p.vertices) - 2 for p in o.data.polygons)
        if zahl > 21000 and t not in ("Haut", "Haar"):
            d = o.modifiers.new("Sparen", "DECIMATE"); d.ratio = 21000 / zahl if t == "Stoff" else 5000 / zahl
        for m in [m for m in o.modifiers if m.type != "ARMATURE"]:
            with bpy.context.temp_override(object=o, active_object=o):
                if o.data.shape_keys: bpy.ops.object.shape_key_remove(all=True, apply_mix=True)
                bpy.ops.object.modifier_apply(modifier=m.name)
        if o.data.shape_keys:
            with bpy.context.temp_override(object=o, active_object=o): bpy.ops.object.shape_key_remove(all=True, apply_mix=True)
        f = fach.get(t, t); i = next((farbbild(m) for m in o.data.materials if m and farbbild(m)), None)
        if f not in neu:
            neu[f] = bpy.data.materials.new(f)
            if i:
                k = bildkopie(i); g = min(2048, k.size[0]) if f == "Haut" else min(1024, k.size[0]) if f in ("Stoff", "Haar") else min(512, k.size[0]); k.scale(g, max(1, g * i.size[1] // i.size[0])); art = "PNG" if f.startswith(("Haar", "Augen")) else "JPEG"
                k.file_format = art; bpy.context.scene.render.image_settings.file_format = art; k.save(filepath=f"{ordner}/T_{name}_{f}.{'png' if art == 'PNG' else 'jpg'}", quality=88)
                if f == "Augen": import augen_malen; augen_malen.main(f"{ordner}/T_{name}_Augen.png", name)  # die Vorlage hat dunkelrote Augen
                if name == "Lucian" and f == "Haut": import bart_malen; bart_malen.main(f"{ordner}/T_Lucian_Haut.jpg", f"{ordner}/T_Lucian_HautGlatt.jpg", True); bart_malen.main(f"{ordner}/T_Lucian_Haut.jpg", f"{ordner}/T_Lucian_Haut.jpg")  # Bart und Falten gehoeren immer dazu
        n = len(o.data.materials); o.data.materials.clear(); o.data.materials.append(neu[f]); o.data.polygons.foreach_set("material_index", [0] * len(o.data.polygons))
        for l in o.data.uv_layers: l.name = "UVMap" if l == o.data.uv_layers.active else l.name
        while len(o.data.uv_layers) > 1: o.data.uv_layers.remove(next(l for l in o.data.uv_layers if l.name != "UVMap"))
        o.data.shade_smooth()
    for t, f in (("Haar", "Straehnen"), ("Haut", "Scheitel")):  # Flaechen unter dem Hut: eigene Faecher, die das Spiel ausblendet
        h = teile[t].data; weg = unterm_hut(teile[t], rig, mass); h.materials.append(neu[f] if f in neu else bpy.data.materials.new(f))
        for i in weg: h.polygons[i].material_index = len(h.materials) - 1
    alle = list(teile.values())
    with bpy.context.temp_override(active_object=alle[0], object=alle[0], selected_objects=alle, selected_editable_objects=alle): bpy.ops.object.join()
    o = alle[0]; o.name = o.data.name = "SK_" + name; rig.name = rig.data.name = "Armature"; knochen = {b.name for b in rig.data.bones}
    for g in [g for g in o.vertex_groups if g.name not in knochen]: o.vertex_groups.remove(g)
    import handteller_bauen; handteller_bauen.handteller(rig, o)  # Knochen in der Handflaeche
    # In Zentimetern ausgeben, damit der Wurzelknochen in Unreal keinen Massstab 100 bekommt
    M = Matrix.Scale(100, 4) @ rig.matrix_world; o.parent = None; o.data.transform(Matrix.Scale(100, 4) @ o.matrix_world); o.matrix_world = Matrix(); rig.data.transform(M); rig.matrix_world = Matrix(); o.parent = rig
    s = bpy.context.scene; s.unit_settings.system = "METRIC"; s.unit_settings.scale_length = .01
    bpy.ops.object.select_all(action="DESELECT"); o.select_set(True); rig.select_set(True); bpy.context.view_layer.objects.active = rig
    bpy.ops.export_scene.fbx(filepath=f"{ordner}/SK_{name}.fbx", use_selection=True, object_types={"MESH", "ARMATURE"}, mesh_smooth_type="FACE", add_leaf_bones=False, bake_anim=False, use_armature_deform_only=False, axis_forward="-Y", axis_up="Z")
    print("AUS", name, len(o.data.vertices), sum(len(p.vertices) - 2 for p in o.data.polygons), [m.name for m in o.data.materials], [round(x) for x in o.dimensions])
    with open(f"{ordner}/{name}.knochen", "w") as d:  # fuer Tests/figur.cpp, Unreal-Raum
        d.write("hut %.2f %.2f %.3f %.3f\n" % (mass[0] * 100, mass[1] * 100, mass[2], mass[3]))
        for b in rig.data.bones:
            q = b.matrix_local.to_quaternion(); p = b.head_local; d.write(f"{b.name} {b.parent.name if b.parent else '-'} {p.x:.4f} {-p.y:.4f} {p.z:.4f} {-q.x:.6f} {q.y:.6f} {-q.z:.6f} {q.w:.6f}\n")


def sitze(rig):
    """Haltung am Steuer: Beine nach vorn, Haende am Lenkrad. Blender-Raum, die Figur blickt nach -Y."""
    P = rig.pose.bones; akt = bpy.context.view_layer.update

    def dreh(n, q):
        akt(); m = P[n].matrix.copy(); o = m.translation.copy(); P[n].matrix = Matrix.Translation(o) @ q.to_matrix().to_4x4() @ Matrix.Translation(-o) @ m; akt()

    def richte(n, kind, ziel): dreh(n, (P[kind].head - P[n].head).rotation_difference(ziel - P[n].head))
    dreh("pelvis", Quaternion((1, 0, 0), -.14)); dreh("neck_01", Quaternion((1, 0, 0), .10)); h = (P["thigh_l"].head + P["thigh_r"].head) / 2  # Lehne 8 Grad
    for s, v in (("l", 1), ("r", -1)):
        a, b, c = (P[x + s].head.copy() for x in ("thigh_", "calf_", "foot_")); A, B = (b - a).length, (c - b).length; fuss = P["foot_" + s].matrix.to_quaternion()
        ziel = h + Vector(((.125 if v > 0 else -.085) , -.69, -.15)); d = ziel - a; L = min(d.length, (A + B) * .985); d.normalize(); pol = Vector((.10 * v, 0, 1)); pol = (pol - d * pol.dot(d)).normalized(); k = (A * A + L * L - B * B) / (2 * A * L)  # im Wagen sitzt man tief, die Knie stehen hoch
        richte("thigh_" + s, "calf_" + s, a + d * A * k + pol * A * math.sqrt(max(0, 1 - k * k))); richte("calf_" + s, "foot_" + s, ziel); dreh("foot_" + s, Quaternion((1, 0, 0), -.45) @ fuss @ P["foot_" + s].matrix.to_quaternion().inverted())
        a, b, c = (P[x + s].head.copy() for x in ("upperarm_", "lowerarm_", "hand_")); A, B = (b - a).length, (c - b).length
        ziel = h + Vector((.185 * v, -.33, .40)); d = ziel - a; L = min(d.length, (A + B) * .985); d.normalize(); pol = Vector((.55 * v, .1, -1)); pol = (pol - d * pol.dot(d)).normalized()
        k = (A * A + L * L - B * B) / (2 * A * L); richte("upperarm_" + s, "lowerarm_" + s, a + d * A * k + pol * A * math.sqrt(max(0, 1 - k * k))); richte("lowerarm_" + s, "hand_" + s, ziel)
        richte("hand_" + s, "middle_01_" + s, P["hand_" + s].head + Vector((-.35 * v, -1, .25)))
        quer = (P["index_01_" + s].head - P["pinky_01_" + s].head).normalized(); achse = (P["middle_01_" + s].head - P["hand_" + s].head).normalized(); soll = Vector((-.3 * v, -.1, 1)); soll = (soll - achse * soll.dot(achse)).normalized()
        dreh("hand_" + s, Quaternion(achse, math.atan2(quer.cross(soll).dot(achse), quer.dot(soll))))
        handflaeche = achse.cross(soll) * v
        for f in ("index", "middle", "ring", "pinky"):
            for i, w in (("01", .75), ("02", 1.1), ("03", .7)):
                kn = f"{f}_{i}_{s}"; akt(); l = (P[kn].tail - P[kn].head).normalized(); dreh(kn, Quaternion(l.cross(handflaeche).normalized(), w))
    akt()


def als_fahrer(rig, teile, ordner, name):
    """Sitzende Figur als festes Modell fuer die Wagen, Ursprung zwischen den Hueftgelenken wie SitzX und SitzZ in WagenData.inl, Blick nach +X, Meter wie bei den Wagen"""
    sitze(rig); h = rig.matrix_world @ ((rig.pose.bones["thigh_l"].head + rig.pose.bones["thigh_r"].head) / 2); dg = bpy.context.evaluated_depsgraph_get(); b = bmesh.new(); neu = bpy.data.meshes.new("roh"); fach = {"Brauen": "Haarkarte", "Wimpern": "Haarkarte2", "Straehnen": "Haar", "Manschetten": "Stoff"}; namen = []
    for t, o in teile.items():
        if t in ("Wimpern", "Haar"): continue
        me = bpy.data.meshes.new_from_object(o.evaluated_get(dg), depsgraph=dg); me.transform(o.matrix_world); f = fach.get(t, t)
        while len(me.uv_layers) > 1: me.uv_layers.remove(next(l for l in me.uv_layers if l != me.uv_layers.active))
        me.uv_layers[0].name = "UVMap"; namen.append(f); neu.materials.append(bpy.data.materials.get("F_" + f) or bpy.data.materials.new("F_" + f))
        for p in me.polygons: p.material_index = len(namen) - 1; p.use_smooth = True
        b.from_mesh(me)
    # Erst den Koerper vereinfachen, dann das Haar dazu: Straehnen vertragen kein Vereinfachen
    b.to_mesh(neu); b.free(); k = bpy.data.objects.new("koerper", neu); bpy.context.scene.collection.objects.link(k); d = k.modifiers.new("d", "DECIMATE"); d.ratio = min(1, 11000 / max(1, sum(len(p.vertices) - 2 for p in neu.polygons)))
    klein = bpy.data.meshes.new_from_object(k.evaluated_get(bpy.context.evaluated_depsgraph_get())); bpy.data.objects.remove(k); haar = bpy.data.meshes.new_from_object(teile["Haar"].evaluated_get(dg), depsgraph=dg); haar.transform(teile["Haar"].matrix_world)
    neu = bpy.data.meshes.new("SM_Fahrer_" + name)
    for f in namen + ["Haar"]: neu.materials.append(bpy.data.materials["F_" + f] if "F_" + f in bpy.data.materials else bpy.data.materials.new("F_" + f))
    for p in haar.polygons: p.material_index = len(namen); p.use_smooth = True
    b = bmesh.new(); b.from_mesh(klein); b.from_mesh(haar)
    b.to_mesh(neu); b.free(); neu.transform(Matrix.Rotation(math.pi / 2, 4, "Z") @ Matrix.Translation(-h)); o = bpy.data.objects.new(neu.name, neu); bpy.context.scene.collection.objects.link(o)
    neu.transform(Matrix.Scale(100, 4)); s = bpy.context.scene; s.unit_settings.system = "METRIC"; s.unit_settings.scale_length = .01
    bpy.ops.object.select_all(action="DESELECT"); o.select_set(True); bpy.context.view_layer.objects.active = o
    bpy.ops.export_scene.fbx(filepath=f"{ordner}/{o.name}.fbx", use_selection=True, object_types={"MESH"}, mesh_smooth_type="FACE", add_leaf_bones=False, bake_anim=False, axis_forward="-Y", axis_up="Z")
    print("FAHRER", name, [round(x) for x in o.dimensions])


def faerbe(o, farbe, stark, mal=False):
    """Farbtextur umfaerben: Helligkeit behalten, Farbton ersetzen. mal = nur entsaettigen und mit der Farbe malnehmen."""
    if not stark: return
    for m in o.data.materials:
        i = m and farbbild(m)
        if not i or i.get("gefaerbt"): continue
        p = np.empty(len(i.pixels), np.float32); i.pixels.foreach_get(p); p = p.reshape(-1, 4)
        deckt = p[:, 3] > .3; h = p[:, :3] @ np.array((.3, .59, .11), np.float32)
        if mal: neu = np.clip((p[:, :3] * (1 - stark) + h[:, None] * stark) * np.array(farbe, np.float32), 0, 1); hell = np.clip((h - .55) / .15, 0, 1)[:, None]; neu = neu * (1 - hell) + p[:, :3] * hell   # Hemd bleibt weiss
        else:
            mitte = max(.03, float(np.mean(h[deckt]))); k = np.array([c ** (1 / 2.2) for c in farbe], np.float32)
            neu = np.clip(k * (.35 + .65 * h / mitte)[:, None], 0, 1)
        p[:, :3] = neu; i.pixels.foreach_set(p.ravel()); i.update(); i["gefaerbt"] = 1


def hutmass(b, rig):
    """Wo der Hut sitzt, vom Kopfknochen aus: nach vorn, nach oben, dazu Laenge und Breite (1 = Modellgroesse)"""
    k = rig.matrix_world @ rig.pose.bones["head"].head; e = [b.matrix_world @ v.co - k for v in b.evaluated_get(bpy.context.evaluated_depsgraph_get()).data.vertices]; oben = max(v.z for v in e if abs(v.x) < .1)
    ring = [v for v in e if oben - .085 < v.z < oben - .055 and abs(v.x) < .12]; vorn, hinten, breit = -min(v.y for v in ring), -max(v.y for v in ring), max(v.x for v in ring)
    return (vorn + hinten) / 2 - .001, oben - .076, (vorn - hinten) / 2 / .101 * 1.03, breit / .083 * 1.045


def relief(rig, teile, ordner, name):
    """Falten und Naehte des Stoffs als eigenes Bild (Tools/falten_bauen.py). Das Netz bleibt, wie es ist."""
    import falten_bauen
    from PIL import Image
    kl = FIGUREN[name][3][0]; f = [x for x in glob.glob(f"{D}/clothes/{kl}/*.png") if x.lower().endswith(("-norm.png", "_normal.png", "-bump.png"))]; bump = bool(f) and f[0].endswith("-bump.png"); fertig = kl in ("male_worksuit01", "male_casualsuit05", "female_casualsuit01")  # die haben schon gemalte Falten
    return falten_bauen.relief(teile["Stoff"], rig, ordner, name, Image.open(f[0]) if f else None, bump, FIGUREN[name][0]["gender"] == 1, .35 if fertig else 1.)


def reliefbild(rig, teile, pfad, bildpfad):
    """Nur zum Ansehen: Stoff mit dem Relief, Arm angewinkelt, Licht von der Seite"""
    m = bpy.data.materials.new("Relief"); m.use_nodes = True; n = m.node_tree.nodes; v = m.node_tree.links; s = n["Principled BSDF"]; s.inputs["Roughness"].default_value = .88; s.inputs["Specular IOR Level"].default_value = .2
    f = n.new("ShaderNodeTexImage"); f.image = farbbild(teile["Stoff"].data.materials[0]); i = n.new("ShaderNodeTexImage"); i.image = bpy.data.images.load(pfad); i.image.colorspace_settings.name = "Non-Color"
    k = n.new("ShaderNodeSeparateColor"); v.new(i.outputs[0], k.inputs[0]); g = n.new("ShaderNodeMath"); g.operation = "SUBTRACT"; g.inputs[0].default_value = 1; v.new(k.outputs[1], g.inputs[1]); c = n.new("ShaderNodeCombineColor"); v.new(k.outputs[0], c.inputs[0]); v.new(g.outputs[0], c.inputs[1]); c.inputs[2].default_value = .95
    a = n.new("ShaderNodeNormalMap"); v.new(c.outputs[0], a.inputs["Color"]); v.new(a.outputs[0], s.inputs["Normal"]); x = n.new("ShaderNodeVectorMath"); x.operation = "SCALE"; v.new(f.outputs[0], x.inputs[0]); v.new(k.outputs[2], x.inputs["Scale"]); v.new(x.outputs[0], s.inputs["Base Color"])
    for t in ("Stoff", "Manschetten"):
        if t in teile:
            for j in range(len(teile[t].data.materials)): teile[t].data.materials[j] = m
    def richte(q, kind, ziel):
        bpy.context.view_layer.update(); b = rig.pose.bones[q]; d = (rig.pose.bones[kind].head - b.head).rotation_difference(Vector(ziel)); W = b.matrix.copy(); b.matrix = Matrix.Translation(W.to_translation()) @ d.to_matrix().to_4x4() @ W.to_3x3().to_4x4(); bpy.context.view_layer.update()
    for q, u in (("l", 1), ("r", -1)): richte("upperarm_" + q, "lowerarm_" + q, (u * .16, 0, -1))
    richte("lowerarm_r", "hand_r", (.25, -1, -.05)); richte("lowerarm_l", "hand_l", (.05, -.12, -1)); bild(rig, bildpfad + ".png"); s = bpy.context.scene; s.render.resolution_x, s.render.resolution_y = 760, 900; o = s.camera; z = rig.matrix_world @ rig.pose.bones["spine_02"].head
    for j, (von, tief) in enumerate((((-.9, -2.2, .25), .05), ((1.5, 1.7, .3), 0), ((-.9, -2.4, .1), -.75), ((1.1, 2.3, .4), -.75))):
        ziel = z + Vector((0, 0, tief)); o.location = ziel + Vector(von); o.rotation_euler = (ziel - o.location).to_track_quat("-Z", "Y").to_euler(); o.data.lens = 85; s.cycles.samples = 24; s.render.filepath = f"{bildpfad}_{j}.png"; bpy.ops.render.render(write_still=True)


def bild(rig, pfad, kopf=False, von=(-.35, -1.2, .02)):
    s = bpy.context.scene
    k = rig.matrix_world @ rig.pose.bones["head"].head
    w = bpy.data.worlds.new("w"); s.world = w; w.use_nodes = True
    w.node_tree.nodes["Background"].inputs[0].default_value = (.3, .34, .42, 1)
    for p, e in (((-1.5, -2.2, .8), 90), ((2, -1, .8), 40), ((0, 2, 1.4), 60)):
        l = bpy.data.lights.new("l", "AREA"); l.energy = e; l.size = 1
        q = bpy.data.objects.new("l", l); s.collection.objects.link(q); q.location = k + Vector(p)
        q.rotation_euler = (k - q.location).to_track_quat("-Z", "Y").to_euler()
    c = bpy.data.objects.new("c", bpy.data.cameras.new("c")); s.collection.objects.link(c); s.camera = c
    ziel = k + Vector((0, 0, .06)) if kopf else Vector((k.x, k.y, k.z * .56))
    c.location = ziel + (Vector(von) if kopf else Vector((-1.1, -4, .25)))
    c.rotation_euler = (ziel - c.location).to_track_quat("-Z", "Y").to_euler(); c.data.lens = 85 if kopf else 62
    s.render.engine = "CYCLES"; s.cycles.samples = int(os.environ.get("PROBEN", 12)); s.cycles.use_denoising = "PROBEN" not in os.environ; s.cycles.max_bounces = 3; s.cycles.transparent_max_bounces = 40
    g = int(os.environ.get("BILD", 400)); s.render.resolution_x, s.render.resolution_y = g, int(g * (1.55 if not kopf else 1.15))
    s.view_settings.view_transform = "AgX"; s.render.filepath = pfad
    bpy.ops.render.render(write_still=True)


if __name__ == "__main__":
    ziel, name = os.path.abspath(sys.argv[1]), sys.argv[2]
    b, rig, teile = baue(name)
    bpy.context.view_layer.update()
    for t, o in teile.items():
        dg = o.evaluated_get(bpy.context.evaluated_depsgraph_get()).data
        print("TEIL", name, t, "Ecken", len(dg.vertices), "Dreiecke", sum(len(p.vertices) - 2 for p in dg.polygons), [(m.name, farbbild(m) and (farbbild(m).name, tuple(farbbild(m).size))) for m in o.data.materials if m])
    if "hut" in sys.argv:  # nur fuers Bild: Hut wie im Spiel auf dem Kopfknochen
        import requisiten_bauen as RQ
        bpy.ops.object.select_all(action="DESELECT"); h = teile["Haar"]; bpy.context.view_layer.objects.active = h
        mass = hutmass(b, rig)
        for h in (teile["Haar"], teile["Haut"]):
            fertig = bpy.data.meshes.new_from_object(h.evaluated_get(bpy.context.evaluated_depsgraph_get())); h.modifiers.clear(); h.data = fertig; weg = unterm_hut(h, rig, mass)
            bm = bmesh.new(); bm.from_mesh(h.data); bmesh.ops.delete(bm, geom=[f for f in bm.faces if f.index in weg], context="FACES"); bm.to_mesh(h.data); bm.free()
        alt = set(bpy.data.objects); RQ.hut("Fedora"); kopf = rig.matrix_world @ rig.pose.bones["head"].head
        for o in set(bpy.data.objects) - alt: o.matrix_world = Matrix.Translation(kopf + Vector((0, -mass[0], mass[1]))) @ Matrix.Rotation(-math.pi / 2, 4, "Z") @ Matrix.Rotation(.05, 4, "X") @ Matrix.Rotation(-.13, 4, "Y") @ Matrix.Diagonal((mass[2], mass[3], (mass[2] + mass[3]) / 2, 1))
    if "bild" in sys.argv:
        bild(rig, f"{ziel}/{name}_bild.png")
        bild(rig, f"{ziel}/{name}_kopf.png", True)
        if "hut" in sys.argv: bild(rig, f"{ziel}/{name}_seite.png", True, (-1.2, -.25, .06)); bild(rig, f"{ziel}/{name}_vorn.png", True, (.1, -1.24, .10)); bild(rig, f"{ziel}/{name}_hinten.png", True, (.8, .95, .14)); bild(rig, f"{ziel}/{name}_oben.png", True, (-.7, -.7, .75))
    if "frisur" in sys.argv:  # so beurteilen wie im Spiel: Augen gemalt, Lucian mit Bart und Falten
        import augen_malen, bart_malen
        def male_bild(o, ende, werk):
            m = next(m for m in o.data.materials if m and farbbild(m)); i = farbbild(m); k = bildkopie(i); pfad = f"{ziel}/{name}_{ende}"; k.file_format = "PNG"; k.save(filepath=pfad); werk(pfad); neu = bpy.data.images.load(pfad)
            for m in o.data.materials:
                for n in m.node_tree.nodes if m else ():
                    if n.type == "TEX_IMAGE" and n.image == i: n.image = neu
        male_bild(teile["Augen"], "augen.png", lambda p: augen_malen.main(p, name))
        if name == "Lucian": male_bild(teile["Haut"], "haut.png", lambda p: bart_malen.main(p, p, "glatt" in sys.argv))
        else: male_bild(teile["Haut"], "haut.png", lambda p: None)
    if "frisur" in sys.argv:  # nah und von vier Seiten, zum Beurteilen der Haare
        for n, von in (("a", (-.30, -.80, .10)), ("b", (-.86, -.05, .10)), ("c", (.45, .75, .12)), ("d", (.18, -.72, .42)), ("e", (.06, -.62, .03))):
            if n in os.environ.get("SEITEN", "abcd"): bild(rig, f"{ziel}/{name}_{n}.png", True, von)
    if "fahrer" in sys.argv:
        s = bpy.context.scene; als_fahrer(rig, teile, ziel, name); s.unit_settings.scale_length = 1; bpy.data.objects["SM_Fahrer_" + name].hide_render = True; bild(rig, f"{ziel}/{name}_sitzt.png")
        for x in rig.pose.bones: x.matrix_basis = Matrix()
        bpy.context.view_layer.update()
    if "relief" in sys.argv:
        pfad = relief(rig, teile, ziel, name)
        if "ansehen" in sys.argv: reliefbild(rig, teile, pfad, f"{ziel}/{name}_relief")
    if "aus" in sys.argv: ausgeben(rig, teile, ziel, name)
