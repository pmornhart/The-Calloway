"""Reliefbild fuer die Kleidung: Naehte aus der Vorlage plus Falten, die aus dem Skelett gerechnet sind (Ellbogen, Achsel, Knopf, Knie, Hosensaum).

Schreibt T_<Figur>_Relief.jpg im UV des Stoffs. Rot und Gruen: Neigung (128 = flach, Gruen zeigt nach unten wie in Unreal), Blau: Schatten in den Falten (255 = keiner).
Wird von menschen_bauen.py gerufen: python Tools/menschen_bauen.py zielordner figur relief
"""
import os
import numpy as np
from PIL import Image, ImageFilter

GROSS = 1024


def rausch(p, saat):
    """Weiches Rauschen im Raum, -1 bis 1"""
    q = np.floor(p).astype(np.int64); f = p - q; f = f * f * (3 - 2 * f); s = 0.
    for i in range(8):
        e = np.array([i & 1, i >> 1 & 1, i >> 2 & 1]); n = q + e
        h = (n[:, 0] * 374761393 + n[:, 1] * 668265263 + n[:, 2] * 2147483647 + saat * 974711) & 0xffffffff; h = ((h ^ (h >> 13)) * 1274126177) & 0xffffffff
        s = s + ((h ^ (h >> 16)) & 0xffff) / 32767.5 * np.prod(np.where(e, f, 1 - f), axis=1) - np.prod(np.where(e, f, 1 - f), axis=1)
    return s


def grat(x):
    """Eine Falte ist oben rund und unten eng"""
    return np.abs(np.cos(x * np.pi)) ** 1.6


def weich(x, a, b):
    t = np.clip((x - a) / (b - a), 0, 1); return t * t * (3 - 2 * t)


