"""Vorschaubilder der eigenen Haeuser (Tools/orte_bauen.py): dieselben Muster wie im Spiel (Content/Python/calloway_orte.py, hier als OSL), Nacht, nasse Strasse, eine Spielfigur als Massstab."""
import math, os, re, tempfile
import bpy
from mathutils import Matrix, Vector
import autos_bauen as A
import orte_teile as T
import beute_bauen  # noqa: F401  traegt weitere Stoffe ein
from calloway_orte import MUSTER, STOFF

ORDNER = tempfile.mkdtemp(prefix="osl_"); MODELLE = os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "Rohdaten", "Modelle")
KOPF = """#include "vector2.h"
float frac(float a){ return a-floor(a); } vector2 frac(vector2 a){ return a-floor(a); } float sst(float a,float b,float x){ float t=clamp((x-a)/(b-a),0,1); return t*t*(3-2*t); } float saturate(float a){ return clamp(a,0,1); }
float lerp(float a,float b,float c){ return a+(b-a)*c; } color lerp(color a,color b,float c){ return a+(b-a)*c; } color lerp(color a,color b,color c){ return a+(b-a)*c; }
float z_h(vector2 p){ return cellnoise(p.x+.5,p.y+.5); }
float z_n(vector2 p){ vector2 g=floor(p); vector2 f=p-g; float a=cellnoise(g.x+.5,g.y+.5), b=cellnoise(g.x+1.5,g.y+.5), c=cellnoise(g.x+.5,g.y+1.5), d=cellnoise(g.x+1.5,g.y+1.5); float u=f.x*f.x*(3-2*f.x), v=f.y*f.y*(3-2*f.y); return mix(mix(a,b,u),mix(c,d,u),v); }
float z_f(vector2 p){ return z_n(p)*.5+z_n(p*2.03+7.1)*.25+z_n(p*4.01+3.7)*.125+z_n(p*8.1+1.3)*.0625; }
"""
ALT = {"Dielen": "DIELEN", "Taefelholz": "HOLZ", "Edelholz": "HOLZ", "Marmor": "MARMOR", "Kachelwand": "KACHEL", "Kachel": "KACHEL", "Kachelgruen": "KACHEL", "Backstein": "KLINKER", "Tapete": "TAPETE", "Wandrot": "TAPETE", "Wandblau": "TAPETE", "Planken": "DIELEN", "Holz": "HOLZ"}
LEUCHT = {"Lampe": (13, 10, 6.5), "Schirm": (.55, 1., 1.9), "Lampenschirm": (2.6, 1.35, .48), "Gluehbirne": (11, 7.2, 3.4), "Glut": (8, 1.5, .16), "Fensterlicht": (2.4, 1.45, .62), "Laternenlicht": (13, 10.2, 7), "Zifferblatt": (1.5, 1.35, 1.05), "Anzeige": (.7, 1.3, 2.), "Kronenlicht": (11, 7, 3.4), "Taxischild": (4.5, 2.7, .8), "Led": (8, 9, 10.5), "Haeuserzeile": (.0045, .006, .012), "Zuginnen": (.48, .35, .2)}


