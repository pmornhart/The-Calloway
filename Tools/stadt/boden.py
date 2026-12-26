# ---- Boden als fertige Dreiecke: die Platte unter der ganzen Stadt, Gehwege und Rasen je Block. Wird von haus.py ausgefuehrt.
import shapely, time
T0 = time.time()
PIERS = [((1222.4, 689.5), (1175.1, 352.5), 60), ((1399.4, 659.5), (1375, 367), 54), ((1575.4, 636.5), (1561.6, 409.1), 62), ((1157.3, -127.6), (1146.7, 74.5), 52), ((1310.5, -113.7), (1298.5, 89.7), 58)] # wie Piers in CallowayLage.cpp
LINIEN = [(v[2], KL[v[3]][0], KL[v[3]][1]) for v in N.E.values()]
FAHR = unary_union([l.buffer(h, quad_segs=3) for l, h, w in LINIEN]); GEHL = [l.buffer(h + w + .2, quad_segs=3) for l, h, w in LINIEN]; GEHB = shapely.STRtree(GEHL)
def geh(b): return unary_union([GEHL[i] for i in GEHB.query(b, 'intersects')])
ufer_ = F['kueste']; mauern = [LineString([ufer_[i], ufer_[(i + 1) % len(ufer_)]]).buffer(13, quad_segs=2) for i in range(len(ufer_)) if KAI[i]]
platte = unary_union([FAHR.buffer(.4), GLEISE.buffer(1), WASSER.buffer(13, quad_segs=3)] + [b.buffer(.3) for b, _, _ in BLOECKE] + mauern + [LineString([a, b]).buffer(w / 2, cap_style='flat') for a, b, w in PIERS])
platte = platte.buffer(1.5, quad_segs=2).buffer(-1.5, quad_segs=2).intersection(KUESTE.buffer(.05))
platte = unary_union([Polygon(q.exterior) for q in (platte.geoms if hasattr(platte, 'geoms') else [platte]) if q.area > 60]).difference(WASSER).simplify(.15)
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
vorn_ = shapely.STRtree(VORN := [rechteck(np.array([a[2], a[3]]), a[4], a[5], -1, a[7] + a[6] + 1) for a in ADR.values()]) # Grundstuecke der Orte sind gepflastert
wege_ = shapely.STRtree(WEGF := [l.buffer(b, quad_segs=2) for l, b in WEGE]); fk, fp, fe = [], [], []
for b, v, a in BLOECKE:
    b = b.simplify(.25); gruen = None
    if a in ('park', 'rondell', 'rand') or (a == 'bau' and v in ('villen', 'theater')):
        gruen = b.difference(geh(b)).buffer(-.6).buffer(.6, quad_segs=2).difference(unary_union([WEGF[i] for i in wege_.query(b, 'intersects')] + [VORN[i] for i in vorn_.query(b, 'intersects')])).simplify(.2)
        if gruen.area < 12: gruen = None
    for nr_art, q in ((0, b if gruen is None else b.difference(gruen)), (1, gruen)):
        if q is None: fk += [0, 0]; continue
        p, e = dreiecke(q, .15); fk += [len(p) // 2, len(e)]; fp += p; fe += e
print(round(time.time() - T0, 1), 's Bloecke', len(fp) // 2, 'Punkte', len(fe) // 3, 'Dreiecke')
