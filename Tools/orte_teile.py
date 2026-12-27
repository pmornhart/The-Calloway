"""Baukasten fuer die eigenen Haeuser (Tools/orte_bauen.py): Mauern mit Oeffnungen, Fenster, Gesimse, Saeulen, Daecher, Raeume, Lampen.

Gezeichnet wird, wie man vor dem Haus steht: x nach RECHTS, y ins Haus HINEIN, z hoch, Ursprung = Tuermitte an der Vorderwand auf dem Boden, Meter.
Beim Ausgeben wird das Haus um 180 Grad gedreht, im Spiel ist daraus der Rahmen von ShopFrame: X = -x, Y = y (cm), Strasse bei -Y.
Alles, was das Spiel ueber den Ort wissen muss (Moebel, Hindernisse, Sitze, Licht, Leute), wird beim Zeichnen gleich mitgeschrieben.
"""
import contextlib, math, os, random, sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
sys.path.insert(1, os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "Content", "Python"))
import bpy
import numpy as np
from mathutils import Matrix, Vector
from mathutils.geometry import tessellate_polygon
import autos_bauen as A
import requisiten_bauen as Q
import laeden_bauen as L
from calloway_orte import STOFF

PI = math.pi
SCHRIFTEN = os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "Rohdaten", "Schriften")
A.STOFFE.update({n: (f, me, ra) for n, (mu, f, ra, me, li) in STOFF.items()})


class Bau:
    """Alles, was zu dem Haus gehoert, das gerade gezeichnet wird"""
    def __init__(self, kennung, b=0, t=0, vor=0):
        self.id, self.b, self.t, self.vor = kennung, b, t, vor
        self.netze = {"haus": [], "innen": [], "tuer": []}
        self.moebel, self.huelle, self.hind, self.raeume, self.sitze, self.leute, self.lichter, self.tun, self.tueren, self.regale, self.aussen, self.gaenge = [], [], [], [], [], [], [], [], [], [], [], []
        self.himmel = set(); self.dunkel, self.klang, self.hoch, self.theke, self.r = False, "", 0., None, random.Random(sum(ord(c) * (i + 7) for i, c in enumerate(kennung)))


class Zustand: G = Bau("leer"); teil = "haus"


Z = Zustand
LAGE = [Matrix.Identity(4)]


def neu(*a): Z.G = Bau(*a); Z.teil = "haus"; LAGE[:] = [Matrix.Identity(4)]; return Z.G


@contextlib.contextmanager
def teil(name):
    alt, Z.teil = Z.teil, name
    try: yield
    finally: Z.teil = alt


@contextlib.contextmanager
def lage(x=0., y=0., z=0., dreh=0., gross=1., kipp=0., neig=0.):
    """Alles darin wird verschoben und gedreht (Grad, gegen den Uhrzeiger von oben). kipp: um x, neig: um y"""
    LAGE.append(LAGE[-1] @ Matrix.Translation((x, y, z)) @ Matrix.Rotation(math.radians(dreh), 4, "Z") @ Matrix.Rotation(math.radians(kipp), 4, "X") @ Matrix.Rotation(math.radians(neig), 4, "Y") @ Matrix.Scale(gross, 4))
    try: yield
    finally: LAGE.pop()


def ort_(x, y, z=0.): v = LAGE[-1] @ Vector((x, y, z)); return v.x, v.y, v.z
def blick_(grad): v = LAGE[-1].to_3x3() @ Vector((math.cos(math.radians(grad)), math.sin(math.radians(grad)), 0)); return math.degrees(math.atan2(v.y, v.x))


# ---------------------------------------------------------------- Netze
def rein(P, N, s):
    """Dreiecke (n,3,3) mit Eckennormalen dazulegen. s: ein Stoff oder je Dreieck einer"""
    M = np.array(LAGE[-1]); R = M[:3, :3]; P = P @ R.T + M[:3, 3]; N = N @ R.T; l = np.linalg.norm(N, axis=2, keepdims=True); l[l == 0] = 1
    Z.G.netze[Z.teil].append((P, N / l, s))


def flaechen(e, f, s, glatt=0., nach=None):
    """Ecken und Vielecke. glatt: bis zu diesem Winkel rund. nach: Richtung (x, y, z) der Sichtseite oder Funktion (Mitte, Normale); ohne: geschlossener Koerper, Seiten nach dem Rauminhalt"""
    e = np.asarray(e, float); tri, stoff = [], []
    for i, q in enumerate(f):
        for j in range(1, len(q) - 1): tri.append((q[0], q[j], q[j + 1])); stoff.append(s if isinstance(s, str) else s[i])
    t = np.array(tri); P = e[t]; n = np.cross(P[:, 1] - P[:, 0], P[:, 2] - P[:, 0]); gut = np.linalg.norm(n, axis=1) > 1e-10; t, P, n = t[gut], P[gut].copy(), n[gut].copy(); stoff = [x for x, g in zip(stoff, gut) if g]
    if not len(t): return
    if nach is not None:
        w = np.array([nach(p.mean(0), q) for p, q in zip(P, n)]) if callable(nach) else n @ np.array(nach, float) > 0
        P[~w] = P[~w][:, ::-1]; t[~w] = t[~w][:, ::-1]; n[~w] *= -1
    else:
        m = P.reshape(-1, 3).mean(0)
        if (np.einsum("ij,ij->i", P[:, 0] - m, n)).sum() < 0: P, t, n = P[:, ::-1], t[:, ::-1], -n
    N = np.repeat(n[:, None], 3, 1) / np.linalg.norm(n, axis=1)[:, None, None]
    if glatt:
        c = math.cos(math.radians(glatt)); an = {}; ein = N[:, 0].copy()
        for i, q in enumerate(t):
            for j in q: an.setdefault(int(j), []).append(i)
        an = {j: np.array(a) for j, a in an.items()}
        for i, q in enumerate(t):
            for j, x in enumerate(q): a = an[int(x)]; N[i, j] = n[a[ein[a] @ ein[i] > c]].sum(0)
    rein(P, N, stoff if not isinstance(s, str) else s)


KASTEN = [(0, 1, 3, 2), (4, 6, 7, 5), (0, 4, 5, 1), (2, 3, 7, 6), (0, 2, 6, 4), (1, 5, 7, 3)]


def k(x0, x1, y0, y1, z0, z1, s, r=0.):
    """Kasten von bis. r: Fase"""
    x0, x1, y0, y1, z0, z1 = min(x0, x1), max(x0, x1), min(y0, y1), max(y0, y1), min(z0, z1), max(z0, z1); m = np.array([(x0 + x1) / 2, (y0 + y1) / 2, (z0 + z1) / 2]); aus = lambda c, n: float(np.dot(c - m, n)) > 0
    if r:
        r = min(r, (x1 - x0) * .45, (y1 - y0) * .45, (z1 - z0) * .45); e, f = [], []; w = [(x0, x1), (y0, y1), (z0, z1)]; nr = {}
        for a in range(8):
            for ax in range(3): nr[a, ax] = len(e); e.append([w[q][(a >> q) & 1] + (0 if q == ax else (r if not (a >> q) & 1 else -r)) for q in range(3)])
            f.append([nr[a, 0], nr[a, 1], nr[a, 2]])
        for ax in range(3):
            u, v = [q for q in range(3) if q != ax]
            for h in (0, 1): f.append([nr[(h << ax) | (i << u) | (j << v), ax] for i, j in ((0, 0), (1, 0), (1, 1), (0, 1))])
            for i in (0, 1):
                for j in (0, 1): c0 = (i << u) | (j << v); c1 = c0 | (1 << ax); f.append([nr[c0, u], nr[c1, u], nr[c1, v], nr[c0, v]])
        flaechen(e, f, s, 0, aus); return
    flaechen([(a, b, c) for a in (x0, x1) for b in (y0, y1) for c in (z0, z1)], KASTEN, s, 0, aus)


def kx(x, y, z, b, t, h, s, r=0., dreh=0.):
    """Kasten auf Hoehe z, Mitte x, y"""
    if dreh:
        with lage(x, y, 0, dreh): k(-b / 2, b / 2, -t / 2, t / 2, z, z + h, s, r)
    else: k(x - b / 2, x + b / 2, y - t / 2, y + t / 2, z, z + h, s, r)


def drehen(x, y, z, profil, s, n=20, achse=(0, 0, 1), glatt=40., von=0., bis=360., riefen=False):
    """Profil [(Radius, Hoehe)] um die Achse. s: Stoff oder Stoff je Ring. riefen: Kanneluren"""
    q = Vector((0, 0, 1)).rotation_difference(Vector(achse).normalized()); voll = bis - von >= 359.9; m = n if voll else n + 1; e, f, st = [], [], []; p = len(profil)
    for i in range(m):
        w = math.radians(von + (bis - von) * i / n); g = 1 - .07 * (i % 2) if riefen else 1
        e += [tuple(q @ Vector((r * g * math.cos(w), r * g * math.sin(w), h)) + Vector((x, y, z))) for r, h in profil]
    for i in range(n):
        j = (i + 1) % m
        for a in range(p - 1):
            v = [i * p + a, j * p + a, j * p + a + 1, i * p + a + 1]
            if profil[a][0] < 1e-6: v = [v[0], v[2], v[3]]
            elif profil[a + 1][0] < 1e-6: v = v[:3]
            f.append(v); st.append(s if isinstance(s, str) else s[a])
    flaechen(e, f, st, glatt)


def z(x, y, z0, z1, r, s, r2=None, n=14):
    """Zylinder oder Kegel"""
    r2 = r if r2 is None else r2; drehen(x, y, 0, [(0, z0), (r, z0), (r2, z1)] + ([(0, z1)] if r2 > 1e-6 else []), s, n)