def osl(name, muster, farbe):
    c = MUSTER[muster].replace("smoothstep(", "sst("); c = c.replace("float2", "vector2").replace("float3", "color").replace("int2", "vector2").replace("int(", "(int)(").replace("(int)(i.x)", "i.x")
    c = re.sub(r"\bz\.([hnf])\(", r"z_\1(", c); c = re.sub(r"vector2\((floor\([^()]*\)|i|j)\)", r"\1", c); c = re.sub(r"\b([a-z]\w*)\.yx\b", r"vector2(\1.y,\1.x)", c); c = c.replace("N.z>.5?q:vector2(q.y,q.x)", "drehq(q,N)")
    c = re.sub(r"dot\(Farbe,color\(([^)]*)\)\)", r"((Farbe[0]+Farbe[1]+Farbe[2])/3)", c); c = re.sub(r"vector2 e=quer>.5\?([^:]*):l;", r"vector2 e=l; if(quer>.5) e=\1;", c); c = re.sub(r"color k=los>\.66\?(.*?):los>\.33\?(.*?):(color\(.*?\));", r"color k=\3; if(los>.33) k=\2; if(los>.66) k=\1;", c); c = re.sub(r"color k=a>\.93\?(.*?):a>\.86\?(.*?):(color\(.*?\));", r"color k=\3; if(a>.86) k=\2; if(a>.93) k=\1;", c)
    c = c.replace("p.z", "p[2]").replace("N.z", "N_[2]"); c = c.replace("vector2 l=min(frac(q/1.6),1.0-frac(q/1.6))", "vector2 l=min(frac(q/1.6),1.0-frac(q/1.6))")
    c = re.sub(r"(vector2|float|color) (\w+=[^;]*);", lambda m: teile_(m.group(1), m.group(2)), c); c = c.replace("return ", "C=").replace("drehq(q,N)", "drehq(q,N_)")
    q = KOPF + "vector2 drehq(vector2 q, vector n){ if(n[2]>.5) return q; return vector2(q.y,q.x); }\nshader m(output color C=0, output float H=0){ point p=P; vector N_=abs(N); vector2 q=vector2(p[0],p[2]); if(N_[2]>.5) q=vector2(p[0],p[1]); else if(N_[0]>.5) q=vector2(p[1],p[2]); color Farbe=color(%f,%f,%f); %s H=(C[0]+C[1]+C[2])/3/(max(max(Farbe[0],Farbe[1]),Farbe[2])+.02); }" % (*farbe, c)
    pfad = os.path.join(ORDNER, name); open(pfad + ".osl", "w").write(q); import _cycles
    if not _cycles.osl_compile(pfad + ".osl", pfad + ".oso"): print("OSL", name, c); return None
    return pfad + ".oso"


def teile_(typ, rest):
    """float a=1, b=2; in OSL geht das genauso, aber nicht mit gemischten Ausdruecken ueber mehrere vector2"""
    r, tief, stueck = [], 0, ""
    for z in rest:
        tief += (z == "(") - (z == ")")
        if z == "," and not tief: r.append(stueck); stueck = ""
        else: stueck += z
    return "; ".join(f"{typ} {s.strip()}" for s in r + [stueck]) + ";"


def stoff(n):
    if n in A.MAT: return A.MAT[n]
    if n.split(".")[0] in A.STOFFE: n = n.split(".")[0]
    if n in A.MAT: return A.MAT[n]
    A.STOFFE.setdefault("Stoff", ((.03, .035, .05), 0, .9))  # Kleiderstoff aus Tools/laeden_bauen.py, im Spiel M_Stoff
    if n not in A.STOFFE and n not in STOFF: print("  Vorschau kennt den Stoff nicht:", n)
    m = A.MAT[n] = bpy.data.materials.new(n); m.use_nodes = True; nt = m.node_tree; b = next(q for q in nt.nodes if q.type == "BSDF_PRINCIPLED"); f, me, ra = A.STOFFE.get(n, ((.4, 0, .4), 0, .5)); mu, le = STOFF[n][0] if n in STOFF else ALT.get(n), STOFF[n][4] if n in STOFF else LEUCHT.get(n)
    b.inputs["Base Color"].default_value = (*f, 1); b.inputs["Metallic"].default_value = me; b.inputs["Roughness"].default_value = ra; pfad = osl(n, mu, f) if mu else None
    if n in ("Glas",): b.inputs["Alpha"].default_value = .13; b.inputs["Roughness"].default_value = .02
    if n in ("Bernstein", "Flaschengruen"): b.inputs["Transmission Weight"].default_value = .6
    if pfad:
        k = nt.nodes.new("ShaderNodeScript"); k.mode = "EXTERNAL"; k.filepath = pfad
        k.outputs.new("NodeSocketColor", "C"); k.outputs.new("NodeSocketFloat", "H")
        if le is None:
            nt.links.new(k.outputs[0], b.inputs["Base Color"]); bu = nt.nodes.new("ShaderNodeBump"); bu.inputs["Strength"].default_value = .35 if mu not in ("MARMOR", "TAPETE", "ORNAMENT", "PARKETT", "SCHACH", "TERRAZZO") else .05; bu.inputs["Distance"].default_value = .02; nt.links.new(k.outputs[1], bu.inputs["Height"]); nt.links.new(bu.outputs[0], b.inputs["Normal"])
        else: nt.links.new(k.outputs[0], b.inputs["Emission Color"]); b.inputs["Emission Strength"].default_value = 1.3
    elif le: g = max(le); b.inputs["Emission Color"].default_value = (*[q / g for q in le], 1); b.inputs["Emission Strength"].default_value = min(g, 9) * .8
    return m


