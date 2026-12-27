"""Malt Leben in die Gesichter: Haarwurzeln unter dem Ansatz, Bartschatten, durchblutete Wangen, Augenschatten, Poren, Leberflecke und Schatten in Falten.

Wird von menschen_bauen.py benutzt. Gemalt wird nicht nach Bildpunkten, sondern nach der Stelle am echten Kopf: Fuer jeden Punkt des Hautbilds
ist bekannt, wo er im Raum liegt. Deshalb passt es bei allen Figuren, egal wie das Gesicht geformt ist.
"""
import math
import bpy
import numpy as np
from mathutils import Vector
from mathutils.bvhtree import BVHTree
from falten_bauen import rausch

# Bartschatten 0 bis 1. Lucian bekommt seinen Bart von bart_malen.py
STOPPEL = {"Lucian": .10, "Leib1": .42, "Leib2": .46, "Gang1": .72, "Gang2": .55, "Gang3": .16, "Mann1": .26, "Mann2": .30, "Mann3": .40, "Mann4": .20}


def weich(a, b, w): x = np.clip((w - a) / (b - a), 0, 1); return x * x * (3 - 2 * x)


def lage(haut, N, ab_z):
    """Je Bildpunkt die Stelle im Raum und der Lichteinfall (0 bis 1), nur Kopf und Hals. Dazu, wo Lippen und Ohren sind."""
    dg = bpy.context.evaluated_depsgraph_get(); me = haut.evaluated_get(dg).data; M = haut.matrix_world; E = np.array([M @ v.co for v in me.vertices]); NO = np.array([M.to_3x3() @ v.normal for v in me.vertices])
    uv = me.uv_layers.active.data; namen = [m.name.lower() if m else "" for m in haut.data.materials]; baum = BVHTree.FromPolygons([Vector(e) for e in E], [tuple(p.vertices) for p in me.polygons])
    # Himmelslicht je Ecke: wie viele von 40 Strahlen kommen ins Freie
    rng = np.random.default_rng(3); r = rng.normal(0, 1, (40, 3)); r /= np.linalg.norm(r, axis=1)[:, None]; frei = np.ones(len(E))
    for i in np.where(E[:, 2] > ab_z)[0]:
        n = NO[i]; d = r + n * 1.02; d /= np.linalg.norm(d, axis=1)[:, None]; o = Vector(E[i] + n * .0012); frei[i] = np.mean([baum.ray_cast(o, Vector(q), .05)[0] is None for q in d])
    P = np.zeros((N, N, 3), np.float32); L = np.ones((N, N), np.float32); art = np.zeros((N, N), np.uint8)
    for p in me.polygons:
        v = list(p.vertices)
        if min(E[k][2] for k in v) < ab_z: continue
        w = 1 if "lips" in namen[p.material_index] else 2 if "ears" in namen[p.material_index] else 0; l = list(p.loop_indices)
        for a in range(1, len(v) - 1):
            t = np.array([uv[l[k]].uv for k in (0, a, a + 1)]) * N; ec = [v[0], v[a], v[a + 1]]; x0, y0 = np.floor(t.min(0) - 1).astype(int); x1, y1 = np.ceil(t.max(0) + 1).astype(int); x0, y0, x1, y1 = max(0, x0), max(0, y0), min(N, x1), min(N, y1)
            det = (t[1, 1] - t[2, 1]) * (t[0, 0] - t[2, 0]) + (t[2, 0] - t[1, 0]) * (t[0, 1] - t[2, 1])
            if abs(det) < 1e-9 or x1 <= x0 or y1 <= y0: continue
            yy, xx = np.mgrid[y0:y1, x0:x1] + .5; A = ((t[1, 1] - t[2, 1]) * (xx - t[2, 0]) + (t[2, 0] - t[1, 0]) * (yy - t[2, 1])) / det; B = ((t[2, 1] - t[0, 1]) * (xx - t[2, 0]) + (t[0, 0] - t[2, 0]) * (yy - t[2, 1])) / det; C = 1 - A - B
            rand = 1.2 / math.sqrt(abs(det) + 1); g = (A >= -rand) & (B >= -rand) & (C >= -rand); q = A[g][:, None] * E[ec[0]] + B[g][:, None] * E[ec[1]] + C[g][:, None] * E[ec[2]]
            P[y0:y1, x0:x1][g] = q; L[y0:y1, x0:x1][g] = np.clip(A[g] * frei[ec[0]] + B[g] * frei[ec[1]] + C[g] * frei[ec[2]], 0, 1); art[y0:y1, x0:x1][g] = w + 1
    return P, L, art


