# ---- Boden als fertige Dreiecke: die Platte unter der ganzen Stadt, Gehwege und Rasen je Block. Wird von haus.py ausgefuehrt.
import shapely, time
RINGFEIN = .08 # so fein sind Bordstein und Gehweg, beide muessen dieselben Punkte haben
T0 = time.time()
PIERS = [((1222.4, 689.5), (1175.1, 352.5), 60), ((1399.4, 659.5), (1375, 367), 54), ((1575.4, 636.5), (1561.6, 409.1), 62), ((1157.3, -127.6), (1146.7, 74.5), 52), ((1310.5, -113.7), (1298.5, 89.7), 58)] # wie Piers in CallowayLage.cpp
LINIEN = [(v[2], KL[v[3]][0], KL[v[3]][1]) for v in N.E.values()]
FAHR = unary_union([l.buffer(h, quad_segs=3) for l, h, w in LINIEN]); GEHL = [l.buffer(h + w + .2, quad_segs=3) for l, h, w in LINIEN]; GEHB = shapely.STRtree(GEHL); AUTO_FREI = []
FBAUM = shapely.STRtree(FLAECHEN)
def teile_(q): return [p for p in (q.geoms if hasattr(q, 'geoms') else [q]) if p.geom_type == 'Polygon']
def geh(b): return unary_union([GEHL[i] for i in GEHB.query(b, 'intersects')])
# Der Gehweg gehoert zum Block: Jede Strasse, auf der gefahren wird, hat auf ganzer Laenge einen Bordstein, auch am Stadtrand. In Gassen und auf Treppen laeuft man auf der Strasse.
rund_ = unary_union([FAHR, *[v[2].buffer(KL[v[3]][0], quad_segs=6) for v in N.E.values()]]).buffer(2., quad_segs=6).buffer(-2.7, quad_segs=6).buffer(.7, quad_segs=6); zu_ = unary_union([rund_, WASSER.buffer(1.2), GLEISE] + AUTO_FREI); alt_ = unary_union([b[0] for b in BLOECKE])
band_ = unary_union([v[2].buffer(KL[v[3]][0] + KL[v[3]][1], quad_segs=3) for v in N.E.values() if v[3] not in 'GT']).intersection(LANDZU.buffer(1)).difference(zu_)
GR_ = [b for b in BLOECKE if b[2] != 'rand']; gb_ = shapely.STRtree([b[0] for b in GR_])
neu_ = []; weg_ = set()
for f in FLAECHEN:
    drin = [i for i in gb_.query(f, 'intersects') if GR_[i][0].intersection(f).area > .5 * GR_[i][0].area]; stueck = unary_union([GR_[i][0] for i in drin] + [band_.intersection(f)]).buffer(.05).buffer(-.05)
    # Loecher mitten im Gehweg, wo gar keine Strasse ist, werden Gehweg. Grosse Flaechen bleiben Wiese.
    if not stueck.is_empty: stueck = unary_union([stueck] + [x for x in teile_(f.difference(zu_).difference(stueck)) if x.area < 260 and x.distance(stueck) < .1]).buffer(.05).buffer(-.05)
    for q in teile_(stueck):
        if q.area < 6: continue
        # Zacken weg: schmale Asphaltkeile im Gehweg fuellen, duenne Spitzen abrunden. Die Fahrbahn bleibt frei.
        glatt = q.buffer(.6).buffer(-.6).intersection(f).difference(zu_).buffer(-.6).buffer(.6, quad_segs=5); glatt = max(teile_(glatt), key=lambda x: x.area, default=q); q = glatt if glatt.area > .8 * q.area else q
        k = [i for i in drin if GR_[i][0].intersects(q)]; best = max(k, key=lambda i: GR_[i][0].area) if k else None; weg_.update(k)
        neu_.append([q, GR_[best][1] if k else viertel(q.representative_point().coords[0]), GR_[best][2] if k else 'bau'])
aussen_ = band_.difference(unary_union(FLAECHEN)); rand0_ = [b for b in BLOECKE if b[2] == 'rand']; rest_ = unary_union([aussen_] + [b[0] for b in rand0_]).difference(zu_).difference(unary_union([b[0] for b in neu_]).buffer(.02)).buffer(.05).buffer(-.05)
def nach_viertel(q, feld=80.):
    # Der Saum um die Stadt haengt zusammen: an den Viertelgrenzen teilen, sonst gehoert alles einem Bezirk
    x0, y0, x1, y1 = q.bounds
    if max(x1 - x0, y1 - y0) < 240: return [q]
    zellen = defaultdict(list)
    for x in np.arange(math.floor(x0 / feld) * feld, x1, feld):
        for y in np.arange(math.floor(y0 / feld) * feld, y1, feld):
            k = shapely.box(x, y, x + feld, y + feld)
            if k.intersects(q): zellen[viertel((x + feld / 2, y + feld / 2))].append(k)
    return [t for k in zellen.values() for t in teile_(q.intersection(unary_union(k)))]