FARBEN = {"warm": (1, .72, .44), "gold": (1, .60, .26), "weiss": (1, .92, .80), "kalt": (.74, .86, 1), "rot": (1, .10, .07), "blau": (.12, .30, 1), "gruen": (.18, 1, .42), "pink": (1, .16, .55), "lila": (.52, .20, 1), "tuerkis": (.10, .85, .85), "orange": (1, .38, .08)}
STUECKE = {}


def einrichten():
    import sys, types
    sys.modules.setdefault("oslquery", types.SimpleNamespace(OSLQuery=lambda p: (_ for _ in ()).throw(RuntimeError())))
    bpy.ops.wm.read_factory_settings(use_empty=True); import addon_utils; addon_utils.enable("cycles")
    import cycles.osl as co; co.update_script_node = lambda *a, **k_: None
    s = bpy.context.scene; s.render.engine = "CYCLES"; s.cycles.shading_system = True; s.cycles.samples = int(os.environ.get("PROBEN", "40")); s.cycles.use_adaptive_sampling = True; s.cycles.adaptive_threshold = .05; s.cycles.use_denoising = True; s.cycles.max_bounces = 5; s.cycles.transparent_max_bounces = 12; s.cycles.sample_clamp_indirect = 3; s.cycles.caustics_reflective = s.cycles.caustics_refractive = False
    s.render.threads_mode = "FIXED"; s.render.threads = int(os.environ.get("FAEDEN", "2")); s.render.resolution_x, s.render.resolution_y = 1280, 720; s.view_settings.view_transform = "AgX"; s.view_settings.look = "AgX - Medium High Contrast"
    w = bpy.data.worlds.new("w"); s.world = w; w.use_nodes = True; w.node_tree.nodes["Background"].inputs[0].default_value = (.030, .048, .095, 1); w.node_tree.nodes["Background"].inputs[1].default_value = 1.1; A.stoff = stoff; T.A.stoff = stoff


def bleibt(o): o["bleibt"] = 1; return o


def figur():
    """Eine Spielfigur aus den Rohdaten, 1,80 m, steht im Ursprung und schaut nach -y"""
    if "figur" not in STUECKE:
        vor = set(bpy.data.objects); bpy.ops.import_scene.fbx(filepath=os.path.join(MODELLE, "SK_Lucian.fbx")); neu = set(bpy.data.objects) - vor; g = []; bpy.context.scene.frame_set(0)
        for o in neu:
            if o.type == "ARMATURE":
                for b in o.pose.bones:
                    if "upperarm" in b.name.lower(): b.rotation_mode = "XYZ"
        bpy.context.view_layer.update(); dg = bpy.context.evaluated_depsgraph_get()
        for o in neu:
            if o.type == "MESH":
                me = bpy.data.meshes.new_from_object(o.evaluated_get(dg), depsgraph=dg); me.transform(o.matrix_world); g.append(me)
        for o in neu: bpy.data.objects.remove(o)
        h = max(v.co.z for me in g for v in me.vertices); f = 1.8 / h
        for me in g:
            me.transform(Matrix.Scale(f, 4))
            for i, m in enumerate(me.materials):
                n = (m.name if m else "").split(".")[0]; fa = next((c for w, c in (("Haut", (.50, .30, .21)), ("Haar", (.02, .015, .012)), ("Augen", (.4, .4, .4)), ("Schuhe", (.02, .012, .01))) if w in n), (.045, .045, .055))
                q = bpy.data.materials.new("fig"); q.use_nodes = True; b = next(x for x in q.node_tree.nodes if x.type == "BSDF_PRINCIPLED"); b.inputs["Base Color"].default_value = (*fa, 1); b.inputs["Roughness"].default_value = .7; me.materials[i] = q
        STUECKE["figur"] = g
    return STUECKE["figur"]


