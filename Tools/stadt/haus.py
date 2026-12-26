"""Adressen, Bloecke und Haeuser auf dem Netz."""
from netz import *
import subprocess, re, os
from collections import defaultdict
VIERTEL = ['villen', 'galerie', 'oper', 'speicher', 'theater', 'altstadt', 'turm', 'hafen', 'kessel', 'bahnhof', 'casino', 'kanal']
MITTE = {'villen': (-1450, -960), 'galerie': (-300, -960), 'oper': (-70, -100), 'speicher': (1400, -330), 'theater': (-1660, 830), 'altstadt': (-120, 670), 'turm': (640, 120), 'hafen': (1500, 950), 'kessel': (1800, -1420), 'bahnhof': (-780, 1080), 'casino': (620, 920), 'kanal': (-800, 180)}
def viertel(p):
    q = Point(p); return min(VIERTEL, key=lambda v: G[v].distance(q) * 3 + .02 * math.hypot(p[0] - MITTE[v][0], p[1] - MITTE[v][1]))
# ---- Adressen: Kennung, Zelle. Kleine sitzen in der Haeuserzeile, grosse stehen frei mit Vorplatz.
SPEZ = [(v, n, x, y) for v, n, x, y, _ in F['orte']]
KLEIN = (14, 12, 0)
MASS = {n: (40, 40, 5) for n in 'oper grandhotel museum casino bank boerse bahnhof fischmarkt zirkus werft hafen stahlwerk kraftwerk rennbahn kuehlhaus lagerhaus gestuet schrottplatz depot friedhof theater penthouse villa'.split()}
MASS.update({n: (28, 26, 4) for n in 'galerie auktion druckerei weinkeller sternwarte botschaft teekontor gewuerz kaffee brueckenhaus kino kapelle verlag garage autohaus leuchtturm zollamt werkstatt tankstelle postamt hotel boxhalle badehaus schleuse bootsverleih stadtpalais'.split()})
REIHE = set()
for z in open('laden_plaetze.txt', encoding='utf-8'): # Kennung | Breite | Tiefe | Vorplatz | Tuerversatz | frei/Reihe/Hof
    a = [x.strip() for x in z.split('|')]
    if z.startswith('#') or len(a) < 6: continue
    MASS[a[0]] = tuple(float(x) for x in a[1:4])
    if a[5] == 'Reihe': REIHE.add(a[0])
MASS['stadtpalais'] = (22, 18, 3); REIHE.add('stadtpalais'); MASS['schwarze_moewe'] = MASS.get('schwarze_moewe', KLEIN)
def frei(n): return n in MASS and n not in REIHE
WUNSCH = {'oper': (-75, -60), 'galerie': (-300, -960), 'bahnhof': (-880, 1080), 'penthouse': (560, 90), 'bank': (700, 90), 'boerse': (520, 240), 'casino': (560, 790), 'reiher': (-130, 640), 'kapelle': (60, 760), 'leuchtturm': (1330, 650), 'hafen': (1480, 660), 'werft': (1660, 670), 'zollamt': (1250, 720), 'kuehlhaus': (1800, 760), 'schleuse': (-1050, 330), 'fischmarkt': (-700, 200), 'bootsverleih': (-990, 260), 'badehaus': (-610, -30), 'villa': (-1380, -900), 'sternwarte': (-1700, -1250), 'gestuet': (-1050, -900), 'friedhof': (-1560, -640), 'weinkeller': (-1240, -1230), 'theater': (-1420, 740), 'zirkus': (-1650, 900), 'rennbahn': (900, 1180), 'boxhalle': (900, 1000),
          'postamt': (-640, 960), 'depot': (-880, 1420), 'taxi': (-720, 1250), 'hotel': (-650, 1080), 'stahlwerk': (1840, -1420), 'kraftwerk': (2030, -1560), 'schrottplatz': (1600, -1580), 'werkstatt': (1650, -1180), 'tankstelle': (1700, -1020), 'brueckenhaus': (1160, -150), 'gewuerz': (1420, -120), 'kaffee': (1600, -130), 'grandhotel': (150, -30), 'botschaft': (190, -200), 'garage': (820, 330), 'museum': (-240, -1180), 'autohaus': (760, 250), 'club': (640, 600), 'juwelier': (-200, -60), 'apotheke': (-260, 520), 'kiosk': (-300, 830), 'uhrmacher': (80, 560), 'altbau': (-20, 860)}
FESTORT = {(int(a[0]), int(a[1])): (float(a[2]), float(a[3])) for a in ([x.strip() for x in z.split('|')] for z in open('adressen_fest.txt', encoding='utf-8') if z[0] != '#')}
def rechteck(c, w, b, t0, t1):
    r = math.radians(w); x, y = np.array([math.cos(r), math.sin(r)]), np.array([-math.sin(r), math.cos(r)]); return Polygon([tuple(c + x * i * b / 2 + y * j) for i, j in ((-1, t0), (1, t0), (1, t1), (-1, t1))])
