"""Gekaemmte Frisuren im Stil der Dreissiger, Straehne fuer Straehne auf den Kopf der Figur gelegt.

Wird von menschen_bauen.py benutzt. Der Kopf wird abgetastet (ohne Ohren), darueber liegt eine duenne Kappe mit weich
auslaufendem Haaransatz und darauf Lagen flacher Straehnen, die alle derselben Kaemmrichtung folgen. Alles selbst gemacht, nichts Fremdes.
"""
import math
import bpy
import numpy as np
from mathutils import Vector
from mathutils.bvhtree import BVHTree

# Stil: Laenge der Straehnen (m), Dicke oben, vorn, an der Seite, hinten (m), Zahl der Straehnen, Lage des Scheitels (m nach links, None = ohne)
STILE = {
    "zurueck": dict(lang=.120, oben=.013, vorn=.018, seite=.0040, hinten=.0065, zahl=2700, scheitel=None),
    "scheitel": dict(lang=.115, oben=.014, vorn=.018, seite=.0040, hinten=.0065, zahl=2700, scheitel=.034),
    "kurz": dict(lang=.036, oben=.0065, vorn=.0075, seite=.0026, hinten=.0040, zahl=3600, scheitel=None),
    "kraus": dict(lang=0, oben=.0060, vorn=.0045, seite=.0030, hinten=.0045, zahl=0, scheitel=None),
    "wellen": dict(lang=.30, oben=.013, vorn=.014, seite=.013, hinten=.013, zahl=1500, scheitel=.030, frau=True),
    "dutt": dict(lang=.20, oben=.010, vorn=.012, seite=.007, hinten=.008, zahl=1900, scheitel=.022, frau=True),
}
# Haaransatz: Winkel von der Stirn (0) ueber das Ohr (90) in den Nacken (180), dazu die Hoehe ueber dem Kopfknochen in Metern
HERR = [(0, .107), (14, .108), (26, .112), (35, .112), (43, .104), (51, .087), (57, .068), (61, .048), (65, .029), (76, .029), (80, .042), (84, .053), (95, .054), (101, .040), (106, .014), (113, -.012), (126, -.021), (150, -.025), (180, -.026)]
DAME = [(0, .107), (16, .107), (30, .105), (42, .094), (52, .074), (59, .052), (65, .035), (77, .035), (81, .044), (86, .053), (95, .054), (101, .040), (107, .012), (115, -.012), (130, -.022), (152, -.030), (180, -.034)]
FRISUR = [None]  # die zuletzt gebaute, gesicht_malen.py malt damit die Haarwurzeln
NAZ, NEL, EL0 = 144, 76, -62.0


def weich(x): x = np.clip(x, 0, 1); return x * x * (3 - 2 * x)


