"""Gibt den Figuren Knochen in der Handflaeche, damit sie sich woelben kann und nicht wie ein Brett am Unterarm haengt.

Aufruf: python Tools/handteller_bauen.py zielordner [Name ...]   liest Rohdaten/Modelle/SK_*.fbx und schreibt sie mit den neuen Knochen in den Zielordner.
menschen_bauen.py ruft handteller() beim Ausgeben selbst auf.
Je Hand kommen zwei Knochen dazu: palm_ring_* und palm_pinky_*. Beide beginnen im Handgelenk und haengen an der Hand, die Finger selbst bleiben, wo sie waren.
Core/CallowayGriff.h (Handteller) dreht sie und nimmt Ring- und kleinen Finger mit. Die Namen muessen dort dieselben sein.
"""
import os, sys


def weich(x, a, b):
    x = min(1., max(0., (x - a) / (b - a)))
    return x * x * (3 - 2 * x)


def handteller(rig, netz):
    """rig und netz in derselben Lage (beliebige Einheit). Verteilt das Gewicht der Hand auf die neuen Knochen."""
    import bpy
    if "palm_ring_r" in rig.data.bones:
        return 0
    zahl = 0
    zum = rig.matrix_world.inverted() @ netz.matrix_world
    bpy.ops.object.select_all(action="DESELECT")
    rig.select_set(True)
    bpy.context.view_layer.objects.active = rig
    bpy.ops.object.mode_set(mode="EDIT")
    for s in "rl":
        e = rig.data.edit_bones
        for n in ("ring", "pinky"):
            b = e.new(f"palm_{n}_{s}")
            b.parent, b.use_connect, b.use_deform = e[f"hand_{s}"], False, True
            b.head, b.tail = e[f"hand_{s}"].head.copy(), e[f"{n}_01_{s}"].head.copy()
            b.roll = e[f"hand_{s}"].roll
    bpy.ops.object.mode_set(mode="OBJECT")
    for s in "rl":
        k = {n: rig.data.bones[f"{n}_{s}"].head_local.copy() for n in ("hand", "index_01", "middle_01", "pinky_01")}
        lang, quer = k["middle_01"] - k["hand"], k["pinky_01"] - k["index_01"]
        hand = netz.vertex_groups[f"hand_{s}"]
        neu = {n: netz.vertex_groups.new(name=f"palm_{n}_{s}") for n in ("ring", "pinky")}
        for v in netz.data.vertices:
            w = next((g.weight for g in v.groups if g.group == hand.index), 0.)
            if w <= 0.:
                continue
            p = zum @ v.co - k["hand"]
            hoch = p.dot(lang) / lang.length_squared
            t = (p - (k["index_01"] - k["hand"]) * hoch).dot(quer) / quer.length_squared
            voll = weich(hoch, .12, .80)  # am Gelenk bleibt alles bei der Hand
            klein = weich(t, .58, .98) * voll
            ring = weich(t, .28, .66) * voll - klein
            for n, x in (("ring", max(0., ring)), ("pinky", klein)):
                if x * w > .004:
                    neu[n].add([v.index], x * w, "REPLACE")
                    zahl += 1
            rest = w * (1. - max(0., ring) - klein)
            hand.add([v.index], max(0., rest), "REPLACE")
    return zahl


def datei(quelle, ziel):
    import bpy
    from mathutils import Matrix
    bpy.ops.wm.read_factory_settings(use_empty=True)
    bpy.ops.import_scene.fbx(filepath=quelle, axis_forward="-Y", axis_up="Z")
    rig = next(o for o in bpy.data.objects if o.type == "ARMATURE")
    netz = next(o for o in bpy.data.objects if o.type == "MESH")
    zahl = handteller(rig, netz)
    # Wie in menschen_bauen.ausgeben: Zentimeter, kein Massstab am Wurzelknochen
    M = Matrix.Scale(100, 4) @ rig.matrix_world
    lage = Matrix.Scale(100, 4) @ netz.matrix_world
    netz.parent = None
    netz.data.transform(lage)
    netz.matrix_world = Matrix()
    rig.data.transform(M)
    rig.matrix_world = Matrix()
    netz.parent = rig
    s = bpy.context.scene
    s.unit_settings.system, s.unit_settings.scale_length = "METRIC", .01
    bpy.ops.object.select_all(action="DESELECT")
    netz.select_set(True)
    rig.select_set(True)
    bpy.context.view_layer.objects.active = rig
    rig.name = rig.data.name = "Armature"
    bpy.ops.export_scene.fbx(filepath=ziel, use_selection=True, object_types={"MESH", "ARMATURE"}, mesh_smooth_type="FACE", add_leaf_bones=False, bake_anim=False, use_armature_deform_only=False, axis_forward="-Y", axis_up="Z")
    with open(os.path.splitext(ziel)[0].replace("SK_", "") + ".neu.knochen", "w") as d:
        for b in rig.data.bones:
            q, p = b.matrix_local.to_quaternion(), b.head_local
            d.write(f"{b.name} {b.parent.name if b.parent else '-'} {p.x:.4f} {-p.y:.4f} {p.z:.4f} {-q.x:.6f} {q.y:.6f} {-q.z:.6f} {q.w:.6f}\n")
    print("HANDTELLER", os.path.basename(ziel), zahl, flush=True)


if __name__ == "__main__":
    wurzel = os.path.join(os.path.dirname(os.path.dirname(os.path.abspath(__file__))), "Rohdaten", "Modelle")
    os.makedirs(sys.argv[1], exist_ok=True)
    namen = sys.argv[2:] or sorted(f[3:-4] for f in os.listdir(wurzel) if f.startswith("SK_") and f.endswith(".fbx"))
    for n in namen:
        datei(os.path.join(wurzel, f"SK_{n}.fbx"), os.path.join(sys.argv[1], f"SK_{n}.fbx"))