def kugel(x, y, z_, r, s, sx=1., sy=1., sz=1., n=14, m=8, unten=-90., oben=90.):
    e = []
    for j in range(m + 1):
        b = math.radians(unten + (oben - unten) * j / m); e += [(x + r * sx * math.cos(b) * math.cos(2 * PI * i / n), y + r * sy * math.cos(b) * math.sin(2 * PI * i / n), z_ + r * sz * math.sin(b)) for i in range(n)]
    flaechen(e, [(j * n + i, j * n + (i + 1) % n, j * n + n + (i + 1) % n, j * n + n + i) for j in range(m) for i in range(n)], s, 60)


def weich(p, n=5, zu=False):
    """Glatte Linie durch die Punkte"""
    p = [np.array(q, float) for q in p]; a = [p[-1]] + p + p[:2] if zu else [2 * p[0] - p[1]] + p + [2 * p[-1] - p[-2]]; r = []
    for i in range(1, len(a) - 2):
        for j in range(n): t = j / n; r.append(.5 * (2 * a[i] + (a[i + 1] - a[i - 1]) * t + (2 * a[i - 1] - 5 * a[i] + 4 * a[i + 1] - a[i + 2]) * t * t + (3 * a[i] - a[i - 1] - 3 * a[i + 1] + a[i + 2]) * t ** 3))
    return r if zu else r + [p[-1]]


def rohr(p, r, s, n=6, rund=False, zu=False, fein=5):
    """Rohr durch Punkte. r: Halbmesser oder je Punkt einer. rund: Kurve statt Knicke"""
    if rund:
        if isinstance(r, (list, tuple)): r = [float(np.interp(i / fein, range(len(r)), r)) for i in range((len(p) - (0 if zu else 1)) * fein + 1)]
        p = weich(p, fein, zu)
    p = [Vector(q) for q in p]; m = len(p); e, f = [], []; alt = None
    for i in range(m):
        t = ((p[(i + 1) % m] - p[i - 1]) if zu else (p[min(i + 1, m - 1)] - p[max(i - 1, 0)])).normalized()
        alt = t.orthogonal().normalized() if alt is None else (alt - t * alt.dot(t)).normalized(); b = t.cross(alt); q = r[i] if isinstance(r, (list, tuple)) else r
        c = max(.5, (p[i] - p[i - 1]).normalized().dot(t)) if 0 < i < m - 1 or zu else 1
        e += [tuple(p[i] + (alt * math.cos(2 * PI * j / n) + b * math.sin(2 * PI * j / n)) * q / math.sqrt(c)) for j in range(n)]
    for i in range(m if zu else m - 1):
        for j in range(n): a, b = i * n, ((i + 1) % m) * n; f.append((a + j, a + (j + 1) % n, b + (j + 1) % n, b + j))
    if not zu: f += [tuple(range(n))[::-1], tuple(range((m - 1) * n, m * n))]
    flaechen(e, f, s, 50)


EBENE = {"xz": lambda a, b, t: (a, t, b), "xy": lambda a, b, t: (a, b, t), "yz": lambda a, b, t: (t, a, b)}


def platte(umriss, t0, t1, s, ebene="xz", loecher=(), rand=None, hinten=True, vorn=True):
    """Ausgeschnittene Platte von t0 bis t1 (xz: y, xy: z, yz: x). rand: Stoff der Kanten"""
    F = EBENE[ebene]; ringe = [list(umriss)] + [list(l) for l in loecher]; alle = [q for r in ringe for q in r]; tri = tessellate_polygon([[Vector((a, b, 0)) for a, b in r] for r in ringe]); ax = np.array(F(0, 0, 1), float)
    for t, v, an in ((t0, -1, vorn), (t1, 1, hinten)):
        if an: flaechen([F(a, b, t) for a, b in alle], tri, s, 0, ax * v)
    if t0 == t1: return
    hand = Vector(F(1, 0, 0)).cross(Vector(F(0, 1, 0))).dot(Vector(ax)) > 0
    for i, r in enumerate(ringe):
        m = len(r); inh = sum(r[j][0] * r[(j + 1) % m][1] - r[(j + 1) % m][0] * r[j][1] for j in range(m)) > 0; f = [(j, (j + 1) % m, m + (j + 1) % m, m + j) for j in range(m)]
        if (inh ^ (i > 0)) != hand: f = [q[::-1] for q in f]
        flaechen([F(a, b, t) for t in (t0, t1) for a, b in r], f, rand or s, 35, lambda c, n: True)


def einzug(p, d):
    """Vieleck um d nach innen versetzt"""
    m = len(p); inh = sum(p[j][0] * p[(j + 1) % m][1] - p[(j + 1) % m][0] * p[j][1] for j in range(m)); v = 1 if inh > 0 else -1; r = []
    for i in range(m):
        a, b, c = Vector(p[i - 1][:2]), Vector(p[i][:2]), Vector(p[(i + 1) % m][:2]); u, w = (b - a), (c - b)
        if u.length < 1e-9 or w.length < 1e-9: r.append(tuple(b)); continue
        u.normalize(); w.normalize(); n1, n2 = Vector((-u.y, u.x)) * v, Vector((-w.y, w.x)) * v; g = n1 + n2; g = g / max(.35, g.dot(n1)) if g.length > 1e-6 else n1; r.append((b.x + g.x * d, b.y + g.y * d))
    return r


def ring_(p, d, y0, y1, s): platte(p, y0, y1, s, loecher=[einzug(p, d)[::-1]])


def zug(profil, pfad, z_, s, zu=False, enden=True):
    """Leiste oder Gesims laengs eines Weges auf dem Grundriss. profil [(vor, hoch)], vor zeigt nach RECHTS vom Weg"""
    p = [Vector(q) for q in pfad]; m = len(p); e, f = [], []; h = len(profil)
    for i in range(m):
        a = (p[i] - p[i - 1]) if (i or zu) else None; b = (p[(i + 1) % m] - p[i]) if (i < m - 1 or zu) else None
        n = [Vector((q.y, -q.x)).normalized() for q in (a, b) if q is not None and q.length > 1e-9]; g = n[0] if len(n) == 1 else (n[0] + n[1]); g = g / max(.3, g.dot(n[0]))
        e += [(p[i].x + g.x * v, p[i].y + g.y * v, z_ + o) for v, o in profil]
    for i in range(m if zu else m - 1):
        for j in range(h - 1): a, b = i * h, ((i + 1) % m) * h; f.append((a + j, b + j, b + j + 1, a + j + 1))
    flaechen(e, f, s, 32, lambda c, n: True)
    if enden and not zu:
        for i, r in ((0, -1), (m - 1, 1)): d = (p[1] - p[0]) if i == 0 else (p[-1] - p[-2]); flaechen(e[i * h:(i + 1) * h], [list(range(h))], s, 0, (d.x * r, d.y * r, 0))


SIMS = {"klein": [(0, 0), (.05, 0), (.06, .05), (.12, .09), (.12, .14), (0, .16)], "gross": [(0, 0), (.06, 0), (.08, .10), (.16, .16), (.18, .28), (.34, .36), (.36, .46), (.30, .50), (0, .54)], "band": [(0, 0), (.06, .01), (.06, .16), (0, .18)], "wulst": [(0, 0), (.06, .02), (.10, .08), (.06, .14), (0, .16)],
        "kehle": [(0, 0), (.04, .02), (.07, .12), (.16, .24), (.30, .30), (.30, .38), (0, .40)], "sockel": [(0, 0), (.10, 0), (.10, .42), (.05, .50), (0, .52)], "decke": [(0, 0), (.03, 0), (.05, .06), (.14, .15), (.16, .16), (.16, .18), (0, .18)], "fuss": [(0, 0), (.022, 0), (.022, .11), (.010, .14), (0, .14)]}


LEUCHTSCHRIFT = {"Gold": "Schrift_Gold", "Messing": "Schrift_Gold", "Bronze": "Schrift_Gold", "Sandstein": "Schrift_Gold", "Lack_Creme": "Schrift_Weiss", "Lack_Weiss": "Schrift_Weiss", "Weisslack": "Schrift_Weiss", "Zinn": "Schrift_Weiss", "Lack_Gelb": "Schrift_Gold"}


def schrift(t, x, y, z_, hoch, s, art="Limelight-Regular", tief=.05, luft=1., bogen=0., fett=0., fein=2):
    """Buchstaben als Koerper, Mitte bei x, z_, Vorderseite bei y. bogen: Halbmesser, auf dem sie stehen (nach oben gewoelbt)"""
    if Z.teil == "haus" and hoch >= .18 and y < .5 and tief > .015: s = LEUCHTSCHRIFT.get(s, s)  # der Name am Haus leuchtet nachts selbst
    datei = os.path.join(SCHRIFTEN, art + ".ttf") if not art.startswith("Libre") else os.path.join(SCHRIFTEN, "..", "..", "Content", "Schriften", art + ".ttf")
    c = bpy.data.curves.new("Schrift", "FONT"); c.font = bpy.data.fonts.load(datei, check_existing=True); c.size = hoch / .7
    if bogen:
        o = bpy.data.objects.new("t", c); bpy.context.scene.collection.objects.link(o)
        def breite(q): c.body = q; bpy.context.view_layer.update(); return o.dimensions.x
        leer = breite("HH"); w = [breite("H" + q + "H") - leer for q in t]; bpy.data.objects.remove(o); bpy.data.curves.remove(c); a = -sum(w) * luft / 2
        for q, b in zip(t, w):
            p = (a + b * luft / 2) / bogen; a += b * luft
            if q.strip():
                with lage(x + bogen * math.sin(p), 0, z_ + bogen * (math.cos(p) - 1), neig=math.degrees(p)): schrift(q, 0, y, 0, hoch, s, art, tief, fett=fett, fein=fein)
        return
    c.body = t; c.align_x = "CENTER"; c.align_y = "CENTER"; c.extrude = tief / 2; c.resolution_u = fein; c.space_character = luft; c.offset = fett; c.materials.append(A.stoff(s))
    o = bpy.data.objects.new("Schrift", c); bpy.context.scene.collection.objects.link(o); o.matrix_world = Matrix.Translation((x, y + tief / 2, z_)) @ Matrix.Rotation(PI / 2, 4, "X"); aus_blender([o])