def vorn(l, d, seite, vor, b):
    """Gerade Front der Breite b neben der Strasse: Mitte der Front und Drehung. Die Strasse liegt bei -y."""
    h = b / 2 + 1; x = [np.array(l.interpolate(s).coords[0]) for s in np.linspace(max(d - h, 0), min(d + h, l.length), 7)]; v = x[-1] - x[0]; n = np.linalg.norm(v)
    if n < b * .9: return None
    v /= n; innen = np.array([-v[1], v[0]]) * seite; tief = max((p - x[3]) @ innen for p in x); schief = min((p - x[3]) @ innen for p in x)
    if tief - schief > (1.1 if b < 16 else 1.8 if b < 24 else 3.2): return None
    return x[3] + innen * (vor + tief + .25), math.degrees(math.atan2(innen[1], innen[0])) - 90
ZU = unary_union([WASSER.buffer(4), GLEISE.buffer(3), unary_union(AUTO).buffer(13), unary_union([LineString([s[:2] for s in r]) for r in F['ramp']]).buffer(6)])
BRUECKE = LineString([(-1883.9, 702.6), (-1883.9 - .8977 * 200, 702.6 - .4406 * 200)]).buffer(17); ZU = ZU.union(BRUECKE)
LANDZU = KUESTE.buffer(-9).difference(SEE.buffer(9)); ADR = {}; PLAETZE = []; GEBRAUCHT = set()
def teile(N, ohne=()):
    n = defaultdict(set)
    for e, v in N.E.items():
        if e not in ohne: n[v[0]].add(v[1]); n[v[1]].add(v[0])
    for a, b in FUSS.values():
        x = [min(n, key=lambda k: math.hypot(*(N.K[k] - np.array(p)))) for p in (a, b)]
        if all(math.hypot(*(N.K[k] - np.array(p))) < 6 for k, p in zip(x, (a, b))): n[x[0]].add(x[1]); n[x[1]].add(x[0])
    rest = set(n); T = []
    while rest:
        k = rest.pop(); S = {k}; L = [k]
        while L:
            for x in n[L.pop()]:
                if x not in S: S.add(x); L.append(x)
        rest -= S; T.append(S)
    return sorted(T, key=len, reverse=True)
print('Teile', [(len(t), [round(float(x)) for x in N.K[next(iter(t))]]) for t in teile(N)])
def adressen():
    E = {e: [v[2], v[2].buffer(KL[v[3]][0] + KL[v[3]][1] * .8, cap_style=2), v] for e, v in N.E.items()}; heil = len(teile(N))
    for v, name, cx, cy in sorted(SPEZ, key=lambda s: (-MASS.get(s[1], KLEIN)[0], s[1] not in WUNSCH, s[1])):
        fest_ort = FESTORT.get((cx, cy)); ziel = fest_ort or WUNSCH.get(name); best = None; b, t, vp = MASS.get(name, KLEIN); gross = frei(name)
        for e, (l, _, d) in E.items():
            if e not in N.E or d[3] in ('GT' if gross else 'T') or d[5] == 'Kreisel' or l.length < b + 14 or G[v].distance(l) > 25: continue
            for s in np.arange(b / 2 + 6, l.length - b / 2 - 5.9, 7):
                for seite in (1, -1):
                    R = vorn(l, s, seite, KL[d[3]][0] + KL[d[3]][1], b)
                    if R is None: continue
                    c, w = R; k = math.hypot(c[0] - ziel[0], c[1] - ziel[1]) * (.5 if fest_ort else .06) if ziel else max(0, 200 - min([math.hypot(*(c - p[0])) for p in PLAETZE if p[2] == v] or [200])) * .03 + rng.random() * 3 + 2 * (d[3] == 'G')
                    if best and k >= best[0] or viertel(c) != v or G[v].distance(Point(c)) > 30: continue
                    q = rechteck(c, w, b + (4 if gross else 0), 0, vp + t + (2 if gross else 0))
                    if q.intersects(ZU) or not LANDZU.contains(q) or any(q.intersects(p[1]) for p in PLAETZE): continue
                    weg = [x for x, (l2, b2, d2) in E.items() if x in N.E and x != e and b2.intersects(q)]
                    if any(KL[N.E[x][3]][2] > 2 or N.E[x][5] or x in GEBRAUCHT for x in weg) or weg and not gross: continue
                    k += 1.4 * len(weg)
                    if best and k >= best[0] or weg and len(teile(N, set(weg))) > heil: continue
                    best = (k, c, w, q, weg, e)
        if best is None: print('KEIN PLATZ', v, name); continue
        for x in best[4]: del N.E[x]
        GEBRAUCHT.add(best[5]); PLAETZE.append((best[1], best[3].buffer(.4), v)); ADR[(cx, cy)] = (name, v, float(best[1][0]), float(best[1][1]), best[2], b, t, vp)
adressen(); print(len(ADR), 'Adressen von', len(SPEZ))
for _ in range(6): # lose Enden nach dem Freiraeumen kuerzen
    g = gezweigt(N); weg = [es[0] for k, es in g.items() if len(es) == 1 and not N.E[es[0]][4] and es[0] not in GEBRAUCHT and N.E[es[0]][3] in 'GNTW' and N.E[es[0]][2].length < 150 and not any(math.hypot(*(N.K[k] - np.array(f))) < 3 for f in FEST)]
    if not weg: break
    for e in weg: N.E.pop(e, None)