def setze_figur(x, y, grad):
    """grad: Blick, 0 = +x"""
    r = []
    for me in figur(): o = bleibt(bpy.data.objects.new("figur", me)); o.matrix_world = Matrix.Translation((x, y, 0)) @ Matrix.Rotation(math.radians(grad + 90), 4, "Z"); bpy.context.scene.collection.objects.link(o); r.append(o)
    return r


def stueck(name):
    """Gemeinsames Moebel als Netz"""
    if name in T.FERTIG and name not in STUECKE:
        def hol(q):
            vor = set(bpy.data.objects); bpy.ops.import_scene.fbx(filepath=os.path.join(MODELLE, f"SM_{q}.fbx")); neu = [o for o in bpy.data.objects if o not in vor]; o = next(o for o in neu if o.type == "MESH"); me = o.data; me.transform(o.matrix_world); [bpy.data.objects.remove(x) for x in neu]
            for i, s in enumerate(me.materials): me.materials[i] = stoff(re.sub(r"\.\d+$", "", s.name).removeprefix("M_"))
            return me
        me = hol(name)
        if name in T.WAGEN:
            rad = hol("Rad"); o = [bpy.data.objects.new("w", me)] + [bpy.data.objects.new("r", rad) for _ in range(4)]
            for i, (x, y) in enumerate(((1.6, .74), (1.6, -.74), (-1.5, .74), (-1.5, -.74))): o[i + 1].matrix_world = Matrix.Translation((x, y, .375)) @ Matrix.Rotation(0 if y > 0 else math.pi, 4, "Z")
            for q in o: bpy.context.scene.collection.objects.link(q)
            bpy.context.view_layer.update(); 
            with bpy.context.temp_override(active_object=o[0], selected_editable_objects=o): bpy.ops.object.join()
            me = o[0].data; bpy.data.objects.remove(o[0]); me.transform(Matrix.Rotation(-math.pi / 2, 4, "Z"))
        STUECKE[name] = me
    if name not in STUECKE:
        alt = T.Z.G, T.Z.teil, T.LAGE[:]; b = T.neu("_" + name); T.zeichne(name); o = T.netz_fertig("SM_" + name, b.netze["haus"], False); me = o.data; bpy.data.objects.remove(o); STUECKE[name] = me; T.Z.G, T.Z.teil, T.LAGE[:] = alt
    return STUECKE[name]


def aufbauen(g, mit_innen=True):
    """Das ganze Haus im Zeichenrahmen in die Szene stellen"""
    s = bpy.context.scene; r = []
    for t in ("haus", "innen"):
        if g.netze[t] and (t == "haus" or mit_innen): r.append(bleibt(T.netz_fertig("v_" + t, g.netze[t], False)))
    if g.netze["tuer"]:
        b = T.netz_fertig("v_tuer", g.netze["tuer"], False); me = b.data; bpy.data.objects.remove(b)
        for t in g.tueren:
            if t["art"] == "offen": continue
            o = bleibt(bpy.data.objects.new("v_tuer", me)); s.collection.objects.link(o); o.matrix_world = Matrix.Translation((t["x"], t["y"], 0)) @ Matrix.Rotation(math.radians(t["dreh"]), 4, "Z"); r.append(o)
    for n, x, y, z, w, gr, aussen in g.moebel:
        if not aussen and not mit_innen: continue
        o = bleibt(bpy.data.objects.new("v_" + n, stueck(n))); s.collection.objects.link(o); o.matrix_world = Matrix.Translation((x, y, z)) @ Matrix.Rotation(math.radians(w), 4, "Z") @ Matrix.Scale(gr, 4); r.append(o)
    for x, y, z, f, kr, we in g.lichter: r.append(lampe(x, y, z, FARBEN[f], 62 * kr * max(1, we / 7)))
    for a in g.aussen:
        if a[0] == "licht": r.append(lampe(*a[1:4], FARBEN[a[4]], 55 * a[5]))
    return r