def aus_blender(objekte=None):
    """Uebernimmt Blender-Objekte (aus requisiten_bauen und Co.) in den Baukasten und loescht sie"""
    bpy.context.view_layer.update(); dg = bpy.context.evaluated_depsgraph_get()
    for o in list(objekte if objekte is not None else [q for q in bpy.data.objects if not q.get("bleibt")]):
        if o.type in ("MESH", "CURVE", "FONT"):
            me = bpy.data.meshes.new_from_object(o.evaluated_get(dg), depsgraph=dg); me.transform(o.matrix_world); me.calc_loop_triangles(); m = len(me.loop_triangles)
            if m:
                l = np.empty(m * 3, np.int32); me.loop_triangles.foreach_get("loops", l); vi = np.empty(m * 3, np.int32); me.loop_triangles.foreach_get("vertices", vi); co = np.empty(len(me.vertices) * 3); me.vertices.foreach_get("co", co); cn = np.array([tuple(q.vector) for q in me.corner_normals]); mi = np.empty(m, np.int32); me.loop_triangles.foreach_get("material_index", mi)
                P, N = co.reshape(-1, 3)[vi].reshape(-1, 3, 3), cn[l].reshape(-1, 3, 3); na = [q.name for q in me.materials]; st = [na[min(i, len(na) - 1)] for i in mi]
                if o.name.split(".")[0] in ("Nabe", "Glas", "Spiegel"): P, N, st = np.concatenate([P, (P - N * .0008)[:, ::-1]]), np.concatenate([N, -N[:, ::-1]]), st + st
                rein(P, N, st)
            bpy.data.meshes.remove(me)
        d = o.data; bpy.data.objects.remove(o)
        if d is not None and d.users == 0: (bpy.data.meshes if isinstance(d, bpy.types.Mesh) else bpy.data.curves).remove(d)


def fremd(bauer, *a, **kw):
    """Ein Stueck aus requisiten_bauen, laeden_bauen oder werke_bauen an der jetzigen Lage"""
    bauer(*a, **kw); aus_blender()


# ---------------------------------------------------------------- Oeffnungen und Mauern
def umriss(x0, x1, z0, z1, form="eckig", n=10):
    """Rand einer Oeffnung, unten links beginnend im Uhrzeigersinn. form: eckig, bogen (Halbkreis), korb (flacher Bogen), spitz, rund, fase, treppe"""
    m, r = (x0 + x1) / 2, (x1 - x0) / 2
    if form == "bogen" and z1 - z0 < r + .02: print("  Bogen zu flach, nehme korb:", x0, x1, z0, z1); form = "korb"
    if form == "rund": return [(m - r * math.cos(2 * PI * i / 20), (z0 + z1) / 2 + r * math.sin(2 * PI * i / 20)) for i in range(20)]
    if form == "bogen": o = [(m - r * math.cos(PI * i / n), z1 - r + r * math.sin(PI * i / n)) for i in range(n + 1)]
    elif form == "korb":
        h = r * .32; R = (r * r + h * h) / (2 * h); w = math.asin(r / R); o = [(m + R * math.sin(-w + 2 * w * i / n), z1 - R + R * math.cos(-w + 2 * w * i / n)) for i in range(n + 1)]
    elif form == "spitz":
        o = [(x0 + 2 * r * (1 - math.cos(PI / 3 * i / 6)), z1 - r * 1.6 + r * 1.6 * math.sin(PI / 3 * i / 6) / math.sin(PI / 3)) for i in range(6)]; o = o + [(m, z1)] + [(2 * m - a, b) for a, b in reversed(o)]
    elif form == "fase": f = r * .35; o = [(x0, z1 - f), (x0 + f, z1), (x1 - f, z1), (x1, z1 - f)]
    elif form == "treppe": f = r * .28; o = [(x0, z1 - 2 * f), (x0 + f, z1 - 2 * f), (x0 + f, z1 - f), (x0 + 2 * f, z1 - f), (x0 + 2 * f, z1), (x1 - 2 * f, z1), (x1 - 2 * f, z1 - f), (x1 - f, z1 - f), (x1 - f, z1 - 2 * f), (x1, z1 - 2 * f)]
    else: o = [(x0, z1), (x1, z1)]
    return [(x0, z0)] + o + [(x1, z0)]


def spanne(p, x=None, z_=None):
    """Wo schneidet eine senkrechte (x) oder waagrechte (z_) Linie das Vieleck"""
    t = []
    for (a, b), (c, d) in zip(p, p[1:] + p[:1]):
        if x is not None: a, b, c, d = b, a, d, c
        v = (x if x is not None else z_) + 1.7e-5  # nie genau durch eine Ecke
        if (b - v) * (d - v) < 0: t.append(a + (c - a) * (v - b) / (d - b))
    return (min(t), max(t)) if len(t) > 1 else None


class Wand:
    """Mauer in der Ebene y = 0 mit Oeffnungen. Sichtseite -y. dick: so tief gehen die Laibungen. oben: eigener oberer Rand, von rechts nach links"""
    def __init__(self, x0, x1, h, s, dick=.30, oben=None, laib=None, z0=0.): self.x0, self.x1, self.h, self.s, self.dick, self.oben, self.laib, self.z0, self.loch = x0, x1, h, s, dick, oben, laib or s, z0, []

    def loch_(self, x0, x1, z0, z1, form="eckig", durch=False, laib=None):
        p = umriss(x0, x1, z0, z1, form); self.loch.append(dict(p=p, x0=x0, x1=x1, z0=z0, z1=z1, durch=durch, laib=laib)); return p

    def bau(self):
        u = [(self.x0, self.z0)]; b0 = self.z0 + 1e-6
        for q in sorted((q for q in self.loch if q["z0"] <= b0), key=lambda q: q["x0"]): u += [(a, max(b, self.z0)) for a, b in q["p"]]
        u += [(self.x1, self.z0)] + (list(self.oben) if self.oben else [(self.x1, self.h), (self.x0, self.h)]); platte(u, 0, 0, self.s, loecher=[q["p"] for q in self.loch if q["z0"] > b0], hinten=False)
        for q in self.loch:  # Laibungen
            p = q["p"]; m = len(p); t = q.get("tief") or self.dick; c = np.array([sum(a for a, _ in p) / m, 0, sum(b for _, b in p) / m])
            flaechen([(a, y, b) for y in (0, t) for a, b in p], [(j, (j + 1) % m, m + (j + 1) % m, m + j) for j in range(m) if not (j == m - 1 and q["z0"] <= b0)], q["laib"] or self.laib, 30, lambda o, n: float(np.dot((c - o) * (1, 0, 1), n)) > 0)


def scheibe(p, y, s="Glas"): platte(p, y, y, s, hinten=False); platte(p, y + .004, y + .004, s, vorn=False)


def fenster(w, x, z0, b, h, form="eckig", rahmen="Lack_Weiss", teile=(2, 3), licht=None, tief=.16, bank="Sandstein", sturz=None, durch=False, vorhang="Tuch_Creme", breit=.055):
    """Fenster in der Wand w. licht: True hell, False dunkel, sonst zufaellig. durch: man sieht wirklich hinein (gehoert zum Raum)"""
    p = w.loch_(x - b / 2, x + b / 2, z0, z0 + h, form, durch); licht = Z.G.r.random() < .42 if licht is None else licht
    if not durch: w.loch[-1]["tief"] = tief + .05
    ring_(p, breit, tief - .05, tief + .03, rahmen); n = max(1, teile[0])
    for i in range(1, n):
        q = x - b / 2 + b * i / n; a = spanne(p, x=q)
        if a: k(q - .016, q + .016, tief - .03, tief + .01, a[0], a[1], rahmen)
    for i in range(1, teile[1]):
        q = z0 + h * i / teile[1]; a = spanne(p, z_=q)
        if a: k(a[0], a[1], tief - .025, tief + .005, q - .014, q + .014, rahmen)
    if durch: scheibe(einzug(p, breit * .5), tief)
    elif licht:
        platte(einzug(p, breit * .5), tief + .045, tief + .045, "Stubenlicht", hinten=False)
        if vorhang:
            for v in (-1, 1):
                m = 7; o = spanne(p, x=x + v * (b / 2 - breit * .6 - 3 * b * .036)); e = [(x + v * (b / 2 - breit * .6 - i * b * .036), tief + .028 + (.012 if i % 2 else 0), min(q, o[1])) for q in (z0 + .03, z0 + h * .97) for i in range(m)]
                flaechen(e, [(i, i + 1, m + i + 1, m + i) for i in range(m - 1)], vorhang, 70, (0, -1, 0))
    else: platte(einzug(p, breit * .5), tief + .01, tief + .01, "Dunkelglas", hinten=False)
    st = bank or "Sandstein"
    if bank: k(x - b / 2 - .08, x + b / 2 + .08, -.10, tief - .04, z0 - .09, z0, bank, .015)
    if sturz == "keil":
        a = z0 + h
        for i in range(-2, 3): o = .26 + (.08 if i == 0 else 0); platte([(x + i * b * .2 - b * .1, a), (x + i * b * .2 + b * .1, a), (x + i * b * .235 + b * .118, a + o), (x + i * b * .235 - b * .118, a + o)], -.05 if i else -.09, 0, st, hinten=False)
    elif sturz == "dach":
        a = z0 + h + .10; k(x - b / 2 - .06, x + b / 2 + .06, -.05, 0, z0 + h, a, st); platte([(x - b / 2 - .16, a), (x + b / 2 + .16, a), (x, a + b * .28)], -.12, 0, st, hinten=False)
    elif sturz == "bogen": q = [r for r in p if r[1] > z0 + 1e-3]; a = einzug(p, -.15); a = [r for r in a if r[1] > z0 + 1e-3]; platte(q + a[::-1], -.05, 0, st, hinten=False)
    elif sturz: zug([(0, 0), (.08, 0), (.10, .10), (0, .13)], [(x - b / 2 - .1, 0), (x + b / 2 + .1, 0)], z0 + h, sturz)
    return p