g = gezweigt(N); N.K = {k: p for k, p in N.K.items() if k in g}
# ---- Bloecke
GEHWEG = unary_union([v[2].buffer(KL[v[3]][0] + KL[v[3]][1], cap_style=1) for v in N.E.values()]).buffer(3).buffer(-3)
FLAECHEN = list(polygonize(unary_union([v[2] for v in N.E.values()]))); BLOECKE = []
for f in FLAECHEN:
    r = f.difference(GEHWEG).difference(WASSER.buffer(2.5)).difference(GLEISE).buffer(-1.5).buffer(1.5)
    for t in (r.geoms if hasattr(r, 'geoms') else [r]):
        if t.area > 60: BLOECKE.append([t, viertel(t.representative_point().coords[0]), 'bau'])
# Flaechen, die rundum Strasse haben, aber wegen einer kleinen Luecke im Netz kein Block waren: aussen herum Haeuser, in der Mitte ein Park
teile_ = lambda q: [t for t in (q.geoms if hasattr(q, 'geoms') else [q]) if t.geom_type == 'Polygon']
zu_ = GEHWEG.buffer(4).buffer(-4); luecke_ = unary_union([Polygon(q.exterior) for q in teile_(zu_)]).difference(unary_union([GEHWEG, WASSER.buffer(4), GLEISE.buffer(2)] + FLAECHEN)).buffer(-3).buffer(3);
for t in teile_(luecke_):
    if t.area < 5000: continue
    kern = t.buffer(-36).buffer(-6).buffer(6); ring_ = t.difference(kern) if t.area > 40000 else t; print('Luecke gefuellt', round(t.area), [round(x) for x in t.representative_point().coords[0]])
    FLAECHEN.append(ring_); BLOECKE.append([ring_.buffer(-.05), 'theater', 'bau'])
    if t.area > 40000:
        for q in teile_(kern): FLAECHEN.append(q); BLOECKE.append([q.buffer(-.05), 'theater', 'park'])
print(len(BLOECKE), 'Bloecke', sorted(round(b[0].area) for b in BLOECKE)[-12:])
# Breite, Tiefe, Luecke, Abstand zum Gehweg, Hinterhaeuser
CH = {'altstadt': ((8, 15), (9, 13), .02, 0, .55), 'oper': ((17, 27), (14, 18), .03, 0, .45), 'turm': ((26, 44), (24, 36), .10, 2, .35), 'casino': ((18, 32), (15, 24), .08, 1, .45), 'bahnhof': ((16, 26), (13, 17), .05, 0, .6), 'kanal': ((8, 14), (11, 14), .04, .5, .45), 'galerie': ((14, 23), (13, 18), .05, 0, .4),
      'speicher': ((26, 52), (18, 28), .10, .5, .8), 'hafen': ((34, 72), (24, 38), .22, 3, .8), 'kessel': ((40, 80), (28, 46), .30, 6, .7), 'theater': ((11, 18), (10, 14), .06, 1.0, .35), 'villen': ((13, 20), (11, 15), .24, 7, .05)}
