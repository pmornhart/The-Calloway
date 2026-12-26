# ---- Leere Stellen in Bloecken und Parks bekommen etwas zu sehen: Spielplatz, Bolzplatz, Kleingaerten, Teich, Parkplatz, Markt, Pavillon, Beete, Pools, Container. Wird von haus.py ausgefuehrt.
# Leer heisst: weiter als LEER Meter von Haus, Strasse, Parkweg, Wasser, Gleis und allem Hingestellten entfernt. Der Test netz rechnet genauso nach.
from PIL import Image, ImageDraw
from scipy import ndimage
LEER, HOECHSTENS = 11.0, 130 # so viele Quadratmeter Kern duerfen bleiben, das ist eine leere Flaeche von gut 1200 m2
FUELLUNG = [] # x, y, dreh, art (Reihenfolge wie FFuellung in Core/CallowayNetz.h)
FMASS = {'spiel': (16, 12), 'bolz': (44, 26), 'garten': (25, 19), 'teich': (26, 17), 'parken': (16.4, 16.6), 'markt': (17, 12), 'pavillon': (8, 8), 'beet': (6.4, 3.4), 'pool': (13, 9), 'container': (14, 9)}
EINZELN = {'spiel': [(0, 0, 0, 0)], 'bolz': [(0, 0, 0, 1)], 'garten': [(x, y, 180 if y < 0 else 0, 2) for x in (-6.2, 6.2) for y in (-4.7, 4.7)], 'teich': [(0, 0, 0, 3)], 'parken': [(0, 0, 0, 4)], 'markt': [(x, y, 0 if y < 0 else 180, 5) for x in (-5.6, 0, 5.6) for y in (-3.9, 3.9)], 'pavillon': [(0, 0, 0, 6)], 'beet': [(0, 0, 0, 7)], 'pool': [(0, 0, 0, 8)]}
# Unreal spiegelt Y: Was im Modell nach -Y zeigt (Gartentor, Verkaufsseite am Marktstand), zeigt in der Stadt nach +Y. Die Tore liegen aussen, die Staende blicken sich an.
STADTHOF = ('parken', 'spiel', 'pavillon', 'beet'); WERKHOF = ('container', 'parken', 'container'); MENUE = {'villen': ('pool', 'teich', 'pavillon', 'pool', 'spiel', 'beet'), 'theater': ('garten', 'spiel', 'bolz', 'garten', 'pavillon', 'beet'), 'hafen': WERKHOF, 'kessel': WERKHOF, 'speicher': WERKHOF}
RASTER = 2.0; RX, RY = -2450.0, -2250.0; RBILD = Image.new('L', (2450, 2375), 0)
def rmal(q):
    for t in (q.geoms if hasattr(q, 'geoms') else [q]):
        if t.geom_type != 'Polygon' or t.is_empty: continue
        i0, j0, i1, j1 = [int((k - o) / RASTER) + a for k, o, a in zip(t.bounds, (RX, RY, RX, RY), (-1, -1, 2, 2))]; maske = Image.new('L', (i1 - i0, j1 - j0), 0); mz = ImageDraw.Draw(maske)
        for n, r in enumerate([t.exterior] + list(t.interiors)): mz.polygon([((x - RX) / RASTER - i0, (y - RY) / RASTER - j0) for x, y in r.coords], fill=0 if n else 255)
        RBILD.paste(255, (i0, j0), maske)