def lampe(x, y, z, farbe, watt, gross=.12):
    l = bpy.data.lights.new("l", "POINT"); l.energy = watt; l.color = farbe; l.shadow_soft_size = gross; o = bleibt(bpy.data.objects.new("l", l)); o.location = (x, y, z); bpy.context.scene.collection.objects.link(o); return o


def umfeld(g, reihe):
    """Strasse, Gehweg, Nachbarn und Stadtlicht"""
    r = []; T_alt = T.Z.G; b = T.neu("_umfeld"); br, vo = g.b, g.vor
    T.k(-60, 60, -4.5 - vo, .02, -.12, 0, "v_Gehweg"); T.k(-60, 60, -30, -4.5 - vo, -.3, -.15, "v_Strasse"); T.k(-60, 60, .02, 60, -.12, -.004, "v_Gehweg")
    A.STOFFE.update({"v_Gehweg": ((.055, .055, .058), 0, .22), "v_Strasse": ((.012, .012, .014), 0, .07), "v_Nachbar": ((.035, .032, .032), 0, .8), "v_Strich": ((.3, .3, .3), 0, .3)})
    if reihe:
        for v in (-1, 1):
            a = v * br / 2 + v * .02; T.k(min(a, a + v * 11), max(a, a + v * 11), .25, 12, 0, 9.5, "v_Nachbar")
            for i in range(3):
                for j in range(2): x = a + v * (2 + i * 3.2); T.k(x - .6, x + .6, .20, .3, 4 + j * 2.9, 5.7 + j * 2.9, "Dunkelglas" if (i + j) % 3 else "Stubenlicht")
    for i in range(12): T.k(-50 + i * 9, -47 + i * 9, -9 - vo, -8.88 - vo, -.15, -.146, "v_Strich")
    r.append(bleibt(T.netz_fertig("v_umfeld", b.netze["haus"], False))); T.Z.G = T_alt
    for x in (-br / 2 - 3, br / 2 + 3): r.append(lampe(x, -4 - vo, 5.6, (1, .70, .40), 700 + br * 26, .3))
    m = bpy.data.lights.new("m", "AREA"); m.energy = 260 * max(br, 12) * .5; m.size = max(14, br); m.color = (.55, .68, 1); o = bleibt(bpy.data.objects.new("m", m)); o.location = (-br * .6, -16 - vo, 15); o.rotation_euler = (Vector((0, 4, 3)) - o.location).to_track_quat("-Z", "Y").to_euler(); bpy.context.scene.collection.objects.link(o); r.append(o); return r


def kamera(von, nach, weit=24., gerade=False):
    """gerade: senkrechte Linien bleiben senkrecht (Haeuser), der Ausschnitt wird geschoben"""
    c = bpy.context.scene.camera
    if not c: c = bleibt(bpy.data.objects.new("c", bpy.data.cameras.new("c"))); bpy.context.scene.collection.objects.link(c); bpy.context.scene.camera = c
    c.data.lens = weit; c.data.clip_start = .03; c.location = von; v = Vector(nach) - Vector(von); c.data.shift_y = v.z / math.hypot(v.x, v.y) * weit / 36 if gerade else 0; nach = (nach[0], nach[1], von[2]) if gerade else nach; c.rotation_euler = (Vector(nach) - Vector(von)).to_track_quat("-Z", "Y").to_euler()


def bild(pfad, belichtung=0.): bpy.context.scene.view_settings.exposure = belichtung; bpy.context.scene.render.filepath = pfad; bpy.ops.render.render(write_still=True)


def weg(r):
    for o in r:
        if o.name in bpy.data.objects: bpy.data.objects.remove(o)