def fenster_reihe(w, xs, z0, b, h, **kw):
    for x in xs: fenster(w, x, z0, b, h, **kw)


def schaufenster(w, x0, x1, z0, z1, form="eckig", rahmen="Nussholz", teile=1, quer=0, breit=.07, bruest=None, tief=.10):
    """Grosses Fenster, durch das man in den Laden sieht. bruest: Stoff der Kassetten darunter"""
    p = w.loch_(x0, x1, z0, z1, form, True); ring_(p, breit, tief - .07, tief + .05, rahmen)
    for i in range(1, teile): q = x0 + (x1 - x0) * i / teile; a = spanne(p, x=q); k(q - .025, q + .025, tief - .05, tief + .03, a[0], a[1], rahmen)
    if quer: a = spanne(p, z_=quer); k(a[0], a[1], tief - .05, tief + .03, quer - .03, quer + .03, rahmen)
    scheibe(einzug(p, breit * .5), tief)
    if bruest:
        n = max(1, round((x1 - x0) / .75))
        for i in range(n): kassette(x0 + (x1 - x0) * i / n + .06, x0 + (x1 - x0) * (i + 1) / n - .06, .14, z0 - .08, -.03, bruest)
    return p


def kassette(x0, x1, z0, z1, y, s, tief=.03):
    """Erhabenes Feld an einer Wand"""
    k(x0, x1, y, y + .06, z0, z1, s, .012); d = min(.07, (x1 - x0) * .2, (z1 - z0) * .2); k(x0 + d, x1 - d, y - tief, y, z0 + d, z1 - d, s, .025)


def tuer(w, x=0., b=1.3, h=2.35, form="eckig", art="dreh", stil="glas", s="Nussholz", griff="Messing", fluegel=1, rahmen=None, oben=0., tief=.12):
    """Eingang: Oeffnung, Rahmen und bewegliche Fluegel. art: dreh, schiebe, offen. oben: Hoehe eines Oberlichts ueber dem Fluegel (bei runden Formen noetig)"""
    p = w.loch_(x - b / 2, x + b / 2, 0, h, form, True); rahmen = rahmen or s; f = .07
    if stil != "keine":
        q = einzug(p, f); platte(p + [(q[-1][0], 0)] + [(a, max(c, 0)) for a, c in reversed(q[1:-1])] + [(q[0][0], 0)], tief - .08, tief + .06, rahmen); hf = h - f - (oben + .06 if oben else 0)
        if oben: k(x - b / 2 + f, x + b / 2 - f, tief - .05, tief + .05, hf, hf + .06, rahmen); r = [r for r in q[1:-1] if r[1] > hf + .06]; scheibe([(x - b / 2 + f, hf + .06)] + r + [(x + b / 2 - f, hf + .06)], tief)
        fb = (b - 2 * f) / fluegel
        if not Z.G.netze["tuer"]:
            LAGE.append(Matrix.Identity(4))
            with teil("tuer"): blatt(fb - .008, hf - .012, stil, s, griff)
            LAGE.pop()
        for i in range(fluegel): X, Y, _ = ort_(x - b / 2 + f + .004 if i == 0 else x + b / 2 - f - .004, tief); Z.G.tueren.append(dict(x=X, y=Y, breit=fb, art=art, spiegel=i, dreh=blick_(0 if i == 0 else 180)))
    X, Y, _ = ort_(x, 0); Z.G.aussen.append(("eingang", X, Y, b, blick_(90))); return p


def innentuer(x0, x1, y0, y1, h, s="Nussholz", stil="kassette", fluegel=1, blatt_hoch=0., griff="Gold"):
    """Zarge und schwingende Blaetter in einem Durchgang zwischen zwei Zimmern. Das Blatt ist dasselbe Netz wie an der Haustuer, der Durchgang muss dazu passen.
    blatt_hoch: Ist der Durchgang hoeher als das Blatt, kommt darueber ein Kaempfer mit Oberlicht."""
    f, u = .07, .03
    with teil("innen"):
        for a in (x0, x1 - f): k(a, a + f, y0 - u, y1 + u, 0, h, s, .006)
        k(x0 + f, x1 - f, y0 - u, y1 + u, h - f, h, s, .006); [k(x0 - .07, x1 + .07, q - .012, q + .012, h, h + .09, s, .008) for q in (y0 - .012, y1 + .012)]
        for a in (x0 - .07, x1): [k(a, a + .07, q - .012, q + .012, 0, h, s, .008) for q in (y0 - .012, y1 + .012)]
        k(x0 + f, x1 - f, y0 - .02, y1 + .02, -.004, .008, s); ym = (y0 + y1) / 2
        if blatt_hoch:
            z = blatt_hoch + .012; k(x0 + f, x1 - f, ym - .05, ym + .05, z, z + .07, s, .008); k(x0 + f, x1 - f, ym - .056, ym + .056, z + .028, z + .042, griff); scheibe([(x0 + f, z + .07), (x1 - f, z + .07), (x1 - f, h - f), (x0 + f, h - f)], ym)
            for i in range(1, 4): q = x0 + f + (x1 - x0 - 2 * f) * i / 4; k(q - .012, q + .012, ym - .02, ym + .02, z + .07, h - f, s)
    b = (x1 - x0 - 2 * f) / fluegel
    for i in range(fluegel): X, Y, _ = ort_(x1 - f - .004 if i else x0 + f + .004, ym); Z.G.tueren.append(dict(x=X, y=Y, breit=b, art="dreh", spiegel=i, dreh=blick_(180 if i else 0)))


def blatt(b, h, stil, s, griff="Messing"):
    """Tuerblatt: Angel bei x = 0, reicht nach +x, von beiden Seiten gleich"""
    t = .025; R = [(0, .01), (b, .01), (b, h), (0, h)]; g = {"glas": (.13, .75, .14), "messing": (.10, .30, .12), "gitter": (.12, .62, .14), "spiegel": (.10, .2, .12)}.get(stil); l = [[(g[0], g[1]), (g[0], h - g[2]), (b - g[0], h - g[2]), (b - g[0], g[1])]] if g else []
    if stil == "bullauge": l = [[(b / 2 - .17 * math.cos(2 * PI * i / 16), 1.55 + .17 * math.sin(2 * PI * i / 16)) for i in range(16)]]
    platte(R, -t, t, s, loecher=l)
    for q in l:
        scheibe(q, 0, "Glas" if stil != "spiegel" else "Spiegel")
        for y in (-t - .012, t): ring_(q, .022, y, y + .012, griff if stil in ("messing", "bullauge", "spiegel") else s)
    for v in (-1, 1):
        y0, y1 = (-t - .018, -t) if v < 0 else (t, t + .018); w0, w1 = (.012, 0) if v < 0 else (0, .012)
        if stil == "glas": k(.13, b - .13, y0, y1, .16, .62, s, .012)
        if stil == "messing": k(.06, b - .06, y0, y1, .05, .24, griff)
        if stil in ("kassette", "bronze"):
            m = 2 if b > .75 else 1
            for i in range(m):
                a, c = .09 + (b - .10) * i / m, (b - .10) * (i + 1) / m + .01
                for u, o in (((.12, .72), (.82, 1.30), (1.40, h - .14)) if h < 2.6 else ((.14, .8), (.95, 1.7), (1.85, h - .16))): k(a, c, y0, y1, u, o, s, .014); k(a + .05, c - .05, y0 - w0, y1 + w1, u + .05, o - .05, griff if stil == "bronze" else s, .02)
        if stil == "bretter":
            for u in (.25, 1.15, h - .32): k(.03, b - .03, y0, y1, u, u + .16, s, .01)
            for u in (.33, h - .24): k(0, b * .72, y0 - w0, y1 + w1, u - .03, u + .03, "Eisen", .006)
        if stil == "stahl":
            k(.02, b - .02, y0, y1, .08, .30, "Eisen")
            for u in (.9, 1.7):
                for i in range(6): kugel(.08 + (b - .16) * i / 5, v * t, u, .014, "Eisen", n=6, m=4)
        if stil == "gitter":
            for i in range(4): a = .2 + (b - .4) * i / 3; rohr([(a, v * .012, .64), (a, v * .012, h - .16)], .007, griff, 5)
        y = v * (t + .055); rohr([(b - .075, v * t, .92), (b - .075, y, .92), (b - .075, y, 1.38), (b - .075, v * t, 1.38)], .011, griff, 7)