class Kopf:
    """Glatter Schaedel ohne Ohren: Abstand von der Mitte je Richtung"""
    def __init__(self, haut, knochen):
        dg = bpy.context.evaluated_depsgraph_get(); me = haut.evaluated_get(dg).data; M = haut.matrix_world
        ecken = [M @ v.co for v in me.vertices]; baum = BVHTree.FromPolygons(ecken, [tuple(p.vertices) for p in me.polygons]); self.k = np.array(knochen)
        self.oben = max(v.z for v in ecken if abs(v.x) < .1) - knochen.z; self.f = self.oben / .152  # Kopfgroesse im Vergleich zur Vorlage
        self.c = self.k + np.array((0, -.012, .068)) * self.f; R = np.zeros((NEL, NAZ)); c = Vector(self.c)
        for i in range(NEL):
            for j in range(NAZ):
                d = Vector(self.richtung(np.array(j / NAZ * math.tau), np.array(self.el(i)))); t = baum.ray_cast(c + d * .30, -d); R[i, j] = (t[0] - c).length if t[0] else np.nan
        # Ohren weg: dort geradeaus vom Haar davor zum Haar dahinter
        gr = np.degrees(np.arange(NAZ) / NAZ * math.tau); w = np.where(gr > 180, 360 - gr, gr)
        for i in range(NEL):
            if self.el(i) > math.radians(28): continue
            for seite in (gr <= 180, gr > 180):
                o = np.where(seite & (w > 72) & (w < 122))[0]; a = np.where(seite & (w >= 62) & (w <= 72))[0]; b = np.where(seite & (w >= 122) & (w <= 130))[0]
                R[i, o] = np.interp(w[o], (67, 126), (np.nanmean(R[i, a]), np.nanmean(R[i, b])))
        R = np.where(np.isfinite(R), R, np.nanmean(R))
        for _ in range(6):
            q = np.pad(R, ((1, 1), (0, 0)), "edge"); q[-1] = R[-1].mean(); R = .4 * R + .15 * (q[:-2] + q[2:]) + .15 * (np.roll(R, 1, 1) + np.roll(R, -1, 1))
        R[-1] = R[-1].mean(); self.R = R

    @staticmethod
    def el(i): return math.radians(EL0 + (90 - EL0) * i / (NEL - 1))
    @staticmethod
    def richtung(az, el): return np.stack((np.sin(az) * np.cos(el), -np.cos(az) * np.cos(el), np.sin(el)), -1)
    @staticmethod
    def winkel(d): return np.arctan2(d[..., 0], -d[..., 1]) % math.tau, np.arcsin(np.clip(d[..., 2], -1, 1))

    def tief(self, d):
        """Abstand der Kopfhaut in Richtung d"""
        az, el = self.winkel(d); x = az / math.tau * NAZ; y = np.clip((np.degrees(el) - EL0) / (90 - EL0) * (NEL - 1), 0, NEL - 1.001); i, j = y.astype(int), x.astype(int); fy, fx = y - i, x - j; R = self.R
        return (R[i, j % NAZ] * (1 - fx) + R[i, (j + 1) % NAZ] * fx) * (1 - fy) + (R[i + 1, j % NAZ] * (1 - fx) + R[i + 1, (j + 1) % NAZ] * fx) * fy