BLOECKE = neu_ + [[q, viertel(q.representative_point().coords[0]), 'rand'] for r in teile_(rest_) if r.area > 6 for q in nach_viertel(r.simplify(.1)) if q.area > 6]
ufer_ = F['kueste']; mauern = [LineString([ufer_[i], ufer_[(i + 1) % len(ufer_)]]).buffer(13, quad_segs=2) for i in range(len(ufer_)) if KAI[i]]
platte = unary_union([FAHR.buffer(.4), GLEISE.buffer(1), WASSER.buffer(13, quad_segs=3)] + [b.buffer(.3) for b, _, _ in BLOECKE] + mauern + [LineString([a, b]).buffer(w / 2, cap_style='flat') for a, b, w in PIERS] + [unary_union([Point(h[:2]).buffer(9, quad_segs=2) for h in HAFENGUT if h[3] % 10 < 4] + [Point(f[:2]).buffer(17, quad_segs=2) for f in FUELLUNG if HAFEN.contains(Point(f[:2]))]).buffer(12, quad_segs=2).buffer(-12, quad_segs=2)]) # wo im Hafen etwas steht, ist befestigt
platte = platte.buffer(1.5, quad_segs=2).buffer(-1.5, quad_segs=2).intersection(KUESTE.buffer(.05))
auto_nah = unary_union(AUTO).buffer(25)
def loecher(q): return [r for r in q.interiors if Polygon(r).area > 160 and Polygon(r).buffer(-4).intersects(auto_nah)] # neben und unter der Autobahn bleibt gewachsene Wiese statt nackter Platte
platte = unary_union([Polygon(q.exterior, loecher(q)) for q in (platte.geoms if hasattr(platte, 'geoms') else [platte]) if q.area > 60]).difference(WASSER).simplify(.15)
# Zwickel zwischen Gaerten, Parks und Strassen: Rasen statt grauer Platte, wie auf der Karte
kahl_ = platte.difference(unary_union([FAHR.buffer(.45), GLEISE.buffer(1.5), WASSER.buffer(13.3), ZU, HAFEN] + mauern + [b.buffer(.02) for b, _, _ in BLOECKE])).buffer(-.6, quad_segs=2).buffer(.6, quad_segs=2)
kahl_ = [q.simplify(.1) for q in teile_(kahl_) if q.area > 12]; BLOECKE += [[q, viertel(q.representative_point().coords[0]), 'rand'] for q in kahl_]; print('Zwickel', len(kahl_), round(sum(q.area for q in kahl_)), 'm2')
def dreiecke(flaeche, klein=.4):
    """Eckpunkte in Dezimetern und je drei Nummern."""
    punkte, ecken, nr_ = [], [], {}
    for q in (flaeche.geoms if hasattr(flaeche, 'geoms') else [flaeche]):
        if q.geom_type != 'Polygon' or q.area < klein: continue
        for t in shapely.constrained_delaunay_triangles(q).geoms:
            e = []
            for x, y in list(t.exterior.coords)[:3]:
                k = (dm(x), dm(y))
                if k not in nr_: nr_[k] = len(punkte) // 2; punkte.extend(k)
                e.append(nr_[k])
            (ax, ay), (bx, by), (cx, cy) = [punkte[2 * i:2 * i + 2] for i in e]; d = (bx - ax) * (cy - ay) - (by - ay) * (cx - ax)
            if d: ecken += e if d > 0 else [e[0], e[2], e[1]] # alle gleich herum
    return punkte, ecken
plp, ple = dreiecke(platte)
print(round(time.time() - T0, 1), 's Platte', len(plp) // 2, 'Punkte', len(ple) // 3, 'Dreiecke', round(platte.area / 1e6, 2), 'km2')
vorn_ = shapely.STRtree(VORN := [rechteck(np.array([a[2], a[3]]), a[4], a[5], -4, a[7] + a[6] + 1) for a in ADR.values()]) # Grundstuecke der Orte sind gepflastert
wege_ = shapely.STRtree(WEGF := [l.buffer(b, quad_segs=2) for l, b in WEGE]); fk, fp, fe = [], [], []
for b, v, a in BLOECKE:
    b = b.simplify(RINGFEIN); gruen = None
    if a in ('park', 'rondell') or (a == 'rand' and v != 'hafen') or (a == 'bau' and v in ('villen', 'theater')):
        gruen = b.difference(geh(b)).buffer(-.6).buffer(.6, quad_segs=2).difference(unary_union([WEGF[i] for i in wege_.query(b, 'intersects')] + [VORN[i] for i in vorn_.query(b, 'intersects')])).simplify(.2)
        if gruen.area < 12: gruen = None
    for nr_art, q in ((0, b if gruen is None else b.difference(gruen)), (1, gruen)):
        if q is None: fk += [0, 0]; continue
        p, e = dreiecke(q, .15); fk += [len(p) // 2, len(e)]; fp += p; fe += e
print(round(time.time() - T0, 1), 's Bloecke', len(fp) // 2, 'Punkte', len(fe) // 3, 'Dreiecke')
