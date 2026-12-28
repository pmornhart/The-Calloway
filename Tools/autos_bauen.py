"""Baut die Wagen des Spiels (Spielzeit 2015), vollstaendig eigene Entwuerfe ohne echte Marken, mit Blender (bpy).

Aufruf: python Tools/autos_bauen.py zielordner wagen [bild|nurbild] [vorn|hinten|seite|nah]
Front zeigt nach +X, die Raeder stehen auf Hoehe 0, Masse in Metern. Das Rad ist ein eigenes Modell, damit es sich drehen kann.

So entsteht eine Karosserie: Kurven fuer Dachlinie, Haube, Breite, Bug und Heck ergeben eine glatte Flaeche F(x,y,z) = 0.
Darauf legt sich ein Netz, das an Kanten von selbst feiner wird. Fenster, Lampen, Fugen und Radlaeufe werden genau auf ihrer
Linie hineingeschnitten (schneide), danach vertieft (fertig). Die Normalen kommen aus der Flaeche selbst, deshalb spiegelt der Lack sauber.
"""
import math, os, sys
import bpy, bmesh
import numpy as np
from mathutils import Vector, Matrix, Euler

STOFFE = {  # Name: Grundfarbe, Metall, Rauheit (nur fuer die Vorschau, im Spiel kommen die Materialien aus calloway_einrichten.py)
    "Lack": ((.012, .014, .02), .3, .16), "Lack2": ((.55, .54, .5), .1, .2), "Chrom": ((.75, .75, .77), 1, .12), "Gummi": ((.012, .012, .012), 0, .75),
    **{"Scheibe" + q: ((.006, .008, .011), 0, .03) for q in ("", "Vorn", "Hinten", "Rechts", "RechtsHinten", "LinksHinten", "Tuer")}, "Leder": ((.09, .03, .015), 0, .5), "Dunkel": ((.01, .01, .011), 0, .55), "Glanz": ((.004, .004, .005), 0, .06), "Felge": ((.36, .36, .38), 1, .26),
    "Led": ((1, 1, 1), 0, .1), "Lampe": ((1, .9, .75), 0, .1), "Ruecklicht": ((.45, .004, .008), 0, .15), "Blaulicht": ((.02, .08, .6), 0, .15), "Taxischild": ((.9, .6, .12), 0, .4),
    "Stahl": ((.09, .09, .1), 1, .3), "Holz": ((.14, .06, .025), 0, .35), "Laternenlicht": ((1, .85, .62), 0, .3), "NeonRot": ((.9, .03, .08), 0, .4), "NeonBlau": ((.05, .25, 1), 0, .4),
    "Innen": ((.05, .045, .04), 0, .9), "Radkasten": ((.01, .01, .011), 0, .55), "Kennzeichen": ((.62, .62, .6), 0, .4),
    "Blinker": ((.75, .24, .01), 0, .2), "BlinkerL": ((.75, .24, .01), 0, .2), "BlinkerR": ((.75, .24, .01), 0, .2),
}
R, SPUR = .375, .74
TIEF, DICK, TUER = .44, .035, .055  # Innenwand der Radhaeuser, Blech samt Verkleidung, Dicke der Tuer
MAT = {}
ZAEHL = 0


def stoff(n):
    if n not in MAT:
        m = MAT[n] = bpy.data.materials.new(n); m.use_nodes = True
        b = next(k for k in m.node_tree.nodes if k.type == "BSDF_PRINCIPLED"); f, me, ra = STOFFE[n]
        b.inputs["Base Color"].default_value = (*f, 1); b.inputs["Metallic"].default_value = me; b.inputs["Roughness"].default_value = ra
        if n.startswith("Scheibe"): b.inputs["Alpha"].default_value = .55
        if n.startswith("Lack"): b.inputs["Coat Weight"].default_value = 1
        if n in ("Led", "Lampe", "Ruecklicht", "Taxischild", "Blaulicht") or n.startswith("Blinker"): b.inputs["Emission Color"].default_value = (*f, 1); b.inputs["Emission Strength"].default_value = {"Led": 5, "Lampe": 2.5, "Ruecklicht": .8}.get(n, 1.2)
    return MAT[n]


# ---------------------------------------------------------------- Flaeche
def kurve(punkte, weich=.06):
    """Weiche Kurve durch Stuetzpunkte: gerade verbinden, dann mit einer Glocke glaetten. Schwingt nie ueber."""
    p = sorted(punkte); a, e, d = p[0][0] - 1.2, p[-1][0] + 1.2, .004
    x = np.arange(a, e, d); y = np.interp(x, [q[0] for q in p], [q[1] for q in p])
    if weich:
        # an den Enden gerade weiterfuehren, sonst knickt die Glaettung dort ab
        l, r = x < p[0][0], x > p[-1][0]; m0 = (p[1][1] - p[0][1]) / (p[1][0] - p[0][0]); m1 = (p[-1][1] - p[-2][1]) / (p[-1][0] - p[-2][0])
        y[l] = p[0][1] + (x[l] - p[0][0]) * m0; y[r] = p[-1][1] + (x[r] - p[-1][0]) * m1
        n = int(3 * weich / d); g = np.exp(-.5 * (np.arange(-n, n + 1) * d / weich) ** 2); g /= g.sum()
        y = np.convolve(np.pad(y, n, mode="edge"), g, "valid")
    ab = np.gradient(y, d)
    f = lambda t: np.interp(t, x, y); f.ab = lambda t: np.interp(t, x, ab)
    return f


def rund(a, b, r):
    """Schnittmenge zweier Koerper mit runder Kante"""
    return np.minimum(-r, np.maximum(a, b)) + np.hypot(np.maximum(a + r, 0), np.maximum(b + r, 0))


class Flaeche:
    def __init__(s, k):
        s.k = k
        for n, w in (("haube", .07), ("dach", .09), ("breit", .16), ("kabine", .18), ("bug", .05), ("heckl", .035), ("bugplan", .07), ("heckplan", .07), ("seite", .06), ("boden", .10)): setattr(s, n, kurve(k[n], k.get("w_" + n, w)))
        s.vorn, s.hint, s.xf, s.xr = k["vorn"], k["hinten"], k["xf"], k["xr"]

    def breite(s, x, z):
        k = s.k; T = s.haube(x); h = (z - .19) / (T - .19 - k.get("woelb", .07))
        W = s.breit(x) - s.seite(h)
        c = k.get("kante")
        if c:  # Lichtkante: darueber faellt die Flanke nach innen
            zc = c[0] + c[1] * x; t = (z - zc) / c[3]; W = W - c[2] * c[3] * np.logaddexp(0, t) + c[2] * .5 * c[3] * np.logaddexp(0, t - 6)
        for xa in (s.vorn, s.hint):
            q = np.hypot(x - xa, z - R); W = W + k.get("backe", .03) * np.exp(-((q - .42) / .17) ** 2) + k.get("lippe", .006) * np.exp(-((q - .435) / .022) ** 2)
        if "schulter" in k: a, b, c = k["schulter"]; W = W + a * np.exp(-((x - b) / c) ** 2) * np.clip(h, 0, 1)
        m = k.get("mulde", .012); W = W - m * np.exp(-((z - .40) / .10) ** 2) * np.exp(-((x - (s.vorn + s.hint) / 2) / .75) ** 4)
        return W

    def G(s, x, z): k = s.k; q = z - k["gurt"]; return s.kabine(x) - k.get("kipp", .40) * q - k.get("kipp2", .18) * np.maximum(q, 0) ** 2

    def R_(s, x, y):
        k = s.k; m = np.tanh((x - k.get("mitte", -.4)) / .45); q = (y / .7) ** 2
        return x + (k.get("bogen", .11) * np.maximum(m, 0) - k.get("bogenh", .09) * np.maximum(-m, 0)) * q, q

    def deck(s, x, y): return s.haube(x) - s.k.get("woelb", .07) * (y / .85) ** 2

    def F(s, p):
        k = s.k; x, y, z = p[:, 0], np.abs(p[:, 1]), p[:, 2]
        seite = (y - s.breite(x, z)) * .96
        oben = (z - s.deck(x, y)) / np.sqrt(1 + s.haube.ab(x) ** 2)
        for xa, a, w in k.get("huegel", ()): oben = oben - a * np.exp(-((x - xa) / w) ** 2 - ((y - .74) / .20) ** 2)  # Kotfluegel ueber dem Rad
        if "sicke" in k:  # zwei Kanten auf der Haube
            a, b, c = k["sicke"]; oben = oben - a * np.exp(-((y - b - c * (s.xf - x)) / .05) ** 2) * np.clip((x - k["scheibe"] + .1) / .4, 0, 1)
        vorn = (x - (s.xf - s.bugplan(y) - s.bug(z))) / np.sqrt(1 + s.bugplan.ab(y) ** 2 + s.bug.ab(z) ** 2)
        hint = ((s.xr + s.heckplan(y) + s.heckl(z)) - x) / np.sqrt(1 + s.heckplan.ab(y) ** 2 + s.heckl.ab(z) ** 2)
        u = rund(seite, oben, k.get("rs", .05)); u = rund(u, vorn, k.get("rv", .06)); u = rund(u, hint, k.get("rh", .035)); u = rund(u, s.boden(x) - z, .05)
        xx, q = s.R_(x, y); dach = (z - (s.dach(xx) - k.get("dachw", .035) * q)) / np.sqrt(1 + s.dach.ab(xx) ** 2)
        kab = rund((y - s.G(x, z)) * .93, dach, k.get("rd", .06))
        if k.get("ende"): kab = rund(kab, ((s.xr + k["ende"][0] + s.heckplan(y) + k["ende"][1] * (z - 1.0)) - x) * k.get("ende3", .9), k["ende"][2])
        kab = rund(np.maximum(kab, k["gurt"] - .30 - z), hint + k.get("ragt", .03), .03)  # die Kabine ragt nie hinten aus dem Heck
        return -rund(-u, -kab, k.get("rk", .03))

    def grad(s, p, h=.0012):
        g = np.stack([s.F(p + np.eye(3)[i] * h) - s.F(p - np.eye(3)[i] * h) for i in range(3)], 1) / (2 * h)
        g[np.abs(p[:, 1]) < 1e-7, 1] = 0
        return g

    def normal(s, p): g = s.grad(p); return g / np.maximum(np.linalg.norm(g, axis=1, keepdims=True), 1e-9)

    def auf(s, p, n=3):
        """Punkte auf die Flaeche ziehen"""
        for _ in range(n):
            g = s.grad(p); d = s.F(p)[:, None] * g / np.maximum((g * g).sum(1, keepdims=True), .04); l = np.linalg.norm(d, axis=1, keepdims=True); p = p - d * np.minimum(1, .02 / np.maximum(l, 1e-9))
        return p

    def strahl(s, o, d, weit=2.0):
        """Erster Austritt aus dem Koerper auf dem Weg von innen nach aussen"""
        o, d = np.broadcast_arrays(np.asarray(o, float), np.asarray(d, float)); n = len(d); a, b = np.zeros(n), np.full(n, weit)
        t = np.linspace(0, weit, 90); innen = np.stack([s.F(o + d * q) < 0 for q in t], 1); erst = np.argmin(innen, 1); a, b = t[np.maximum(erst - 1, 0)], t[erst]
        for _ in range(22):
            m = (a + b) / 2; i = s.F(o + d * m[:, None]) < 0; a, b = np.where(i, m, a), np.where(i, b, m)
        return o + d * ((a + b) / 2)[:, None]

    def y(s, x, z): return s.strahl(np.array([[x, 0, z]]), np.array([[0, 1., 0]]))[0][1]
    def z(s, x, y): return s.strahl(np.array([[x, y, .55]]), np.array([[0, 0, 1.]]))[0][2]


# ---------------------------------------------------------------- Netz
def vieleck(p, ecken):
    """Abstand zu einem Vieleck, innen negativ"""
    e = np.asarray(ecken, float); d = np.full(len(p), 1e9); w = np.zeros(len(p), bool)
    for a, b in zip(e, np.roll(e, -1, 0)):
        ab, ap = b - a, p - a; t = np.clip(ap @ ab / max(ab @ ab, 1e-12), 0, 1); d = np.minimum(d, np.linalg.norm(ap - t[:, None] * ab, axis=1))
        q = (a[1] > p[:, 1]) != (b[1] > p[:, 1]); w ^= q & (p[:, 0] < (b[0] - a[0]) * (p[:, 1] - a[1]) / (b[1] - a[1] if b[1] != a[1] else 1e-12) + a[0])
    return np.where(w, -d, d)


def zug(p, punkte):
    e = np.asarray(punkte, float); d = np.full(len(p), 1e9)
    for a, b in zip(e[:-1], e[1:]):
        ab, ap = b - a, p - a; t = np.clip(ap @ ab / max(ab @ ab, 1e-12), 0, 1); d = np.minimum(d, np.linalg.norm(ap - t[:, None] * ab, axis=1))
    return d


def ecken_rund(e, r=.03, n=5):
    """Ecken eines Vielecks abrunden"""
    e = [np.array(q[:2], float) for q in e]; aus = []
    for i, b in enumerate(e):
        a, c = e[i - 1], e[(i + 1) % len(e)]; u, v = a - b, c - b; lu, lv = np.linalg.norm(u), np.linalg.norm(v); q = min(r, lu * .48, lv * .48); p0, p1 = b + u / lu * q, b + v / lv * q
        aus += [(1 - t) ** 2 * p0 + 2 * t * (1 - t) * b + t * t * p1 for t in np.linspace(0, 1, n)]
    return aus


def glatt(p, n=8):
    """Weicher Linienzug durch Punkte (Catmull-Rom)"""
    p = [np.array(q, float) for q in p]; q = [2 * p[0] - p[1]] + p + [2 * p[-1] - p[-2]]; aus = []
    for i in range(1, len(q) - 2):
        a, b, c, d = q[i - 1:i + 3]
        aus += [.5 * (2 * b + (c - a) * t + (2 * a - 5 * b + 4 * c - d) * t * t + (3 * b - a - 3 * c + d) * t ** 3) for t in np.linspace(0, 1, n, endpoint=False)]
    return aus + [p[-1]]