class Frisur:
    def __init__(self, kopf, stil):
        self.K, self.name, self.s = kopf, stil, STILE[stil]; self.linie = np.array(DAME if self.s.get("frau") else HERR, float)

    def ansatz(self, P, zacken=True):
        """Wie weit ein Punkt innerhalb des Haaransatzes liegt, in Metern"""
        q = (P - self.K.c); az = np.degrees(np.abs(np.arctan2(q[..., 0], -q[..., 1]))); z = (np.interp(az, self.linie[:, 0], self.linie[:, 1]) - (.012 * weich((70 - az) / 15) + .013 * np.exp(-((az - 86) / 11) ** 2) if self.name == "kraus" else 0)) * self.K.f
        if zacken: a = np.arctan2(q[..., 0], -q[..., 1]); z = z + .0016 * np.sin(a * 7 + .6) + .0011 * np.sin(a * 17 + 1) + .0006 * np.sin(a * 41 + 2)
        return P[..., 2] - self.K.k[2] - z

    def dicke(self, d):
        """Abstand der obersten Lage von der Kopfhaut"""
        s = self.s; az, el = self.K.winkel(d); w = np.abs((np.degrees(az) + 180) % 360 - 180); hoch = weich((np.degrees(el) - 8) / 42); vorn = weich((62 - w) / 45) * weich((78 - np.degrees(el)) / 30); hinten = weich((w - 105) / 50)
        T = s["seite"] * (1 - hoch) * (1 - hinten) + s["hinten"] * (1 - hoch) * hinten + s["oben"] * hoch; T = T * (1 - vorn) + s["vorn"] * vorn
        if s["scheitel"] is not None:  # am Scheitel liegt das Haar an, daneben woelbt es sich auf
            P = self.K.c + d * self.K.tief(d)[..., None]; ab = np.abs(P[..., 0] - s["scheitel"]); nah = weich((np.degrees(el) - 25) / 20) * weich((.055 - P[..., 1] + self.K.c[1]) / .03); T = T * (1 - nah * .80 * (1 - weich(ab / .016)))
        return T * self.K.f

    def huelle(self, d):
        """Wo die Haare liegen: auf dem Kopf, bei langem Haar unterhalb der Ohren frei herunter"""
        R = self.K.tief(d)
        if self.name != "wellen": return R
        az, el = self.K.winkel(d); gleich = self.K.tief(self.K.richtung(az, np.full_like(az, math.radians(4)))); unten = np.clip(-np.degrees(el) / 50, 0, 1.2); frei = gleich * (1.02 + .07 * np.sin(unten * 2.8) - .13 * unten ** 3) / np.maximum(.2, np.cos(np.minimum(el, 0)))
        return np.where(el < 0, np.maximum(np.minimum(R, frei * 1.05), frei), R)  # tief unten traefe der Strahl sonst die Schulter

    def zug(self, P, d, weg):
        """Kaemmrichtung an einem Punkt"""
        q = (P - self.K.c) / self.K.f; x, y, z = q[..., 0], q[..., 1], q[..., 2]; w = np.degrees(np.abs(np.arctan2(x, -y))); hinten = weich((y - .02) / .07); seite = weich((np.abs(x) - .045) / .03); null = np.zeros_like(x); sx = np.sign(x)
        if self.name in ("zurueck", "kurz"):
            v = np.stack((-x * 1.2 * (1 - seite), null + 1, null - .10), -1); u = np.stack((null, null + 1, -.30 - .35 * weich((.03 - z) / .06)), -1); v = v * (1 - seite)[..., None] + u * seite[..., None]; r = np.stack((-x * 1.3, null + .1, null - 1), -1)
        elif self.name == "scheitel":
            rechts = np.where(x < self.s["scheitel"], 1., 0.); fern = weich(np.abs(x - self.s["scheitel"]) / .05)
            v = np.stack((np.where(rechts > 0, -.95 + .35 * fern, .75), .70 + .25 * fern, null - .15), -1); u = np.stack((null, null + 1, null - .55), -1); v = v * (1 - seite)[..., None] + u * seite[..., None]; r = np.stack((-x * 1.2, null + .1, null - 1), -1)
        elif self.name == "wellen":
            rechts = np.where(x < self.s["scheitel"], -1., 1.); v = np.stack((rechts * 1.0, .42 - .3 * hinten, null - .25), -1); u = np.stack((sx * .05, np.where(w < 74, .75, .05) + .25 * weich((.03 - z) / .05) * np.where(w < 84, 1., 0.), null - 1.), -1); v = v * (1 - seite)[..., None] + u * seite[..., None]; r = np.stack((x * .8, null, null - 1), -1)
            # Wasserwellen: Die Straehnen schwingen alle gemeinsam hin und her
            f = np.cos(self.phase(P)) * .30 * weich(weg / .03); quer = np.cross(d, v * (1 - hinten)[..., None] + r * hinten[..., None]); quer /= np.maximum(1e-6, np.linalg.norm(quer, axis=-1))[..., None]; return v * (1 - hinten)[..., None] + r * hinten[..., None] + quer * (f * np.where(x < self.s["scheitel"], -1, 1))[..., None]
        else:  # dutt: vom Scheitel zur Seite, dann alles zum Knoten im Nacken
            ziel = np.array((0, .092, -.018)) - q; ziel /= np.maximum(1e-6, np.linalg.norm(ziel, axis=-1))[..., None]; rechts = np.where(x < self.s["scheitel"], -1., 1.); nah = np.exp(-(np.abs(x - self.s["scheitel"]) / .035)) * weich((z - .03) / .04)
            v = ziel * (1 - nah)[..., None] + np.stack((rechts * 1.1, null + .5, null), -1) * nah[..., None]; f = np.cos(q[..., 2] * 150 + 1.) * .22 * weich((.03 - y) / .05); v = v + np.stack((null, null, f), -1); return v
        return v * (1 - hinten)[..., None] + r * hinten[..., None]

    def phase(self, P):
        q = (P - self.K.c) / self.K.f; return q[..., 2] * 66 + q[..., 1] * 14 + np.sin(q[..., 0] * 22) * .5