class Raster:
    def __init__(s): s.d = defaultdict(list)
    def zellen(s, q):
        a, b, c, d = q.bounds; return [(x, y) for x in range(int(a // 40), int(c // 40) + 1) for y in range(int(b // 40), int(d // 40) + 1)]
    def rein(s, q, i):
        for z in s.zellen(q): s.d[z].append(i)
    def query(s, q): return {i for z in s.zellen(q) for i in s.d[z]}
HAUSP = []; HAEUSER = []; DA = Raster()
import json; LANDSTR = [LineString(p).buffer(h + 1.4) for h, p in json.load(open('landstrassen.json'))]; LANDBAUM = STRtree(LANDSTR) # aus ring::Bahnen(): dort wuerde der Kern das Haus wieder streichen
def aufland(q): return len(LANDBAUM.query(q, 'intersects')) > 0
def fits(q, frei): return frei.covers(q) and not aufland(q) and not any(q.intersects(HAUSP[i]) for i in DA.query(q))
def haus(q, c, w, b, t, v, art):
    HAUSP.append(q.buffer(-.15)); DA.rein(q, len(HAUSP) - 1); HAEUSER.append((float(c[0]), float(c[1]), w, float(b), float(t), v, art))
for a in ADR.values():
    q = rechteck(np.array([a[2], a[3]]), a[4], a[5] + (4 if frei(a[0]) else 0), -1, a[7] + a[6] + (2 if frei(a[0]) else 0)).buffer(-.1); HAUSP.append(q); DA.rein(q, len(HAUSP) - 1)
def reihe(ring, frei, v, links, r):
    """Haeuser entlang einer Linie, Front zur Linie, jedes schliesst ans vorige an. links: der Block liegt links der Laufrichtung."""
    (b0, b1), (t0, t1), luecke, zurueck, _ = CH[v]; s = r.random() * 3; L = ring.length
    def bau(s, bb, tt):
        if s + bb > L + 2: return None
        p, q = np.array(ring.interpolate(s).coords[0]), np.array(ring.interpolate(min(s + bb, L)).coords[0]); n = np.linalg.norm(q - p)
        if n < bb * .93: return None
        x = (q - p) / n; y = np.array([-x[1], x[0]]) * (1 if links else -1); mitte = (p + q) / 2; bauch = np.array(ring.interpolate(s + bb / 2).coords[0]); ein = max(0, (bauch - mitte) @ y) + zurueck + .25
        c = mitte + y * (ein + tt / 2); w = math.degrees(math.atan2(y[1], y[0])) - 90; h = rechteck(c, w, bb - .1, -tt / 2, tt / 2); return (h, c, w, bb - .1, tt) if fits(h, frei) else None
    while s < L - 5:
        if r.random() < luecke: s += r.uniform(5, 14) * (1 + (v in ('villen', 'kessel', 'hafen'))); continue
        b = r.uniform(b0, b1); t = r.uniform(t0, t1); da = bau(s, b, t) or bau(s, b * .8, t) or bau(s, b * .62, max(t * .7, 8))
        if not da: # Rest bis zum Nachbarn genau ausfuellen
            lo, hi = 4.0, b * .62; tt = max(t * .7, 8); da = bau(s, lo, tt)
            for _ in range(6 if da else 0):
                m = (lo + hi) / 2; x = bau(s, m, tt)
                if x: da = x; lo = m
                else: hi = m
        if da: haus(*da, v, 0); s += da[3] + .1 + (r.uniform(6, 16) if v == 'villen' else 0)
        else: s += 2
def fuellen(bl, v, r):
    fr = prepared.prep(bl.buffer(.3)); e = LineString(bl.exterior.coords); reihe(e, fr, v, bl.exterior.is_ccw, r)
    for i in bl.interiors: reihe(LineString(i.coords), fr, v, not i.is_ccw, r)
    (b0, b1), (t0, t1), _, _, anteil = CH[v]; x0, y0, x1, y1 = bl.bounds # hinten: Seitenfluegel, Werkstaetten, Hallen
    for _ in range(int(bl.area / 260 * anteil)):
        p = np.array([r.uniform(x0, x1), r.uniform(y0, y1)])
        if not bl.contains(Point(p)): continue
        d = e.project(Point(p)); a, b = np.array(e.interpolate(max(d - 5, 0)).coords[0]), np.array(e.interpolate(min(d + 5, e.length)).coords[0]); w = math.degrees(math.atan2(b[1] - a[1], b[0] - a[0])) + 90 * (r.random() < .3)
        for f in (1.0, .7, .5):
            bb, tt = r.uniform(b0, b1) * f, r.uniform(t0, t1) * f * .9
            if min(bb, tt) < 6: break
            h = rechteck(p, w, bb, -tt / 2, tt / 2); hb = h.buffer(2.6)
            if fr.covers(h) and not aufland(h) and not any(hb.intersects(HAUSP[i]) for i in DA.query(hb)): haus(h, p, w, bb, tt, v, 1); break
for p, art in (((-125, 660), 'platz'), ((62, 765), 'platz'), ((-60, 90), 'park'), (TURM, 'rondell'), ((250, 1090), 'park'), ((-300, 1180), 'park'), ((-330, 130), 'park'), ((830, 0), 'park'), ((-790, 300), 'park'), ((-640, -330), 'park'), ((-1060, 960), 'park'), ((820, 700), 'park'), ((-240, -930), 'platz'), ((-360, -1090), 'platz'), ((-420, -880), 'park'), ((-1640, 900), 'platz'), ((-1600, 1090), 'park'), ((1120, 1000), 'park'), ((1300, -210), 'platz'), ((-560, 720), 'park'), ((60, -420), 'park')):
    q = Point(p); min(BLOECKE, key=lambda b: b[0].distance(q))[2] = art
for p, R, _ in KREISEL:
    for b in BLOECKE:
        if b[0].contains(Point(p)) and b[0].area < 7000: b[2] = 'rondell'
for i, (b, v, art) in enumerate(BLOECKE):
    if art == 'bau': fuellen(b, v, np.random.default_rng(100 + i))
# Steht ein Laden der Haeuserzeile an einem Platz oder Park, bekommt er Nachbarn: eine geschlossene Zeile zu beiden Seiten
for a in ADR.values():
    if frei(a[0]): continue
    p = Point(a[2], a[3])
    for b, v, art in BLOECKE:
        if art == 'bau' or b.distance(p) > 6: continue
        e = LineString(b.exterior.coords); L = e.length; m = e.project(p); w = min(70, L * .22); f = lambda s: e.interpolate(s % L).coords[0]; zeile = LineString([f(m + s) for s in np.arange(-w, w + .1, 2)]); alt = CH[a[1]]; CH[a[1]] = (alt[0], alt[1], 0, 0, 0)
        reihe(zeile, prepared.prep(b.buffer(.6)), a[1], b.exterior.is_ccw, np.random.default_rng(int(abs(a[2]) * 7))); CH[a[1]] = alt; break
# Aussenseite: Strassen am Rand haben auch dort Haeuser, locker auslaufend
aussen = LANDZU.difference(unary_union(FLAECHEN)).difference(GEHWEG).difference(ZU.buffer(5)).difference(unary_union(AUTO).buffer(17)); apre = prepared.prep(aussen); nah = aussen.buffer(1)
for i, v in enumerate(list(N.E.values())):
    if v[3] == 'T' or v[5] == 'Kreisel': continue
    for s in (1, -1):
        if v[3] == 'K' and KUESTE.exterior.distance(v[2].offset_curve(12 * s).interpolate(.5, normalized=True)) < KUESTE.exterior.distance(v[2].interpolate(.5, normalized=True)): continue # der Kai bleibt frei
        o = v[2].offset_curve((KL[v[3]][0] + KL[v[3]][1] + .3) * s)
        for l in (o.geoms if hasattr(o, 'geoms') else [o]):
            if not l.is_empty and l.length > 10 and nah.intersects(l): reihe(l, apre, viertel(v[2].interpolate(.5, normalized=True).coords[0]), s > 0, np.random.default_rng(5000 + i * 2 + (s > 0)))
# Hafen: Lagerschuppen an der Kaistrasse mit Luecken zum Wasser, davor Container, Kisten, Poller und Kutter
PIERS = [((1222.4, 689.5), (1175.1, 352.5), 60), ((1399.4, 659.5), (1375, 367), 54), ((1575.4, 636.5), (1561.6, 409.1), 62), ((1157.3, -127.6), (1146.7, 74.5), 52), ((1310.5, -113.7), (1298.5, 89.7), 58)] # wie Piers in CallowayLage.cpp
HAFEN = Polygon([(955, -190), (1990, -190), (1990, 720), (955, 720)]); PIERF = [LineString([a, b]).buffer(w / 2, cap_style='flat') for a, b, w in PIERS]; steg = unary_union([LineString([a, b]).buffer(5) for a, b, _ in PIERS])
kai_ = KUESTE.buffer(-15).intersection(HAFEN).difference(unary_union(FLAECHEN)).difference(GEHWEG.buffer(.1)).difference(ZU).difference(unary_union([p.buffer(5) for p in PIERF])); kpre = prepared.prep(kai_.buffer(.4)); alt = CH['hafen']; CH['hafen'] = ((20, 40), (13, 21), .34, .6, 0)
for i, v in enumerate(list(N.E.values())):
    if v[3] in 'GT' or v[5] == 'Kreisel' or not v[2].intersects(HAFEN): continue
    for s in (1, -1):
        o = v[2].offset_curve((KL[v[3]][0] + KL[v[3]][1] + .3) * s)
        for l in (o.geoms if hasattr(o, 'geoms') else [o]):
            if not l.is_empty and l.length > 24 and kai_.buffer(2).intersects(l): reihe(l, kpre, 'hafen', s > 0, np.random.default_rng(9000 + i * 2 + (s > 0)))
CH['hafen'] = alt; rh = np.random.default_rng(1934); HAFENGUT = []; belegt = Raster(); BELEGT = [] # x, y, dreh, art: 0 bis 2 Container (rot, blau, gruen), dazu 10 je Lage; 3 Kisten, 4 Poller, 5 Kutter, 6 Bank
def gut(p, w, b, t, art, rand, flaeche):
    q = rechteck(np.array(p), w, b, -t / 2, t / 2); h = q.buffer(rand)
    if not flaeche.covers(h) or any(h.intersects(HAUSP[i]) for i in DA.query(h)) or any(h.intersects(BELEGT[i]) for i in belegt.query(h)): return False
    BELEGT.append(q); belegt.rein(q, len(BELEGT) - 1); HAFENGUT.append((float(p[0]), float(p[1]), float(w), art)); return True
hof = KUESTE.buffer(-7).intersection(HAFEN).difference(unary_union(FLAECHEN)).difference(GEHWEG.buffer(2.5)).difference(ZU); hof = unary_union([hof] + [p.buffer(-5) for p in PIERF]).difference(steg).difference(GEHWEG.buffer(2.5)); hpre = prepared.prep(hof); ufer = LineString(list(KUESTE.exterior.coords))
def richtung(p): d = ufer.project(Point(p)); a, b = np.array(ufer.interpolate(max(d - 4, 0)).coords[0]), np.array(ufer.interpolate(d + 4).coords[0]); return math.degrees(math.atan2(b[1] - a[1], b[0] - a[0]))
for _ in range(1500): # Container stehen in kurzen Reihen, bis drei hoch
    p = np.array([rh.uniform(965, 1975), rh.uniform(-180, 705)])
    if not hof.contains(Point(p)): continue
    i = next((k for k, f in enumerate(PIERF) if f.contains(Point(p))), None)
    if i is not None: a, b = np.array(PIERS[i][0]), np.array(PIERS[i][1]); w = math.degrees(math.atan2(*(b - a)[::-1]))
    else: w = richtung(p)
    if i is not None and np.linalg.norm(p - np.array(PIERS[i][1])) < 135: continue # vorn am Pier stehen Lagerhaus und Kran
    u = np.array([math.cos(math.radians(w)), math.sin(math.radians(w))]); q = np.array([-u[1], u[0]]); n = rh.integers(1, 4); gefunden = 0
    for k in range(n):
        for j in range(2): gefunden += gut(p + q * k * 2.75 + u * j * 6.5, w, 6.1, 2.5, int(rh.integers(0, 3)) + 10 * int(rh.choice([0, 1, 2], p=[.45, .35, .2])), .1, hpre)
    if gefunden: gut(p - q * 3.4, w + rh.uniform(-20, 20), 1.6, 1.6, 3, .2, hpre)
    if len(HAFENGUT) > 620: break
kante = KUESTE.buffer(-1.2).exterior
for d in np.arange(0, kante.length, 13):
    p = np.array(kante.interpolate(d).coords[0])
    if HAFEN.contains(Point(p)) and KUESTE.exterior.distance(Point(p)) < 1.6 and min(l.distance(Point(p)) for l in (v[2] for v in N.E.values() if v[3] == 'K')) < 420:
        HAFENGUT.append((float(p[0]), float(p[1]), 0., 4)); w = richtung(p)
        if rh.random() < .22: # Kutter laengsseits
            x = np.array(KUESTE.exterior.interpolate(KUESTE.exterior.project(Point(p))).coords[0]); aus = (x - p) / np.linalg.norm(x - p); m = x + aus * 3.4; boot = rechteck(m, w, 15, -2.4, 2.4)
            if not boot.intersects(KUESTE) and not any(boot.buffer(4).intersects(BELEGT[i]) for i in belegt.query(boot.buffer(4))): BELEGT.append(boot); belegt.rein(boot, len(BELEGT) - 1); HAFENGUT.append((float(m[0]), float(m[1]), w, 5))
        elif rh.random() < .22: b = p + (p - np.array(KUESTE.exterior.interpolate(KUESTE.exterior.project(Point(p))).coords[0])) * 1.6; gut(b, w, 1.8, .7, 6, .2, prepared.prep(KUESTE))
from collections import Counter; print('Hafen', len(HAFENGUT), sorted(Counter(h[3] % 10 for h in HAFENGUT).items()))
print(len(HAEUSER), 'Haeuser')

# Freies Land, das rundum von Strassen und Haeusern eingeschlossen ist, wird ein Stadtpark. Sonst liegt dort nur nackter Asphalt.
fest_ = unary_union([GEHWEG.buffer(.1)] + FLAECHEN + [h.buffer(4) for h in HAUSP])
for q in teile_(fest_.buffer(14, quad_segs=2)): # Luecken bis 28 Meter gelten als geschlossen
    for i in q.interiors:
        t = Polygon(i).buffer(15).difference(fest_).intersection(LANDZU).difference(ZU).buffer(-3).buffer(3)
        for t in teile_(t):
            if t.area > 4000 and not t.intersects(HAFEN): FLAECHEN.append(t); BLOECKE.append([t, viertel(t.representative_point().coords[0]), 'park']); print('Park', round(t.area), [round(x) for x in t.representative_point().coords[0]])

# Was danach zwischen Strassen, Bloecken und Hausgaerten noch eingeschlossen ist, bekommt auch Gras und spaeter eine Fuellung
gart_ = unary_union([rechteck(np.array([h[0], h[1]]), h[2], h[3] + 7, -h[4] / 2 - 3, h[4] / 2 + 5) for h in HAEUSER]); fest_ = unary_union([GEHWEG.buffer(.1), gart_] + FLAECHEN)
for q in teile_(fest_.buffer(6, quad_segs=2)):
    for i in q.interiors:
        for t in teile_(Polygon(i).buffer(7).difference(fest_).intersection(LANDZU).difference(ZU).buffer(-2).buffer(2)):
            if t.area > 400 and not t.intersects(HAFEN): FLAECHEN.append(t); BLOECKE.append([t, viertel(t.representative_point().coords[0]), 'park']); print('Restflaeche', round(t.area), [round(x) for x in t.representative_point().coords[0]])

# ---- Parkwege, Baeume, Hoehen
r_ = np.random.default_rng(77); HAUSBAUM = STRtree(HAUSP); WEGE = []; BAEUME = []; BR = defaultdict(list)
SL = list(N.E.values()); STRASSEN = STRtree([v[2] for v in SL])
def baum(x, y, g, weit=5.5, haus_=2.2):
    p = Point(x, y); z = (int(x // 12), int(y // 12))
    if any(math.hypot(x - a, y - b) < weit for i in (-1, 0, 1) for k in (-1, 0, 1) for a, b in BR[(z[0] + i, z[1] + k)]): return
    if len(HAUSBAUM.query(p.buffer(haus_), 'intersects')) or WASSER.distance(p) < 2.5 or GLEISE.distance(p) < 3: return
    if any(SL[i][2].distance(p) < KL[SL[i][3]][0] + .9 for i in STRASSEN.query(p.buffer(14))): return
    BR[z].append((x, y)); BAEUME.append((float(x), float(y), float(g)))
for b, v, art in BLOECKE:
    if art != 'park': continue
    m = b.centroid if b.contains(b.centroid) else b.representative_point(); q = b.buffer(-max(9, math.sqrt(b.area) * .16)); q = max(q.geoms, key=lambda a: a.area) if hasattr(q, 'geoms') else q
    if q.is_empty: continue
    e = q.exterior; n = max(6, int(e.length / 42)); ring = kurve([np.array(e.interpolate(i / n, normalized=True).coords[0]) + r_.normal(0, 3, 2) for i in range(n)], True, 5); WEGE.append((ring, 2.2))
    a = b.exterior; k = max(4, int(a.length / 130)); w0 = r_.random()
    for i in range(k):
        p = np.array(a.interpolate((i + w0) / k, normalized=True).coords[0]); z = np.array(ring.interpolate(ring.project(Point(p))).coords[0]); WEGE.append((LineString([p, z]), 1.8))
    if b.area > 14000:
        for i in (0, 1): p, z = (np.array(ring.interpolate((i * .25 + h * .5 + .1) % 1, normalized=True).coords[0]) for h in (0, 1)); c = np.array(m.coords[0]); WEGE.append((kurve([p, c + r_.normal(0, 6, 2), z]), 1.8))
PW = unary_union([w.buffer(b + 1.2) for w, b in WEGE])
exec(open('fuellung.py').read())
for v in SL: # Alleen: Baeume in Reihe am Bordstein
    if v[3] in 'ABK' and v[5] != 'Kreisel':
        for s in (1, -1):
            for d in np.arange(12, v[2].length - 11, 12.5):
                p, q = np.array(v[2].interpolate(d - 2).coords[0]), np.array(v[2].interpolate(d + 2).coords[0]); u = (q - p) / np.linalg.norm(q - p); c = (p + q) / 2 + np.array([-u[1], u[0]]) * s * (KL[v[3]][0] + 1.5); baum(c[0], c[1], .95 + .2 * r_.random(), 6, 1.2)
DICHT = {'villen': 170, 'theater': 260, 'kanal': 900, 'altstadt': 1100, 'galerie': 900, 'oper': 900, 'bahnhof': 1100, 'casino': 1100}
for b, v, art in BLOECKE:
    x0, y0, x1, y1 = b.bounds; n = {'park': 62, 'platz': 1e9, 'rondell': 90, 'bau': DICHT.get(v, 4000)}[art]; innen = prepared.prep(b.buffer(-2))
    for _ in range(int((x1 - x0) * (y1 - y0) / n)):
        x, y = r_.uniform(x0, x1), r_.uniform(y0, y1); p = Point(x, y)
        if innen.contains(p) and not (art == 'park' and PW.intersects(p)): baum(x, y, .75 + .8 * r_.random(), 6.4 if art == 'park' else 7.5)
    if art == 'platz':
        e = b.buffer(-5)
        if e.geom_type == 'Polygon' and not e.is_empty:
            for d in np.arange(0, e.exterior.length - 6, 11): p = e.exterior.interpolate(d); baum(p.x, p.y, .8)
print(len(BAEUME), 'Baeume', len(WEGE), 'Parkwege')
def hoehe(v, art, x, y, b, t, r):
    a, c = {'altstadt': (8.5, 15), 'oper': (15, 24), 'turm': (17, 34), 'casino': (12, 26), 'bahnhof': (13, 23), 'kanal': (8, 15), 'galerie': (11, 21), 'speicher': (15, 27), 'hafen': (9, 15), 'kessel': (10, 21), 'theater': (8.5, 14), 'villen': (6.2, 9)}[v]; h = r.uniform(a, c)
    if v == 'turm': h += 85 * math.exp(-((x - TURM[0]) ** 2 + (y - TURM[1]) ** 2) / 235 ** 2) * r.uniform(.35, 1.15) * (min(b, t) > 17)
    if v == 'casino' and r.random() < .10 and min(b, t) > 17: h += r.uniform(18, 40)
    if art: h *= .62 if v != 'turm' else .5
    if min(b, t) < 9 and v not in ('altstadt', 'kanal', 'villen', 'theater'): h = min(h, 14)
    return max(h, 3.6)
HAEUSER = [(x, y, w % 360, b, t, hoehe(v, a, x, y, b, t, r_), v, a) for x, y, w, b, t, v, a in HAEUSER]
rand_ = unary_union([rechteck(np.array([x, y]), w, b + 7, -t / 2 - 3, t / 2 + 5) for x, y, w, b, t, h, v, a in HAEUSER]).difference(unary_union(FLAECHEN)).difference(GEHWEG.buffer(-.5)).difference(ZU).intersection(LANDZU).buffer(-1).buffer(1)
for t in rand_.geoms:
    if t.area > 40: BLOECKE.append([t.simplify(.6), viertel(t.representative_point().coords[0]), 'rand'])
KS = [v[2] for v in SL if v[3] == 'K']; KAI = [int(min(k.distance(Point(p)) for k in KS) < 74 or 1000 < p[0] < 1960 and -130 < p[1] < 680) for p in F['kueste']]
# Buchseiten: zehn je Bezirk, immer erreichbar: Parks, Plaetze, Gaerten, Sackgassen und schmale Gehwege
SEITEN = []; BLOCKBAUM = STRtree([b for b, _, _ in BLOECKE]) # rundum nur Bloecke des eigenen Bezirks
for n, vname in enumerate(VIERTEL):
    kand = []
    for b, v, a in BLOECKE:
        if v == vname and (a in ('park', 'platz') or a == 'bau' and v in ('villen', 'theater') or a == 'rand'):
            x0, y0, x1, y1 = b.bounds
            for _ in range(int(min(60, b.area / 90)) + 2):
                p = Point(r_.uniform(x0, x1), r_.uniform(y0, y1))
                if b.buffer(-1.5).contains(p) and not len(HAUSBAUM.query(p.buffer(1.8), 'intersects')): kand.append((p.x, p.y, 0 if a in ('park', 'platz') else 25))
    for v in SL:
        if v[5] == 'Kreisel' or v[3] in 'ABS' or viertel(v[2].interpolate(.5, normalized=True).coords[0]) != vname: continue
        for d in np.arange(9, v[2].length - 8, 23):
            p, q = np.array(v[2].interpolate(d - 2).coords[0]), np.array(v[2].interpolate(d + 2).coords[0]); u = (q - p) / np.linalg.norm(q - p); c = (p + q) / 2 + np.array([-u[1], u[0]]) * r_.choice((-1, 1)) * (KL[v[3]][0] + KL[v[3]][1] * .55); kand.append((c[0], c[1], 60 if v[3] in 'NW' else 10))
    def gut(k): return all(viertel((k[0] + 60 * math.cos(w), k[1] + 60 * math.sin(w))) == vname for w in np.arange(0, 6.2, .785)) and all(BLOECKE[j][1] == vname for j in BLOCKBAUM.query(Point(k[:2]).buffer(24))) and LANDZU.contains(Point(k[:2])) and not len(HAUSBAUM.query(Point(k[:2]).buffer(1.1), 'intersects')) and all(math.hypot(k[0] - t[0], k[1] - t[1]) > 1.6 for t in BAEUME if abs(t[0] - k[0]) < 2)
    kand = [k for k in kand if gut(k)]; wahl = []
    while len(wahl) < 10: k = max(kand, key=lambda k: min([math.hypot(k[0] - w[0], k[1] - w[1]) for w in wahl] or [100 + 100 * r_.random()]) - k[2]); wahl.append(k)
    SEITEN.append([w[:2] for w in wahl])
exec(open('ausgabe.py').read())
if __name__ == '__main__' and os.environ.get('BILD'):
    from PIL import Image, ImageDraw
    S = 1.6; X0, Y0 = -2450, -2250; im = Image.new('RGB', (int(4900 * S), int(4750 * S)), (24, 46, 66)); z = ImageDraw.Draw(im); f = lambda c: [((x - X0) * S, (y - Y0) * S) for x, y in c]
    def poly(p, farbe, loch=None):
        for q in (p.geoms if hasattr(p, 'geoms') else [p]):
            if q.is_empty: continue
            z.polygon(f(q.exterior.coords), fill=farbe)
            if loch: [z.polygon(f(i.coords), fill=loch) for i in q.interiors]
    poly(KUESTE, (70, 98, 66)); poly(SEE, (24, 46, 66))
    BF = {'altstadt': (150, 128, 100), 'oper': (128, 122, 140), 'turm': (118, 130, 142), 'casino': (146, 128, 122), 'bahnhof': (132, 124, 112), 'kanal': (120, 134, 134), 'galerie': (138, 130, 118), 'speicher': (128, 118, 112), 'hafen': (118, 118, 116), 'kessel': (112, 104, 98), 'theater': (96, 120, 80), 'villen': (78, 112, 70)}
    for b, v, a in sorted(BLOECKE, key=lambda b: -b[0].area): poly(b, {'park': (64, 128, 62), 'platz': (196, 184, 160), 'rondell': (90, 150, 80)}.get(a, BF[v]))
    poly(WASSER, (40, 90, 120), (120, 134, 134)); poly(GLEISE, (88, 78, 70))
    for v in N.E.values(): z.line(f(v[2].coords), fill=(120, 116, 108), width=int(2 * (KL[v[3]][0] + KL[v[3]][1]) * S), joint='curve')
    FA = {'B': (226, 206, 150), 'A': (214, 206, 180), 'S': (206, 200, 186), 'K': (196, 206, 210), 'N': (188, 184, 176), 'W': (170, 162, 158), 'G': (190, 176, 150), 'T': (160, 190, 150)}
    for v in sorted(N.E.values(), key=lambda v: KL[v[3]][2]): z.line(f(v[2].coords), fill=FA[v[3]], width=max(2, int(2 * KL[v[3]][0] * S)), joint='curve')
    for a in AUTO: z.line(f(a.coords), fill=(240, 180, 60), width=int(19 * S))
    HF = {'altstadt': (176, 82, 52), 'oper': (92, 84, 122), 'turm': (70, 92, 122), 'casino': (158, 92, 86), 'bahnhof': (120, 84, 66), 'kanal': (74, 112, 116), 'galerie': (160, 120, 78), 'speicher': (142, 74, 58), 'hafen': (92, 98, 106), 'kessel': (96, 78, 70), 'theater': (150, 96, 100), 'villen': (168, 104, 74)}
    for x, y, w, b, t, h, v, a in HAEUSER: z.polygon(f(rechteck(np.array([x, y]), w, b, -t / 2, t / 2).exterior.coords), fill=tuple(int(c * (.82 if a else 1)) for c in HF[v]), outline=(40, 34, 32))
    for a in ADR.values(): z.polygon(f(rechteck(np.array([a[2], a[3]]), a[4], a[5], a[7], a[7] + a[6]).exterior.coords), fill=(236, 196, 80), outline=(60, 40, 10))
    im.save('h.png'); im.resize((im.width // 4, im.height // 4), Image.LANCZOS).save('h_klein.png')
    k = lambda x0, y0, x1, y1, n: im.crop([int(q * S) for q in (x0 - X0, y0 - Y0, x1 - X0, y1 - Y0)]).save(n)
    k(-700, 200, 400, 1200, 'h_alt.png'); k(-1300, -550, 1100, 1300, 'h_kern.png')