# ---------------------------------------------------------------- Haus
def seitenwand(x, v, y0, y1, h, kante="Sandstein"):
    """Damit eine freie Seitenwand nicht kahl ist: Sockel, Simse und flache Fenster. v: -1 links, 1 rechts. Es ragt hoechstens 10 cm vor, Nachbarn duerfen anstossen"""
    def q(a, c, z0, z1, vor, s): k(min(x, x + v * vor), max(x, x + v * vor), a, c, z0, z1, s)
    r = random.Random(round(y1 * 100) + (7 if v > 0 else 3)); stock = [z_ for z_ in (1.15 + 3.15 * i for i in range(1, 9)) if z_ + 1.75 < h]; n = max(1, int((y1 - y0 - 1.6) / 2.7)); weit = (y1 - y0) / n
    q(y0 + .02, y1 - .02, 0, .55, .06, kante)
    for z_ in stock: q(y0 + .02, y1 - .02, z_ - .72, z_ - .58, .07, kante)
    for z_ in stock:
        for i in range(n):
            if n > 2 and r.random() < .12: continue
            m = y0 + weit * (i + .5); b = .48; o = z_ + 1.45; s = "Stubenlicht" if r.random() < .3 else "Dunkelglas"
            q(m - b, m + b, z_, o, .012, s); q(m - b - .10, m + b + .10, z_ - .10, z_, .10, kante); q(m - b - .10, m + b + .10, o, o + .14, .06, kante)
            for a, c in ((m - b - .06, m - b), (m + b, m + b + .06), (m - .02, m + .02)): q(a, c, z_, o, .045, "Lack_Weiss")
            q(m - b, m + b, z_ + .92, z_ + .96, .04, "Lack_Weiss")


def koerper(b, t, h, s, dach="Dachgrau", attika=.45, x=0., y=0., hinten=None, kante=None, seiten=None):
    """Seiten, Rueckwand und flaches Dach. Die Vorderwand macht eine Wand"""
    x0, x1 = x - b / 2, x + b / 2; hinten = hinten or s; Z.G.hoch = max(Z.G.hoch, h + attika); o = h + attika
    for e, n, q in (([(x0, y, 0), (x0, y + t, 0), (x0, y + t, o), (x0, y, o)], (-1, 0, 0), s), ([(x1, y, 0), (x1, y + t, 0), (x1, y + t, o), (x1, y, o)], (1, 0, 0), s), ([(x0, y + t, 0), (x1, y + t, 0), (x1, y + t, o), (x0, y + t, o)], (0, 1, 0), hinten)): flaechen(e, [(0, 1, 2, 3)], q, 0, n)
    if seiten or (seiten is None and Z.G.id not in ("kuehlhaus", "friedhof", "kapelle") and t >= 6 and h >= 5 and x == 0 and y == 0 and len(LAGE) == 1): [seitenwand(q, v, y, y + t, h) for q, v in ((x0, -1), (x1, 1))]
    if dach: flaechen([(x0, y, h), (x1, y, h), (x1, y + t, h), (x0, y + t, h)], [(0, 1, 2, 3)], dach, 0, (0, 0, 1))
    if attika:
        d = .22; platte([(x0 - .03, y - .03), (x1 + .03, y - .03), (x1 + .03, y + t + .03), (x0 - .03, y + t + .03)], o, o + .07, kante or "Kantstein", "xy", [[(x0 + d, y + d), (x0 + d, y + t - d), (x1 - d, y + t - d), (x1 - d, y + d)]])
        for a, c, n in (((x0 + d, y), (x0 + d, y + t), (1, 0, 0)), ((x1 - d, y), (x1 - d, y + t), (-1, 0, 0)), ((x0, y + d), (x1, y + d), (0, 1, 0)), ((x0, y + t - d), (x1, y + t - d), (0, -1, 0))): flaechen([(*a, h), (*c, h), (*c, o), (*a, o)], [(0, 1, 2, 3)], hinten, 0, n)


def huelle(x0, x1, y0, y1, h=4., tueren=((0, 1.3),), dick=.30, seiten="lrhv"):
    """Undurchdringliche Aussenwaende fuer das Spiel: Vorderwand mit Luecken fuer die Tueren, Seiten und Rueckwand"""
    a = x0
    if "v" in seiten:
        for m, b in sorted(tueren): stoss(a, m - b / 2, y0, y0 + dick, 0, h); a = m + b / 2
        stoss(a, x1, y0, y0 + dick, 0, h)
    if "l" in seiten: stoss(x0, x0 + dick, y0, y1, 0, h)
    if "r" in seiten: stoss(x1 - dick, x1, y0, y1, 0, h)
    if "h" in seiten: stoss(x0, x1, y1 - dick, y1, 0, h)


def _kiste(x0, x1, y0, y1): p = [ort_(a, b) for a in (x0, x1) for b in (y0, y1)]; return min(q[0] for q in p), max(q[0] for q in p), min(q[1] for q in p), max(q[1] for q in p)


def stoss(x0, x1, y0, y1, z0=0., z1=1.):
    """Hindernis: am Haus (immer da) oder innen (nur, solange der Raum steht)"""
    if x1 - x0 > .01 and y1 - y0 > .01: (Z.G.huelle if Z.teil == "haus" else Z.G.hind).append((*_kiste(x0, x1, y0, y1), z0, z1))


def dach_sattel(b, t, h, hoch, s, x=0., y=0., ueber=.35, laengs=False, giebel=None, dick=.14):
    """Satteldach. laengs: First laeuft nach hinten, der Giebel zeigt zur Strasse"""
    Z.G.hoch = max(Z.G.hoch, h + hoch)
    if laengs: q = ueber * hoch * 2 / b; platte([(x - b / 2 - ueber, h - q), (x, h + hoch), (x + b / 2 + ueber, h - q), (x + b / 2 + ueber, h - q + dick), (x, h + hoch + dick * 1.2), (x - b / 2 - ueber, h - q + dick)], y - ueber, y + t + ueber, s)
    else: q = ueber * hoch * 2 / t; platte([(y - ueber, h - q), (y + t / 2, h + hoch), (y + t + ueber, h - q), (y + t + ueber, h - q + dick), (y + t / 2, h + hoch + dick * 1.2), (y - ueber, h - q + dick)], x - b / 2 - ueber, x + b / 2 + ueber, s, "yz")
    if giebel:
        if laengs: platte([(x - b / 2, h), (x + b / 2, h), (x, h + hoch)], y + .004, y + t, giebel)
        else: platte([(y, h), (y + t, h), (y + t / 2, h + hoch)], x - b / 2, x + b / 2, giebel, "yz")


def dach_walm(b, t, h, hoch, s, x=0., y=0., ueber=.4, first=None, oben=None):
    """Walmdach oder Mansarde (oben: Breite und Tiefe der flachen Platte)"""
    Z.G.hoch = max(Z.G.hoch, h + hoch); a, c = b / 2 + ueber, t / 2 + ueber; m = y + t / 2; ob, ot = oben or ((max(0., b - t), 0.) if first is None else (first, 0.))
    if t > b and not oben and first is None: ob, ot = 0., t - b
    e = [(x - a, m - c, h), (x + a, m - c, h), (x + a, m + c, h), (x - a, m + c, h), (x - ob / 2, m - ot / 2, h + hoch), (x + ob / 2, m - ot / 2, h + hoch), (x + ob / 2, m + ot / 2, h + hoch), (x - ob / 2, m + ot / 2, h + hoch)]
    flaechen(e, [(0, 1, 5, 4), (1, 2, 6, 5), (2, 3, 7, 6), (3, 0, 4, 7), (4, 5, 6, 7)], s, 0, (0, 0, 1)); k(x - a, x + a, m - c, m + c, h - .16, h + .004, "Kantstein")


def saeule(x, y, z0, z1, r, s, stil="glatt", n=20, stossen=True):
    """Saeule mit Fuss und Kopf. stil: glatt, rippen, korinth, eisen, eckig, gedreht"""
    h = z1 - z0
    if stil == "eckig": kx(x, y, z0, r * 2.5, r * 2.5, r * 1.1, s, .02); kx(x, y, z0 + r * 1.1, r * 1.9, r * 1.9, h - r * 2.3, s, .02); kx(x, y, z1 - r * 1.2, r * 2.3, r * 2.3, r * .5, s, .02); kx(x, y, z1 - r * .7, r * 2.7, r * 2.7, r * .7, s, .02)
    elif stil == "eisen": drehen(x, y, z0, [(0, 0), (r * 1.7, 0), (r * 1.7, r), (r * 1.1, r * 1.8), (r * 1.1, r * 3), (r * 1.3, r * 3.3), (r, r * 3.8), (r * .85, h - r * 4), (r * 1.15, h - r * 3.8), (r * .9, h - r * 3.3), (r * 1.9, h - r * .5), (r * 1.9, h), (0, h)], s, 14)
    else:
        kx(x, y, z0, r * 2.7, r * 2.7, r * .45, s, .01); drehen(x, y, z0, [(r * 1.28, r * .45), (r * 1.34, r * .62), (r * 1.28, r * .80), (r * 1.08, r * .92), (r * 1.14, r * 1.05), (r * 1.02, r * 1.2)], s, n)
        if stil == "gedreht":
            m, w = 26, 12; e = []
            for j in range(m + 1):
                for i in range(w): a = 2 * PI * i / w; q = r * (.84 + .16 * math.cos(2 * a - j * .6)); e.append((x + q * math.cos(a), y + q * math.sin(a), z0 + r * 1.2 + (h - r * 2.9) * j / m))
            flaechen(e, [(j * w + i, j * w + (i + 1) % w, j * w + w + (i + 1) % w, j * w + w + i) for j in range(m) for i in range(w)], s, 60)
        else: drehen(x, y, z0, [(r, r * 1.2), (r * .99, h * .35), (r * .86, h - r * 1.7)], s, n * 2 if stil == "rippen" else n, riefen=stil == "rippen", glatt=12 if stil == "rippen" else 40)
        if stil == "korinth":
            drehen(x, y, z1, [(r * .9, -r * 2.5), (r * .95, -r * 2.4), (r * .85, -r * 2.3), (r * .95, -r * 1.2), (r * 1.3, -r * .45)], s, n)
            for hh, w0 in ((-r * 1.6, 0), (-r * .95, PI / 8)):
                for i in range(8): a = 2 * PI * i / 8 + w0; c, d = math.cos(a) * r, math.sin(a) * r; rohr([(x + c * .9, y + d * .9, z1 + hh - r * .6), (x + c * 1.12, y + d * 1.12, z1 + hh), (x + c * 1.38, y + d * 1.38, z1 + hh + r * .12)], [r * .20, r * .17, r * .07], s, 5)
        else: drehen(x, y, z1, [(r * .86, -r * 1.7), (r * .95, -r * 1.55), (r * .88, -r * 1.4), (r * .9, -r * .95), (r * 1.25, -r * .5)], s, n)
        kx(x, y, z1 - r * .5, r * 2.75, r * 2.75, r * .5, s, .01)
    if stossen: stoss(x - r * 1.1, x + r * 1.1, y - r * 1.1, y + r * 1.1, z0, z1)