for q in HAUSP: rmal(q)
for w, b in WEGE: rmal(w.buffer(b))
for v in SL: rmal(v[2].buffer(KL[v[3]][0] + KL[v[3]][1]))
for q in AUTO: rmal(q.buffer(6.5))
wasser_ = unary_union([WASSER, GLEISE]); [rmal(q) for q in teile_(wasser_)]
voll = np.array(RBILD) > 0; rf = np.random.default_rng(2015); GESTELLT = []
zaehl_ = Counter()
for q in BELEGT: rmal(q)
kaihof_ = hof.difference(unary_union([Point(b).buffer(135) for _, b, _ in PIERS])).difference(unary_union([l.buffer(16) for l in AUTO])) # die Kais zaehlen mit, nur die Spitzen der Piers bleiben fuer Lagerhaus und Kran frei
for b, v, art in BLOECKE + [[t, 'hafen', 'kai'] for t in teile_(kaihof_)]:
    if b.area < 600: continue
    x0, y0, x1, y1 = b.bounds; i0, j0, i1, j1 = [int((q - o) / RASTER) for q, o in ((x0 - 16, RX), (y0 - 16, RY), (x1 + 16, RX), (y1 + 16, RY))]; fenster = voll[j0:j1, i0:i1]; drin = Image.new('L', (i1 - i0, j1 - j0), 0); dz = ImageDraw.Draw(drin); dz.polygon([((x - RX) / RASTER - i0, (y - RY) / RASTER - j0) for x, y in b.exterior.coords], fill=1)
    for r in b.interiors: dz.polygon([((x - RX) / RASTER - i0, (y - RY) / RASTER - j0) for x, y in r.coords], fill=0)
    drin = np.array(drin) > 0; menue = ('markt', 'markt', 'beet') if art == 'platz' else ('teich', 'spiel', 'bolz', 'pavillon', 'beet') if art in ('park', 'rondell') else MENUE.get(v, STADTHOF)
    if art == 'park' and b.area > 25000: menue = ('teich', 'bolz', 'spiel', 'pavillon', 'beet', 'markt')
    zu = [HAUSP[i].buffer(2.2, join_style=2) for i in HAUSBAUM.query(b, 'intersects')] + [w.buffer(x + .8) for w, x in WEGE if w.intersects(b)] + [BELEGT[i].buffer(1.2) for i in belegt.query(b)] + [wasser_.buffer(3)]; frei_ = b.buffer(-1.6).difference(unary_union(zu)); hier = Counter()
    mitte_b = b.centroid if art in ('park', 'platz', 'rondell') else None
    if mitte_b is not None: frei_ = frei_.difference(mitte_b.buffer(11 if art != 'platz' else 12)) # dort steht ein Brunnen oder ein Denkmal
    for _ in range(600):
        ab = ndimage.distance_transform_edt(~fenster) * RASTER; kern = (ab > (9.5 if art == 'kai' else LEER)) & drin; lab, n = ndimage.label(kern)
        if not n: break
        gr = ndimage.sum(kern, lab, range(1, n + 1)) * RASTER ** 2; k = int(np.argmax(gr))
        if gr[k] < HOECHSTENS: break
        jj, ii = np.nonzero(lab == k + 1); ordnung = np.argsort(-ab[jj, ii])[:400]; wahl = [ordnung[0]] + list(rf.choice(ordnung, min(14, len(ordnung)), replace=False)); gesetzt = False; fpre = prepared.prep(frei_)
        def nah_gleich(n_, p): return sum(1 for a, q in GESTELLT if a == n_ and math.hypot(q[0] - p[0], q[1] - p[1]) < 130)
        p0 = np.array([(ii[wahl[0]] + i0 + .5) * RASTER + RX, (jj[wahl[0]] + j0 + .5) * RASTER + RY]); e = b.exterior; d = e.project(Point(p0)); a_, c_ = (np.array(e.interpolate(q % e.length).coords[0]) for q in (d - 9, d + 9)); w0 = math.degrees(math.atan2(*(c_ - a_)[::-1]))
        reihenfolge = sorted(set(menue), key=lambda m: (hier[m] / (1.6 if menue.count(m) > 1 else 1) + nah_gleich(m, p0) * (.7 if m != 'beet' else .1) + (2.2 if m == 'beet' else 0), -FMASS[m][0]))
        for m in reihenfolge + ['beet']:
            if m == 'bolz' and hier[m] >= 1 or m == 'teich' and hier[m] >= 2: continue
            B, T = FMASS[m]
            for i in wahl:
                p = np.array([(ii[i] + i0 + .5) * RASTER + RX, (jj[i] + j0 + .5) * RASTER + RY])
                for w in (w0, w0 + 90, w0 + 30, w0 - 30) if m != 'beet' else (w0, w0 + 45):
                    q = rechteck(p, w, B, -T / 2, T / 2)
                    if fpre.covers(q): gesetzt = True; break
                if gesetzt: break
            if gesetzt: break
        for i in ordnung if not gesetzt else (): # verwinkelt: irgendwo in der Naehe passt immer noch ein Beet
            m, p = 'beet', np.array([(ii[i] + i0 + .5) * RASTER + RX, (jj[i] + j0 + .5) * RASTER + RY])
            for w in range(0, 180, 30):
                q = rechteck(p, w, *[FMASS[m][0]], -FMASS[m][1] / 2, FMASS[m][1] / 2)
                if fpre.covers(q): gesetzt = True; break
            if gesetzt: break
        if not gesetzt: fenster[jj[wahl[0]] - 3:jj[wahl[0]] + 4, ii[wahl[0]] - 3:ii[wahl[0]] + 4] = True; zaehl_['passt nicht'] += 1; continue # zu verwinkelt, bleibt Wiese mit Baeumen
        c, s = math.cos(math.radians(w)), math.sin(math.radians(w)); hier[m] += 1; zaehl_[m] += 1; GESTELLT.append((m, p)); frei_ = frei_.difference(q.buffer(1.4, join_style=2)); HAUSP.append(q); rmal(q); voll = np.array(RBILD) > 0; fenster = voll[j0:j1, i0:i1]
        if m == 'container':
            for r in range(3):
                for x in (-3.3, 3.3):
                    if rf.random() < .86: y = (r - 1) * 2.8; HAFENGUT.append((float(p[0] + c * x - s * y), float(p[1] + s * x + c * y), w, int(rf.integers(0, 3)) + 10 * int(rf.choice([0, 1, 2], p=[.6, .3, .1]))))
        else:
            for x, y, dreh, nr_a in EINZELN[m]: FUELLUNG.append((float(p[0] + c * x - s * y), float(p[1] + s * x + c * y), w + dreh, nr_a))
HAUSBAUM = STRtree(HAUSP); print('Fuellung', sorted(zaehl_.items()), len(FUELLUNG))