def feld(p, K, mann=True):
    """Hoehe des Stoffs in Metern an den Punkten p. K: Knochenkoepfe in der Grundhaltung. Vorn ist -Y."""
    h = np.zeros(len(p)); w1, w2 = rausch(p * 9, 1), rausch(p * 21, 2); vorn = np.array((0, -1., 0)); becken, brust = K["pelvis"], K["spine_03"]
    arm = np.zeros(len(p))
    for s in "lr":
        a, b, c = K["upperarm_" + s], K["lowerarm_" + s], K["hand_" + s]; aus = np.sign(a[0]); d1, d2 = (b - a) / np.linalg.norm(b - a), (c - b) / np.linalg.norm(c - b); l1, l2 = np.linalg.norm(b - a), np.linalg.norm(c - b)
        t1, t2 = (p - a) @ d1, (p - b) @ d2; r1, r2 = np.linalg.norm(p - a - t1[:, None] * d1, axis=1), np.linalg.norm(p - b - t2[:, None] * d2, axis=1)
        unten = t2 > 0; t = np.where(unten, t2, t1 - l1); r = np.where(unten, r2, r1); ist = weich(r, .13, .085) * weich(t, -l1 * .93, -l1 * .70) * (t < l2 * 1.05); arm = np.maximum(arm, ist)
        achse = np.where(unten[:, None], d2, d1); q = p - np.where(unten[:, None], b, a) - np.where(unten, t2, t1)[:, None] * achse; q /= np.linalg.norm(q, axis=1)[:, None] + 1e-9; innen = q @ vorn; seite = q @ np.cross(d1, vorn)
        # Ellbogen: in der Beuge eng gestaucht, die Falten laufen schraeg nach aussen aus
        x = (t + .030 * seite * t / (np.abs(t) + .035) + .012 * w1) / .027
        h += ist * .0046 * grat(x) * np.exp(-(t / .085) ** 2) * (.30 + .70 * weich(innen, -.5, .7)) * (.75 + .35 * w2)
        # Oberarm und Unterarm: lange, schraege Zuege, die sich um den Arm drehen
        x = (t + .10 * seite + .035 * w1) / .072
        h += ist * .0034 * grat(x) * weich(np.abs(t), .03, .09) * (.45 + .55 * w1) * weich(t, l2 * .98, l2 * .80)
        # vor dem Aermelsaum staucht es noch einmal leicht
        h += ist * .0014 * grat((t + .02 * seite + .01 * w1) / .024) * np.exp(-((t - l2 * .80) / .045) ** 2)
        # Achsel: Zuege strahlen von der Armkugel auf Brust und Ruecken
        m = a + np.array((-aus * .035, 0, -.115)); v = p - m; w = np.arctan2(v[:, 2], -v[:, 0] * aus); e = np.linalg.norm(v[:, [0, 2]], axis=1)
        h += (1 - ist) * .0030 * grat(w * 1.45 + e * 3.5 + w1 * 1.1 + .4) * weich(e, .03, .08) * weich(e, .24, .08) * np.clip(.25 + .9 * w1 + .3 * w2, 0, 1)
    rumpf = (1 - arm) * weich(p[:, 2], becken[2] - .16, becken[2] - .10); hell = weich(np.abs(p[:, 0]), .045, .085)  # Hemd und Krawatte bleiben glatt
    x, y, z = p.T; vor = weich(-y, .0, .06); taille = becken[2] + .13
    if mann:  # Zug vom Knopf: ein X ueber dem Bauch
        w = np.arctan2(z - taille, np.abs(x) + 1e-5); e = np.hypot(x, z - taille)
        h += rumpf * vor * .0030 * grat(w * 1.7 + .5 + e * np.sign(w) * 2.5 + w1 * .8) * weich(e, .02, .06) * weich(e, .20, .06) * weich(np.abs(w), 1.2, .7) * np.clip(.45 + .8 * w1, 0, 1)
    # Taille seitlich und hinten: quer gestaucht, darunter faellt der Schoss glatt
    h += rumpf * (1 - .65 * vor) * .0019 * grat((z + .05 * np.abs(x) + .022 * w1) / .043) * np.exp(-((z - taille - .02) / .075) ** 2) * (.6 + .5 * w2)
    # Ruecken und Brust: ruhige lange Beulen
    h += rumpf * hell * .0030 * rausch(p * np.array((9., 9., 4.)), 5)
    for s in "lr":
        a, b, c = K["thigh_" + s], K["calf_" + s], K["foot_" + s]; bein = (1 - arm) * (np.sign(x) == np.sign(a[0])) * weich(z, becken[2] + .03, becken[2] - .05); vor = weich(-(y - (b[1] + a[1]) / 2), -.03, .05); t = z - b[2]
        # Kniekehle: wenige, ungleiche Falten, die schraeg nach vorn auslaufen. Ueber der Kniescheibe liegt der Stoff fast glatt, sonst sieht es nach Ringen aus.
        w3 = rausch(p * np.array((13., 13., 17.)), 7); q = t + .055 * np.abs(x - b[0]) / .07 * np.sign(t) * weich(np.abs(t), 0., .05) + .026 * w1 + .018 * (x - b[0]) / .07
        h += bein * .0034 * grat(q / .052) * np.exp(-((t + .01) / .075) ** 2) * (1 - .88 * vor) * np.clip(.5 + .9 * w3, 0, 1)
        h += bein * .0030 * grat((t * .55 + (x - b[0]) * np.sign(a[0]) + .03 * w1) / .062) * weich(np.abs(t), .06, .16) * (.5 + .5 * w1)       # schraege Zuege am Bein
        h += bein * .0055 * grat((z - c[2] + .035 * vor + .012 * w1) / .036) * np.exp(-((z - c[2] - .035) / .055) ** 2) * (.65 + .35 * vor)       # Stoff staucht auf dem Schuh
    return h


def verwischt(a, r=9):
    """Mittel im Quadrat, r Punkte nach jeder Seite"""
    for achse in (0, 1):
        c = np.cumsum(np.pad(a.astype(np.float64), [(r + 1, r) if k == achse else (0, 0) for k in (0, 1)], mode="edge"), axis=achse); n = a.shape[achse]
        a = (np.take(c, np.arange(n) + 2 * r + 1, axis=achse) - np.take(c, np.arange(n), axis=achse)) / (2 * r + 1)
    return a


def vorlage(i, bump):
    """Neigung aus dem Bild der Vorlage. Dort zeigt Gruen nach oben."""
    b = i.convert("RGB").resize((GROSS, GROSS), Image.LANCZOS)
    if bump:
        g = np.asarray(b.convert("L").filter(ImageFilter.GaussianBlur(1.2)), np.float32) / 255; return np.clip(-np.gradient(g, axis=1) * .9, -.5, .5), np.clip(-np.gradient(g, axis=0) * .9, -.5, .5)
    n = np.asarray(b, np.float32) / 127.5 - 1; z = np.maximum(n[..., 2], .35); return n[..., 0] / z, -n[..., 1] / z