def pilaster(x, z0, z1, b, s, vor=.10, felder=False):
    k(x - b * .62, x + b * .62, -vor - .04, 0, z0, z0 + b * .5, s, .015); k(x - b / 2, x + b / 2, -vor, 0, z0 + b * .5, z1 - b * .5, s, .012)
    if felder: k(x - b * .3, x + b * .3, -vor - .025, -vor, z0 + b * .9, z1 - b * .95, s, .012)
    k(x - b * .56, x + b * .56, -vor - .03, 0, z1 - b * .55, z1 - b * .42, s, .01); k(x - b * .52, x + b * .52, -vor - .01, 0, z1 - b * .42, z1 - b * .30, s); k(x - b * .66, x + b * .66, -vor - .07, 0, z1 - b * .30, z1, s, .015)


def gesims(x0, x1, z_, s, art="gross", seiten=.0, y=0., gross=1.):
    zug([(a * gross, b * gross) for a, b in SIMS[art]], ([(x0, y + seiten)] if seiten else []) + [(x0, y), (x1, y)] + ([(x1, y + seiten)] if seiten else []), z_, s)


def zahnschnitt(x0, x1, z_, s, b=.10, vor=.12, hoch=.12, y=0.):
    n = max(2, round((x1 - x0) / (b * 2)))
    for i in range(n): a = x0 + (x1 - x0) * (i + .25) / n; k(a, a + (x1 - x0) / n * .5, y - vor, y, z_, z_ + hoch, s)


def quadern(x0, x1, z0, z1, s, b=.42, h=.34, vor=.05):
    """Eckquader an beiden Kanten"""
    n = max(1, int((z1 - z0) / h))
    for i in range(n):
        q = b * (1 if i % 2 else .68)
        for a, c in ((x0 - .02, x0 + q), (x1 - q, x1 + .02)): k(a, c, -vor, .02, z0 + i * h + .012, z0 + (i + 1) * h - .012, s, .02)


def giebel(x, z_, b, h, s, feld=None, vor=.35, tief=.5, y=0.):
    """Dreiecksgiebel ueber einem Portal"""
    platte([(x - b / 2 + .1, z_ + .1), (x + b / 2 - .1, z_ + .1), (x, z_ + h - .02)], y - vor + .16, y + tief, feld or s); k(x - b / 2, x + b / 2, y - vor, y + tief, z_, z_ + .16, s, .02)
    for v in (-1, 1): platte([(x + v * b / 2 + v * .08, z_ + .12), (x + v * b / 2 + v * .08, z_ + .30), (x, z_ + h + .22), (x, z_ + h)], y - vor - .05, y + tief, s)


def balkon(x, z_, b, t=.9, s="Sandstein", gitter="Eisen", bauch=True, y=0.):
    with lage(x, y, z_):
        k(-b / 2, b / 2, -t, 0, -.16, 0, s, .03)
        for q in (-b / 2 + .3, b / 2 - .3): platte([(-t * .8, -.16), (0, -.16), (0, -.85), (-.12, -.7), (-t * .35, -.42)], q - .09, q + .09, s, "yz")
        gelaender([(-b / 2 + .05, 0), (-b / 2 + .05, -t + .05), (b / 2 - .05, -t + .05), (b / 2 - .05, 0)], 0, .94, gitter, bauch)


def gelaender(pfad, z0, h, s="Eisen", bauch=False, abstand=.14, hand=None, r=.009):
    """Gelaender laengs eines Weges"""
    for (a, b), (c, d) in zip(pfad, pfad[1:]):
        l = math.hypot(c - a, d - b); n = max(1, round(l / abstand)); u, v = (d - b) / l, -(c - a) / l
        for i in range(n + 1):
            x, y = a + (c - a) * i / n, b + (d - b) * i / n; u_, v_ = (u, v) if bauch else (0, 0); rohr([(x, y, z0), (x + u_ * .09, y + v_ * .09, z0 + h * .3), (x, y, z0 + h * .66), (x, y, z0 + h)] if bauch else [(x, y, z0), (x, y, z0 + h)], r, s, 4)
    rohr([(a, b, z0 + h) for a, b in pfad], .024, hand or s, 7); rohr([(a, b, z0 + .08) for a, b in pfad], .012, s, 4)


def markise(x0, x1, z_, aus, s, fall=.55, zacken=True, y=0.):
    """Stoffmarkise mit Volant"""
    n = max(3, round((x1 - x0) / .31)); e = []
    for i in range(n + 1): x = x0 + (x1 - x0) * i / n; e += [(x, y, z_), (x, y - aus, z_ - fall)]
    f = [(2 * i, 2 * i + 1, 2 * i + 3, 2 * i + 2) for i in range(n)]; flaechen(e, f, s, 0, (0, 0, 1)); flaechen([(a, b, c - .012) for a, b, c in e], f, s, 0, (0, 0, -1))
    for x in (x0, x1): platte([(y, z_), (y - aus, z_ - fall), (y, z_ - fall)], x - .003, x + .003, s, "yz")
    p = [(x0, z_ - fall)]
    for i in range(n): a, b = x0 + (x1 - x0) * i / n, x0 + (x1 - x0) * (i + 1) / n; p += [(a, z_ - fall - .16)] + ([(a + (b - a) * q, z_ - fall - .16 - .08 * math.sin(PI * q)) for q in (.25, .5, .75)] if zacken else [])
    platte(p + [(x1, z_ - fall - .16), (x1, z_ - fall)], y - aus - .006, y - aus + .006, s); rohr([(x0, y - aus, z_ - fall), (x1, y - aus, z_ - fall)], .018, "Eisen", 6)
    for x in (x0 + .05, x1 - .05): rohr([(x, y, z_ - fall - .35), (x, y - aus, z_ - fall)], .012, "Eisen", 5)


def birnen(punkte, s="Gluehbirne", r=.035, abstand=.22):
    """Kleine Lampen laengs eines Weges"""
    p = [Vector(q) for q in punkte]
    for a, b in zip(p, p[1:]):
        n = max(1, round((b - a).length / abstand))
        for i in range(n): q = a + (b - a) * (i + .5) / n; kugel(q.x, q.y, q.z, r, s, n=6, m=4)


def neon(p, s, r=.022, y=None, rund=False, zu=False):
    """Neonroehre durch Punkte (x, z) in der Ebene y oder durch Raumpunkte"""
    rohr([(a, y, b) for a, b in p] if y is not None else p, r, s, 6, rund, zu, 4)


def laterne(x, z_, y=0., s="Eisen", glas="Milchlicht", gross=1., arm=.42):
    """Wandlaterne an einem geschwungenen Arm"""
    with lage(x, y, z_, 0, gross):
        k(-.05, .05, -.03, 0, -.22, .16, s, .01); rohr([(0, -.03, -.12), (0, -arm * .6, -.20), (0, -arm, -.02), (0, -arm, .10)], .014, s, 6, True); drehen(0, -arm, .08, [(0, 0), (.05, 0), (.075, .03), (.125, .34), (.15, .36), (.02, .48), (0, .54)], [s, s, glas, s, s, s], 6, glatt=10)
        for i in range(6): a = 2 * PI * i / 6; rohr([(math.cos(a) * .078, -arm + math.sin(a) * .078, .11), (math.cos(a) * .128, -arm + math.sin(a) * .128, .42)], .008, s, 4)
    aussenlicht(x, y - arm, z_ + .2)


def aussenlicht(x, y, z_, farbe="warm", kraft=1.): X, Y, W = ort_(x, y, z_); Z.G.aussen.append(("licht", X, Y, W, farbe, kraft))


def fahne(x, z_, s, s2=None, lang=2.4, aus=1.6, mast="Messing", y=0.):
    """Schraeg vor der Wand haengende Fahne"""
    m = 9; e = []; a, b = (y - .05, z_), (y - aus * .75, z_ + aus * .75); rohr([(x, a[0], a[1]), (x, b[0] - .12, b[1] + .12)], .022, mast, 7); kugel(x, b[0] - .16, b[1] + .16, .05, mast, n=8, m=6)
    for j in range(m + 1):
        for i in range(5): u, q = i / 4, j / m; e.append((x + .07 * math.sin(q * 7 + u * 2) * q, a[0] + (b[0] - a[0]) * (.18 + .8 * u), a[1] + (b[1] - a[1]) * (.18 + .8 * u) - lang * q))
    f = [(j * 5 + i, j * 5 + i + 1, j * 5 + 6 + i, j * 5 + 5 + i) for j in range(m) for i in range(4)]; st = [s2 if s2 and i in (1, 2) else s for j in range(m) for i in range(4)]; flaechen(e, f, st, 60, (1, 0, 0)); flaechen([(p - .006, q, r) for p, q, r in e], f, st, 60, (-1, 0, 0))