def male(haut, augen, rig, frisur, name, haarfarbe, bild, mann, alter):
    """Malt auf ein Bild von Blender (N x N, 4 Kanaele). Zeile 0 ist unten, genau wie bei UV."""
    N = bild.size[0]; p = np.empty(N * N * 4, np.float32); bild.pixels.foreach_get(p); p = p.reshape(N, N, 4); K = frisur.K; k = K.k; f = K.f
    P, L, art = lage(haut, N, k[2] - .13 * f); da = art > 0; Q = P[da]; c = p[da][:, :3].copy(); licht = L[da]; lippe, ohr = art[da] == 2, art[da] == 3
    A = np.array([augen.matrix_world @ v.co for v in augen.data.vertices]); li = A[A[:, 0] > 0]; auge = (li.min(0) + li.max(0)) / 2; lp = Q[lippe]; mund = np.array((0, lp[:, 1].min(), (lp[:, 2].min() + lp[:, 2].max()) / 2)); mb = lp[:, 0].max()
    nz = Q[(np.abs(Q[:, 0]) < .006) & (Q[:, 2] > mund[2] + .008) & (Q[:, 2] < auge[2])]; nase = nz[nz[:, 1].argmin()]; mitte = np.abs(Q[:, 0]); x, y, z = mitte, Q[:, 1], Q[:, 2]; hell0 = float(np.median((c @ np.array((.3, .59, .11)))[(z < auge[2]) & (z > mund[2]) & (y < auge[1] + .02)]))
    n1, n2, n3, n4 = (rausch(Q * s, i) for s, i in ((60, 1), (190, 2), (520, 3), (1300, 4))); rng = np.random.default_rng(sum(map(ord, name))); korn = rng.normal(0, 1, len(Q))
    def fleck(o, *r): return np.exp(-(((x - o[0]) / r[0]) ** 2 + ((y - o[1]) / r[1]) ** 2 + ((z - o[2]) / r[2]) ** 2))
    hell = weich(.12, .45, hell0)  # auf dunkler Haut sieht man Roete kaum, dafuer waermere und dunklere Stellen
    gesicht = weich(auge[1] + .085 * f, auge[1] + .035 * f, y) * weich(mund[2] - .055 * f, mund[2] - .030 * f, z)
    # Blut: Wangen, Nasenspitze, Nasenfluegel, Ohren, Kinn. Stirn etwas gelblicher.
    wange = fleck((auge[0] * 1.25, auge[1] + .004, (auge[2] + mund[2]) / 2 + .004), .020, .030, .017); spitze = fleck(nase, .012, .014, .011); fluegel = fleck((.015, nase[1] + .016, nase[2] - .003), .008, .012, .009); kinn = fleck((0, mund[1] + .004, mund[2] - .030 * f), .017, .03, .013)
    rot = (.75 * wange + .45 * spitze + .45 * fluegel + .30 * kinn) * (1 + .35 * n1) + .32 * ohr + .06 * n1 * gesicht; c *= 1 + rot[:, None] * (np.array((-.02, -.155, -.130)) * hell + np.array((-.06, -.13, -.14)) * (1 - hell)) * (.85 if mann else 1.)
    stirn = weich(auge[2] + .030 * f, auge[2] + .050 * f, z) * gesicht; c *= 1 + stirn[:, None] * np.array((.0, -.008, -.045))
    # Augen: Hoehle dunkler, Traenensack und Lidfalte blaeulich braun, Lidrand roetlich
    schatten = fleck((auge[0] * .92, auge[1] - .010, auge[2] - .0165), .0165, .016, .0055) * (.55 + .45 * alter) + .55 * fleck((auge[0] * .62, auge[1] - .008, auge[2] - .006), .007, .014, .010) + .42 * fleck((auge[0], auge[1] - .012, auge[2] + .0125), .019, .014, .0050)
    c *= 1 - schatten[:, None] * np.array((.15, .17, .13)); d = np.linalg.norm((np.stack((x, y, z), 1) - auge) * (1, .35, 1.7), axis=1); c *= 1 - weich(.0235, .0175, d)[:, None] * np.array((.05, .085, .075)) * (y < auge[1] + .004)[:, None]
    # Lippen: weniger Puppe. Rand laeuft aus, feine senkrechte Rillen, dunkle Mundspalte
    rille = np.abs(np.sin(Q[:, 0] * 2100 + n2 * 2.2)) ** 3; c[lippe] *= (1 - .10 * rille[lippe] + .05 * n2[lippe])[:, None]
    if mann: grau = c[lippe] @ np.array((.3, .59, .11)); c[lippe] = c[lippe] * .72 + (np.clip(hell0, 0, 1) * np.array((.86, .60, .53)) * (grau / max(grau.mean(), .01))[:, None]) * .28
    else: c[lippe] *= np.array((.97, .84, .85))
    # Hautton nie gleichmaessig: grosse Flecken, kleine Flecken, Poren (Nase und Wangen am staerksten)
    pore = weich(.10, .75, n3 * .75 + korn * .20) * (.35 + .9 * np.clip(wange + spitze + fluegel + .4 * stirn, 0, 1)); c *= (1 + .026 * n1 + .030 * n2 + .022 * n4 - .085 * pore * gesicht * (1 if mann else .65))[:, None]
    for _ in range(int(3 + 7 * alter + 2 * rng.uniform())):  # Leberflecke
        i = rng.integers(len(Q)); g = rng.uniform(.0006, .0013); c *= 1 - np.exp(-(np.linalg.norm(Q - Q[i], axis=1) / g) ** 2)[:, None] * np.array((.38, .50, .55)) * rng.uniform(.5, 1.) * (not lippe[i])
    # Schatten, wo wenig Himmel hinkommt: Nasenloch, Lidfalte, hinter dem Ohr, unter der Lippe
    c *= (.45 + .55 * weich(.05, .62, licht))[:, None] ** np.array((.80, 1.0, 1.0))
    # Haarwurzeln: Unter dem Ansatz ist die Kopfhaut dunkel, davor stehen einzelne Haare
    az = np.degrees(np.abs(np.arctan2(Q[:, 0], -(y - K.c[1])))); t = frisur.ansatz(Q.astype(float)); hf = np.clip(np.array(haarfarbe), 0, 1) ** (1 / 2.2) * 1.12; strich = weich(-.2, .9, rausch(Q * np.array((900, 420, 420)), 9) + .45 * korn * .6)
    dichte = weich(-.0085, .0100, t + .0022 * n2) * (1 - ohr * (t < .006)); deckt = np.clip(dichte * (.52 + .62 * strich), 0, .90) * (1 if name != "Lucian" else .95); c = c * (1 - deckt[:, None]) + hf * (.85 + .25 * strich[:, None]) * deckt[:, None]
    if mann and STOPPEL.get(name, 0):  # Bartschatten: Wange unter der Linie Ohr bis Mundwinkel, Oberlippe, Kinn, Hals
        ohrz = k[2] + .036 * f; hinten = np.clip((y - (mund[1] + .012)) / (k[1] - .014 - mund[1]), 0, 1); linie = mund[2] + .009 + (ohrz - mund[2] - .009) * hinten ** 1.9; b = weich(.012, -.010, z - linie + .004 * n1)
        ober = weich(mb * 1.65, mb * .75, x + .0015 * n2) * weich(nase[2] - .006, nase[2] - .012, z) * weich(mund[2] - .002, mund[2] + .003, z); b = np.maximum(b, ober) * weich(k[1] + .022, k[1] - .004, y) * weich(k[2] - .108 * f, k[2] - .080 * f, z) * (1 - lippe) * (1 - ohr)
        nah = np.linalg.norm((np.stack((x, z), 1) - (0, mund[2])) / (mb * 1.02, .0072), axis=1); b *= np.where(y < mund[1] + .02, weich(.80, 1.08, nah), 1); s = STOPPEL[name]; punkt = weich(.1, 1.0, rausch(Q * np.array((2600, 1700, 1300)), 21) + .25 * korn) * (.8 + .2 * n2); blau = hf * .55 + np.array((.30, .30, .31)) * .45 * hell0 * 1.6
        c = c * (1 - (b * s * .50)[:, None]) + blau * (b * s * .50)[:, None]; a = (b * np.clip(s * .70, 0, .46) * np.clip(punkt, 0, 1))[:, None]; c = c * (1 - a) + hf * .80 * a
    p[da, :3] = np.clip(c, 0, 1); bild.pixels.foreach_set(p.ravel()); bild.update(); return bild