def relief(o, rig, ziel, name, bild=None, bump=False, mann=True, eigen=1.):
    """o: Stoff in der Grundhaltung. bild: Reliefbild der Vorlage. eigen: Staerke der gerechneten Falten."""
    me = o.data; M = np.array(o.matrix_world); V = np.empty(len(me.vertices) * 3); me.vertices.foreach_get("co", V); V = V.reshape(-1, 3) @ M[:3, :3].T + M[:3, 3]
    me.calc_loop_triangles(); L = np.empty(len(me.loop_triangles) * 3, np.int64); me.loop_triangles.foreach_get("loops", L); L = L.reshape(-1, 3); T = np.empty(len(L) * 3, np.int64); me.loop_triangles.foreach_get("vertices", T); T = T.reshape(-1, 3)
    U = np.empty(len(me.loops) * 2); me.uv_layers.active.data.foreach_get("uv", U); U = U.reshape(-1, 2); K = {b.name: np.array(rig.matrix_world @ b.head) for b in rig.pose.bones}
    P = np.zeros((GROSS, GROSS, 3)); R = np.zeros((GROSS, GROSS, 3)); H = np.zeros((GROSS, GROSS, 3)); voll = np.zeros((GROSS, GROSS), bool)
    for l, t in zip(L, T):
        u = U[l] * (GROSS, -GROSS) + (0, GROSS); u -= np.floor(u.mean(0) / GROSS) * GROSS; e1, e2 = u[1] - u[0], u[2] - u[0]; det = e1[0] * e2[1] - e1[1] * e2[0]
        if abs(det) < 1e-9: continue
        x0, y0 = np.maximum(np.floor(u.min(0)).astype(int) - 1, 0); x1, y1 = np.minimum(np.ceil(u.max(0)).astype(int) + 2, GROSS)
        if x1 <= x0 or y1 <= y0: continue
        gx, gy = np.meshgrid(np.arange(x0, x1) + .5 - u[0, 0], np.arange(y0, y1) + .5 - u[0, 1]); b = (gx * e2[1] - gy * e2[0]) / det; c = (gy * e1[0] - gx * e1[1]) / det
        rand = .9 / np.sqrt(abs(det)); drin = (b > -rand) & (c > -rand) & (b + c < 1 + rand); a = V[t]; d1, d2 = a[1] - a[0], a[2] - a[0]
        ru, rv = (d1 * e2[1] - d2 * e1[1]) / det, (d2 * e1[0] - d1 * e2[0]) / det; j, i = np.nonzero(drin); innen = (b[j, i] >= 0) & (c[j, i] >= 0) & (b[j, i] + c[j, i] <= 1); y, x = j + y0, i + x0; nimm = innen | ~voll[y, x]; j, i, y, x = j[nimm], i[nimm], y[nimm], x[nimm]
        P[y, x] = a[0] + b[j, i, None] * d1 + c[j, i, None] * d2; R[y, x] = ru / (np.linalg.norm(ru) + 1e-12); H[y, x] = rv / (np.linalg.norm(rv) + 1e-12); voll[y, x] = True
    p = P[voll]; eps = .0012; h = feld(p, K, mann); su, sv = np.zeros((2, GROSS, GROSS)); su[voll] = (feld(p + R[voll] * eps, K, mann) - feld(p - R[voll] * eps, K, mann)) / (2 * eps); sv[voll] = (feld(p + H[voll] * eps, K, mann) - feld(p - H[voll] * eps, K, mann)) / (2 * eps)
    nx, ny = -su * eigen, -sv * eigen
    if bild: a, b = vorlage(bild, bump); nx, ny = nx + a, ny + b
    # Schatten im Tal: Hoehe gegen ihre Umgebung
    hh = np.zeros((GROSS, GROSS), np.float32); hh[voll] = h * eigen; dicht = verwischt(voll.astype(np.float32)); um = verwischt(hh) / np.maximum(dicht, 1e-3); tal = np.where(voll, np.clip((um - hh) / .0016, 0, 1), 0)
    lang = np.sqrt(nx * nx + ny * ny + 1); aus = np.stack((nx / lang * .5 + .5, ny / lang * .5 + .5, 1 - .45 * tal), -1); aus[~voll] = np.where(np.isfinite(aus[~voll]), aus[~voll], .5)
    pfad = os.path.join(ziel, f"T_{name}_Relief.jpg"); Image.fromarray((np.clip(aus, 0, 1) * 255 + .5).astype(np.uint8)).save(pfad, quality=93, subsampling=0); print("RELIEF", name, "gefuellt %.2f" % voll.mean(), "Neigung %.3f" % np.sqrt(su[voll] ** 2 + sv[voll] ** 2).mean()); return pfad