def banner(x, z0, z1, b, s, y=-.12, spitz=True, rand="Messing"):
    """Senkrechtes Tuch flach vor der Wand"""
    platte([(x - b / 2, z1), (x + b / 2, z1), (x + b / 2, z0 + (b * .4 if spitz else 0)), (x, z0), (x - b / 2, z0 + (b * .4 if spitz else 0))], y, y + .012, s); rohr([(x - b / 2 - .1, y, z1), (x + b / 2 + .1, y, z1)], .02, rand, 6)


def poller(x, y, s="Eisen", hoch=.9): drehen(x, y, 0, [(.11, 0), (.11, .08), (.075, .12), (.07, hoch - .2), (.10, hoch - .16), (.07, hoch - .1), (.09, hoch - .03), (0, hoch + .04)], s, 12); stoss(x - .1, x + .1, y - .1, y + .1, 0, hoch)


def gitterband(x0, x1, y, z0, z1, s="Eisen", abstand=.14, spitzen=True):
    n = max(1, round((x1 - x0) / abstand))
    for i in range(n + 1):
        x = x0 + (x1 - x0) * i / n; rohr([(x, y, z0), (x, y, z1)], .010, s, 4)
        if spitzen: drehen(x, y, z1, [(.020, 0), (.022, .02), (0, .10)], s, 5)
    for q in (z0 + .12, z1 - .12): k(x0, x1, y - .015, y + .015, q - .012, q + .012, s)


def gaube(x, z_, y, b=1.1, h=1.2, s="Schieferdach", rahmen="Lack_Weiss", licht=None, rund=True, t=1.4):
    """Dachfenster, das aus der Schraege schaut"""
    licht = Z.G.r.random() < .5 if licht is None else licht; p = umriss(x - b / 2, x + b / 2, z_, z_ + h, "bogen" if rund else "eckig"); platte(einzug(p, -.14), y, y + t, s); platte(einzug(p, -.10), y - .05, y, rahmen, loecher=[einzug(p, .10)[::-1]]); platte(einzug(p, .09), y - .01, y - .01, "Stubenlicht" if licht else "Dunkelglas", hinten=False)
    a = spanne(p, x=x); k(x - .02, x + .02, y - .04, y - .01, a[0], a[1], rahmen); q = spanne(p, z_=z_ + h * .5); k(q[0], q[1], y - .04, y - .01, z_ + h * .5 - .02, z_ + h * .5 + .02, rahmen)


def turmhelm(x, y, z_, r, h, s, n=8, stil="spitz", knauf="Gold", ueber=.3):
    Z.G.hoch = max(Z.G.hoch, z_ + h)
    p = {"spitz": [(r + ueber, -.05), (r * .72, h * .22), (r * .30, h * .62), (0, h)], "zwiebel": [(r + ueber, -.05), (r * .8, h * .06), (r * .78, h * .12), (r * 1.08, h * .28), (r * 1.0, h * .42), (r * .5, h * .60), (r * .16, h * .74), (r * .08, h * .9), (0, h)], "kuppel": [(r + ueber, -.04)] + [(r * math.cos(PI / 2 * i / 7), h * math.sin(PI / 2 * i / 7)) for i in range(7)] + [(0, h)]}[stil]
    drehen(x, y, z_, [(0, -.05)] + p, s, n, glatt=30 if n < 12 else 45)
    if knauf: rohr([(x, y, z_ + h * .97), (x, y, z_ + h + .7)], .03, knauf, 6); kugel(x, y, z_ + h + .15, .14, knauf, n=10, m=6)


def buesche(x0, x1, y0, y1, z0, h, s="Laubwand", saat=3):
    """Beschnittene Hecke mit unruhiger Oberflaeche"""
    r = random.Random(saat); f = lambda a: max(2, int(a / .16)); nx, ny, nz = f(x1 - x0), f(y1 - y0), f(h); w = lambda: r.uniform(-.035, .035); lx, ly = x1 - x0, y1 - y0
    for n, m, F, v in ((nx, nz, lambda a, b: (x0 + lx * a, y0, z0 + h * b), (0, -1, 0)), (nx, nz, lambda a, b: (x0 + lx * a, y1, z0 + h * b), (0, 1, 0)), (ny, nz, lambda a, b: (x0, y0 + ly * a, z0 + h * b), (-1, 0, 0)), (ny, nz, lambda a, b: (x1, y0 + ly * a, z0 + h * b), (1, 0, 0)), (nx, ny, lambda a, b: (x0 + lx * a, y0 + ly * b, z0 + h), (0, 0, 1))):
        flaechen([tuple(np.array(F(i / n, j / m)) + (w(), w(), w())) for j in range(m + 1) for i in range(n + 1)], [(j * (n + 1) + i, j * (n + 1) + i + 1, (j + 1) * (n + 1) + i + 1, (j + 1) * (n + 1) + i) for j in range(m) for i in range(n)], s, 0, v)


# ---------------------------------------------------------------- Raeume
def raum(x0, x1, y0, y1, h, boden, wand, decke="Decke", taefel=None, w=None, offen=(), fuss="Nussholz", sims="Lack_Creme", waende="lrhv", dicht=True):
    """Begehbares Zimmer. taefel: (Hoehe, Stoff) fuer den unteren Teil der Waende. w: Vorderwand, deren Oeffnungen auch innen offen sind.
    offen: Durchgaenge (seite, von, bis, hoch, form) mit seite l, r, h, v. waende: welche gezeichnet werden. dicht: Waende sind Hindernisse"""
    decke = {"Lack_Creme": "Putz_Creme", "Lack_Schwarz": "Putz_Schwarz", "Lack_Weiss": "Putz_Weiss"}.get(decke, decke)
    with teil("innen"):
        Z.G.raeume.append((*_kiste(x0, x1, y0, y1), h)); decke or Z.G.himmel.add(len(Z.G.raeume) - 1); eck = [(x0, y0), (x1, y0), (x1, y1), (x0, y1)]
        if boden: flaechen([(a, b, 0) for a, b in eck], [(0, 1, 2, 3)], boden, 0, (0, 0, 1))
        if boden and w:  # Schwelle: Unter der Tuer reichte der Boden nur bis zur Innenwand, davor sah man einen schwarzen Streifen
            for q in w.loch:
                if q["durch"] and q["z0"] < .02 and q["x1"] > x0 and q["x0"] < x1: k(max(q["x0"], x0), min(q["x1"], x1), .0, y0 + .012, -.06, .006, boden)
        if boden and "v" not in waende and 0 < y0 < .7: k(x0, x1, .0, y0 + .012, -.06, .006, boden)  # offenes Tor ohne Innenwand
        if boden:  # ebenso in Durchgaengen zwischen zwei Zimmern: die Mauer dazwischen hat sonst keinen Boden. Knapp tiefer, damit nichts flimmert
            for q in offen: d = .5; k(*{"l": (x0 - d, x0, q[1], q[2]), "r": (x1, x1 + d, q[1], q[2]), "h": (q[1], q[2], y1, y1 + d), "v": (q[1], q[2], y0 - d, y0)}[q[0]], -.06, -.004, boden)
        if decke: flaechen([(a, b, h) for a, b in eck], [(0, 1, 2, 3)], decke, 0, (0, 0, -1))
        for sd, a0, a1, ebene, t, n in (("l", y0, y1, "yz", x0, 1), ("r", y0, y1, "yz", x1, -1), ("h", x0, x1, "xz", y1, -1), ("v", x0, x1, "xz", y0, 1)):
            if sd not in waende: continue
            W = Wand(a0, a1, h, wand)
            for q in offen:
                if q[0] == sd: W.loch_(q[1], q[2], 0, q[3], q[4] if len(q) > 4 else "eckig")
            if sd == "v" and w: W.loch += [q for q in w.loch if q["durch"] and q["x1"] > x0 and q["x0"] < x1]
            for u0, u1, st in (((0, taefel[0], taefel[1]), (taefel[0], h, wand)) if taefel else ((0, h, wand),)): 
                for b0, b1 in stuecke(W, a0, a1, u0, u1): u, l = schneid(W, b0, b1, u0, u1); platte(u, t, t, st, ebene, l, hinten=n > 0, vorn=n < 0)
            def leiste(art, z_, st, treffer):
                a = a0
                for b, c in sorted((q["x0"], q["x1"]) for q in W.loch if treffer(q)) + [(a1, a1)]:
                    b, c = max(a0, b), min(a1, c)
                    if b - a > .06: zug(SIMS[art], {"l": [(x0, b), (x0, a)][::-1], "r": [(x1, b), (x1, a)], "h": [(b, y1), (a, y1)][::-1], "v": [(b, y0), (a, y0)]}[sd] if False else innen_([(t, a), (t, b)] if ebene == "yz" else [(a, t), (b, t)], sd), z_, st)
                    a = max(a, c)
            if fuss: leiste("fuss", 0, fuss, lambda q: q["z0"] < .14)
            if sims: leiste("decke", h - .18, sims, lambda q: q["z1"] > h - .18)
            if taefel: leiste("klein", taefel[0] - .08, taefel[1], lambda q: q["z0"] < taefel[0] + .08 and q["z1"] > taefel[0] - .08)
            if dicht and sd != "v" or (dicht and not w):  # Innenwaende sind fest, wo keine Luecke ist
                a = a0
                for b, c in sorted((q["x0"], q["x1"]) for q in W.loch if q["z0"] < .2) + [(a1, a1)]:
                    d = -.12 if n > 0 else .12
                    if b - a > .02: stoss(*((min(t, t + d), max(t, t + d), a, b) if ebene == "yz" else (a, b, min(t, t + d), max(t, t + d))), 0, h)
                    a = c
        for q in offen: d = .5; Z.G.gaenge.append(_kiste(*{"l": (x0 - d, x0 + .1, q[1], q[2]), "r": (x1 - .1, x1 + d, q[1], q[2]), "h": (q[1], q[2], y1 - .1, y1 + d), "v": (q[1], q[2], y0 - d, y0 + .1)}[q[0]]))