def farbbild(name, farbe, kraus):
    """Bild fuer Haare, 1024 x 1024: links die Kappe (oben deckend, unten auslaufender Ansatz), rechts sechs Streifen Straehnen (oben Wurzel, unten Spitze)"""
    N = 1024; rng = np.random.default_rng(11); y = np.linspace(0, 1, N)[:, None]; hell = np.zeros((N, N), np.float32); deckt = np.zeros((N, N), np.float32)
    def faser(breit, saat, zug=.0):
        r = np.random.default_rng(saat); f = np.zeros(breit)
        for korn, stark in ((1, .30), (3, .34), (9, .24), (26, .16)): f += stark * np.interp(np.arange(breit), np.arange(0, breit + korn, korn), r.uniform(-1, 1, len(np.arange(0, breit + korn, korn))))
        return f
    K = N // 4; f = faser(K, 3)
    if kraus:
        # kleine dichte Locken: gerundetes Rauschen in zwei Groessen, an den Kaemmen hell, dazwischen dunkel
        def rausch(korn):
            q = rng.uniform(-1, 1, (N // korn + 2, K // korn + 2)); yy, xx = np.arange(N) / korn, np.arange(K) / korn; a, b = yy.astype(int), xx.astype(int); fy, fx = weich(yy - a)[:, None], weich(xx - b)[None]
            return (q[a][:, b] * (1 - fx) + q[a][:, b + 1] * fx) * (1 - fy) + (q[a + 1][:, b] * (1 - fx) + q[a + 1][:, b + 1] * fx) * fy
        hell[:, :K] = .35 + 1.0 * (1 - np.clip(np.abs(rausch(13)) * 2.4, 0, 1)) * (.6 + .4 * rausch(5)) + .25 * rausch(3); rand = rng.uniform(0, 1, (N, K)); rand = (rand + np.roll(rand, 1, 0) + np.roll(rand, 1, 1)) / 3; deckt[:, :K] = np.clip((1 - y) * 7 - rand * 5.2 - .1, 0, 1)
    else:
        # Unten der Ansatz: erst einzelne Haare, nach innen immer dichter. Das Spiel blendet Halbdeckendes weich aus.
        hell[:, :K] = .66 + .24 * f[None]; lang = np.convolve(rng.uniform(0, 1, K + 4), np.ones(3) / 3, "valid")[:K]; tief = (1 - y) * 2.2; deckt[:, :K] = np.clip((weich(1 - tief * 0 - y) * 1.9 - lang[None] * .95), 0, 1) * weich((1 - y) / .10)
        deckt[: N // 3, :K] = np.maximum(deckt[: N // 3, :K], weich((N / 3 - np.arange(N // 3)[:, None]) / (N / 6)))
    # Jeder Streifen besteht aus einzeln gezeichneten Haaren. Dichte Streifen haben in der Mitte einen dunklen Grund, die Raender bestehen immer nur aus einzelnen Haaren.
    B = (N - K) // 6; zeile = np.arange(N); x = np.arange(B)[None]
    for s in range(6):
        # 0 und 1: dunkle, dichte Unterlage. 2 und 3: Straehnen obenauf. 4: duenne Straehne. 5: einzelne Haare. Alle laufen spitz und ungleich lang aus.
        x0 = K + s * B; viele = (200, 190, 175, 140, 80, 26)[s]; h = np.full((N, B), .62, np.float32); a = np.zeros((N, B), np.float32); mitte = np.abs(np.arange(B) / B - .5); grundton = (.62, .74, .96, 1.04, 1.06, 1.05)[s]
        if s < 4:
            zitter = np.interp(np.arange(B), np.arange(0, B + 6, 6), rng.uniform(-1, 1, len(np.arange(0, B + 6, 6)))); ende = .62 + .20 * zitter - .10 * s * .5
            grund = np.clip(((.36 - .05 * s) * (1 - weich((y - .15) / .80)) - mitte[None] + .06 * zitter[None]) * 14, 0, 1) * weich((ende[None] - y) / .30) * weich(y / .05); a = np.maximum(a, grund.astype(np.float32) * (1, .9, .40, .22)[s])
        for _ in range(viele):
            u0 = np.clip(rng.normal(.5, .21), .04, .96) * B; lauf = u0 + (rng.normal(0, 3.) + (B * .5 - u0) * .55) * y[:, 0] ** 1.7 + rng.normal(0, 1.6) * np.sin(y[:, 0] * rng.uniform(2, 5) + rng.uniform(0, 6)); stark = rng.uniform(.65, 1.25); ton = grundton * (.80 + .42 * rng.uniform() ** 1.3); von, bis = rng.uniform(0, .06), 1 - .62 * rng.uniform() ** 1.5
            breite = stark * np.clip((bis - y[:, 0]) / .35, .30, 1); prof = np.clip(1.30 - np.abs(x - lauf[:, None]) / breite[:, None], 0, 1) * (weich((zeile / N - von) / .05) * weich((bis - zeile / N) / .16))[:, None]; prof = prof.astype(np.float32); h = h * (1 - prof * .85) + ton * prof * .85; a = np.maximum(a, prof)
        deckt[:, x0:x0 + B] = a; hell[:, x0:x0 + B] = h * (.86 + .14 * weich(y / .20))
    k = 1.38 * np.array(farbe, np.float32) ** (1 / 2.2); p = np.ones((N, N, 4), np.float32); p[..., :3] = np.clip(k * (np.clip(hell, .20, 1.7) ** .80)[..., None], 0, 1); p[..., 3] = deckt; p = p[::-1]  # Zeile 0 ist unten
    b = bpy.data.images.new(name, N, N, alpha=True); b.pixels.foreach_set(p.ravel()); b.update(); b.pack(); b["gefaerbt"] = 1; return b


def stoff(farbe, kraus, rau):
    m = bpy.data.materials.new("Haarbild"); m.use_nodes = True; t = m.node_tree; n = t.nodes.new("ShaderNodeTexImage"); n.image = farbbild("haar_diffuse", farbe, kraus); n.label = "diffuse"; b = next(x for x in t.nodes if x.type == "BSDF_PRINCIPLED")
    t.links.new(n.outputs["Color"], b.inputs["Base Color"]); t.links.new(n.outputs["Alpha"], b.inputs["Alpha"]); b.inputs["Roughness"].default_value = rau; b.inputs["Specular IOR Level"].default_value = .3; return m


def baue(haut, rig, stil, farbe, dicht=1.):
    """Gibt das fertige Haar als ein Netz zurueck, fest am Kopfknochen"""
    K = Kopf(haut, rig.matrix_world @ rig.pose.bones["head"].head); F = Frisur(K, stil); s = F.s; rng = np.random.default_rng(5); E, FL, UV, NO = [], [], [], []; kraus = stil.startswith("kraus"); n0 = 0
    # Kappe
    na, ne = (144, 64) if kraus else (96, 46); az = np.arange(na + 1) / na * math.tau; el = np.radians(np.linspace(-58, 89.5, ne)); A, L = np.meshgrid(az, el); d = K.richtung(A, L); H = K.tief(d); P = K.c + d * H[..., None]; tief = F.ansatz(P)
    if stil == "wellen": H = F.huelle(d); w = np.degrees(np.abs((A + math.pi) % math.tau - math.pi)); P = K.c + d * H[..., None]; z = (P[..., 2] - K.k[2]) / K.f; tief = np.where((z < .07) & (w > 70), np.minimum((w - 70) * .0016, (z + .036)), tief)  # das lange Haar hat innen eine dunkle Schale, sonst schaut man hindurch
    voll = weich(tief / (.034 if kraus else .02)); dick = F.dicke(d) * (1. if kraus else .42) * voll + (.0004 if kraus else .0008)
    if kraus:
        zahl = rng.normal(0, 1, (ne, na)); 
        for _ in range(2): zahl = (zahl + np.roll(zahl, 1, 0) + np.roll(zahl, -1, 0) + np.roll(zahl, 1, 1) + np.roll(zahl, -1, 1)) / 5
        zahl = np.concatenate((zahl, zahl[:, :1]), 1) / zahl.std(); dick = dick + zahl * voll * .0007 * np.cos(L)
    P = P + d * dick[..., None]; v = np.clip(tief / (.020 if kraus else .024), 0, 1); u = np.abs((np.arange(na + 1) * (.20 if not kraus else .28)) % 2 - 1); E.append(P.reshape(-1, 3)); q = np.cross(np.gradient(P, axis=1), np.gradient(P, axis=0)); q *= np.sign((q * d).sum(-1))[..., None]; q[-3:] = d[-3:]; q /= np.maximum(1e-9, np.linalg.norm(q, axis=-1))[..., None]; NO.append(q.reshape(-1, 3)); idx = np.arange(ne * (na + 1)).reshape(ne, na + 1)
    for i in range(ne - 1):
        for j in range(na):
            if max(tief[i, j], tief[i + 1, j], tief[i, j + 1], tief[i + 1, j + 1]) < 0: continue
            FL.append((idx[i, j], idx[i, j + 1], idx[i + 1, j + 1], idx[i + 1, j]))
            for a, b in ((i, j), (i, j + 1), (i + 1, j + 1), (i + 1, j)): UV.append((.004 + .242 * u[b], .004 + .99 * v[a, b] if not kraus else .004 + .99 * (v[a, b] * .5 + (.5 * abs((a * .19) % 2 - 1) * (v[a, b] >= 1)))))
    n0 += ne * (na + 1)
    # Straehnen: erst die unteren Lagen, dann die sichtbaren
    if s["zahl"]:
        Z = int(s["zahl"] * dicht); roh = rng.normal(0, 1, (Z * 14, 3)); roh /= np.linalg.norm(roh, axis=1)[:, None]; roh = roh[np.degrees(np.arcsin(roh[:, 2])) > -50]; P = K.c + roh * K.tief(roh)[:, None]; t = F.ansatz(P); gut = t > .0015 - .0060 * rng.uniform(0, 1, len(t)) ** 3; roh, t = roh[gut], t[gut]  # ein paar feine Haare stehen schon vor dem Ansatz
        rand = np.where(t < .010)[0][: Z // 4]; rest = np.setdiff1d(np.arange(len(roh)), rand)[: Z - len(rand)]; wahl = np.concatenate((rand, rest)); d = roh[wahl]; t = t[wahl]; 
        if s["scheitel"] is not None:  # am Scheitel und am Wirbel faellt das Haar auseinander, dort braucht es mehr Wurzeln
            extra = rng.normal(0, 1, (Z * 30, 3)); extra /= np.linalg.norm(extra, axis=1)[:, None]; P = K.c + extra * K.tief(extra)[:, None]; q = (P - K.c) / K.f; gut = (np.abs(q[:, 0] - s["scheitel"]) < .013) & (q[:, 2] > .035) & (q[:, 1] < .085) & (F.ansatz(P) > .004); extra = extra[gut][: Z // 6]; d = np.concatenate((d, extra)); t = np.concatenate((t, np.full(len(extra), .02)))
        Z = len(d); am_rand = t < .010
        lage = .52 + .48 * rng.uniform(0, 1, Z) ** .8; lage[am_rand] *= .8; seg = 14 if stil == "wellen" else 9 if stil == "dutt" else 6 if stil != "kurz" else 4
        az, el = K.winkel(d); w = np.degrees(np.abs((az + math.pi) % math.tau - math.pi)); oben = weich((np.degrees(el) - 5) / 35)
        lang = s["lang"] * rng.uniform(.70, 1.15, Z) * K.f
        if stil in ("zurueck", "scheitel"): lang *= .34 + .66 * oben  # Seiten und Nacken kurz geschnitten
        breit = rng.uniform(.0040, .0066, Z) * (1.45 if dicht < 1 else 1) * (1.15 if s.get("frau") else 1.) * (.72 if stil == "kurz" else 1) * np.where(am_rand, .70, 1.); streif = np.where(lage > .80, rng.choice((2, 2, 3, 3, 3, 4, 4, 5), Z), np.where(lage > .62, rng.integers(1, 4, Z), rng.integers(0, 2, Z))); streif[am_rand] = rng.choice((3, 4, 4, 5), int(am_rand.sum())); streif[t < .0025] = 5
        p = K.c + d * K.tief(d)[:, None]; schnitt = -.044 + rng.normal(0, .0045, Z); reihen = []; stop = np.zeros(Z, bool); weg = np.zeros(Z); schritt = lang / seg; alt = None
        for q in range(seg + 1):
            r = p - K.c; d = r / np.linalg.norm(r, axis=1)[:, None]; v = F.zug(p, d, weg); v = v - d * (v * d).sum(1)[:, None]; v /= np.maximum(1e-6, np.linalg.norm(v, axis=1))[:, None]
            if alt is not None: v = .35 * alt + .65 * v; v /= np.maximum(1e-6, np.linalg.norm(v, axis=1))[:, None]
            alt = v; g = q / seg; hub = F.dicke(d) * lage * weich((weg + .003) / .016) * (1 - .45 * weich((g - .45) / .55) * (stil != "wellen")) + .0010 + .0006 * lage
            if stil == "wellen": hub = hub + .0030 * K.f * np.sin(F.phase(p)) * weich(weg / .04) * (.6 + .4 * lage)
            if stil == "dutt": hub = hub + .0012 * np.sin((p[:, 2] - K.c[2]) * 150) * weich((.02 - (p[:, 1] - K.c[1])) / .05)
            ort = K.c + d * (F.huelle(d) + hub)[:, None]
            if stil == "wellen": ort[:, 2] = np.maximum(ort[:, 2], K.k[2] + schnitt * K.f)
            quer = np.cross(v, d); quer /= np.maximum(1e-6, np.linalg.norm(quer, axis=1))[:, None]; b = breit * (.70 + .30 * min(1, g * 4)) * (1 - .50 * g ** 2)
            kipp = rng.normal(0, .0004, Z) if q == 0 else kipp; reihen.append((ort - quer * b[:, None] - d * kipp[:, None], ort + quer * b[:, None] + d * kipp[:, None])); weiter = schritt * ~stop
            if stil == "wellen": fall = -v[:, 2] * weiter / K.f; hoehe = (p[:, 2] - K.k[2]) / K.f - schnitt; weiter = np.where((hoehe < .05) & (fall > hoehe), weiter * np.clip(hoehe / np.maximum(fall, 1e-6), 0, 1), weiter)  # alle Enden auf einer Hoehe
            elif stil != "dutt": weiter = np.where(F.ansatz(p + v * weiter[:, None], False) < 0, weiter * .3, weiter)
            p = K.c + d * F.huelle(d)[:, None]; p = p + v * weiter[:, None]; weg = weg + weiter
            if stil == "wellen": p[:, 2] = np.maximum(p[:, 2], K.k[2] + schnitt * K.f)  # keine Straehne laeuft an der Schnittkante vorbei
            z = (p[:, 2] - K.k[2]) / K.f
            if stil == "wellen": stop |= z < schnitt + .001
            elif stil == "dutt": stop |= np.linalg.norm((p - K.c) / K.f - np.array((0, .092, -.018)), axis=1) < .020
            else: stop |= F.ansatz(p, False) < -.004
        x = np.stack([np.stack(r, 1) for r in reihen], 1); E.append(x.reshape(-1, 3))
        mi = x.mean(2); lauf = np.gradient(mi, axis=1); lauf[:, 1:] = np.where(np.linalg.norm(lauf[:, 1:], axis=-1, keepdims=True) < 1e-6, lauf[:, :-1], lauf[:, 1:]); qu = x[:, :, 1] - x[:, :, 0]; no = np.cross(qu, lauf); aus = mi - K.c; aus[..., 2] = np.maximum(aus[..., 2], -.02); no *= np.where((no * aus).sum(-1) < 0, -1, 1)[..., None]; no /= np.maximum(1e-9, np.linalg.norm(no, axis=-1))[..., None]; aus /= np.linalg.norm(aus, axis=-1)[..., None]; no = np.where((no * aus).sum(-1)[..., None] < .25, aus, no) * .45 + aus; no /= np.linalg.norm(no, axis=-1)[..., None]; qu /= np.maximum(1e-9, np.linalg.norm(qu, axis=-1))[..., None]
        NO.append(np.stack((no - qu * .16, no + qu * .16), 2).reshape(-1, 3) / math.sqrt(1 + .16 ** 2))
        m = seg + 1; ganz = np.maximum(weg, 1e-4); teil = np.arange(m) / seg
        for i in range(Z):
            o = n0 + i * m * 2; u0 = .25 + streif[i] * .125 + .003; u1 = u0 + .119; spitze = 1 if stil != "dutt" else .78
            for q in range(seg):
                a = o + q * 2; FL.append((a, a + 1, a + 3, a + 2)); g0, g1 = teil[q] * spitze, teil[q + 1] * spitze; UV += [(u0, 1 - g0), (u1, 1 - g0), (u1, 1 - g1), (u0, 1 - g1)]
        n0 += Z * m * 2
    if stil == "dutt":  # Knoten: gewickelte Straehnen auf einer flachen Kugel
        mitte = K.c + np.array((0, .092, -.018)) * K.f; mitte = K.c + (mitte - K.c) / np.linalg.norm(mitte - K.c) * (K.tief((mitte - K.c) / np.linalg.norm(mitte - K.c)) + .002 * K.f); aus = (mitte - K.c) / np.linalg.norm(mitte - K.c); re = np.array((1., 0, 0)); ho = np.cross(aus, re); gross = .033 * K.f
        for i in range(150):
            r0 = rng.uniform(.05, .98); a0 = rng.uniform(0, math.tau); ln = rng.uniform(1.6, 2.6); br = rng.uniform(.0040, .0062); sch = (0, 1, 2)[i % 3]; m = 10; reihe = []
            for q in range(m + 1):
                g = q / m; a = a0 + ln * g; r = np.clip(r0 + .16 * (g - .5), .02, 1.05); h = math.sqrt(max(0, 1.12 - r * r)) * .72; rad = (re * math.cos(a) + ho * math.sin(a)); nor = rad * r * .9 + aus * (h + .12); nor /= np.linalg.norm(nor); o = mitte + (rad * r + aus * h) * gross * (1 + .022 * math.sin(r * 13)); tan = -re * math.sin(a) + ho * math.cos(a); qu = np.cross(tan, nor); qu /= np.linalg.norm(qu); reihe += [o - qu * br, o + qu * br]
            E.append(np.array(reihe)); NO.append(np.array([w / np.linalg.norm(w) for w in np.array(reihe) - mitte + aus * gross * .3])); u0 = .25 + sch * .125 + .003
            for q in range(m): a = n0 + q * 2; FL.append((a, a + 1, a + 3, a + 2)); g0, g1 = .1 + .6 * q / m, .1 + .6 * (q + 1) / m; UV += [(u0, 1 - g0), (u0 + .119, 1 - g0), (u0 + .119, 1 - g1), (u0, 1 - g1)]
            n0 += (m + 1) * 2
    E = np.concatenate(E); me = bpy.data.meshes.new("Haar"); me.from_pydata([tuple(map(float, e)) for e in E], [], [tuple(int(i) for i in f) for f in FL]); l = me.uv_layers.new(name="UVMap"); l.data.foreach_set("uv", np.array(UV, np.float32).ravel())
    me.update(); me.polygons.foreach_set("use_smooth", [True] * len(me.polygons)); me.normals_split_custom_set_from_vertices([tuple(map(float, q)) for q in np.concatenate(NO)])
    me.materials.append(stoff(farbe, kraus, .8 if kraus else .46))
    o = bpy.data.objects.new("Haar", me); bpy.context.scene.collection.objects.link(o); o.vertex_groups.new(name="head").add(list(range(len(me.vertices))), 1, "REPLACE"); o.parent = rig; o.matrix_parent_inverse = rig.matrix_world.inverted(); o.modifiers.new("Armature", "ARMATURE").object = rig
    o["frisur"] = stil; FRISUR[0] = F; print("HAAR", stil, "Flaechen", len(me.polygons)); return o