class Netz:
    """Halbe Karosserie (y >= 0): Punkte V, Dreiecke T, je Dreieck Stoff M und Bereich B"""
    def __init__(s, f, nq=42, dx=.062):
        s.f = f; k = f.k; za = k.get("achse", .58); a, b = f.xr + .62, f.xf - .62; st = [(x, 0.) for x in np.linspace(a, b, int((b - a) / dx))]
        nf = 17 if nq > 35 else 10; st = [(a, -q) for q in np.linspace(math.pi / 2, 0, nf, endpoint=False)[1:]] + st + [(b, q) for q in np.linspace(math.pi / 2, 0, nf, endpoint=False)[1:]][::-1]
        th = np.linspace(-math.pi / 2, math.pi / 2, 260); P = []
        for x, q in st:
            d = np.stack([np.full_like(th, math.sin(q)), math.cos(q) * np.cos(th), math.cos(q) * np.sin(th)], 1); d[[0, -1], 1] = 0
            P.append(f.strahl(np.array([[x, 0, za]]), d, 2.2))
        P = np.array(P); L = np.linalg.norm(np.diff(P, axis=1), axis=2); u = np.diff(P, axis=1) / np.maximum(L, 1e-9)[..., None]; k2 = np.zeros(L.shape); k2[:, 1:] = np.arccos(np.clip((u[:, 1:] * u[:, :-1]).sum(2), -1, 1)); g = L + .05 * k2
        c = np.concatenate([np.zeros((len(P), 1)), np.cumsum(g, 1)], 1); c /= c[:, -1:]
        for _ in range(12): c[1:-1] = (c[:-2] + 2 * c[1:-1] + c[2:]) / 4
        Q = np.array([[np.interp(np.linspace(0, 1, nq), c[i], P[i, :, j]) for j in range(3)] for i in range(len(P))]).transpose(0, 2, 1); m, n = Q.shape[:2]
        pole = f.strahl(np.array([[a, 0, za], [b, 0, za]]), np.array([[-1., 0, 0], [1., 0, 0]]), 2.2); s.V = np.concatenate([Q.reshape(-1, 3), pole]); T = []
        i, j = np.meshgrid(np.arange(m - 1), np.arange(n - 1), indexing="ij"); i, j = i.ravel(), j.ravel(); q = np.stack([i * n + j, (i + 1) * n + j, (i + 1) * n + j + 1, i * n + j + 1], 1)
        w = ((i + j) % 2 == 0)[:, None]; T = np.concatenate([np.where(w, q[:, [0, 1, 2]], q[:, [0, 1, 3]]), np.where(w, q[:, [0, 2, 3]], q[:, [1, 2, 3]])]); j = np.arange(n - 1)
        s.T = np.concatenate([T, np.stack([np.full(n - 1, m * n), j, j + 1], 1), np.stack([np.full(n - 1, m * n + 1), (m - 1) * n + j + 1, (m - 1) * n + j], 1)])
        s.M = np.zeros(len(s.T), int); s.B = np.zeros(len(s.T), int); s.D = np.zeros(len(s.T), bool); s.fest = np.abs(s.V[:, 1]) < 1e-6; s.V[s.fest, 1] = 0; s.V = f.auf(s.V); s.zu = []; s.tiefe = {0: (0, 0)}; s.stoffe = ["Lack"]

    def kanten(s):
        e = np.sort(np.concatenate([s.T[:, [0, 1]], s.T[:, [1, 2]], s.T[:, [2, 0]]]), 1); u, inv = np.unique(e[:, 0] * 10000000 + e[:, 1], return_inverse=True)
        return np.stack([u // 10000000, u % 10000000], 1), inv.reshape(3, -1).T

    def teile(s, E, K, wahl, P):
        """Kanten mit wahl bei P teilen, Nachbarn bleiben lueckenlos"""
        neu = np.full(len(E), -1); neu[wahl] = len(s.V) + np.arange(wahl.sum()); s.V = np.concatenate([s.V, P]); s.fest = np.concatenate([s.fest, np.zeros(len(P), bool)])
        m = neu[K]; z = (m >= 0).sum(1); T, M, B, D = [s.T[z == 0]], [s.M[z == 0]], [s.B[z == 0]], [s.D[z == 0]]
        def dazu(t, w): T.append(np.array(t).reshape(-1, 3)); M.append(np.repeat(s.M[w][None], len(t), 0).ravel()); B.append(np.repeat(s.B[w][None], len(t), 0).ravel()); D.append(np.repeat(s.D[w][None], len(t), 0).ravel())
        for i in range(3):
            a, b, c = i, (i + 1) % 3, (i + 2) % 3
            w = (z == 1) & (m[:, a] >= 0); t, n = s.T[w], m[w]; dazu([np.stack([t[:, a], n[:, a], t[:, c]], 1), np.stack([n[:, a], t[:, b], t[:, c]], 1)], w)
            w = (z == 2) & (m[:, a] < 0); t, n = s.T[w], m[w]  # Kante a bleibt ganz: Ecke c abschneiden, Rest ueber die kuerzere Diagonale
            kurz = (np.linalg.norm(s.V[t[:, a]] - s.V[n[:, b]], axis=1) < np.linalg.norm(s.V[t[:, b]] - s.V[n[:, c]], axis=1))[:, None]; q = [t[:, a], t[:, b], n[:, b], n[:, c]]
            dazu([np.stack([n[:, c], n[:, b], t[:, c]], 1), np.where(kurz, np.stack([q[0], q[1], q[2]], 1), np.stack([q[0], q[1], q[3]], 1)), np.where(kurz, np.stack([q[0], q[2], q[3]], 1), np.stack([q[1], q[2], q[3]], 1))], w)
        w = z == 3; t, n = s.T[w], m[w]; dazu([np.stack([t[:, 0], n[:, 0], n[:, 2]], 1), np.stack([n[:, 0], t[:, 1], n[:, 1]], 1), np.stack([n[:, 2], n[:, 1], t[:, 2]], 1), n[:, :3]], w)
        s.T, s.M, s.B, s.D = np.concatenate(T), np.concatenate(M), np.concatenate(B), np.concatenate(D)

    def feiner(s, tol=.0016, wo=None, laenge=None):
        """Kanten teilen, die zu weit neben der Flaeche liegen oder (mit laenge) zu lang sind"""
        E, K = s.kanten(); P = (s.V[E[:, 0]] + s.V[E[:, 1]]) / 2; mitte = np.abs(P[:, 1]) < 1e-9; Q = s.f.auf(P, 2); Q[mitte, 1] = 0; l = np.linalg.norm(s.V[E[:, 0]] - s.V[E[:, 1]], axis=1)
        w = ((np.linalg.norm(P - Q, axis=1) > tol) & (l > .02) | (np.linalg.norm(s.f.normal(s.V[E[:, 0]]) - s.f.normal(s.V[E[:, 1]]), axis=1) > .22) & (l > .03)) if laenge is None else (l > laenge) & wo(P)
        s.teile(E, K, w, Q[w]); s.fest[len(s.fest) - w.sum():] = mitte[w]

    def lage(s, art, P, winkel=35):
        """Punkte in der Ansicht, in der ein Umriss gezeichnet ist"""
        c, q = math.cos(math.radians(winkel)), math.sin(math.radians(winkel)); f = s.f
        if art == "seite": return P[:, [0, 2]]
        if art == "oben": return P[:, [0, 1]]
        return np.stack([P[:, 1] * c + ((f.xf - P[:, 0]) if art == "vorn" else (P[:, 0] - f.xr)) * q, P[:, 2]], 1)

    def maske(s, art, P, N):
        if art == "seite": return (N[:, 1] > .30) & (P[:, 1] > .30)
        if art == "oben": return N[:, 2] > .35
        if art == "vorn": return (P[:, 0] > s.f.xf - 1.05) & (N[:, 0] + .75 * N[:, 1] > .25)
        return (P[:, 0] < s.f.xr + .95) & (-N[:, 0] + .75 * N[:, 1] > .25)

    def linie(s, art, punkte, breit, tiefe=.006, winkel=35, stoffname="Dunkel", nur=0, wand="Dunkel"):
        """Schmale Fuge entlang eines Linienzugs: erst alle Kanten teilen, die ihn kreuzen, dann beide Raender schneiden"""
        C = s.V[s.T].mean(1); g = s.maske(art, C, s.f.normal(C)) & (s.B == nur); E, K = s.kanten(); ek = np.zeros(len(E), bool); ek[K[g].ravel()] = True
        a, b = s.lage(art, s.V[E[:, 0]], winkel), s.lage(art, s.V[E[:, 1]], winkel); t = np.full(len(E), -1.); q = np.asarray(punkte, float)
        for c, d in zip(q[:-1], q[1:]):
            u, v, w = b - a, d - c, c - a; n = u[:, 0] * v[1] - u[:, 1] * v[0]; n = np.where(np.abs(n) < 1e-12, 1e-12, n); x = (w[:, 0] * v[1] - w[:, 1] * v[0]) / n; y = (w[:, 0] * u[:, 1] - w[:, 1] * u[:, 0]) / n
            j = ek & (x > .001) & (x < .999) & (y >= 0) & (y <= 1); t[j] = x[j]
        w = t >= 0; P = s.V[E[w, 0]] + (s.V[E[w, 1]] - s.V[E[w, 0]]) * t[w][:, None]; Q = s.f.auf(P, 2); m = np.abs(P[:, 1]) < 1e-9; Q[m, 1] = 0; s.teile(E, K, w, Q); s.fest[len(s.fest) - len(Q):] = True
        return s.schneide(art, lambda p: zug(p, punkte) - breit, stoffname, tiefe, wand, winkel=winkel, fein=9., nur=nur)

    def schneide(s, art, phi, stoffname=None, tiefe=0., wand="Dunkel", fein=.016, winkel=35, wo=None, nur=None, tuer=False):
        """phi(Punkte in der Ansicht) < 0 ist innen. Schneidet die Linie phi = 0 ins Netz und gibt dem Inneren Stoff und Tiefe. nur: nur innerhalb dieses Bereichs. tuer: nur als Tuer merken."""
        f = lambda P: phi(s.lage(art, P, winkel)) if art != "raum" else phi(P)
        def gilt():
            C = s.V[s.T].mean(1); N = s.f.normal(C); w = s.maske(art, C, N) if art != "raum" else np.ones(len(C), bool)
            if wo is not None: w &= wo(C)
            if nur is not None: w &= s.B == nur
            if s.zu: w &= ~np.isin(s.B, s.zu)  # Radlaeufe bleiben Loecher
            return w
        for _ in range(3):  # in der Naehe der Linie feiner
            E, K = s.kanten(); g = gilt(); ek = np.zeros(len(E), bool); ek[K[g].ravel()] = True; a, b = s.V[E[:, 0]], s.V[E[:, 1]]; l = np.linalg.norm(a - b, axis=1); P = (a + b) / 2; w = ek & (l > fein * 1.5); d = np.full(len(E), 9.); d[w] = np.abs(f(P[w])); w &= d < np.maximum(l * .75, fein)
            if not w.any(): break
            Q = s.f.auf(P[w], 2); m = np.abs(P[w][:, 1]) < 1e-9; Q[m, 1] = 0; s.teile(E, K, w, Q); s.fest[len(s.fest) - len(Q):] = m
        E, K = s.kanten(); g = gilt(); ek = np.zeros(len(E), bool); ek[K[g].ravel()] = True; W = f(s.V); W[np.abs(W) < 1e-7] = 0
        def nullstelle(i):
            a, b = s.V[E[i, 0]], s.V[E[i, 1]]; wa = W[E[i, 0]]; u, o = np.zeros(len(i)), np.ones(len(i))
            for _ in range(16): m = (u + o) / 2; q = np.sign(f(a + (b - a) * m[:, None])) == np.sign(wa); u, o = np.where(q, m, u), np.where(q, o, m)
            return (u + o) / 2
        i = np.where(ek & (W[E[:, 0]] * W[E[:, 1]] < 0))[0]
        if len(i):  # Punkte dicht an der Linie auf sie schieben: vermeidet Splitter
            t = nullstelle(i); P = s.V[E[i, 0]] + (s.V[E[i, 1]] - s.V[E[i, 0]]) * t[:, None]; w = np.full(len(s.V), .22)
            for seite, q in ((0, t), (1, 1 - t)):
                for j in np.where(q < .22)[0]:
                    v = E[i[j], seite]
                    if not s.fest[v] and q[j] < w[v]: w[v] = q[j]; s.V[v] = P[j]; W[v] = 0
            i = np.where(ek & (W[E[:, 0]] * W[E[:, 1]] < 0))[0]
            if len(i):
                t = nullstelle(i); P = s.V[E[i, 0]] + (s.V[E[i, 1]] - s.V[E[i, 0]]) * t[:, None]; wahl = np.zeros(len(E), bool); wahl[i] = True; Q = s.f.auf(P, 2); Q[np.abs(P[:, 1]) < 1e-9, 1] = 0; s.teile(E, K, wahl, Q); W = np.concatenate([W, np.zeros(len(P))])
        s.fest |= W == 0
        inn = W[s.T]; mitte = np.where(np.abs(inn).max(1) > 0, inn.sum(1), f(s.V[s.T].mean(1))); w = gilt() & (mitte < 0) & (inn.max(1) <= 1e-9)
        if ZAEHL: print(art, stoffname, len(s.T))
        if tuer: s.D[w] = True; return
        nr = len(s.tiefe); s.tiefe[nr] = (tiefe, s.nr(wand)); s.B[w] = nr
        if stoffname: s.M[w] = s.nr(stoffname)
        return nr

    def ausduennen(s, lang=.095, krumm=.17):
        """Punkte entfernen, die nach dem Schneiden niemand mehr braucht: nie auf einer Linie, nie wo sich die Flaeche woelbt"""
        for _ in range(5):
            N = s.f.normal(s.V); T = s.T.tolist(); um = [[] for _ in s.V]
            for i, t in enumerate(T):
                for v in t: um[v].append(i)
            V, weg, gesperrt = s.V, np.zeros(len(T), bool), np.zeros(len(s.V), bool); nachbar = [set(w for i in u for w in T[i]) - {v} for v, u in enumerate(um)]
            kurz = np.array([min((np.linalg.norm(V[v] - V[w]) for w in nachbar[v]), default=9) if not s.fest[v] else 9 for v in range(len(V))])
            for v in np.argsort(kurz):
                if kurz[v] > .08: break
                if gesperrt[v] or not nachbar[v]: continue
                q = list(nachbar[v])
                if gesperrt[q].any() or len({(int(s.B[i]), int(s.M[i]), bool(s.D[i])) for i in um[v]}) > 1 or np.linalg.norm(N[q] - N[v], axis=1).max() > krumm: continue
                best, ziel = .12, -1
                for w in q:
                    if np.linalg.norm(V[q] - V[w], axis=1).max() > lang * 1.25 or len(nachbar[v] & nachbar[w]) != 2: continue
                    g = 9.
                    for i in um[v]:
                        t = T[i]
                        if w in t: continue
                        a, b, c = (V[w if x == v else x] for x in t); a0, b0, c0 = (V[x] for x in t); n = np.cross(b - a, c - a); n0 = np.cross(b0 - a0, c0 - a0); l = max((b - a) @ (b - a), (c - b) @ (c - b), (a - c) @ (a - c)); g = min(g, (np.linalg.norm(n) / l) if n @ n0 > .8 * np.linalg.norm(n) * np.linalg.norm(n0) else -1)
                    if g > best: best, ziel = g, w
                if ziel < 0: continue
                for i in um[v]:
                    if ziel in T[i]: weg[i] = True
                    else: T[i] = [ziel if x == v else x for x in T[i]]
                gesperrt[v] = True; gesperrt[q] = True
            s.T, s.M, s.B, s.D = np.array(T)[~weg], s.M[~weg], s.B[~weg], s.D[~weg]
        u, inv = np.unique(s.T, return_inverse=True); s.V, s.fest, s.T = s.V[u], s.fest[u], inv.reshape(-1, 3)

    def wenden(s):
        """Kanten drehen, bis sie laengs der Woelbung laufen statt quer: sonst reissen Spiegelungen an Knicken zackig ab"""
        N = s.weich()
        for _ in range(6):
            V = s.V; T = s.T.tolist(); wer = {}; fertig = np.zeros(len(T), bool); zahl = 0
            for i, t in enumerate(T):
                for j in range(3): wer[(t[j], t[(j + 1) % 3])] = (i, t[(j + 2) % 3])
            K = np.array([k for k in wer if k[0] < k[1] and k[::-1] in wer]); g = np.linalg.norm(N[K[:, 0]] - N[K[:, 1]], axis=1)
            for a, b in K[np.argsort(-g)].tolist():
                (i, c), (j, d) = wer[(a, b)], wer[(b, a)]
                if fertig[i] or fertig[j] or (s.B[i], s.M[i], s.D[i]) != (s.B[j], s.M[j], s.D[j]) or (c, d) in wer or (d, c) in wer: continue
                alt, neu = np.linalg.norm(N[a] - N[b]), np.linalg.norm(N[c] - N[d]); l = np.linalg.norm(V[c] - V[d])
                if alt < .04 or neu > alt * .8 or l > .115: continue
                m = N[a] + N[b]; m = m / np.linalg.norm(m); q1, q2 = np.cross(V[d] - V[a], V[c] - V[a]) @ m, np.cross(V[c] - V[b], V[d] - V[b]) @ m; q0 = np.cross(V[b] - V[a], V[c] - V[a]) @ m
                if q0 < 0: q1, q2 = -q1, -q2
                if min(q1, q2) < .10 * l * l: continue
                T[i] = [a, d, c]; T[j] = [b, c, d]; fertig[i] = fertig[j] = True; zahl += 1
            s.T = np.array(T)
            if zahl < 5: break

    def weich(s, r=.045):
        """Normalen ueber eine kleine Kugel gemittelt: haengt nicht vom Netz ab, Spiegelungen laufen deshalb glatt"""
        N = np.zeros_like(s.V); q = 1 / math.sqrt(3)
        for d in [(1, 0, 0), (-1, 0, 0), (0, 1, 0), (0, -1, 0), (0, 0, 1), (0, 0, -1)] + [(a * q, b * q, c * q) for a in (1, -1) for b in (1, -1) for c in (1, -1)]:
            for e in (r, r * .5): p = s.V + np.array(d) * e; u = p[:, 1] < 0; p[u, 1] *= -1; m = s.f.normal(p); m[u, 1] *= -1; N += m
        N[s.V[:, 1] < 1e-6, 1] = 0
        return N / np.linalg.norm(N, axis=1, keepdims=True)

    def nr(s, n):
        if n not in s.stoffe: s.stoffe.append(n)
        return s.stoffe.index(n)

    def fertig(s, loch, scheiben, innen):
        """Bereiche vertiefen, Waende einziehen, Radlaeufe oeffnen, spiegeln, auf beiden Seiten die Vordertuer ausschneiden.
        Ergibt dreimal (Punkte, Dreiecke je Ecke, Normalen je Ecke, Stoffe): Wagen, linke Tuer und rechte Tuer. innen: (groberes Netz, dessen Scheiben, wo es gilt)"""
        def ordnen(q): n = q.weich(); c = np.cross(q.V[q.T[:, 1]] - q.V[q.T[:, 0]], q.V[q.T[:, 2]] - q.V[q.T[:, 0]]); d = (c * n[q.T].sum(1)).sum(1) < 0; q.T[d] = q.T[d][:, [0, 2, 1]]; return n
        N = ordnen(s); tief = np.array([s.tiefe[i][0] for i in range(len(s.tiefe))]); IN, DU, LA = s.nr("Innen"), s.nr("Dunkel"), 0
        E = np.concatenate([s.T[:, [0, 1]], s.T[:, [1, 2]], s.T[:, [2, 0]]]); D = np.tile(np.arange(len(s.T)), 3); gegen = {(b, a): d for (a, b), d in zip(E.tolist(), D.tolist())}
        blech, tuer = ([[], [], []] for _ in range(2))  # Wagen und Tuer, beide gibt es links und gespiegelt rechts
        def dazu(ziel, p, n, m): ziel[0].append(np.asarray(p)); ziel[1].append(np.asarray(n)); ziel[2].append(np.asarray(m))
        def wand(ziel, a, b, c, d, m, beide=False):
            n = np.cross(b - a, c - a); l = np.linalg.norm(n)
            if l < 1e-12: return
            n = n / l; dazu(ziel, [(a, b, c), (a, c, d)], [(n,) * 3] * 2, [m] * 2)
            if beide is not False: a, b, c, d = (q - n * .0012 for q in (a, b, c, d)); dazu(ziel, [(c, b, a), (d, c, a)], [(-n,) * 3] * 2, [IN if beide is True else beide] * 2)
        X = s.V[s.T] - N[s.T] * tief[s.B][:, None, None]; zu = np.isin(s.B, loch); glas = np.isin(s.B, scheiben)
        for ziel, w in ((blech, ~zu & ~s.D), (tuer, ~zu & s.D)): dazu(ziel, X[w], N[s.T][w], s.M[w])
        c = np.cross(X[:, 1] - X[:, 0], X[:, 2] - X[:, 0]); schief = (c * N[s.T].sum(1)).sum(1) < .15 * 3 * np.linalg.norm(c, axis=1)  # an Knicken umgeklappte Splitter von beiden Seiten zeigen
        for ziel, w in ((blech, ~zu & ~s.D & schief), (tuer, ~zu & s.D & schief)): dazu(ziel, (X[w] - N[s.T][w] * .0008)[:, ::-1], N[s.T][w][:, ::-1], s.M[w])
        w = s.D & ~glas; dazu(tuer, (s.V[s.T[w]] - N[s.T[w]] * TUER)[:, ::-1], -N[s.T[w]][:, ::-1], np.full(w.sum(), IN)); w = s.D & glas; dazu(tuer, (X[w] - N[s.T][w] * .004)[:, ::-1], -N[s.T[w]][:, ::-1], s.M[w])  # Tuer von innen
        w = glas & ~s.D; dazu(blech, (X[w] - N[s.T][w] * .004)[:, ::-1], -N[s.T[w]][:, ::-1], s.M[w])  # Scheiben von innen
        for (a, b), d in zip(E.tolist(), D.tolist()):
            o = gegen.get((a, b))
            if o is None: continue
            bd, bo, A, B, NA, NB = s.B[d], s.B[o], s.V[a], s.V[b], N[a], N[b]
            if s.D[d] and not s.D[o]:  # Rand der Tuer und Tuerrahmen am Wagen
                t = tief[bd]; wand(tuer, B - NB * t, A - NA * t, A - NA * TUER, B - NB * TUER, DU if glas[d] else LA); wand(blech, A - NA * t, B - NB * t, B - NB * .10, A - NA * .10, LA, True)
                q = np.cross(B - A, (NA + NB) / 2); q = q / max(np.linalg.norm(q), 1e-9) * .034; ia, ib = A - NA * (DICK + .011), B - NB * (DICK + .011); wand(blech, ia, ib, ib + q + NB * .012, ia + q + NA * .012, IN, True)  # Verkleidung um die Oeffnung
            if bd == bo: continue
            z = tuer if s.D[d] else blech
            if zu[d] and not zu[o]:  # Radlauf: Blech nach innen umlegen, dann Radkasten, von beiden Seiten zu sehen
                if A[1] < TIEF + .01 and B[1] < TIEF + .01: continue
                e = lambda p, y: np.array([p[0], y, p[2]]); qa, qb = e(A, max(TIEF, A[1] - .03)), e(B, max(TIEF, B[1] - .03)); wand(blech, A, B, qb, qa, LA, LA); wand(blech, qa, qb, e(B, TIEF), e(A, TIEF), s.nr("Radkasten"), True); continue
            if zu[d] or zu[o]: continue
            if glas[d] and not glas[o]: r = TUER if z is tuer else DICK + .01; wand(z, A - NA * tief[bd], B - NB * tief[bd], B - NB * r, A - NA * r, IN, True)  # Laibung bis zur Innenhaut
            if glas[d] and not glas[o] and z is not tuer:  # Flansch deckt den Rand der Innenhaut
                q = np.cross(B - A, (NA + NB) / 2); q = q / max(np.linalg.norm(q), 1e-9) * .026; ia, ib = A - NA * (DICK + .009), B - NB * (DICK + .009); wand(z, ia, ib, ib + q + NB * .015, ia + q + NA * .015, IN, True)
            if tief[bd] > tief[bo]: wand(z, A - NA * tief[bo], B - NB * tief[bo], B - NB * tief[bd], A - NA * tief[bd], s.tiefe[bd][1])
        i, weg, frei, wo = innen; NI = ordnen(i); w = ~np.isin(i.B, weg) & wo(i.V[i.T].mean(1))  # Innenhaut mit Oeffnung fuer die Tuer
        t = i.T[w & ~i.D][:, ::-1]; dazu(blech, frei(i.V[t] - NI[t] * DICK), -NI[t], np.full(len(t), IN))
        S = np.array([1, -1, 1]); fein = lambda z: [np.concatenate(q) for q in z]; um = lambda p, n, m: ((p * S)[:, ::-1], (n * S)[:, ::-1], m); b, t = fein(blech), fein(tuer)
        return [np.concatenate(q) for q in zip(b, um(*b))], t, um(*t)


def ins_netz(name, P, N, M, stoffe):
    """Dreiecke mit eigenen Normalen als Blender-Netz"""
    q = P.reshape(-1, 3); n = N.reshape(-1, 3); sch = np.round(np.concatenate([q * 20000, n * 60], 1)).astype(np.int64); _, erst, inv = np.unique(sch, axis=0, return_index=True, return_inverse=True); T = inv.reshape(-1, 3)
    ok = (T[:, 0] != T[:, 1]) & (T[:, 1] != T[:, 2]) & (T[:, 0] != T[:, 2]); T, M = T[ok], M[ok]; V, VN = q[erst], n[erst]
    me = bpy.data.meshes.new(name); me.from_pydata(V.tolist(), [], T.tolist())
    for s in stoffe: me.materials.append(stoff(s))
    me.polygons.foreach_set("material_index", M.astype(np.int32)); me.polygons.foreach_set("use_smooth", np.ones(len(T), bool)); me.update()
    if len(me.polygons) == len(T): me.normals_split_custom_set(VN[T].reshape(-1, 3).tolist())
    o = bpy.data.objects.new(name, me); bpy.context.scene.collection.objects.link(o)
    return o


# ---------------------------------------------------------------- Die sieben Wagen
def spiegelbild(p): return [tuple(q) for q in p if q[0]] + [(-a, b) for a, b in reversed(p) if a]


SEITE = [(-.2, .10), (0, .062), (.12, .030), (.35, .004), (.55, 0), (.75, .008), (.92, .026), (1.05, .05), (1.3, .1)]
BUG = [(.05, .20), (.17, .10), (.30, .025), (.42, 0), (.56, .008), (.68, .04), (.78, .10), (.90, .2)]
HECK = [(.05, .22), (.17, .13), (.32, .05), (.48, .012), (.60, .0), (.78, .015), (.92, .03), (1.05, .06), (1.5, .2)]
PLAN = [(0, 0), (.25, .008), (.5, .042), (.68, .10), (.80, .18), (.90, .32), (1.0, .55)]
PLANH = [(0, 0), (.3, .006), (.55, .03), (.72, .07), (.83, .13), (.92, .26), (1.0, .45)]
WAGEN = {
    # Grosse Limousine
    "Limousine": dict(vorn=1.62, hinten=-1.50, xf=2.50, xr=-2.70, gurt=1.0, scheibe=1.02, kipp=.36, rs=.055, backe=.022, kante=(.80, -.014, .26, .055), sicke=(.010, .48, .06), mitte=-.5,
        haube=[(-2.72, .99), (-2.45, 1.045), (-2.0, 1.055), (-1.0, 1.03), (.4, 1.01), (1.0, 1.0), (1.6, .955), (2.1, .885), (2.38, .80), (2.52, .70)],
        dach=[(-2.7, .75), (-2.25, .985), (-1.95, 1.10), (-1.28, 1.375), (-.85, 1.452), (-.35, 1.475), (.0, 1.452), (.28, 1.385), (1.08, .965), (1.5, .74)],
        breit=[(-2.75, .85), (-2.2, .905), (-1.4, .935), (0, .935), (1.5, .935), (2.1, .905), (2.6, .86)], kabine=[(-2.4, .60), (-1.8, .72), (-1.0, .80), (-.2, .815), (.5, .795), (1.2, .70)],
        bug=BUG, heckl=HECK, bugplan=PLAN, heckplan=PLANH, seite=SEITE, boden=[(-2.8, .32), (-2.2, .21), (-1.5, .175), (1.6, .17), (2.2, .175), (2.6, .20)],
        sitz=(0, 0.47, 8, 1), striche=[("hinten0", [(-.1, .872), (.42, .872)], .006, "Chrom")], bank=-.98, leder="Leder", kabende=-2.05, spiegel=(.62, 1.03), griffe=[(-.10, .835), (-1.02, .85)], griffstoff="Chrom", schild=(.76, .50), schildv=(.36, .46), schriftx=0,
        glas=dict(unten=[(-1.9, 1.045), (-.4, 1.005), (1.0, .985)], ende=(-1.78, .62), saeulen=[(-.28, -.06, .040), (-1.22, -.10, .014)], oben=.20, heckglas=(-1.40, -2.16, .09), chrom=True),
        teile=[("vorn0", spiegelbild([(0, .745), (.36, .745), (.40, .70), (.385, .52), (.33, .455), (0, .455)]), "Chrom", 0, .03, [("form", spiegelbild([(0, .728), (.348, .728), (.382, .692), (.368, .528), (.32, .472), (0, .472)]), .025, "Dunkel", .035)]),
            ("vorn", [(.44, .725), (.70, .755), (.98, .785), (1.03, .765), (.90, .665), (.70, .625), (.45, .615)], "Glanz", .006, .03, [("band", [(.46, .712), (.70, .738), (.99, .772)], .007, "Led", .003), ("band", [(.47, .630), (.70, .640), (.88, .678)], .006, "Led", .003), ("band", [(0.660, 0.682), (0.800, 0.700), (0.930, 0.728)], 0.008, "Blinker", .004)]),
            ("vorn0", spiegelbild([(0, .415), (.32, .415), (.36, .30), (0, .30)]), "Dunkel", .02, .02), ("vorn", [(.55, .40), (.93, .44), (.90, .34), (.56, .29)], "Dunkel", .03, .03),
            ("hinten", [(.42, .90), (.62, .915), (.92, .93), (1.10, .90), (1.06, .84), (.85, .795), (.42, .785)], "Ruecklicht", .003, .03, [("band", [(.44, .845), (1.03, .868)], .005, "Glanz", .004), ("band", [(0.500, 0.815), (0.800, 0.822), (0.980, 0.845)], 0.01, "Blinker", .004)]),
            ("hinten0", spiegelbild([(0, .835), (.31, .835), (.33, .69), (0, .69)]), "Lack", .018, .03, [], "Lack"),
            ("hinten0", spiegelbild([(0, .36), (.70, .37), (.76, .30), (.70, .22), (0, .22)]), "Dunkel", .01, .03)],
        fugen=[("seite", [(.93, .94), (.965, .72), (.93, .45), (.88, .36), (.70, .335), (-.10, .335), (-.24, .35), (-.27, .50), (-.285, .75), (-.28, 1.0)]), ("seite", [(-.24, .335), (-.80, .335), (-.93, .37), (-1.02, .56), (-1.13, .78), (-1.24, .90), (-1.30, 1.0)]),
            ("oben", [(.96, .70), (1.5, .725), (2.0, .70), (2.24, .60), (2.36, .38), (2.385, 0)]), ("oben", [(-2.10, .60), (-2.4, .63), (-2.62, .64)]), ("hinten0", [(.64, 1.02), (.635, .92)]), ("hinten0", [(.40, .78), (.38, .66), (.30, .635), (0, .63)]), ("vorn", [(1.0, .755), (1.12, .74), (1.30, .735)])],
        staebe=[("vorn", [.505, .553, .601, .649, .697], -.365, .365, .0075, "Chrom", -.012)], linsen=[(.60, .682, .034, -.004), (.72, .698, .030, -.004)], rohre=[(.56, .285, .045, 1.9)], zeichen=[("vorn", .795, .034), ("hinten", .955, .036)]),
    # Sportliche Limousine, vier Tueren, Fliessheck
    "Coupe": dict(vorn=1.62, hinten=-1.45, xf=2.42, xr=-2.48, gurt=.95, scheibe=.95, kipp=.42, rs=.045, backe=.040, kante=(.735, -.030, .36, .048), sicke=(.016, .40, .10), mitte=-.5, schulter=(.018, -1.45, .55),
        haube=[(-2.5, .985), (-2.36, 1.0), (-2.0, .995), (-1.2, .985), (.4, .955), (.95, .945), (1.6, .90), (2.05, .835), (2.32, .755), (2.45, .66)],
        dach=[(-2.6, .70), (-2.25, .93), (-1.95, 1.05), (-1.3, 1.265), (-.8, 1.36), (-.3, 1.395), (.05, 1.372), (.28, 1.305), (1.02, .90), (1.4, .68)],
        breit=[(-2.6, .86), (-2.1, .925), (-1.4, .955), (0, .925), (1.6, .945), (2.05, .92), (2.5, .87)], kabine=[(-2.4, .50), (-1.8, .66), (-1.0, .775), (-.2, .80), (.5, .775), (1.2, .68)],
        bug=[(.05, .16), (.17, .06), (.26, .01), (.38, 0), (.52, .02), (.62, .05), (.72, .11), (.85, .22)], heckl=[(.05, .24), (.17, .15), (.32, .06), (.46, .025), (.62, .02), (.80, .015), (.95, -.005), (1.05, .02), (1.5, .3)], bugplan=PLAN, heckplan=PLANH, seite=SEITE,
        boden=[(-2.8, .34), (-2.1, .20), (-1.5, .155), (1.6, .145), (2.2, .15), (2.6, .17)],
        sitz=(-.04, 0.42, 12, 1), striche=[("hinten0", [(-.1, .862), (.41, .862)], .009, "Glanz")], bank=-.98, leder="Dunkel", kabende=-1.95, spiegel=(.55, .985), griffe=[(-.14, .775), (-.98, .80)], schild=(.62, .50), schildv=(.40, .46),
        glas=dict(unten=[(-1.7, 1.035), (-.6, .975), (.9, .935)], ende=(-1.52, 1.0), saeulen=[(-.30, -.10, .036), (-1.12, -.15, .012)], oben=.18, heckglas=(-1.18, -2.10, .10), rund=.03),
        teile=[("vorn0", spiegelbild([(0, .640), (.40, .625), (.47, .555), (.40, .395), (.33, .335), (0, .335)]), "Glanz", 0, .03, [("form", spiegelbild([(0, .626), (.392, .611), (.452, .552), (.388, .405), (.322, .350), (0, .350)]), .025, "Dunkel", .035)]),
            ("vorn", [(.50, .640), (.74, .690), (1.02, .745), (1.08, .735), (.95, .650), (.72, .590), (.52, .580)], "Glanz", .006, .025, [("band", [(.52, .598), (.70, .606), (.92, .652), (1.03, .722)], .0075, "Led", .003), ("band", [(.70, .606), (.74, .672)], .006, "Led", .003), ("band", [(0.800, 0.665), (0.900, 0.692), (1.000, 0.720)], 0.008, "Blinker", .004)]),
            ("vorn", [(.56, .50), (.88, .53), (.96, .45), (.90, .28), (.60, .24)], "Dunkel", .045, .04), ("vorn0", spiegelbild([(0, .285), (.36, .285), (.40, .20), (0, .20)]), "Dunkel", .02, .02),
            ("hinten", [(.40, .885), (.70, .900), (1.02, .925), (1.12, .885), (.98, .845), (.80, .775), (.62, .785), (.40, .835)], "Ruecklicht", .003, .02, [("band", [(.42, .866), (.72, .872), (1.04, .895)], .005, "Glanz", .004), ("band", [(.60, .81), (.80, .80), (.95, .85)], .004, "Glanz", .004), ("band", [(0.700, 0.838), (0.840, 0.840), (1.000, 0.868)], 0.009, "Blinker", .004)]),
            ("hinten0", spiegelbild([(0, .69), (.31, .69), (.33, .55), (0, .55)]), "Lack", .016, .03, [], "Lack"),
            ("hinten0", spiegelbild([(0, .39), (.62, .41), (.78, .34), (.72, .20), (0, .20)]), "Glanz", .015, .03)],
        fugen=[("seite", [(.90, .90), (.94, .68), (.90, .42), (.84, .33), (.66, .305), (-.12, .305), (-.26, .32), (-.29, .48), (-.31, .72), (-.30, .98)]), ("seite", [(-.26, .305), (-.76, .305), (-.89, .34), (-.97, .54), (-1.08, .76), (-1.20, .89), (-1.24, 1.0)]),
            ("oben", [(.90, .68), (1.5, .70), (1.95, .665), (2.18, .55), (2.28, .30), (2.30, 0)]), ("oben", [(-2.12, .58), (-2.36, .60)]), ("hinten0", [(.60, .98), (.59, .90)]), ("hinten0", [(.52, .77), (.50, .54), (.42, .505), (0, .50)]), ("vorn", [(1.06, .71), (1.18, .70), (1.34, .70)])],
        staebe=[("vorn", [.39, .43, .47, .51, .55, .59], -.40, .40, .0045, "Glanz", -.010)], linsen=[(.615, .632, .028, -.004), (.76, .660, .026, -.004)], rohre=[(.50, .275, .046, 1.0), (.62, .280, .046, 1.0)], zeichen=[("vorn", .700, .030), ("hinten", .945, .032)]),
    # Flacher Keil mit Mittelmotor
    "Roadster": dict(vorn=1.32, hinten=-1.34, xf=2.28, xr=-2.18, gurt=.80, scheibe=1.10, kipp=.62, kipp2=.3, rs=.028, rv=.035, rd=.05, rk=.022, backe=.030, kante=(.60, -.055, .38, .08), sicke=(.012, .42, -.06), huegel=((1.36, .115, .62), (-1.34, .03, .5)), mitte=-.25, achse=.48, woelb=.05, bogen=.20, mulde=.03, schulter=(.045, -1.30, .55), dachw=.03,
        haube=[(-2.2, .90), (-1.9, .925), (-1.3, .90), (-.6, .83), (.3, .775), (.9, .785), (1.32, .775), (1.8, .68), (2.12, .56), (2.32, .46)],
        dach=[(-2.4, .80), (-1.9, .925), (-1.2, 1.035), (-.6, 1.118), (-.25, 1.135), (.08, 1.105), (1.25, .69), (1.6, .56)],
        breit=[(-2.3, .90), (-1.9, .955), (-1.3, .985), (-.5, .945), (.3, .925), (1.32, .965), (1.9, .95), (2.4, .89)], kabine=[(-2.2, .42), (-1.4, .60), (-.7, .74), (0, .765), (.6, .72), (1.3, .60)],
        bug=[(.05, .04), (.13, 0), (.20, .01), (.30, .06), (.42, .15), (.55, .30), (.8, .7)], heckl=[(.05, .26), (.17, .16), (.35, .06), (.55, .03), (.74, .02), (.88, 0), (.98, .04), (1.4, .3)], bugplan=[(0, 0), (.25, .03), (.5, .075), (.7, .135), (.82, .205), (.92, .34), (1.0, .55)], heckplan=[(0, 0), (.4, .01), (.7, .05), (.86, .11), (.95, .24), (1.05, .5)],
        seite=[(-.2, .06), (0, .035), (.15, .02), (.4, .012), (.6, 0), (.8, .01), (1.0, .03), (1.3, .08)], boden=[(-2.4, .34), (-1.9, .20), (-1.4, .125), (1.3, .115), (1.9, .12), (2.4, .14)],
        sitz=(-.12, 0.29, 22, 1), leder="Dunkel", kabende=-1.05, rueckwand=-.86, spiegel=(.55, .86), griffe=[(-.42, .66)], schild=(.44, .46), schildv=(.205, .44), lauf=.405, spiegelstoff="Glanz", schweller=.07, asaeule=.06, wisch=.02,
        glas=dict(unten=[(-1.0, .875), (-.3, .835), (.9, .775)], ende=(-.84, 1.6), saeulen=[(-.62, .5, .012)], oben=.10, rund=.02, rand=.040, hinten=.05),
        teile=[("vorn", [(.52, .545), (.78, .615), (1.04, .705), (1.10, .690), (.92, .575), (.70, .505)], "Glanz", .006, .015, [("band", [(.56, .535), (.70, .530)], .007, "Led", .003), ("band", [(.70, .530), (.80, .600)], .007, "Led", .003), ("band", [(.70, .530), (.98, .640)], .007, "Led", .003), ("band", [(0.840, 0.620), (0.940, 0.652), (1.030, 0.685)], 0.008, "Blinker", .004)]),
            ("vorn", [(.44, .40), (.84, .47), (1.02, .42), (.94, .20), (.50, .165)], "Dunkel", .06, .02), ("vorn0", spiegelbild([(0, .30), (.30, .32), (.36, .165), (0, .165)]), "Glanz", .012, .02),
            ("seite", [(-.69, .60), (-.90, .70), (-.915, .52), (-.90, .32), (-.70, .30)], "Dunkel", .018, .02),
            ("hinten0", spiegelbild([(0, .80), (.70, .81), (.82, .76), (.78, .58), (.60, .53), (0, .53)]), "Glanz", .025, .02, [("band", [(.46, .752), (.77, .757)], .010, "Ruecklicht", .012), ("band", [(.46, .700), (.765, .705)], .010, "Ruecklicht", .012), ("band", [(.46, .648), (.755, .650)], .010, "Ruecklicht", .012, ("band", [(0.480, 0.600), (0.600, 0.600), (0.720, 0.606)], 0.01, "Blinker", .004))], "Lack"),
            ("hinten0", spiegelbild([(0, .50), (.70, .48), (.84, .40), (.72, .15), (0, .15)]), "Glanz", .02, .03),
            ("oben", spiegelbild([(-1.0, .0)])[:1] + [(-1.0, .40), (-1.70, .50), (-1.78, .0), (-1.78, -.1), (-1.0, -.1)], "Glanz", .006, .03)],
        fugen=[("seite", [(.80, .74), (.86, .56), (.82, .34), (.70, .24), (-.40, .24), (-.58, .30), (-.60, .55), (-.635, .72), (-.62, .80)]), ("oben", [(1.12, .62), (1.55, .52), (1.9, .40), (1.98, 0)]), ("vorn", [(1.0, .56), (1.12, .60)])],
        staebe=[("vorn", [.235, .30], .42, .72, .006, "Glanz", -.03), ("hinten", [.585, .625, .665, .705, .745, .78], -.40, .40, .006, "Dunkel", -.010)], linsen=[(.70, .560, .024, -.004)], rohre=[(.10, .33, .062, 1.0)], zeichen=[("vorn", .445, .030)], zneig=.6),
    # Kompaktwagen mit Steilheck
    "Lieferwagen": dict(vorn=1.28, hinten=-1.36, xf=2.10, xr=-2.05, gurt=.98, scheibe=.92, kipp=.34, rs=.05, backe=.026, kante=(.79, -.02, .28, .052), sicke=(.008, .46, .08), mitte=-.6, bogenh=.05,
        haube=[(-2.2, 1.0), (-1.8, 1.02), (-1.0, 1.01), (.3, .985), (.85, .975), (1.3, .935), (1.7, .865), (1.98, .775), (2.12, .68)],
        dach=[(-2.9, .5), (-2.3, 1.10), (-2.02, 1.345), (-1.75, 1.405), (-1.1, 1.462), (-.5, 1.475), (-.1, 1.452), (.18, 1.385), (.92, .945), (1.3, .72)], ende=(.10, .62, .06),
        breit=[(-2.2, .86), (-1.8, .895), (-1.3, .915), (0, .905), (1.3, .915), (1.75, .885), (2.2, .84)], kabine=[(-2.2, .68), (-1.6, .74), (-.8, .785), (-.1, .79), (.5, .765), (1.1, .69)],
        bug=BUG, heckl=[(.05, .18), (.17, .10), (.30, .025), (.45, 0), (.60, .012), (.78, .035), (.92, .06), (1.05, .10), (1.5, .3)], bugplan=PLAN, heckplan=PLANH, seite=SEITE, boden=[(-2.4, .30), (-1.8, .21), (-1.4, .175), (1.3, .17), (1.8, .18), (2.3, .21)],
        sitz=(-.16, 0.47, 6, 1), bank=-1.02, leder="Dunkel", spiegel=(.50, 1.01), griffe=[(-.28, .815), (-1.02, .83)], schild=(.56, .50), schildv=(.40, .46),
        glas=dict(unten=[(-1.9, 1.045), (-.6, 1.0), (.8, .965)], ende=(-1.46, .36), saeulen=[(-.42, -.04, .040), (-1.16, -.06, .014)], oben=.10, heckglas=(1.06, 1.36, .10)),
        teile=[("vorn0", spiegelbild([(0, .675), (.46, .685), (.46, .625), (0, .615)]), "Glanz", .008, .012, [("band", [(-.1, .628), (.5, .638)], .004, "Chrom", .004)]),
            ("vorn", [(.44, .690), (.68, .725), (.94, .765), (1.0, .745), (.92, .650), (.74, .600), (.45, .615)], "Glanz", .006, .025, [("band", [(.47, .630), (.72, .616), (.90, .660), (.96, .742)], .007, "Led", .003), ("band", [(0.620, 0.695), (0.760, 0.712), (0.880, 0.728)], 0.008, "Blinker", .004)]),
            ("vorn0", spiegelbild([(0, .47), (.42, .47), (.52, .30), (.40, .235), (0, .235)]), "Dunkel", .03, .04), ("vorn", [(.62, .42), (.90, .45), (.88, .33), (.66, .30)], "Dunkel", .025, .03),
            ("hinten", [(.50, .915), (.74, .935), (1.02, .955), (1.08, .91), (1.02, .80), (.80, .765), (.52, .785)], "Ruecklicht", .003, .04, [("band", [(.55, .85), (.78, .85), (.98, .872)], .006, "Glanz", .004), ("band", [(0.600, 0.812), (0.780, 0.808), (0.940, 0.832)], 0.011, "Blinker", .004)]),
            ("hinten0", spiegelbild([(0, .40), (.62, .41), (.72, .33), (.66, .215), (0, .215)]), "Dunkel", .008, .04)],
        fugen=[("seite", [(.72, .93), (.80, .72), (.78, .45), (.72, .36), (.56, .33), (-.24, .33), (-.38, .345), (-.41, .50), (-.43, .74), (-.42, .99)]), ("seite", [(-.38, .33), (-.72, .33), (-.84, .37), (-.90, .54), (-1.0, .75), (-1.12, .88), (-1.18, 1.0)]),
            ("oben", [(.86, .68), (1.3, .70), (1.68, .665), (1.88, .55), (1.97, .30), (1.985, 0)]), ("hinten0", [(.52, .76), (.50, .50), (.42, .475), (0, .47)])],
        staebe=[("vorn", [.30, .35, .40], -.40, .40, .006, "Glanz", -.008)], linsen=[(.56, .662, .036, -.004)], rohre=[(.50, .255, .034, 1.0)], zeichen=[("vorn", .720, .034), ("hinten", .87, .040)]),
    # Sportwagen mit Heckmotor
    "Staatskarosse": dict(vorn=1.22, hinten=-1.24, xf=2.18, xr=-2.22, gurt=.90, scheibe=.98, kipp=.46, kipp2=.35, rs=.075, rv=.09, rh=.05, backe=.045, mulde=.018, mitte=-.35, achse=.52, woelb=.09, schulter=(.055, -1.28, .55), huegel=((1.30, .055, .55), (-1.24, .02, .5)), bogen=.14, bogenh=.10,
        haube=[(-2.25, .80), (-2.0, .865), (-1.5, .905), (-.8, .90), (.2, .885), (.85, .865), (1.22, .835), (1.65, .765), (1.98, .665), (2.2, .53)],
        dach=[(-2.5, .60), (-2.15, .80), (-1.8, .955), (-1.2, 1.145), (-.7, 1.262), (-.25, 1.298), (.12, 1.265), (.32, 1.205), (1.02, .82), (1.4, .60)],
        breit=[(-2.3, .84), (-1.85, .92), (-1.25, .965), (-.4, .915), (.4, .895), (1.22, .925), (1.7, .885), (2.3, .80)], kabine=[(-2.3, .38), (-1.7, .54), (-1.0, .69), (-.3, .755), (.4, .74), (1.1, .65)],
        bug=[(.05, .14), (.15, .05), (.26, .005), (.38, 0), (.48, .02), (.58, .07), (.70, .18), (.85, .35)], heckl=[(.05, .24), (.17, .14), (.32, .05), (.46, .01), (.58, 0), (.70, .02), (.82, .06), (1.0, .16), (1.5, .5)], bugplan=[(0, 0), (.25, .02), (.5, .08), (.66, .15), (.78, .24), (.88, .38), (1.0, .65)], heckplan=[(0, 0), (.3, .015), (.55, .06), (.72, .13), (.85, .24), (.95, .42), (1.05, .7)],
        seite=[(-.2, .08), (0, .045), (.15, .02), (.4, .002), (.6, 0), (.8, .014), (1.0, .045), (1.3, .1)], boden=[(-2.4, .34), (-1.9, .22), (-1.3, .15), (1.2, .14), (1.8, .15), (2.3, .17)],
        sitz=(-.12, 0.35, 16, 1), leder="Leder", rueckwand=-1.74, kabende=-1.45, spiegel=(.56, .925), griffe=[(-.36, .725)], schild=(.46, .48), schildv=(.27, .44), lauf=.405, asaeule=.066,
        glas=dict(unten=[(-1.3, .960), (-.4, .915), (.9, .885)], ende=(-1.12, 1.25), saeulen=[(-.52, .12, .016)], oben=.22, heckglas=(-.98, -1.72, .10), rund=.04),
        teile=[("vorn", [(.62, .600), (.70, .670), (.84, .735), (.95, .745), (.975, .690), (.90, .605), (.76, .555), (.66, .555)], "Glanz", .006, .06, [("band", [(.68, .580), (.76, .575), (.88, .620), (.945, .690), (.925, .722), (.84, .712), (.73, .665), (.67, .615), (.68, .580)], .0065, "Led", .003), ("band", [(0.760, 0.618), (0.820, 0.645), (0.880, 0.670)], 0.01, "Blinker", .004)]),
            ("vorn", [(.50, .40), (.90, .44), (.94, .33), (.86, .235), (.52, .215)], "Dunkel", .04, .04, [("band", [(.55, .385), (.88, .420)], .007, "Led", .012, .012)]), ("vorn0", spiegelbild([(0, .345), (.38, .345), (.36, .20), (0, .20)]), "Dunkel", .025, .03),
            ("hinten0", spiegelbild([(0, .715), (.60, .715), (.60, .685), (0, .685)]), "Ruecklicht", .003, .006), ("hinten", [(.50, .722), (.74, .745), (1.0, .765), (1.04, .735), (.90, .672), (.70, .652), (.50, .672)], "Ruecklicht", .003, .025, [("band", [(.55, .698), (.96, .724)], .004, "Glanz", .004), ("band", [(0.620, 0.680), (0.760, 0.681), (0.920, 0.698)], 0.007, "Blinker", .004)]),
            ("oben", [(-1.80, -.1), (-1.80, .42), (-1.98, .40), (-1.98, -.1)], "Dunkel", .015, .03), ("hinten0", spiegelbild([(0, .345), (.60, .355), (.70, .29), (.62, .20), (0, .20)]), "Glanz", .012, .03)],
        fugen=[("seite", [(.80, .86), (.86, .64), (.80, .38), (.70, .29), (.50, .275), (-.34, .275), (-.50, .30), (-.54, .50), (-.57, .70), (-.56, .92)]), ("oben", [(.94, .52), (1.3, .50), (1.7, .42), (1.92, .26), (1.97, 0)]), ("oben", [(-1.74, 0), (-1.74, .48), (-1.95, .50)]), ("hinten0", [(.62, .62), (0, .60)])],
        staebe=[("vorn", [.245, .295], -.33, .33, .005, "Glanz", -.010), ("vorn", [.275, .325], .48, .72, .005, "Glanz", -.015)], linsen=[(.735, .655, .036, -.004)], rohre=[(.42, .275, .046, 1.0), (.54, .280, .046, 1.0)], zeichen=[("vorn", .600, .028)], zneig=.5),
    # Grosser Gelaendewagen der Streife
    "Polizei": dict(vorn=1.50, hinten=-1.42, xf=2.40, xr=-2.46, gurt=1.16, scheibe=.98, kipp=.27, rs=.055, backe=.034, kante=(.93, -.012, .26, .055), sicke=(.014, .50, .04), mitte=-.6, achse=.66, woelb=.06, bogenh=.05, polizei=True,
        haube=[(-2.6, 1.16), (-2.0, 1.19), (-1.0, 1.18), (.3, 1.155), (.95, 1.15), (1.5, 1.12), (2.0, 1.055), (2.28, .97), (2.42, .86)],
        dach=[(-3.2, .5), (-2.7, 1.20), (-2.35, 1.66), (-2.05, 1.725), (-1.3, 1.772), (-.6, 1.785), (-.15, 1.765), (.15, 1.70), (.98, 1.12), (1.4, .83)], ende=(.12, .42, .07),
        breit=[(-2.6, .90), (-2.1, .945), (-1.4, .965), (0, .955), (1.5, .965), (2.05, .935), (2.5, .89)], kabine=[(-2.6, .74), (-1.8, .81), (-.8, .845), (-.1, .845), (.5, .825), (1.2, .75)],
        bug=[(.05, .24), (.24, .12), (.36, .04), (.50, 0), (.72, .005), (.86, .035), (.96, .09), (1.10, .2)], heckl=[(.05, .24), (.24, .13), (.38, .04), (.52, .0), (.70, .012), (.95, .035), (1.15, .06), (1.4, .13), (1.8, .3)], bugplan=PLAN, heckplan=PLANH, seite=SEITE, boden=[(-2.6, .40), (-2.0, .28), (-1.4, .235), (1.5, .225), (2.1, .25), (2.5, .30)],
        sitz=(.02, 0.72, 2, 1), bank=-.95, leder="Dunkel", spiegel=(.60, 1.21), griffe=[(-.10, .965), (-.98, .98)], griffstoff="Glanz", spiegelstoff="Glanz", schild=(.72, .50), schildv=(.36, .46), schriftx=.35, schweller=.075,
        glas=dict(unten=[(-2.2, 1.215), (-.6, 1.185), (.9, 1.155)], ende=(-2.0, .20), saeulen=[(-.28, -.03, .044), (-1.26, -.05, .030)], oben=.08, heckglas=(1.26, 1.63, .11)),
        teile=[("vorn0", spiegelbild([(0, .875), (.44, .875), (.48, .80), (.44, .60), (0, .60)]), "Glanz", .004, .03, [("form", spiegelbild([(0, .858), (.428, .858), (.462, .798), (.426, .618), (0, .618)]), .025, "Dunkel", .035)]),
            ("vorn", [(.50, .865), (.72, .895), (.98, .925), (1.02, .895), (.98, .790), (.80, .745), (.51, .745)], "Glanz", .006, .025, [("band", [(.53, .760), (.78, .762), (.94, .800), (.975, .895)], .0085, "Led", .003), ("band", [(0.620, 0.855), (0.780, 0.872), (0.910, 0.888)], 0.01, "Blinker", .004)]),
            ("vorn0", spiegelbild([(0, .50), (.52, .50), (.60, .36), (.52, .30), (0, .30)]), "Dunkel", .02, .03), ("vorn", [(.68, .60), (.92, .63), (.92, .50), (.70, .47)], "Dunkel", .03, .03),
            ("hinten", [(.74, 1.10), (.95, 1.12), (1.08, 1.10), (1.10, .86), (1.0, .80), (.76, .80)], "Ruecklicht", .003, .03, [("band", [(.76, .95), (1.08, .955)], .012, "Glanz", .004), ("band", [(0.800, 0.885), (0.920, 0.884), (1.050, 0.892)], 0.016, "Blinker", .004)]),
            ("hinten0", spiegelbild([(0, .56), (.70, .57), (.82, .48), (.74, .30), (0, .30)]), "Dunkel", .008, .04),
            ("seite", [(.90, 1.40), (.95, .90), (.95, .62), (.90, .42), (.62, .38), (-.80, .38), (-.92, .42), (-1.0, .62), (-1.12, .86), (-1.24, 1.0), (-1.27, 1.40)], "Lack2", 0, .03)],
        fugen=[("seite", [(.90, 1.13), (.95, .90), (.95, .62), (.90, .45), (.72, .41), (-.08, .41), (-.24, .425), (-.27, .60), (-.285, .85), (-.28, 1.18)]), ("seite", [(-.24, .41), (-.72, .41), (-.86, .45), (-.95, .62), (-1.07, .86), (-1.20, 1.0), (-1.26, 1.20)]),
            ("oben", [(.92, .74), (1.5, .76), (1.98, .72), (2.18, .60), (2.27, .32), (2.29, 0)]), ("hinten0", [(.70, .79), (.68, .64), (.60, .61), (0, .605)])],
        staebe=[("vorn", [.66, .705, .75, .795, .84], -.43, .43, .008, "Glanz", -.010)], linsen=[(.62, .832, .040, -.004), (.76, .838, .034, -.004)], rohre=[(.55, .345, .042, 1.3)], zeichen=[("vorn", .915, .036), ("hinten", 1.02, .040)], nummer="PH 110"),
    # Geldtransporter: hoher, kantiger Kasten auf einem Transporter, hinten nur eine kleine Panzerscheibe in der Seitentuer
    "Kastenwagen": dict(vorn=1.70, hinten=-1.72, xf=2.52, xr=-2.88, gurt=1.27, scheibe=1.42, kipp=.03, kipp2=.02, rs=.05, rk=.045, rd=.045, rh=.03, rv=.09, backe=.014, mulde=.0, sicke=(.012, .50, .06), mitte=.3, bogen=.09, bogenh=.0, achse=.80, woelb=.035, dachw=.012, w_dach=.05, w_heckplan=.03, zweifarbig=1.335,
        haube=[(-3.2, 1.30), (.6, 1.30), (1.25, 1.285), (1.6, 1.235), (2.0, 1.15), (2.3, 1.06), (2.5, .97)],
        dach=[(-3.6, 2.44), (-.2, 2.44), (.30, 2.41), (.52, 2.32), (1.42, 1.29), (1.8, .85)], ende=(.0, .0, .035), ragt=.0,
        breit=[(-3.2, .955), (.9, .955), (1.6, .945), (2.2, .915), (2.6, .87)], kabine=[(-3.2, .957), (.4, .957), (.9, .945), (1.45, .905)],
        bug=[(.05, .22), (.24, .10), (.36, .02), (.50, 0), (.72, .01), (.90, .05), (1.02, .10), (1.15, .2)], heckl=[(0, .0), (2.6, .0)], bugplan=PLAN, heckplan=[(0, 0), (.80, .0), (.90, .010), (.96, .05), (1.02, .16)], seite=[(-.2, .06), (0, .022), (.12, .0), (1.4, .0)], boden=[(-3.0, .36), (-2.2, .33), (-1.4, .29), (1.5, .27), (2.1, .28), (2.6, .32)],
        sitz=(.16, 0.78, 2, 1), rueckwand=-.42, leder="Dunkel", spiegel=(1.02, 1.42), griffe=[(-.02, 1.08)], griffstoff="Dunkel", spiegelstoff="Dunkel", schild=(.62, .56), schildv=(.36, .47), schweller=.09,
        glas=dict(unten=[(-2.2, 1.36), (-.6, 1.36), (.5, 1.36), (1.2, 1.33)], ende=(-.16, .0), saeulen=[(-.30, -.0, .020)], oben=.62, luke=(-.98, -.64, 1.76, 1.97)),
        teile=[("vorn0", spiegelbild([(0, 1.00), (.42, 1.00), (.50, .93), (.46, .70), (0, .70)]), "Dunkel", .012, .04),
            ("vorn", [(.60, 1.02), (.82, 1.06), (1.04, 1.12), (1.10, 1.08), (1.02, .84), (.84, .76), (.62, .76)], "Glanz", .008, .04, [("band", [(.64, .785), (.83, .785), (.985, .855), (1.045, 1.05)], .009, "Led", .003), ("band", [(.70, 1.005), (.86, 1.035), (1.00, 1.065)], .012, "Blinker", .004)]),
            ("vorn", [(-.1, .66), (.70, .66), (1.00, .67), (1.42, .67), (1.42, .10), (-.1, .10)], "Dunkel", .0, .01), ("vorn0", spiegelbild([(0, .40), (.44, .40), (.48, .35), (.44, .315), (0, .315)]), "Glanz", .02, .02),
            ("hinten0", [(.80, 1.18), (.905, 1.18), (.905, .74), (.80, .74)], "Ruecklicht", .003, .012, [("band", [(.81, .98), (.895, .98)], .030, "Blinker", .004)]),
            ("hinten0", spiegelbild([(0, .56), (.99, .56), (.99, .30), (0, .30)]), "Dunkel", .0, .01),
            ("seite", [(-1.22, .56), (1.23, .56), (1.23, .69), (-1.22, .69)], "Dunkel", 0, .01), ("seite", [(-3.2, .56), (-2.21, .56), (-2.21, .69), (-3.2, .69)], "Dunkel", 0, .01)],
        fugen=[("seite", [(1.20, 1.25), (1.235, 1.00), (1.225, .68), (1.17, .50), (.98, .44), (.02, .44), (-.14, .455), (-.175, .62), (-.18, .90), (-.18, 1.36)]),
            *[("seite", z) for a in (0, .055) for z in ([(-.42 - a, .44), (-.42 - a, 2.26 - a)], [(-.42 - a, 2.26 - a), (-1.16 + a, 2.26 - a)], [(-1.16 + a, 2.26 - a), (-1.16 + a, .44)])],
            ("oben", [(1.30, .80), (1.7, .80), (2.10, .76), (2.30, .64), (2.40, .34), (2.42, 0)]), ("hinten0", [(0, .57), (0, 2.30)]), ("hinten0", [(0, 2.30), (.84, 2.30)]), ("hinten0", [(.84, 2.30), (.84, 1.20)]), ("hinten0", [(.77, .57), (.77, 1.22)])],
        staebe=[("vorn", [.76, .82, .88, .94], -.43, .43, .011, "Dunkel", -.004)], linsen=[(.74, .90, .055, -.004), (.90, .925, .045, -.004)], rohre=[(.60, .33, .030, 1.0)], zeichen=[("vorn", 1.06, .036)]),
    # Kombi als Taxi
    "Taxi": dict(vorn=1.52, hinten=-1.36, xf=2.36, xr=-2.48, gurt=.99, scheibe=.95, kipp=.35, rs=.055, backe=.022, kante=(.78, -.012, .26, .055), sicke=(.009, .46, .06), mitte=-.6, bogenh=.05, taxi=True,
        haube=[(-2.6, 1.0), (-2.0, 1.025), (-1.0, 1.02), (.3, .995), (.95, .985), (1.5, .945), (1.98, .875), (2.24, .79), (2.38, .69)],
        dach=[(-3.3, .5), (-2.75, 1.05), (-2.30, 1.355), (-1.95, 1.425), (-1.2, 1.472), (-.5, 1.488), (-.1, 1.468), (.2, 1.40), (1.0, .955), (1.4, .73)], ende=(.12, .62, .06),
        breit=[(-2.6, .86), (-2.1, .90), (-1.4, .925), (0, .92), (1.5, .925), (2.0, .90), (2.5, .855)], kabine=[(-2.6, .67), (-1.8, .755), (-.9, .80), (-.1, .805), (.5, .785), (1.2, .70)],
        bug=BUG, heckl=HECK, bugplan=PLAN, heckplan=PLANH, seite=SEITE, boden=[(-2.7, .32), (-2.1, .21), (-1.4, .175), (1.5, .17), (2.1, .18), (2.5, .21)],
        sitz=(-.04, 0.47, 7, 1), bank=-1.0, leder="Dunkel", spiegel=(.54, 1.02), griffe=[(-0.16, 0.825), (-0.88, 0.84)], schild=(.80, .50), schildv=(.36, .46),
        glas=dict(unten=[(-2.3, 1.05), (-.6, 1.01), (.9, .975)], ende=(-2.06, .45), saeulen=[(-.32, -.04, .040), (-1.22, -.05, .028)], oben=.12, heckglas=(1.08, 1.36, .10), chrom=True),
        teile=[("vorn0", spiegelbild([(0, .715), (.31, .715), (.36, .66), (.31, .50), (0, .50)]), "Chrom", 0, .03, [("form", spiegelbild([(0, .700), (.30, .700), (.343, .655), (.298, .515), (0, .515)]), .025, "Dunkel", .03)]),
            ("vorn", [(.42, .705), (.68, .735), (.92, .765), (.99, .745), (.90, .655), (.70, .605), (.45, .600)], "Glanz", .006, .035, [("band", [(.46, .615), (.70, .622), (.88, .668), (.96, .742)], .0065, "Led", .003), ("band", [(0.600, 0.700), (0.750, 0.716), (0.870, 0.732)], 0.008, "Blinker", .004)]),
            ("vorn0", spiegelbild([(0, .43), (.46, .43), (.54, .31), (.46, .25), (0, .25)]), "Dunkel", .025, .03), ("vorn", [(.66, .42), (.88, .44), (.88, .35), (.68, .33)], "Dunkel", .025, .025),
            ("hinten", [(.56, .925), (.80, .94), (1.04, .955), (1.10, .915), (1.02, .815), (.84, .775), (.58, .785)], "Ruecklicht", .003, .03, [("band", [(.60, .852), (1.04, .885)], .005, "Glanz", .004), ("band", [(0.640, 0.818), (0.840, 0.818), (0.990, 0.846)], 0.01, "Blinker", .004)]),
            ("hinten0", spiegelbild([(0, .90), (.31, .90), (.33, .73), (0, .73)]), "Lack", .016, .03, [], "Lack"), ("hinten0", spiegelbild([(0, .37), (.66, .38), (.74, .31), (.68, .22), (0, .22)]), "Dunkel", .008, .03)],
        fugen=[("seite", [(.86, .94), (.92, .72), (.90, .45), (.84, .36), (.66, .335), (-.14, .335), (-.28, .35), (-.31, .50), (-.33, .75), (-.32, 1.0)]), ("seite", [(-.28, .335), (-.70, .335), (-.82, .37), (-.89, .56), (-1.0, .77), (-1.12, .90), (-1.20, 1.03)]),
            ("oben", [(.90, .69), (1.5, .71), (1.92, .68), (2.12, .56), (2.215, .32), (2.23, 0)]), ("hinten0", [(.56, .77), (.54, .54), (.46, .515), (0, .51)])],
        staebe=[("vorn", [.545, .580, .615, .650, .685], -.33, .33, .0055, "Chrom", -.012)], linsen=[(.57, .665, .036, -.004)], rohre=[(.52, .27, .036, 1.2)], zeichen=[("vorn", .760, .034), ("hinten", .965, .034)]),
}


# ---------------------------------------------------------------- Einzelteile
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


def kasten(name, mitte, mass, s, rund=.02, dreh=(0, 0, 0), stufen=2):
    x, y, z = (k / 2 for k in mass); M = Matrix.Translation(mitte) @ Euler(dreh).to_matrix().to_4x4()
    e = [M @ Vector((a, b, c)) for a in (-x, x) for b in (-y, y) for c in (-z, z)]
    return netz(name, e, [(0, 1, 3, 2), (4, 6, 7, 5), (0, 4, 5, 1), (2, 3, 7, 6), (0, 2, 6, 4), (1, 5, 7, 3)], [s], glatt=bool(rund), mods=[("BEVEL", dict(width=min(rund, min(mass) * .45), segments=stufen))] if rund else ())


def drehteil(name, profil, mitte, achse, s, n=28, wahl=None, stoffe=None, sicht=0):
    """Profil [(Radius, Hoehe)] um eine Achse drehen. sicht: +1 oder -1, wenn die Sichtseite laengs der Achse feststeht"""
    q = Vector((0, 0, 1)).rotation_difference(Vector(achse).normalized()); e, f, w = [], [], []
    for i in range(n):
        a = 2 * math.pi * i / n
        e += [q @ Vector((r * math.cos(a), r * math.sin(a), h)) + Vector(mitte) for r, h in profil]
    k = len(profil)
    for i in range(n):
        for j in range(k - 1):
            f.append((i * k + j, ((i + 1) % n) * k + j, ((i + 1) % n) * k + j + 1, i * k + j + 1)); w.append(wahl[j] if wahl else 0)
    o = netz(name, e, f, stoffe or [s], w)
    b = bmesh.new(); b.from_mesh(o.data); bmesh.ops.remove_doubles(b, verts=b.verts, dist=1e-5); bmesh.ops.recalc_face_normals(b, faces=b.faces)
    if sicht and sum(p.normal.dot(Vector(achse)) * p.calc_area() for p in b.faces) * sicht < 0: bmesh.ops.reverse_faces(b, faces=b.faces)
    b.to_mesh(o.data); b.free()
    return o


def rohr(name, punkte, r, s, weich=True, fein=2):
    c = bpy.data.curves.new(name, "CURVE"); c.dimensions = "3D"; c.bevel_depth = r; c.bevel_resolution = fein; c.resolution_u = 4
    p = c.splines.new("NURBS" if weich and len(punkte) > 2 else "POLY"); p.points.add(len(punkte) - 1)
    for a, b in zip(p.points, punkte): a.co = (*b, 1)
    if p.type == "NURBS": p.order_u = 3; p.use_endpoint_u = True
    c.use_fill_caps = True
    o = bpy.data.objects.new(name, c); bpy.context.scene.collection.objects.link(o); c.materials.append(stoff(s))
    return o


# Speichen je Wagen: (Anzahl, [(Winkel innen, Winkel aussen, Breite innen, Breite aussen)], Stoff, Woelbung innen, Woelbung aussen, Deckel). Winkel als Weg in m neben der Mittellinie, Breite halbiert
RAEDER = {
    "": (5, [(-.019, -.055, .0165, .0120), (.019, .055, .0165, .0120)], "Felge", .50, .86, "Glanz"),                                   # Halden Sechs: fuenf Doppelspeichen
    "Coupe": (10, [(-.004, -.030, .0075, .0065), (.004, .030, .0075, .0065)], "Felge", .42, .90, "Glanz"),                          # Kormoran: zehn schlanke V-Speichen
    "Lieferwagen": (7, [(0, 0, .0230, .0300)], "Felge", .58, .80, "Felge"),                                                        # Luettje: sieben breite, schlichte Speichen
    "Staatskarosse": (5, [(0, .034, .0310, .0200)], "Felge", .40, .92, "Chrom"),                                                   # Moewe: fuenf kraeftige, leicht gedreht
    "Roadster": (10, [(0, -.028, .0125, .0070), (0, .012, .0090, .0060)], "Glanz", .30, .94, "Chrom"),                               # Baronesse: schwarz, tief geschuesselt, je Speiche ein Zweig
    "Polizei": (12, [(0, 0, .0120, .0260)], "Dunkel", .66, .72, "Chrom"),                                                          # Streife: Stahlrad, flach und dunkel
    "Kastenwagen": (10, [(0, 0, .0230, .0300)], "Felge", .70, .70, "Dunkel"),                                                       # Kasten: schlichtes Stahlrad
    "Taxi": (14, [(0, .012, .0100, .0230)], "Felge", .72, .78, "Felge"),                                                           # Taxi: Radkappe wie eine Turbine
}


def rad(art=""):
    """Rad mit flachem Reifen und Felge, Speichen aus RAEDER. Achse Y, aussen +Y."""
    b, r = .117, .287; zahl, zweige, s_speiche, w0, w1, deckel = RAEDER[art]; horn = "Dunkel" if art == "Polizei" else "Felge"; tiefe = w0 + .12
    drehteil("Reifen", [(r - .012, -b * .80), (r + .004, -b * .96), (.325, -b), (.355, -b * .93), (.369, -b * .80), (R, -b * .55), (R, b * .55), (.369, b * .80), (.355, b * .93), (.325, b), (r + .010, b * .97), (r + .002, b * .90), (r - .006, b * .80)], (0, 0, 0), (0, 1, 0), "Gummi", 48)
    drehteil("Horn", [(r + .003, b * .86), (r + .005, b * .93), (r - .004, b * .95), (r - .014, b * .88), (r - .020, b * .70), (r - .034, b * .45), (r - .040, -b * .78)], (0, 0, 0), (0, 1, 0), horn, 48, sicht=1)
    drehteil("Rueckseite", [(r - .012, -b * .80), (0, -b * .72)], (0, 0, 0), (0, 1, 0), "Dunkel", 24, sicht=-1)
    drehteil("Innen", [(r - .036, -b * .5), (0, -b * .5)], (0, 0, 0), (0, 1, 0), "Dunkel", 24, sicht=1)
    gross = .215 if art in ("Roadster", "Staatskarosse") else .186; drehteil("Scheibe", [(.070, -b * .02), (gross - .008, -b * .02), (gross, -b * .08), (gross, -b * .5)], (0, 0, 0), (0, 1, 0), "Felge", 36, sicht=1)
    drehteil("Nabe", [(0, b * tiefe), (.026, b * tiefe), (.032, b * (tiefe - .05)), (.060, b * (tiefe - .08)), (.074, b * (tiefe - .22)), (.080, b * .0), (.080, -b * .4)], (0, 0, 0), (0, 1, 0), s_speiche, 30)
    if art == "Roadster": drehteil("Zentralmutter", [(0, b * (tiefe + .20)), (.022, b * (tiefe + .20)), (.036, b * (tiefe + .10)), (.038, b * (tiefe - .06))], (0, 0, 0), (0, 1, 0), deckel, 6)
    else: drehteil("Deckel", [(0, b * (tiefe + .05)), (.022, b * (tiefe + .04)), (.027, b * (tiefe - .02))], (0, 0, 0), (0, 1, 0), deckel, 20)
    for i in range(zahl):
        a = 2 * math.pi * i / zahl + math.pi / 2; c, s = math.cos(a), math.sin(a)
        for innen, aussen, b0, b1 in zweige:
            e, f = [], []
            for t in np.linspace(0, 1, 6):  # Speiche: innen dick, aussen schmal, leicht nach aussen gewoelbt
                rr = .050 + t * (r - .062); w = b0 + (b1 - b0) * t; mitte = innen + (aussen - innen) * t ** 1.3; v = b * (w0 + (w1 - w0) * t ** 1.6); h = .034 - .010 * t
                e += [(rr, v - h, mitte - w), (rr, v - .005, mitte - w), (rr, v, mitte - w * .55), (rr, v, mitte + w * .55), (rr, v - .005, mitte + w), (rr, v - h, mitte + w)]
            for j in range(5): f += [(j * 6 + q, (j + 1) * 6 + q, (j + 1) * 6 + (q + 1) % 6, j * 6 + (q + 1) % 6) for q in range(6)]
            e = [(x * c - z * s, y, x * s + z * c) for x, y, z in e]
            o = netz("Speiche", e, f + [tuple(range(6)), tuple(range(30, 36))], [s_speiche]); o.modifiers.new("k", "EDGE_SPLIT").split_angle = math.radians(40)
    if art != "Roadster":
        for i in range(5): q = 2 * math.pi * i / 5 + math.pi / 2 + math.pi / 5; drehteil("Schraube", [(0, b * (tiefe - .02)), (.0065, b * (tiefe - .03)), (.0075, b * (tiefe - .12))], (.048 * math.cos(q), 0, .048 * math.sin(q)), (0, 1, 0), "Chrom", 8)


def spiegel(f, x, z, s_oben="Lack"):
    """Aussenspiegel auf der Tuer, beide Seiten"""
    y0 = f.y(x, z - .03); y = y0 + .125
    for s in (1, -1):
        e, fl, w = [], [], []; n, m = 20, 10
        for i in range(m + 1):
            for j in range(n):
                u, v = math.pi * i / m, 2 * math.pi * j / n; c = lambda q, p: math.copysign(abs(math.cos(q)) ** p, math.cos(q)); si = lambda q, p: math.copysign(abs(math.sin(q)) ** p, math.sin(q))
                px, py, pz = .125 * c(u, .9), .112 * si(u, .55) * c(v, .75), .070 * si(u, .55) * si(v, .75)
                px = max(px, -.030); py *= 1 - .10 * max(0, px / .1); e.append((x + px - .05 * (py / .11) ** 2 * (px > -.03) - .02 * py / .11, s * (y + py), z + pz + .10 * py * .3))
        for i in range(m):
            for j in range(n): fl.append((i * n + j, i * n + (j + 1) % n, (i + 1) * n + (j + 1) % n, (i + 1) * n + j)); w.append(1 if math.sin(2 * math.pi * (j + .5) / n) < -.25 else 0)
        netz("Spiegel", e, fl, [s_oben, "Glanz"], w)
        kasten("Glas", (x - .0315, s * (y + .004), z), (.004, .185, .105), "Chrom", .012, (0, 0, s * -.05))
        rohr("Fuss", [(x + .02, s * (y0 - .03), z - .055), (x + .03, s * (y0 + .03), z - .052), (x + .02, s * (y - .02), z - .035)], .017, "Glanz")


def polster(name, M, lang, breit, dick, s, felder, lehne=False):
    """Sitzkissen oder Lehne mit Wangen, Naehten und Pfeifen. Die Mitte bleibt genau so hoch wie ein glatter Kasten dieser Masse, damit niemand darin versinkt. M: Mitte und Drehung"""
    weich = lambda q: (lambda c: c * c * (3 - 2 * c))(min(1, max(0, q))); bank = breit > .9; naht = breit / 2 - .115; quer = sorted({-naht, naht} | ({0., -.012, .012} if bank else set()))
    la = sorted({round(v, 4) for v in [*np.linspace(-lang / 2, lang / 2, 9), *(-lang / 2 + .02, lang / 2 - .02, -lang / 2 + .045, lang / 2 - .045), *(q + d for q in felder for d in (-.011, 0, .011))]})
    lb = sorted({round(v, 4) for v in [*np.linspace(-naht, naht, 15 if bank else 7), *(v + d for v in (-naht, naht) for d in (-.010, .010)), *quer, *(z * (breit / 2 - d) for z in (-1, 1) for d in (0, .012, .030, .052, .078))]}); e, f = [], []
    for a in la:
        schmal = 1 - .12 * weich((a / lang + .5 - .55) / .45) if lehne else 1
        for b in lb:
            rand = breit / 2 - abs(b); c = dick / 2 - .050 * (1 - weich(rand / .040)) - .045 * abs(2 * a / lang) ** 12 + (.018 if bank else .034) * weich((.112 - rand) / .045)
            if abs(b) < naht - .004: c -= .0065 * sum(math.exp(-((a - q) / .007) ** 2) for q in felder)
            c -= .009 * sum(math.exp(-((b - q) / .006) ** 2) for q in quer); e.append((a, b * schmal, c))
    m, k = len(lb), len(la); f = [(j * m + i, j * m + i + 1, (j + 1) * m + i + 1, (j + 1) * m + i) for j in range(k - 1) for i in range(m - 1)]
    ring = [i for i in range(m)] + [j * m + m - 1 for j in range(1, k)] + [(k - 1) * m + i for i in range(m - 2, -1, -1)] + [j * m for j in range(k - 2, 0, -1)]; n = len(ring); z = len(e)
    for tief, zu in ((-dick / 2 + .018, 1.), (-dick / 2, .955)): e += [(e[i][0] * zu, e[i][1] * zu, tief) for i in ring]
    f += [(ring[i], ring[(i + 1) % n], z + (i + 1) % n, z + i) for i in range(n)] + [(z + i, z + (i + 1) % n, z + n + (i + 1) % n, z + n + i) for i in range(n)] + [tuple(z + n + i for i in range(n))]
    return netz(name, [M @ (Vector((c, b, a)) if lehne else Vector((a, b, c))) for a, b, c in e], f, [s])


def cockpit(f, k, xb, c):
    """Was zu einem richtigen Innenraum gehoert: Duesen, Uhren, Karte, Klima, Handschuhfach, Schaltung, Becherhalter, Pedale, Spiegel, Blenden, Gurte, Matten. xb: Kante vom Armaturenbrett, c: Mitte vom Lenkrad"""
    x, z = k["sitz"][:2]; h = k["gurt"]; edel = k.get("leder", "Leder") == "Leder"; zier = "Holz" if edel else "Felge"; offen = k.get("dachw") is not None; w = min(f.y(xb, h - .10), f.y(xb, h - .06)) - .085; bau = lambda n, *a, **b: kasten("Innen" + n, *a, **b)
    bau("Zier", (xb - .003, 0, h - .105), (.014, 2 * w, .020), zier, .005)
    for y in (-.215, .215, -(w - .085), w - .085):
        bau("Duese", (xb - .004, y, h - .062), (.016, .128, .056), "Stahl", .012); bau("Duese", (xb - .008, y, h - .062), (.012, .114, .043), "Radkasten", .008)
        for q in (-.013, 0, .013): bau("Lamelle", (xb - .013, y, h - .062 + q), (.012, .108, .0025), "Stahl", 0, (0, .35, 0))
        bau("Lamelle", (xb - .018, y, h - .062), (.006, .010, .018), "Stahl", .002)
    bau("Klima", (xb - .003, 0, h - .148), (.014, .25, .046), "Glanz", .008)
    for y in (-.092, .092):
        drehteil("InnenKnopf", [(0, .020), (.0135, .019), (.0160, .015), (.0165, 0)], (xb - .008, y, h - .148), (-1, 0, 0), "Stahl", 20); drehteil("InnenKnopf", [(.0185, .0015), (.0205, .0015)], (xb - .010, y, h - .148), (-1, 0, 0), "Laternenlicht", 20)
    for i in range(4): bau("Taste", (xb - .011, (i - 1.5) * .034, h - .148), (.006, .026, .016), "Radkasten", .003); bau("Taste", (xb - .0145, (i - 1.5) * .034, h - .152), (.001, .010, .0016), "Laternenlicht", 0)
    bau("Fach", (xb - .001, -.40, h - .152), (.014, min(.36, 2 * (w - .41)), .078), "Radkasten", .012); bau("Fachgriff", (xb - .010, -.40, h - .128), (.010, .075, .009), "Stahl", .003)
    # Karte auf dem Bildschirm: Strassen, Weg, Standort
    B = Matrix.Translation((xb + .04, 0, h - .015)) @ Matrix.Rotation(-.2, 4, "Y") @ Matrix.Translation((-.0112, 0, 0)); auf = lambda y, q: tuple(B @ Vector((0, y, q)))
    for p in (((-.11, .02), (.11, .035)), ((-.11, -.03), (.02, -.02), (.11, -.035)), ((-.06, -.05), (-.05, .05)), ((.05, -.05), (.035, .05)), ((.085, -.05), (.09, .05))): rohr("InnenKarte", [auf(*q) for q in p], .0009, "Felge", weich=False, fein=0)
    rohr("InnenKarte", [auf(*q) for q in ((-.055, -.048), (-.0525, .0245), (.040, .0305), (.036, .048))], .0021, "NeonBlau", weich=False, fein=0); drehteil("InnenKarte", [(0, .003), (.0055, .002)], auf(-.0535, -.004), (-1, 0, .2), "Laternenlicht", 12)
    # Zwei Rundinstrumente vor dem Fahrer
    I = Matrix.Translation((c.x + .22, .34, h + .005)) @ Matrix.Rotation(-.1, 4, "Y") @ Matrix.Translation((-.0805, 0, 0)); achse = (I.to_3x3() @ Vector((-1, 0, 0)))
    for y, zeiger in ((.078, 2.5), (-.078, 1.9)):
        m = I @ Vector((0, y, .001)); drehteil("InnenUhr", [(.0275, .002), (.0290, .007), (.0320, .006), (.0325, 0)], m, achse, "Stahl", 28); drehteil("InnenUhr", [(0, .0015), (.028, .0015)], m, achse, "Glanz", 28)
        for i in range(11): a = -.7 + i * .454; d = I.to_3x3() @ Vector((0, math.cos(a), math.sin(a))); rohr("InnenStrich", [tuple(m + achse * .003 + d * .0205), tuple(m + achse * .003 + d * .0250)], .0007, "Laternenlicht", weich=False, fein=0)
        d = I.to_3x3() @ Vector((0, math.cos(zeiger), math.sin(zeiger))); rohr("InnenZeiger", [tuple(m + achse * .0045 - d * .004), tuple(m + achse * .0045 + d * .021)], .0010, "NeonRot", weich=False, fein=0)
    bau("Anzeige", I @ Vector((-.001, 0, 0)), (.003, .066, .046), "Glanz", .001, (0, -.1, 0)); bau("Anzeige", I @ Vector((-.003, 0, .008)), (.001, .030, .003), "NeonBlau", 0, (0, -.1, 0)); bau("Anzeige", I @ Vector((-.003, 0, -.004)), (.001, .040, .002), "Laternenlicht", 0, (0, -.1, 0))
    # Mittelkonsole
    oben = z - .04; bau("Konsole", (x + .33, 0, oben + .002), (.46, .150, .008), "Glanz" if edel else "Radkasten", .003); bau("Konsole", (x + .33, .078, oben + .002), (.46, .008, .012), zier, .002); bau("Konsole", (x + .33, -.078, oben + .002), (.46, .008, .012), zier, .002)
    s = Vector((x + .43, 0, oben + .004)); drehteil("InnenSchaltung", [(.040, 0), (.036, .010), (.020, .034), (.010, .046)], s, (0, 0, 1), "Leder", 16); rohr("InnenSchaltung", [tuple(s + Vector((0, 0, .04))), tuple(s + Vector((-.006, 0, .078)))], .006, "Stahl", weich=False)
    drehteil("InnenSchaltung", [(0, .034), (.016, .031), (.0215, .018), (.020, .004), (.012, -.006), (0, -.007)], s + Vector((-.007, 0, .076)), (-.1, 0, 1), "Glanz", 18)
    for dx in (.20, .29): drehteil("InnenBecher", [(.030, .003), (.033, .006), (.037, .005), (.038, 0)], (x + dx, 0, oben + .005), (0, 0, 1), "Stahl", 22); drehteil("InnenBecher", [(0, .0018), (.031, .0018)], (x + dx, 0, oben + .005), (0, 0, 1), "Gummi", 22)
    if not offen: bau("Lehne", (x - .03, 0, z - .005), (.30, .165, .075), k.get("leder", "Leder"), .022)
    # Pedale und Matten
    px = min(c.x + .40, k["scheibe"] - .16); bo = f.boden(0) + .066
    for y, br, hh in ((.40, .085, .055), (.27, .050, .115)): bau("Pedal", (px, y, bo + .10), (.012, br, hh), "Stahl", .004, (0, .45, 0)); bau("Pedal", (px - .008, y, bo + .104), (.006, br * .8, hh * .8), "Gummi", .002, (0, .45, 0)); rohr("InnenPedal", [(px + .006, y, bo + .11), (px + .07, y, bo + .20)], .007, "Radkasten", weich=False)
    for s in (1, -1):
        bau("Matte", (x + .62, s * .37, bo + .004), (.52, .40, .010), "Gummi", .004)
        if k.get("bank"): bau("Matte", (k["bank"] + .50, s * .37, bo + .004), (.26, .42, .010), "Gummi", .004)
    # Innenspiegel haengt am Glas, die Blenden liegen unter dem Himmel
    sx = x + (.50 if not offen else .44); sz = float(f.z(sx, 0)) - (.095 if not offen else .062); bau("Spiegel", (sx, 0, sz), (.024, .225, .058), "Glanz", .011, (0, .08, -.10)); bau("Spiegel", (sx - .0125, .001, sz - .001), (.002, .205, .044), "Chrom", .0008, (0, .08, -.10)); rohr("InnenSpiegel", [(sx + .008, 0, sz + .01), (sx + .035, 0, float(f.z(sx + .035, 0)) - .012)], .007, "Radkasten", weich=False)
    if not offen:
        bx = x + .36  # so weit vorn wie moeglich, aber ganz unter dem Dach: Unter der schraegen Scheibe hinge die Blende vor dem Gesicht
        steigt = lambda q: math.atan2(float(f.z(q + .035, .35)) - float(f.z(q - .035, .35)), .07)
        while bx > x + .02 and min(steigt(bx + q) for q in (-.04, .02, .08)) < -.24: bx -= .01
        for s in (1, -1): dz = math.atan2(float(f.z(bx + .07, .35)) - float(f.z(bx - .07, .35)), .14); print('Blende', round(bx - x, 2), round(dz, 2)) if s > 0 else None; bau("Blende", (bx, s * .35, float(f.z(bx, .35)) - DICK - .009), (.135, .30, .008), "Innen", .003, (0, -dz, 0))
        gx = k["griffe"][0][0] - .16
        for s in (1, -1):  # Gurt an der Saeule: oben der Umlenker, unten die Rolle
            hoehen = np.linspace(float(f.boden(gx)) + .16, h + .27, 12); e = [(gx + d, s * (float(f.y(gx, q)) - .062), q) for q in hoehen for d in (-.022, .022)]; netz("InnenGurt", e, [(2 * i, 2 * i + 1, 2 * i + 3, 2 * i + 2) for i in range(11)], ["Radkasten"])
            y = s * (float(f.y(gx, h + .27)) - .058); bau("Umlenker", (gx, y, h + .27), (.060, .014, .028), "Stahl", .005); y = s * (float(f.y(gx, h - .14)) - .070); bau("Schloss", (gx, y, h - .14), (.034, .008, .050), "Stahl", .003)
            bau("Schnalle", (x + .02, s * .115, z + .02), (.024, .016, .085), "Radkasten", .004); bau("Schnalle", (x + .02, s * .115, z + .063), (.018, .011, .005), "NeonRot", 0)


def sitze(f, k):
    """Sitze, Armaturenbrett und Lenkrad passend zum Fahrer (Huefte, Neigung und Groesse wie in der Tabelle SITZ)"""
    x, z, neig, gr = k["sitz"]; n = math.radians(neig); leder = k.get("leder", "Leder")
    def dreh(p): m = n / 2; return (x + p[0] * math.cos(m) - p[1] * math.sin(m), z + p[0] * math.sin(m) + p[1] * math.cos(m))
    reihen = [(x, z, (.35, -.35), .50)] + ([(k["bank"], z + .02, (0,), 1.22)] if k.get("bank") else [])
    for sx, sz, ys, breit in reihen:
        for y in ys:
            w = min(n * .6 + .10, .16); u = max(sz - .235, float(f.boden(sx)) + .02 + .28 * math.sin(w)); o = sz - .065; felder = (-.16, -.08, 0, .08, .16)
            polster("Sitz", Matrix.Translation((sx + .13, y, (o + u) / 2)) @ Matrix.Rotation(-w, 4, "Y"), .56, breit, o - u, leder, felder); polster("Lehne", Matrix.Translation((sx - .17 - .06, y, sz + .17)) @ Matrix.Rotation(-.20 - n, 4, "Y"), .66, breit * .94, .15, leder, (-.20, -.11, -.02, .07, .16), True)
            for yy in ((y,) if breit < 1 else (-.36, .36)): kasten("Kopfstuetze", (sx - .30 - .28 * math.sin(n), yy, sz + .60 * math.cos(n) ** 1.5), (.10, .25, .17), leder, .045, (0, -.12 - n, 0), 5); [rohr("InnenStange", [(sx - .30 - .28 * math.sin(n) + .004, yy + d, sz + .60 * math.cos(n) ** 1.5 - .06), (sx - .285 - .20 * math.sin(n), yy + d, sz + .42)], .0055, "Stahl", weich=False) for d in (-.055, .055)]
    b, h = k["scheibe"], k["gurt"]
    e, x0 = [], np.linspace(max(b - .66, dreh((.45, .40))[0] + .07), b - .05, 9)  # Armaturenbrett: bleibt ueberall unter Blech und Scheibe
    for j, q in enumerate(x0):
        oben = min(h - .03, *(f.z(q, y) - .055 for y in (0, .35, .6))) - (.05 if j == 0 else .012 if j == 1 else 0); unten = h - .20 + (.03 if j == 0 else 0); w = min(f.y(q, oben), f.y(q, (oben + unten) / 2), f.y(q, unten)) - .055
        e += [(q, y, z) for y, z in ((-w, unten), (-w, oben - .03), (-w + .03, oben), *((w * i / 4, oben) for i in (-3, -1.5, 0, 1.5, 3)), (w - .03, oben), (w, oben - .03), (w, unten))]
    m = 11; netz("Brett", e, [(j * m + i, j * m + (i + 1) % m, (j + 1) * m + (i + 1) % m, (j + 1) * m + i) for j in range(8) for i in range(m)] + [tuple(range(m)), tuple(range(8 * m, 9 * m))], ["Dunkel"]).modifiers.new("k", "EDGE_SPLIT").split_angle = math.radians(50)
    kasten("Bildschirm", (x0[0] + .04, 0, h - .015), (.02, .26, .12), "Glanz", .01, (0, -.2, 0)); kasten("Tunnel", (x + .25, 0, z - .12), (1.0, .20, .16), "Dunkel", .04)
    q = dreh((.45, .40)); c = Vector((q[0], .34, q[1])); a = Vector((-.86 * math.cos(n) - .5 * math.sin(n), 0, -.86 * math.sin(n) + .5 * math.cos(n))).normalized(); q = Vector((0, 0, 1)).rotation_difference(a); r = .185; k["lenk"] = tuple(c)
    rohr("Lenkrad", [tuple(c + q @ Vector((r * math.cos(i * math.pi / 24), r * math.sin(i * math.pi / 24), 0))) for i in range(49)], .014, "Dunkel", weich=False)
    drehteil("Nabe", [(0, .016), (.030, .015), (.056, .009), (.068, -.004), (.066, -.02), (.05, -.05)], c - a * .02, a, "Dunkel", 30); drehteil("InnenKnopf", [(.0125, 0), (.0135, .0025), (.0155, .0025), (.0165, 0)], c - a * .0045, a, "Stahl", 24)
    def speiche(w):  # flach und breit, seitlich mit Tasten
        M = Matrix.Translation(c) @ q.to_matrix().to_4x4() @ Matrix.Rotation(w, 4, "Z"); e = [(.050, -.024, -.018), (.050, .024, -.018), (.105, .017, -.010), (.105, -.017, -.010), (r, .014, 0), (r, -.014, 0)]
        netz("InnenSpeiche", [M @ Vector((x_, y_, z_ + d)) for d in (.005, -.005) for x_, y_, z_ in e], [(0, 1, 2, 3), (3, 2, 4, 5), (7, 6, 9, 8), (8, 9, 11, 10), (1, 0, 6, 7), (2, 1, 7, 8), (4, 2, 8, 10), (0, 3, 9, 6), (3, 5, 11, 9)], ["Stahl"], glatt=False, mods=[("BEVEL", dict(width=.002, segments=2))])
        if abs(math.cos(w)) < .5:
            for d in (-.009, .009): o = kasten("InnenTaste", (0, 0, 0), (.022, .013, .006), "Radkasten", .002); o.matrix_world = M @ Matrix.Translation((.088, d, -.005))
    for w in (math.pi / 2, -math.pi / 2, math.pi): speiche(w)
    rohr("Lenksaeule", [tuple(c - a * .03), tuple(c - a * .40)], .035, "Dunkel"); kasten("Instrumente", (c.x + .22, .34, h + .005), (.16, .34, .07), "Dunkel", .03, (0, -.1, 0))
    cockpit(f, k, float(x0[0]), c)
    kasten("Boden", ((b - .3 + k.get("bank", x - .1) - .4) / 2, 0, f.boden(0) + .045), (b - .3 - k.get("bank", x - .1) + .5, 1.45, .04), "Dunkel", 0)


def schrift(text, x, z, gross, f, s="Dunkel", ab=.0035, tuer=True):
    """Schrift auf der Flanke, legt sich an die Woelbung an, auf beiden Seiten lesbar"""
    for seite in (1, -1):
        c = bpy.data.curves.new("Schrift", "FONT"); c.body = text; c.size = gross; c.align_x = "CENTER"; c.align_y = "CENTER"; c.resolution_u = 6; o = bpy.data.objects.new("s", c); me = bpy.data.meshes.new_from_object(o.evaluated_get(bpy.context.evaluated_depsgraph_get())); bpy.data.objects.remove(o)
        b = bmesh.new(); b.from_mesh(me); bmesh.ops.triangulate(b, faces=b.faces); [bmesh.ops.subdivide_edges(b, edges=[e for e in b.edges if e.calc_length() > .05], cuts=1) for _ in range(2)]; bmesh.ops.triangulate(b, faces=b.faces); me = bpy.data.meshes.new("Schrift")
        for v in b.verts: X = x - seite * v.co.x; Z = z + v.co.y; v.co = (X, seite * (f.y(X, Z) + ab), Z)
        b.normal_update()
        for q in b.faces:
            if q.normal.y * seite < 0: q.normal_flip()
        b.to_mesh(me); b.free(); me.materials.append(stoff(s)); o = bpy.data.objects.new("Schrift", me); bpy.context.scene.collection.objects.link(o)
        if tuer: o["tuer"] = 1 if seite > 0 else 2  # steht auf der Tuer, 1 links, 2 rechts


def blatt(m, b, d):
    """Flaches Schild fuer das Bild T_Kennzeichen (Tools/kennzeichen_malen.py), Sichtseite nach d (+1 vorn, -1 hinten)"""
    o = netz("Kennzeichen", [(m[0] + d * .0056, y * b / 2, m[2] + z * .055) for y, z in ((-d, -1), (d, -1), (d, 1), (-d, 1))], [(0, 1, 2, 3)], ["Kennzeichen"], glatt=False)
    if o.data.polygons[0].normal.x * d < 0: o.data.flip_normals()


def schildbild(o):
    """Bildlage der Kennzeichen, nach Ort: So bleibt sie auch richtig, wenn die Flaechen zerteilt wurden. Von vorn gesehen liegt links bei -y, von hinten bei +y."""
    me = o.data; nr = me.materials.find("Kennzeichen"); u = me.uv_layers.new(name="UVMap")
    for d in (1, -1):
        l = [q for p in me.polygons if p.material_index == nr and p.normal.x * d > 0 for q in p.loop_indices]
        if not l: continue
        e = np.array([me.vertices[me.loops[q].vertex_index].co for q in l]); a, b = e.min(0), e.max(0); w = (e - a) / np.maximum(b - a, 1e-6)
        for q, (_, y, z) in zip(l, w): u.data[q].uv = (y if d > 0 else 1 - y, z)


def lesbar(text, mitte, gross, achse, s="Dunkel"):
    """Kleine flache Schrift (Kennzeichen, Taxischild), Blick in Richtung achse (+1 vorn, -1 hinten)"""
    c = bpy.data.curves.new("Schrift", "FONT"); c.body = text; c.size = gross; c.align_x = c.align_y = "CENTER"; c.resolution_u = 2; c.materials.append(stoff(s)); o = bpy.data.objects.new("Schrift", c); bpy.context.scene.collection.objects.link(o)
    o.location = mitte; o.rotation_euler = (math.pi / 2, 0, achse * math.pi / 2)


# ---------------------------------------------------------------- Zusammenbau
def baue(name):
    k = WAGEN[name]; f = Flaeche(k); n = Netz(f); xf, xr, v, h = f.xf, f.xr, f.vorn, f.hint
    for _ in range(3): n.feiner()
    ra = k.get("lauf", .412)
    loch = [n.schneide("raum", lambda P, a=a: np.maximum(np.hypot(P[:, 0] - a, P[:, 2] - R) - ra, TIEF - P[:, 1]), fein=.03) for a in (v, h)]; n.zu = loch
    form = lambda e, r=.03: (lambda p, q=ecken_rund(e, r): vieleck(p, q))

    # Scheiben: einmal ins Blech, einmal in die Innenhaut
    g = k["glas"]; bug, hb = g.get("rand", .050), g.get("hinten", .075); gx = g["ende"]
    def dachkante(x, y=.62): xx, q = f.R_(x, np.full_like(x, y)); return f.dach(xx) - k.get("dachw", .035) * q, f.dach.ab(xx)
    def seitenglas(p):
        x, z = p[:, 0], p[:, 1]; d, m = dachkante(x); r = bug + (hb - bug) * np.clip((gx[0] + .5 - x) / .9, 0, 1); q = (z - d) / np.sqrt(1 + m * m) + r
        unten = np.interp(x, [a for a, _ in g["unten"]], [b for _, b in g["unten"]]) - z; hint = (gx[0] + gx[1] * (z - k["gurt"]) - x) / math.hypot(1, gx[1])
        d = rund(rund(q, unten, .035), hint, g.get("rund", .05))
        if "luke" in g: a, b, c, e = g["luke"]; d = np.minimum(d, vieleck(p, ecken_rund([(a, c), (b, c), (b, e), (a, e)], .03)))  # kleine Panzerscheibe in der Kastentuer
        return d
    def scheiben(p):
        d = seitenglas(p) + (.026 if g.get("chrom") else .018)
        for x, m, w in g["saeulen"]: d = np.maximum(d, w - np.abs(p[:, 0] - x - m * (p[:, 1] - k["gurt"])))
        return d
    def front(P, r=0.):
        x, y, z = P[:, 0], np.abs(P[:, 1]), P[:, 2]; xx, q = f.R_(x, y)
        return np.maximum(rund(rund((y - f.G(x, z) + k.get("asaeule", .072)) * .95 + r, (g["oben"] - xx) * .9 + r, .05), (f.deck(x, y) + .012 - z) * 1.6 + r, .03), z - f.dach(xx) - .014 + r * .2)
    vorne = lambda C: (C[:, 0] > g["oben"] - .25) & (C[:, 0] < k["scheibe"] + .06) & (C[:, 2] > k["gurt"] - .08)
    heck = None
    if "heckglas" in g:
        q0, q1, sm = g["heckglas"]
        if k.get("ende"): heck = lambda P, r=0.: rund(np.abs(P[:, 2] - (q0 + q1) / 2) - (q1 - q0) / 2 + r, (np.abs(P[:, 1]) - f.G(P[:, 0], P[:, 2]) + sm) + r, .06); hinten = lambda C: (C[:, 0] < xr + .75) & (C[:, 0] < h) & (C[:, 2] > q0 - .1)
        else: heck = lambda P, r=0.: rund(rund(np.abs(P[:, 1]) - f.G(P[:, 0], P[:, 2]) + sm + r, (f.R_(P[:, 0], np.abs(P[:, 1]))[0] - q0) + r, .05), q1 - P[:, 0] + r, .06); hinten = lambda C: (C[:, 0] < q0 + .25) & (C[:, 0] > q1 - .1) & (C[:, 2] > k["gurt"] - .02)
    chrom = g.get("chrom")
    if chrom: a = n.schneide("seite", seitenglas, "Chrom", .0, fein=.022); b = n.schneide("seite", lambda p: seitenglas(p) + .011, "Glanz", .003, nur=a, fein=.03)
    else: b = n.schneide("seite", lambda p: seitenglas(p) + .002, "Glanz", .003, fein=.022)
    glas = [n.schneide("seite", scheiben, "Scheibe", .007, "Glanz", nur=b, fein=.03)]
    b = n.schneide("raum", front, "Glanz", .002, wo=vorne, fein=.03); glas.append(n.schneide("raum", lambda P: front(P, .030), "ScheibeVorn", .004, "Glanz", nur=b, fein=.04))
    if heck: b = n.schneide("raum", heck, "Glanz", .002, wo=hinten, fein=.03); glas.append(n.schneide("raum", lambda P: heck(P, .028), "ScheibeHinten", .004, "Glanz", nur=b, fein=.04))
    i = Netz(f, 22, .13); zu = [i.schneide("seite", lambda p: scheiben(p) - .010, "Scheibe", fein=.05), i.schneide("raum", lambda P: front(P, .018), "Scheibe", wo=vorne, fein=.07)] + ([i.schneide("raum", lambda P: heck(P, .016), "Scheibe", wo=hinten, fein=.07)] if heck else [])

    # Flaechen aus der Liste: (Ansicht, Umriss, Stoff, Tiefe, Rundung[, innere Teile])
    for t in k["teile"]:
        art, e, s, tief, r = t[:5]; w = 0 if art in ("vorn0", "hinten0") else 35; a = art.rstrip("0"); nr = n.schneide(a, form(e, r), s, tief, winkel=w, nur=0 if s == "Lack2" else None, fein=.018, wand=t[6] if len(t) > 6 else "Dunkel")
        for u in (t[5] if len(t) > 5 else ()):
            if u[0] == "band": n.linie(a, u[1], u[2], u[4], w, u[3], nr, "Glanz")
            else: n.schneide(a, form(u[1], u[2]), u[3], u[4], winkel=w, fein=.013, nur=nr, wand="Glanz")
    for art, z, r, s in k.get("striche", ()): n.linie(art.rstrip("0"), z, r, 0., 0 if art.endswith("0") else 35, s)
    sch = k.get("schweller", .045); n.schneide("raum", lambda P: np.maximum(P[:, 2] - f.boden(P[:, 0]) - sch, xr + .16 - P[:, 0]), "Dunkel", 0, wo=lambda C: (C[:, 0] < xf - .08) & (C[:, 2] < .5), fein=.06)
    # Vordertuer: unten der erste Linienzug der Fugen, oben der Fensterrahmen, hinten die Mitte der ersten Saeule
    tl = [tuple(q) for q in glatt(k["fugen"][0][1], 6)]; sx, sm, _ = g["saeulen"][0]; uk = lambda x: float(np.interp(x, [a for a, _ in g["unten"]], [q for _, q in g["unten"]])) + .012; unten = tl[:-1] + [(sx + sm * (uk(sx) - k["gurt"]) + (tl[0][0] - .10 - sx) * q / 6, uk(sx + (tl[0][0] - .10 - sx) * q / 6)) for q in range(7)]
    def tuerform(p): return np.minimum(vieleck(p, unten), np.maximum(np.maximum(seitenglas(p) - .017, sx + sm * (p[:, 1] - k["gurt"]) - p[:, 0]), k["gurt"] - .06 - p[:, 1]))
    zu += [i.schneide("raum", lambda P, a=a: np.maximum(np.hypot(P[:, 0] - a, P[:, 2] - R) - ra - .008, TIEF - .03 - P[:, 1]), fein=.05) for a in (v, h)]
    def flanke(C): return (C[:, 1] > .30) & ((f.normal(C)[:, 1] > .30) | (C[:, 1] > f.G(C[:, 0], C[:, 2]) - .02))  # auch die flache Schulter unter dem Fenster
    tuerraum = lambda P: tuerform(P[:, [0, 2]])
    n.schneide("raum", tuerraum, fein=.05, tuer=True, wo=flanke); i.schneide("raum", lambda P: tuerraum(P) - .012, fein=.05, tuer=True, wo=flanke)
    n.schneide("raum", lambda P: np.abs(tuerraum(P)) - .003, "Dunkel", 0., fein=9., nur=0, wo=flanke)
    for art, z in k["fugen"][1:]:
        n.linie(art.rstrip("0"), glatt(z, 6) if len(z) > 2 else z, .0030, 0., 0 if art.endswith("0") else 35)
    if "zweifarbig" in k: n.schneide("raum", lambda P: k["zweifarbig"] - P[:, 2], "Lack2", 0, nur=0, fein=.05)
    x0, x1 = (xr + .30 if k.get("ende") else k["kabende"]), k["scheibe"] - .06
    n.ausduennen(); n.wenden()
    if ZAEHL: print({("Tuer " if d else "") + n.stoffe[m]: int(((n.M == m) & (n.D == d)).sum()) for m in range(len(n.stoffe)) for d in (False, True)}, "innen", len(i.T), "Punkte", len(n.V))
    def weg_vom_rad(P):  # die Innenhaut darf nirgends in den Radlauf ragen
        for a in (v, h):
            d = P[..., [0, 2]] - (a, R); l = np.linalg.norm(d, axis=-1); w = (l < ra + .006) & (P[..., 1] > TIEF - .02); P[..., 0] = np.where(w, a + d[..., 0] / l * (ra + .006), P[..., 0]); P[..., 2] = np.where(w, R + d[..., 1] / l * (ra + .006), P[..., 2])
        P[..., 1] -= np.sign(P[..., 1]) * .022 * np.clip((k["gurt"] - .10 - P[..., 2]) / .06, 0, 1) * (np.abs(P[..., 1]) > .5)  # hinter eingelassenen Teilen bleibt Luft
        return P
    wagen, tuer, tuer2 = n.fertig(loch, glas, (i, zu, weg_vom_rad, lambda C: (C[:, 0] > (xr if k.get("bank") else k["rueckwand"] - .05)) & (C[:, 0] < k["scheibe"] + .06)))
    ins_netz("Karosserie", *wagen, n.stoffe); ins_netz("Tuerblech", *tuer, n.stoffe)["tuer"] = 1; ins_netz("Tuerblech", *tuer2, n.stoffe)["tuer"] = 2
    ang = max(tl[:14], key=lambda q: q[0])[0]; k["angel"] = (ang, f.y(ang, .62) - .03, .62)  # Scharnier: vorderste Stelle der Tuer
    x, z = k["griffe"][0]; y = f.y(x + .35, z - .14) - TUER
    for s in (1, -1):
        for o in (kasten("Armlehne", (x + .42, s * (y - .03), z - .13), (.62, .08, .05), "Dunkel", .02), kasten("Tuergriff", (x + .62, s * (y - .02), z - .03), (.12, .02, .025), "Chrom", .008), kasten("Tuertasche", (x + .42, s * (y - .015), z - .36), (.60, .05, .12), "Dunkel", .02),
                  kasten("InnenTuer", (x + .33, s * (y - .004), z - .232), (.40, .026, .125), k.get("leder", "Leder"), .012), kasten("InnenTuer", (x + .40, s * (y - .010), z - .072), (.62, .022, .016), "Holz" if k.get("leder", "Leder") == "Leder" else "Felge", .004), kasten("InnenTuer", (x + .62, s * (y - .035), z - .101), (.075, .034, .008), "Stahl", .003),
                  drehteil("InnenBox", [(.044, .012), (.050, .016), (.056, .012), (.058, 0)], (x + .63, s * (y - .002), z - .235), (0, -s, 0), "Stahl", 26), drehteil("InnenBox", [(0, .015), (.030, .013), (.045, .009)], (x + .63, s * (y - .002), z - .235), (0, -s, 0), "Radkasten", 26)): o["tuer"] = 1 if s > 0 else 2
    def schott(x, hoch):  # Trennwand quer durch den Wagen, folgt genau dem Blech
        z = np.linspace(float(f.boden(x)) + .015, hoch, 14); y = np.array([f.y(x, q) - .032 for q in z]); y = np.where(np.minimum(np.hypot(x - v, z - R), np.hypot(x - h, z - R)) < ra + .012, np.minimum(y, TIEF - .006), y)
        q = np.array([[(x, s * a, c) for s in (-1, 1)] for a, c in zip(y, z)]); t = np.array([d for i in range(13) for d in ((q[i, 0], q[i, 1], q[i + 1, 1]), (q[i, 0], q[i + 1, 1], q[i + 1, 0]))]); n = np.zeros_like(t); n[:, :, 0] = 1
        ins_netz("Schott", np.concatenate([t, t[:, ::-1] - (.004, 0, 0)]), np.concatenate([n, -n]), np.zeros(len(t) * 2, int), ["Dunkel"])
    schott(k["scheibe"] + .03, f.z(k["scheibe"] + .03, 0) - .015)
    if not k.get("bank"): schott(k["rueckwand"], f.z(k["rueckwand"], 0) - .015)
    if "heckglas" in g: a, c = k.get("bank", -.42) - .20, (xr + .22 if k.get("ende") else g["heckglas"][1] + .02); kasten("Hutablage", ((a + c) / 2, 0, k["gurt"] - .05), (a - c, 2 * min(.68, *(f.y(q, k["gurt"] - .05) - .05 for q in np.linspace(a, c, 6))), .03), "Dunkel", 0)

    # Radhaus nach innen schliessen
    for a in (v, h):
        for s in (1, -1):
            r = ra + .004; w = [i * 2 * math.pi / 40 for i in range(40)]; e = [(a + r * math.cos(q), s * TIEF, max(R + r * math.sin(q), float(f.boden(a + r * math.cos(q))) - .004)) for q in w]; e = np.array(e); m = np.array([a, s * TIEF, R]); d = np.array([(m, e[i], e[(i + 1) % 40]) for i in range(40)]); d = d[:, ::-1] if s > 0 else d; ny = np.zeros((40, 3, 3)); ny[:, :, 1] = s; ins_netz("Radhaus", np.concatenate([d, d[:, ::-1] - (0, s * .004, 0)]), np.concatenate([ny, -ny]), np.zeros(80, int), ["Dunkel"])

    def auf(art, a, z, ab=0.):
        """Punkt auf der Flaeche von vorn oder hinten gesehen"""
        d = 1 if art == "vorn" else -1; o = (xf - .55 if d > 0 else xr + .55); p = f.strahl(np.array([[o, abs(a), z]]), np.array([[d, 0., 0]]), 1.2)[0]; return (p[0] + d * ab, a, z)
    for art, z, y0, y1, r, s, ab in k.get("staebe", ()):  # waagerechte Staebe
        for q in (z if isinstance(z, (list, tuple)) else [z]):
            y = np.linspace(y0, y1, 9); rohr("Stab", [auf(art, a, q, ab) for a in y], r, s, weich=False, fein=1)
            if y0 > 0: rohr("Stab", [auf(art, -a, q, ab) for a in y], r, s, weich=False, fein=1)
    for art, y, z0, z1, r, s, ab in k.get("streben", ()):  # senkrechte Staebe
        for q in y:
            for u in (1, -1): rohr("Strebe", [auf(art, u * q, z, ab) for z in np.linspace(z0, z1, 7)], r, s, weich=False, fein=1)
    for y, z, r, ab in k.get("linsen", ()):
        for u in (1, -1):
            m = auf("vorn", u * y, z, ab); ach = (1, u * .12, 0); drehteil("Linse", [(0, r * .42), (r * .5, r * .36), (r * .82, r * .16), (r * .88, 0)], m, ach, "Lampe", 20); drehteil("Linsenring", [(r * .88, -.004), (r * .90, r * .10), (r * 1.08, r * .06), (r * 1.14, -.01)], m, ach, "Chrom", 24)
    for y, z, r, b in k.get("rohre", ()):  # Auspuff, b = Breite zu Hoehe
        for u in (1, -1):
            m = auf("hinten", u * y, z, .012); o = drehteil("Auspuff", [(r * .80, -.10), (r * .84, .0), (r * .95, .010), (r, .0), (r, -.10)], (0, 0, 0), (-1, 0, 0), "Chrom", 24); q = drehteil("Schlund", [(r * .82, -.05), (0, -.05)], (0, 0, 0), (-1, 0, 0), "Dunkel", 16)
            for t in (o, q): t.data.transform(Matrix.Translation(m) @ Matrix.Diagonal((1, b, 1, 1)))
    if "zeichen" in k:  # eigenes Zeichen: Ring mit Welle
        for art, z, r in k["zeichen"]:
            m = auf(art, 0, z, .002); a = (1 if art == "vorn" else -1, 0, k.get("zneig", .15)); drehteil("Zeichen", [(r * .74, .002), (r * .78, .006), (r * .96, .006), (r, 0)], m, a, "Chrom", 24); drehteil("Zeichengrund", [(0, .002), (r * .76, .002)], m, a, "Glanz", 24)
            c = Vector(m) + Vector(a).normalized() * .004; rohr("Welle", [tuple(c + Vector((0, r * t, r * .22 * math.sin(t * 4.2) - t * 0))) for t in np.linspace(-.72, .72, 6)], r * .085, "Chrom", fein=0)
    for art, z, b in (("hinten", *k["schild"]), ("vorn", *k["schildv"])):  # neutrales Kennzeichen
        d = 1 if art == "vorn" else -1; m = Vector(auf(art, 0, z, .012)); m.x = max(d * auf(art, a, zz, .008)[0] for a in (0, b / 2) for zz in (z - .05, z + .05)) * d; kasten("Rahmen", m, (.010, b + .006, .116), "Dunkel", .004); blatt(m, b, d); kasten("Halter", m - Vector((d * .012, 0, 0)), (.03, b + .02, .125), "Dunkel", .006)

    alt = set(bpy.data.objects)
    for x, z in k["griffe"][:1]: griffe(f, k, x, z)
    spiegel(f, *k["spiegel"], k.get("spiegelstoff", "Lack"))
    for o in set(bpy.data.objects) - alt:  # Griffe und Spiegel gehoeren zu den Tueren
        o["tuer"] = 1 if sum(q[1] for q in o.bound_box) + o.location.y * 8 > 0 else 2
    for x, z in k["griffe"][1:]: griffe(f, k, x, z)
    sitze(f, k)
    b = k["scheibe"]
    for y0, y1 in ((.52, -.04), (-.08, -.60)):  # Scheibenwischer
        p = []
        for t in np.linspace(0, 1, 7): y = y0 + (y1 - y0) * t; x = b - .055 - .11 * (y / .7) ** 2 - .05 * t - k.get("wisch", 0); p.append((x, y, f.z(x, abs(y)) + .010))
        rohr("Wischer", p, .006, "Dunkel", fein=1)
    for z, y0, y1, r, s in k.get("leisten", ()): rohr("Leiste", [(0, 0, 0)] * 2, r, s)
    zusatz(name, k, f, auf)
    return k


def griffe(f, k, x, z):
    for s in (1, -1): y = f.y(x, z); w = math.atan2(f.y(x + .08, z) - f.y(x - .08, z), .16); kasten("Griff", (x, s * (y + .014), z), (.20, .020, .026), k.get("griffstoff", "Lack"), .010, (0, 0, s * w)); kasten("Griffmulde", (x, s * (y + .001), z), (.215, .012, .040), "Glanz", .005, (0, 0, s * w))


def zusatz(name, k, f, auf):
    if name == "Polizei":
        z = f.z(-.35, 0) + .015; kasten("Balkenfuss", (-.35, 0, z + .012), (.20, 1.12, .035), "Dunkel", .012)
        for s in (1, -1): kasten("Blaulicht", (-.35, s * .36, z + .075), (.25, .50, .095), "Blaulicht", .035, stufen=3); kasten("Balkenende", (-.35, s * .59, z + .070), (.22, .06, .085), "Glanz", .025)
        kasten("Balkenmitte", (-.35, 0, z + .072), (.23, .22, .085), "Glanz", .02)
        schrift("POLIZEI", k["schriftx"], .80, .205, f)
        x = auf("vorn", 0, .62, 0)[0]  # Rammbuegel
        for s in (1, -1): rohr("Buegel", [(x - .10, s * .30, .40), (x + .07, s * .30, .42), (x + .085, s * .30, .60), (x + .06, s * .29, .84)], .024, "Dunkel")
        for z in (.50, .68, .84): rohr("Quer", [(x + (.08 if z < .8 else .062), .31, z), (x + (.08 if z < .8 else .062), -.31, z)], .022, "Dunkel")
        for s in (1, -1): rohr("Reling", [(q, s * (f.G(q, 1.70) - .06), f.z(q, float(f.G(q, 1.70)) - .06) + (.045 if 0 < i < 8 else .0)) for i, q in enumerate(np.linspace(-.05, -1.95, 9))], .014, "Glanz")
    if name == "Taxi":
        z = f.z(-.30, 0); kasten("Schildfuss", (-.30, 0, z + .012), (.16, .42, .03), "Dunkel", .01); kasten("Taxischild", (-.30, 0, z + .085), (.12, .46, .13), "Taxischild", .03)
        for s in (1, -1): lesbar("TAXI", (-.30 + s * .0605, 0, z + .085), .115, s)
        for s in (1, -1): rohr("Reling", [(q, s * (f.G(q, 1.40) - .07), f.z(q, float(f.G(q, 1.40)) - .07) + (.035 if 0 < i < 8 else .0)) for i, q in enumerate(np.linspace(-.05, -1.95, 9))], .012, "Chrom")
    if name == "Roadster":  # Heckfluegel
        x, z = f.xr + .20, f.z(f.xr + .22, .3)
        for s in (1, -1): kasten("Stuetze", (x + .02, s * .48, z + .06), (.12, .018, .17), "Glanz", .006, (0, .25, 0))
        e, fl = [], []; pr = [(.13, .0), (.10, .014), (.02, .020), (-.08, .024), (-.13, .034), (-.128, .026), (-.06, .008), (.04, -.004)]; ys = np.linspace(-.80, .80, 13)
        for y in ys: e += [(x - .02 - .10 * (y / .8) ** 2 + a, y, z + .145 - .025 * (y / .8) ** 4 + b) for a, b in pr]
        for i in range(12): fl += [(i * 8 + j, (i + 1) * 8 + j, (i + 1) * 8 + (j + 1) % 8, i * 8 + (j + 1) % 8) for j in range(8)]
        netz("Fluegel", e, fl + [tuple(range(8)), tuple(range(96, 104))], ["Lack"])
    if name == "Kastenwagen":  # Geldtransporter
        schrift("HALDENWERT", -2.0, 1.10, .20, f, "Lack2", tuer=False)
        a, b, c, e = k["glas"]["luke"]
        for s in (1, -1):
            kasten("Blende", ((a + b) / 2, s * (f.y((a + b) / 2, 1.86) - .05), 1.86), (b - a + .10, .012, e - c + .10), "Dunkel", 0)  # man sieht nicht hinein
            for z in (1.27, 1.72, 2.18): x, _, _ = auf("hinten", s * .87, z); kasten("Scharnier", (x - .006, s * .865, z), (.032, .10, .060), "Dunkel", .010)
            for z in (.80, 1.50, 2.10): kasten("Scharnier", (-.448, s * (f.y(-.448, z) + .004), z), (.050, .026, .10), "Dunkel", .008)
            y = f.y(-1.03, 1.12); kasten("Griffplatte", (-1.03, s * (y + .003), 1.12), (.10, .012, .20), "Dunkel", .005); kasten("Griff", (-1.03, s * (y + .022), 1.12), (.030, .030, .16), "Chrom", .010)
            kasten("Trittstufe", (-.79, s * .90, .36), (.70, .16, .035), "Dunkel", .010)
            rohr("Regenleiste", [(x, s * (f.y(x, 2.36) + .003), 2.36) for x in np.linspace(.10, -2.82, 14)], .009, "Dunkel", fein=0)
            x, _, _ = auf("hinten", s * .42, 1.40); rohr("Riegelstange", [(x - .020, s * .09, z) for z in (.66, 1.3, 2.22)], .011, "Chrom", weich=False, fein=0)
        x, _, _ = auf("hinten", .05, 1.20); kasten("Riegel", (x - .024, 0, 1.20), (.035, .26, .035), "Chrom", .010)
        kasten("Trittbrett", (f.xr - .05, 0, .40), (.16, 1.50, .05), "Dunkel", .012)
        kasten("Klima", (-1.6, 0, f.z(-1.6, 0) + .06), (.80, .74, .13), "Lack2", .035)
        for s in (1, -1): kasten("Rundumlicht", (.02, s * .62, f.z(.02, .62) + .035), (.10, .20, .075), "Blinker", .020)
    if name == "Limousine":
        for s in (1, -1): rohr("Leiste", [(x, s * (f.y(x, .315) + .001), .315) for x in np.linspace(f.vorn - .47, f.hint + .47, 9)], .008, "Chrom", fein=0)


def kuerzen(P, N, M, lang=.125):
    """Lange Kanten halbieren, bis keine mehr laenger ist: Beulen verschieben im Spiel die Punkte, dafuer muessen genug da sein"""
    while True:
        nxt = [1, 2, 0]; l = np.linalg.norm(P[:, nxt] - P, axis=2) > np.where(np.isin(M, ["Innen", "Leder", "Radkasten"]), 9, lang)[:, None]; z = l.sum(1)
        if not z.any(): return P, N, M
        mp, mn = (P + P[:, nxt]) / 2, N + N[:, nxt]; mn = mn / np.maximum(np.linalg.norm(mn, axis=2, keepdims=True), 1e-9); aus = [(P[z == 0], N[z == 0], M[z == 0])]
        for k in range(3):  # Ecken 0..2, Kantenmitten 3..5
            r = [(k + i) % 3 for i in range(3)]; ecke = lambda w, q: np.stack([(A[w][:, r[i]] if i < 3 else B[w][:, r[i - 3]]) for i in q], 1)
            for w, drei in (((z == 1) & l[:, k], [(0, 3, 2), (3, 1, 2)]), ((z == 2) & ~l[:, k], [(0, 1, 4), (0, 4, 5), (5, 4, 2)]), ((z == 3) & (k == 0), [(0, 3, 5), (3, 1, 4), (5, 4, 2), (3, 4, 5)])):
                if not w.any(): continue
                for t in drei:
                    A, B = P, mp; p = ecke(w, t); A, B = N, mn; aus.append((p, ecke(w, t), M[w]))
        P, N, M = (np.concatenate([a[i] for a in aus]) for i in range(3))


def kiste(P):
    """Mitte und halbe Ausdehnung in Unreal: cm, x vorn, y rechts, z oben"""
    a, b = P.min((0, 1)), P.max((0, 1)); return (a + b) / 2 * (100, -100, 100), (b - a) / 2 * 100


def innenmass(k):
    """Neigung der Lehne in Grad, Wagenboden bei den Fuessen, Innenhimmel ueber dem Kopf und Mitte des Fahrertuergriffs (y links negativ) in cm"""
    f = Flaeche(k); x, _, neig, _ = k["sitz"]; kopf = x - .80 * math.sin(math.radians(neig)); gx, gz = k["griffe"][0]
    return neig, (float(f.boden(0)) + .065) * 100, (min(f.z(kopf + q, .34) for q in (-.10, 0, .10)) - DICK) * 100, gx * 100, -(f.y(gx, gz) + .014) * 100, gz * 100


def tuerwand(t, angel, griff, eins=100.):
    """Abstand der Tuer von der Wagenmitte innen, wo die Hand sie zuzieht, in 65, 75 ... 125 cm Hoehe. angel und griff: (x, z) in cm. eins: cm je Einheit des Modells"""
    from mathutils import Vector
    aus = []; x0 = angel[0] + (griff[0] - angel[0]) * .79; m = t.matrix_world.inverted()
    for z in range(65, 126, 10):
        y = []
        for x in range(-8, 9, 4):
            for h in (-3, 0, 3):
                da, wo, _, _ = t.ray_cast(m @ (Vector((x0 + x - angel[0], -70, z + h - angel[1])) / eins), (m.to_3x3() @ Vector((0, 1, 0))).normalized())
                if da: y.append((t.matrix_world @ wo).y * eins)
        aus.append(min(y) if y else 0)
    return aus  # noch ab der Angel


def daten(name, k, ziel, t):
    """Zeile dieses Wagens in WagenData.inl ersetzen (Aufbau: FWagenmass in Core/CallowayGlas.h)"""
    import fcntl
    r = lambda q: ", ".join("%g" % round(float(x) + 0., 1) for x in q); a, b = k["huelle"]; x, lage, neig, gross = k["sitz"]; c = k["lenk"]; art = {"Vorn": 0, "Hinten": 1, "Tuer": 2, "LinksHinten": 2, "Rechts": 3, "RechtsHinten": 3}
    s = ["{\"%s\", %d, %s, %s}" % (n, art[n[7:]], "true" if n == "ScheibeTuer" else "false", r((*m, *h))) for n, m, h in k["scheiben"]]
    an = k["angel"]; w = [q + an[1] * 100 if q else 0 for q in tuerwand(t, (an[0] * 100, an[2] * 100), (k["griffe"][0][0] * 100, 0))]
    zeile = '{"SM_%s", %s, {%s}, %s, {%s}}, // Bug %s, Scheinwerfer rechts %s, Ruecklicht rechts %s' % (name, r(((b[0] - a[0]) * 100, k["breite"] * 100, b[2] * 100, k["vorn"] * 100, k["hinten"] * 100, SPUR * 100, *(k["angel"] * np.array((100, -100, 100))), x * 100, -34, lage * 100, x * 100, 34, lage * 100, c[0] * 100, -c[1] * 100, c[2] * 100)), ", ".join(s), r(innenmass(k)), r(w), r((b[0] * 100,)), r(k["licht"]), r(k["rueck"]))
    with open(ziel + ".sperre", "w") as sp:
        fcntl.flock(sp, fcntl.LOCK_EX); alt = [q for q in open(ziel, encoding="utf-8").read().split("\n") if q.startswith("{") and not q.startswith('{"SM_%s"' % name)] if os.path.exists(ziel) else []
        with open(ziel, "w", encoding="utf-8") as d: d.write(KOPF + "\n".join(sorted(alt + [zeile], key=lambda q: list(WAGEN).index(q.split('"')[1][3:]))) + "\n")
        os.remove(ziel + ".sperre")


KOPF = """// Erzeugt von Tools/autos_bauen.py. Nicht von Hand aendern. Alles in cm: x vorn, y rechts, z oben, z = 0 ist der Boden.
"""


def zusammen(name, behalten=(), tuer=0, k=None, blech=True):
    """Teile zu einem Netz verbinden, Normalen bleiben erhalten. tuer: nur die Teile der Vordertuer, 1 links, 2 rechts"""
    dg = bpy.context.evaluated_depsgraph_get(); teile = []
    for o in list(bpy.data.objects):
        if o in behalten or o.type not in ("MESH", "CURVE", "FONT") or (o.get("tuer") or 0) != tuer: continue
        me = bpy.data.meshes.new_from_object(o.evaluated_get(dg), depsgraph=dg); me.transform(o.matrix_world); me.calc_loop_triangles(); m = len(me.loop_triangles)
        if not m: continue
        l = np.empty(m * 3, np.int32); me.loop_triangles.foreach_get("loops", l); vi = np.empty(m * 3, np.int32); me.loop_triangles.foreach_get("vertices", vi); co = np.empty(len(me.vertices) * 3); me.vertices.foreach_get("co", co); cn = np.array([tuple(q.vector) for q in me.corner_normals]); mi = np.empty(m, np.int32); me.loop_triangles.foreach_get("material_index", mi)
        P, N = co.reshape(-1, 3)[vi].reshape(-1, 3, 3), cn[l].reshape(-1, 3, 3)
        if o.name.split('.')[0] in ('Nabe', 'Auspuff', 'Spiegel', 'Zeichen', 'Zeichengrund', 'Schlund', 'Glas', 'InnenGurt', 'InnenKnopf', 'InnenUhr', 'InnenBecher', 'InnenBox', 'InnenSchaltung', 'InnenKarte'): P, N, mi = np.concatenate([P, (P - N * .0008)[:, ::-1]]), np.concatenate([N, -N[:, ::-1]]), np.concatenate([mi, mi])  # offene Teile von beiden Seiten zeigen
        if o.name.split('.')[0] in ('Brett', 'Instrumente', 'Tunnel', 'Boden', 'Hutablage', 'Schott', 'Lenkrad', 'Lenksaeule', 'Nabe', 'Armlehne', 'Tuertasche', 'Lehne', 'Sitz', 'Kopfstuetze', 'Bildschirm') or o.name.startswith('Innen'): fest = True  # Innenraum: wird nicht verbeult
        else: fest = False
        if ZAEHL: print('  -', o.name, m)
        teile.append((P, N, [me.materials[min(i, len(me.materials) - 1)].name for i in mi] if not fest else ['Radkasten' if me.materials[min(i, len(me.materials) - 1)].name == 'Dunkel' else me.materials[min(i, len(me.materials) - 1)].name for i in mi]))
    P, N, M = np.concatenate([t[0] for t in teile]), np.concatenate([t[1] for t in teile]), np.array([x for t in teile for x in t[2]], dtype=object)
    w = M == "Blinker"; M[w] = np.where(P[w].mean(1)[:, 1] > 0, "BlinkerL", "BlinkerR")  # y zeigt hier nach links, jede Seite blinkt fuer sich
    if k:  # Seitenscheiben einzeln benennen, damit jede fuer sich zerspringen kann
        w = M == "Scheibe"; c = P[w].mean(1)
        M[w] = ("", "ScheibeTuer", "ScheibeRechts")[tuer] if tuer else np.where(c[:, 1] > 0, "ScheibeLinksHinten", "ScheibeRechtsHinten")
        if not tuer: k["huelle"] = P.min((0, 1)), P.max((0, 1))
        w = np.isin(M, ["Lack", "Dunkel"]) & (np.abs(P[:, :, 0]).min(1) < .3) & (P[:, :, 2].max(1) < k["gurt"] - .1); k["breite"] = max(k.get("breite", 0), np.abs(P[w][:, :, 1]).max() * 2 if w.any() else 0)
        k.setdefault("scheiben", []).extend((x, *kiste(P[M == x])) for x in STOFFE if x.startswith("Scheibe") and (M == x).any())
        for x, z in (("licht", ("Led", "Lampe")), ("rueck", ("Ruecklicht",))):
            w = np.isin(M, z) & (P[:, :, 1].mean(1) < -.25) & (np.abs(P[:, :, 0].mean(1)) > 1.2)
            if not tuer: k[x] = kiste(P[w])[0]
        if tuer: P = P - np.array(k["angel"]) * (1, 1 if tuer == 1 else -1, 1)
    if blech and not name.startswith("SM_Rad"): P, N, M = kuerzen(P, N, M)  # kurze Kanten, damit sich Blech verbeulen kann
    M[M == "Radkasten"] = "Dunkel"
    alle = [s for s in STOFFE if (M == s).any()]; M = np.array([alle.index(x) for x in M])
    for o in list(bpy.data.objects):
        if o not in behalten and (o.get("tuer") or 0) == tuer: bpy.data.objects.remove(o)
    if ZAEHL: print({s: int((M == i).sum()) for i, s in enumerate(alle)})
    o = ins_netz(name, P, N, M, alle); schildbild(o) if "Kennzeichen" in alle else None; return o


def bildflaechen(o):
    """Leinwaende (Stoff Gemaelde) bekommen Bildkoordinaten: jede Flaeche fuer sich, aufrecht, ohne das Bild zu verzerren. Die ganze Zahl davor waehlt eines der acht Bilder (T_Gemaelde)."""
    me = o.data; nr = next((i for i, m in enumerate(me.materials) if m and m.name.split(".")[0] == "Gemaelde"), -1); fl = [p for p in me.polygons if p.material_index == nr]
    if nr < 0 or not fl: return
    lage = me.uv_layers.active or me.uv_layers.new(name="UVMap"); eck = {}; vater = {p.index: p.index for p in fl}
    def wurzel(i):
        while vater[i] != i: i = vater[i]
        return i
    for p in fl:
        n = tuple(round(q * 20) for q in p.normal)
        for v in p.vertices: k = (n, tuple(round(q * 2000) for q in me.vertices[v].co)); vater[wurzel(p.index)] = wurzel(eck.setdefault(k, p.index))
    gruppen = {}
    for p in fl: gruppen.setdefault(wurzel(p.index), []).append(p)
    for g in gruppen.values():
        n = g[0].normal.copy(); oben = Vector((0, 0, 1)) - n * n.z; oben = oben.normalized() if oben.length > .3 else Vector((0, 1, 0)); rechts = oben.cross(n); orte = [me.vertices[v].co for p in g for v in p.vertices]; a, b = [q.dot(rechts) for q in orte], [q.dot(oben) for q in orte]
        br, ho = max(max(a) - min(a), 1e-4), max(max(b) - min(b), 1e-4); s = br / ho / (4 / 3); su, sv = min(1, s), min(1, 1 / s); m = sum(orte, Vector()) / len(orte); feld = int(abs(m.x * 37.7 + m.y * 91.3 + m.z * 17.1 + br * 53)) % 8
        for p in g:
            for l in p.loop_indices: q = me.vertices[me.loops[l].vertex_index].co; lage.data[l].uv = (feld + .5 + ((q.dot(rechts) - min(a)) / br - .5) * su * .994, .5 + ((q.dot(oben) - min(b)) / ho - .5) * sv * .994)


def ausgeben(o, ordner):
    bildflaechen(o)
    s = bpy.context.scene; s.unit_settings.system = "METRIC"; s.unit_settings.scale_length = .01
    o.scale = (100,) * 3; bpy.ops.object.select_all(action="DESELECT"); o.select_set(True); bpy.context.view_layer.objects.active = o; bpy.ops.object.transform_apply(scale=True)
    bpy.ops.export_scene.fbx(filepath=f"{ordner}/{o.name}.fbx", use_selection=True, object_types={"MESH"}, mesh_smooth_type="FACE", add_leaf_bones=False, bake_anim=False, axis_forward="-Y", axis_up="Z")
    o.scale = (.01,) * 3; bpy.ops.object.transform_apply(scale=True)


def durchsichtig():
    """Rueckseiten ausblenden wie Unreal: So faellt jedes Loch und jede falsch gewickelte Flaeche auf"""
    for m in MAT.values():
        if m.name.startswith("Scheibe"): continue
        t = m.node_tree; aus = next(q for q in t.nodes if q.type == "OUTPUT_MATERIAL"); b = next(q for q in t.nodes if q.type == "BSDF_PRINCIPLED"); g, d, x = t.nodes.new("ShaderNodeNewGeometry"), t.nodes.new("ShaderNodeEmission"), t.nodes.new("ShaderNodeMixShader")
        d.inputs[0].default_value = (1, 0, 1, 1); d.inputs[1].default_value = 3; t.links.new(g.outputs["Backfacing"], x.inputs[0]); t.links.new(b.outputs[0], x.inputs[1]); t.links.new(d.outputs[0], x.inputs[2]); t.links.new(x.outputs[0], aus.inputs[0])


def schildprobe(nr):
    """Nur fuer die Vorschau: ein Kennzeichen vom Bild auf den Wagen"""
    b = os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "Rohdaten", "Texturen", "T_Kennzeichen.png")
    if "Kennzeichen" not in MAT or not os.path.exists(b): return
    t = MAT["Kennzeichen"].node_tree; i, v, k = t.nodes.new("ShaderNodeTexImage"), t.nodes.new("ShaderNodeMapping"), t.nodes.new("ShaderNodeTexCoord"); i.image = bpy.data.images.load(b)
    v.inputs["Location"].default_value = (nr % 8 / 8, 1 - (nr // 8 + 1) / 32, 0); v.inputs["Scale"].default_value = (1 / 8, 1 / 32, 1); t.links.new(k.outputs["UV"], v.inputs[0]); t.links.new(v.outputs[0], i.inputs[0])
    t.links.new(i.outputs[0], next(q for q in t.nodes if q.type == "BSDF_PRINCIPLED").inputs["Base Color"])


def bild(pfad, von=(5.2, -5.0, 1.5), ziel=(-.05, 0, .62), linse=50, breit=1000, hoch=560, proben=int(os.environ.get('PROBEN', 24))):
    """Studio mit Lichtdecke, damit man die Flaechen im Lack beurteilen kann"""
    s = bpy.context.scene; w = bpy.data.worlds.new("w"); s.world = w; w.use_nodes = True; w.node_tree.nodes["Background"].inputs[0].default_value = (.20, .23, .28, 1)
    bpy.ops.mesh.primitive_plane_add(size=80); b = bpy.data.materials.new("Boden"); b.use_nodes = True; q = next(k for k in b.node_tree.nodes if k.type == "BSDF_PRINCIPLED"); q.inputs["Base Color"].default_value = (.06, .062, .066, 1); q.inputs["Roughness"].default_value = .35; bpy.context.object.data.materials.append(b)
    for p, e, g, h in (((0, 0, 5.5), 420, 7.5, 1.6), ((2, -7, 3.2), 420, 6, 1.4), ((-6, 5, 3), 380, 5, 2), ((7, 3, 2.6), 260, 4, 1.4)):
        l = bpy.data.lights.new("l", "AREA"); l.energy = e; l.shape = "RECTANGLE"; l.size, l.size_y = g, h; q = bpy.data.objects.new("l", l); s.collection.objects.link(q); q.location = p; q.rotation_euler = (Vector((0, 0, .5)) - q.location).to_track_quat("-Z", "Y").to_euler()
    c = bpy.data.objects.new("c", bpy.data.cameras.new("c")); s.collection.objects.link(c); s.camera = c; c.location = von; c.rotation_euler = (Vector(ziel) - c.location).to_track_quat("-Z", "Y").to_euler(); c.data.lens = linse
    s.render.engine = "CYCLES"; s.cycles.samples = proben; s.cycles.use_denoising = True; s.render.resolution_x, s.render.resolution_y = breit, hoch; s.view_settings.view_transform = "AgX"; s.cycles.max_bounces = 6
    s.render.filepath = pfad; s.render.image_settings.file_format = "PNG"; bpy.ops.render.render(write_still=True)


BLICK = {"stirn": ((3.4, -.5, 1.42), (.2, 0, 1.08), 62), "gross": ((8.2, -7.0, 2.3), (-.15, 0, 1.15), 50), "gross2": ((-8.2, -7.0, 2.4), (-.25, 0, 1.15), 50), "gross3": ((0, -13, 1.5), (-.18, 0, 1.15), 70), "vorn": ((5.4, -4.9, 1.45), (-.02, 0, .62), 50), "hinten": ((-5.4, -4.9, 1.6), (-.02, 0, .62), 50), "seite": ((0, -8.6, 1.05), (-.05, 0, .68), 56), "nah": ((4.3, -2.2, 1.0), (1.6, -.3, .62), 50), "tuer": ((.9, -3.4, 1.55), (0, -.3, .95), 45), "front": ((8, 0, .9), (0, 0, .66), 100), "heck": ((-8, 0, 1.0), (0, 0, .7), 100), "luke": ((-3.2, -3.0, .9), (-.8, -.9, .5), 90), "rechts": ((1.2, -3.6, 1.6), (0, .1, .7), 40), "innen": ((.5, .35, .98), (-.6, -.75, .5), 18), "innen2": ((-.05, .0, 1.05), (1.0, .1, .6), 18), "innen3": ((.4, -.3, .9), (-.9, .6, .5), 18), "schulter": ((.6, 3.2, 1.3), (.15, .85, .72), 85), "bogen": ((-3.4, -3.6, 1.5), (-1.2, -.95, .72), 170), "falz": ((.6, 3.4, 1.2), (.15, .95, .60), 220), "links": ((3.0, 5.6, 1.6), (.1, 0, .62), 50), "einstieg": ((1.0, 3.4, 1.7), (.25, .2, .75), 40), "unten": ((-4.6, -3.6, .12), (-.4, 0, .55), 50), "oben": ((3, -4, 4.5), (0, 0, .7), 45)}
VORSCHAU = {"Limousine": (.006, .007, .011), "Coupe": (.012, .10, .055), "Roadster": (.24, .012, .02), "Lieferwagen": (.30, .29, .24), "Staatskarosse": (.55, .54, .50), "Polizei": (.008, .008, .010), "Taxi": (.45, .25, .02), "Kastenwagen": (.010, .030, .13)}  # nur fuer die Vorschau


if __name__ == "__main__":
    bpy.ops.wm.read_factory_settings(use_empty=True); bpy.context.preferences.view.use_translate_new_dataname = False
    ordner, name = os.path.abspath(sys.argv[1]), sys.argv[2]; art = sys.argv[3] if len(sys.argv) > 3 else ""
    if name.split("_")[0] == "Rad": rad(name[4:]); o = zusammen("SM_" + name); k = None
    else:
        k = baue(name); t = zusammen("SM_" + name + "_Tuer", tuer=1, k=k); t2 = zusammen("SM_" + name + "_Tuer2", (t,), tuer=2, k=k); o = zusammen("SM_" + name, (t, t2), k=k); print("## Tuer", name, "Dreiecke", len(t.data.polygons), "Scharnier cm (x vorn, y rechts, z oben)", [round(q * 100, 1) for q in (k["angel"][0], -k["angel"][1], k["angel"][2])], "Sitz", k["sitz"])
        if art != "nurbild": ausgeben(t, ordner); ausgeben(t2, ordner)
        kern = os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "Source", "TheCalloway", "Core"); daten(name, k, os.path.join(kern if os.path.isdir(kern) and art != "nurbild" else ordner, "WagenData.inl"), t)
        if "ohneglas" in sys.argv:
            for q in (o, t, t2): d = bmesh.new(); d.from_mesh(q.data); bmesh.ops.delete(d, geom=[f for f in d.faces if q.data.materials[f.material_index].name.startswith("Scheibe")], context="FACES"); d.to_mesh(q.data); d.free()
    print("##", name, "Dreiecke", len(o.data.polygons), "Punkte", len(o.data.vertices), "Masse", [round(x, 2) for x in o.dimensions])
    if art != "nurbild": ausgeben(o, ordner)
    if art:
        bpy.context.scene.unit_settings.scale_length = 1
        if k:
            rad(name if name in RAEDER else ""); r = zusammen("SM_Rad", (o, t, t2))
            for q, s in ((t, 1), (t2, -1)): q.matrix_world = Matrix.Translation(Vector((k["angel"][0], s * k["angel"][1], k["angel"][2]))) @ Matrix.Rotation(math.radians(-62 * s if "offen" in sys.argv else 0), 4, "Z")
            for x in (k["vorn"], k["hinten"]):
                for s in (1, -1): c = r.copy(); bpy.context.scene.collection.objects.link(c); c.matrix_world = Matrix.Translation((x, s * SPUR, R)) @ Matrix.Rotation(0 if s > 0 else math.pi, 4, "Z")
            bpy.data.objects.remove(r)
            b = next(q for q in stoff("Lack").node_tree.nodes if q.type == "BSDF_PRINCIPLED"); b.inputs["Base Color"].default_value = (*VORSCHAU[name], 1); schildprobe(list(VORSCHAU).index(name) * 11 + (16 if name == "Polizei" else 32 if name == "Taxi" else 60))
        if "rueck" in sys.argv: durchsichtig()
        for a in [q for q in sys.argv[4:] if q in BLICK] or ["vorn"]:
            von, ziel, l = BLICK[a]
            if not k: von, ziel, l = (.7, 1.5, .35), (0, 0, 0), 70
            bild(f"{ordner}/{name}_{a}.png", von, ziel, l)
            for q in list(bpy.data.objects):
                if q.type in ("LIGHT", "CAMERA") or q.name.startswith("Plane"): bpy.data.objects.remove(q)