def innen_(p, sd):
    """Weg so herum, dass die Leiste in den Raum zeigt (zug: nach rechts vom Weg)"""
    (a, b), (c, d) = p; soll = {"l": (1, 0), "r": (-1, 0), "h": (0, -1), "v": (0, 1)}[sd]; return p if (d - b) * soll[0] - (c - a) * soll[1] > 0 else p[::-1]


def stuecke(W, a0, a1, z0, z1):
    """Teilt einen Wandstreifen an Oeffnungen, die ganz hindurchgehen. Sonst bliebe oben ein haarfeiner Faden quer ueber der Tuer stehen"""
    aus, a = [], a0
    for q in sorted((q for q in W.loch if q["z0"] <= z0 + 1e-6 and q["z1"] > z1 - 1e-6), key=lambda q: q["x0"]):
        if min(b for _, b in q["p"] if b > z0 + 1e-4) < z1 - 1e-4: continue  # Rundbogen, der erst im Streifen ansetzt
        if q["x0"] - a > .001: aus.append((a, q["x0"]))
        a = max(a, q["x1"])
    return aus + ([(a, a1)] if a1 - a > .001 else [])


def schneid(W, a0, a1, z0, z1):
    """Streifen einer Wand zwischen zwei Hoehen mit den Oeffnungen darin. Fenster, die oben hinausragen, werden eine Kerbe. Nur Rundboegen, die mitten im Streifen ansetzen, behalten eine haarfeine Bruecke"""
    fuss, l, kerbe = [], [], []
    for q in W.loch:
        if q["z1"] <= z0 + 1e-6 or q["z0"] >= z1 - 1e-6 or q["x1"] <= a0 + 1e-6 or q["x0"] >= a1 - 1e-6: continue
        p = [(min(max(a, a0 + .001), a1 - .001), min(b, z1 - .002)) for a, b in q["p"]]
        if q["z0"] <= z0 + 1e-6: x = spanne(q["p"], z_=z0 + 1e-4); fuss.append([(max(x[0], a0 + .001), z0)] + [(a, b) for a, b in p if b > z0 + 1e-4] + [(min(x[1], a1 - .001), z0)])
        elif q["z1"] > z1 - 1e-6 and len(unten := [a for a, b in q["p"] if b < z1 - 1e-4]) == 2 and min(unten) > a0 + .001 and max(unten) < a1 - .001:
            kerbe += [(max(unten), z1), (max(unten), q["z0"]), (min(unten), q["z0"]), (min(unten), z1)]
        else: l.append(p)
    kerbe = [e for i in sorted(range(0, len(kerbe), 4), key=lambda i: -kerbe[i][0]) for e in kerbe[i:i + 4]]; u = [(a0, z0)]
    for c in sorted(fuss, key=lambda c: c[0][0]): u += c
    return u + [(a1, z0), (a1, z1)] + kerbe + [(a0, z1)], l


def gang(x0, x1, y0, y1): Z.G.gaenge.append(_kiste(x0, x1, y0, y1))


def licht(x, y, z_, farbe="warm", kraft=1., weite=7.):
    """Echte Lampe im Raum. farbe: warm, gold, weiss, kalt, rot, blau, gruen, pink, lila, tuerkis"""
    if farbe in ("warm", "gold", "weiss", "kalt"): kraft *= 1.25 * max(1., z_ / 2.8) ** 1.4  # hohe Saele brauchen mehr, sonst bleibt der Boden dunkel
    Z.G.lichter.append((*ort_(x, y, z_), farbe, kraft, max(weite, z_ * 2.1 + 1.5)))


def sitz(x, y, blick, h=.47, wer="frei", tut=""):
    """Platz zum Hinsetzen. blick: Grad, 0 = nach rechts, 90 = nach hinten, -90 = zur Strasse. wer: frei (Spieler) oder gast"""
    X, Y, _ = ort_(x, y); Z.G.sitze.append(dict(x=X, y=Y, h=h, blick=blick_(blick), wer=wer, tut=tut))


def mensch(x, y, blick, art="gast", tut="steht", wer=""):
    """Jemand, der hier steht. art: personal oder gast, tut: steht, redet, raucht, putzt, tippt, spielt, tanzt, schreibt, schaut, arbeitet, singt"""
    X, Y, _ = ort_(x, y); Z.G.leute.append(dict(x=X, y=Y, blick=blick_(blick), art=art, tut=tut, wer=wer))


def tun(x, y, blick, art, text, sagt="", sitzt=False, h=.47):
    """Eine kleine Sache zum Tun. art: sitzen, trinken, ansehen, hoeren. text: Hinweis ohne Taste, sagt: Untertitel danach"""
    X, Y, _ = ort_(x, y); Z.G.tun.append(dict(x=X, y=Y, blick=blick_(blick), art=art, text=text, sagt=sagt, sitzt=sitzt, h=h))


def theke_platz(x, y, blick=90., tief=1.4, wer=""):
    """Hier wird bedient: der Kunde steht bei x, y und schaut nach blick, die Bedienung gegenueber"""
    X, Y, _ = ort_(x, y); Z.G.theke = (X, Y, blick_(blick)); a = math.radians(blick); mensch(x + math.cos(a) * tief, y + math.sin(a) * tief, blick + 180, "personal", "bedient", wer)


def auslage(x, y, z_, blick=-90., neig=0.):
    """Platz fuer eine Ware, die man kaufen kann. blick: von wo aus man sie ansieht"""
    Z.G.regale.append((*ort_(x, y, z_), blick_(blick), neig))


BAUER, MASSE = {}, {}


def moebel(name, x, y, dreh=0., z_=0., gross=1., fest=True):
    """Ein Stueck, das es nur einmal als Modell gibt und das oft dasteht (Tools/orte_moebel.py oder SM_Laden_*). Vorn ist -y, dreh in Grad"""
    Z.G.moebel.append((name, *ort_(x, y, z_), blick_(dreh), gross * LAGE[-1].to_scale().x, Z.teil == "haus"))
    if fest and z_ < 1.2:
        m = masse(name); a = math.radians(dreh); p = [(q * math.cos(a) - r * math.sin(a), q * math.sin(a) + r * math.cos(a)) for q in (m[0] * gross, m[1] * gross) for r in (m[2] * gross, m[3] * gross)]; kn = 0. if abs(math.sin(2 * a)) < .02 else .12
        stoss(x + min(q[0] for q in p) + kn, x + max(q[0] for q in p) - kn, y + min(q[1] for q in p) + kn, y + max(q[1] for q in p) - kn, z_, z_ + m[5] * gross)


# fertige Modelle aus Rohdaten/Modelle: halbe Breite, halbe Tiefe, Hoehe. Wagen zeigen wie alle Moebel mit der Schnauze nach -y
FERTIG = {**{n: (.97, 2.5, 1.45) for n in ("Limousine", "Coupe", "Roadster", "Lieferwagen", "Staatskarosse", "Taxi", "Polizei")}, "Fahrrad": (.9, .3, 1.1), "Grab_Kreuz": (.5, .3, 1.3), "Grab_Rund": (.5, .3, 1.1), "Grab_Stele": (.5, .3, 1.6), "Automat": (.5, .5, 1.8), "Tonne": (.4, .4, 1.), "Bank": (.9, .4, .9), "Vitrine": (.6, .4, 1.2), "Telefon": (.5, .5, 2.3)}
WAGEN = ("Limousine", "Coupe", "Roadster", "Lieferwagen", "Staatskarosse", "Taxi", "Polizei")


def zeichne(name): BAUER[name]() if name in BAUER else fremd(L.TEILE[name[6:]] if name.startswith("Laden_") else Q.TEILE[name])


def masse(name):
    if name in FERTIG: a, b, c = FERTIG[name]; return (-a, a, -b, b, 0., c)
    if name not in MASSE:
        alt = Z.G, Z.teil, LAGE[:]; b = neu("_" + name); zeichne(name); P = np.concatenate([p.reshape(-1, 3) for p, _, _ in b.netze["haus"]]); a, c = P.min(0), P.max(0); MASSE[name] = tuple(float(q) for q in (a[0], c[0], a[1], c[1], a[2], c[2])); Z.G, Z.teil, LAGE[:] = alt
    return MASSE[name]


def netz_fertig(name, liste, umdrehen=True):
    """Alle Teile zu einem Netz. umdrehen: um 180 Grad fuer das Spiel"""
    P = np.concatenate([p for p, _, _ in liste]); N = np.concatenate([n for _, n, _ in liste]); M = np.array([x for p, _, s in liste for x in ([s] * len(p) if isinstance(s, str) else s)], dtype=object)
    if umdrehen: P, N = P * (-1, -1, 1), N * (-1, -1, 1)
    alle = sorted(set(M)); nr = {s: i for i, s in enumerate(alle)}; return A.ins_netz(name, P, N, np.array([nr[x] for x in M]), alle)
