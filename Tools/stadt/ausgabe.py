# ---- Datei fuer den Spielkern: alles in Dezimetern als short, damit nichts gerechnet werden muss
KART = {'bau': 0, 'park': 1, 'platz': 2, 'rondell': 3, 'rand': 4}; KLASSE = 'GTNWSKAB'
def dm(x): return int(round(x * 10))
def reihen(name, werte, je=30): return 'const short %s[] = {\n%s};\n' % (name, ''.join(','.join(map(str, werte[i:i + je])) + ',\n' for i in range(0, len(werte), je)))
# Knoten, die aufeinander liegen, werden einer
for e in [e for e, v in N.E.items() if v[2].length < .5]:
    a, b = N.E.pop(e)[:2]
    if a == b: continue
    for v in N.E.values(): v[0], v[1] = [a if k == b else k for k in v[:2]]
    del N.K[b]; print('zusammengelegt', b, 'auf', a)
# Unter den Autobahnen hindurch: Die Zubringer verbinden die Stadt auf beiden Seiten
def arm_(k): return [v for v in N.E.values() if k in v[:2]]
for a, b in [(a, b) for a in sorted(N.K) for b in sorted(N.K) if a < b and 44 < math.dist(N.K[a], N.K[b]) < 46.5 and len(arm_(a)) == len(arm_(b)) == 1 and arm_(a)[0] is not arm_(b)[0]]:
    mitte_ = LineString([N.K[a], N.K[b]]); 
    if not any(q.distance(mitte_.interpolate(.5, normalized=True)) < 3 for q in AUTO): continue
    N.E[max(N.E) + 1] = [a, b, LineString([N.K[a], mitte_.interpolate(.33, normalized=True).coords[0], mitte_.interpolate(.67, normalized=True).coords[0], N.K[b]]), 'S', False, arm_(a)[0][5]]; print('Zubringer', a, b, arm_(a)[0][5])
nr = {k: i for i, k in enumerate(sorted(N.K))}; NAMEN = ['']; st, sp, bl, bp = [], [], [], []
for v in N.E.values():
    if v[5] not in NAMEN: NAMEN.append(v[5])
    c = v[2].simplify(.12).coords; c = [tuple(N.K[v[0]])] + list(c)[1:-1] + [tuple(N.K[v[1]])]; st += [nr[v[0]], nr[v[1]], KLASSE.index(v[3]), NAMEN.index(v[5]), len(c)]; sp += [dm(q) for p in c for q in p]
WASSER = WASSER.difference(unary_union([v[2].buffer(KL[v[3]][0] + KL[v[3]][1] + .4, quad_segs=3) for v in N.E.values() if v[2].intersects(WASSER)])).buffer(-.5).buffer(.5, quad_segs=2)
wa, wp = [], []
for q in (WASSER.geoms if hasattr(WASSER, 'geoms') else [WASSER]):
    for r in [q.exterior] + list(q.interiors): c = list(r.simplify(.4).coords)[:-1]; wa.append(len(c)); wp += [dm(x) for p in c for x in p]
we, wq = [], []
for l, b in WEGE: c = l.simplify(.3).coords; we += [len(c), dm(b)]; wq += [dm(x) for p in c for x in p]
ha = [x for h in HAEUSER for x in (dm(h[0]), dm(h[1]), int(round(h[2] * 10)) % 3600, dm(h[3]), dm(h[4]), dm(h[5]), VIERTEL.index(h[6]) * 2 + h[7])]
ad = [x for (cx, cy), a in sorted(ADR.items()) for x in (cx, cy, dm(a[2]), dm(a[3]), int(round(a[4] * 10)) % 3600, dm(a[5]), dm(a[6]), dm(a[7]), int(frei(a[0])))]
exec(open('boden.py').read())
# Erst hier: boden.py teilt die Bloecke neu ein, und zu jedem Block gehoeren genau zwei Stuecke Belag in derselben Reihenfolge
for b, v, a in BLOECKE:
    b = b.simplify(RINGFEIN); r = [b.exterior] + list(b.interiors); bl += [VIERTEL.index(v), KART[a], len(r)]
    for q in r: c = list(q.coords)[:-1]; bl.append(len(c)); bp += [dm(x) for p in c for x in p]
alle = (('kPlattenpunkte', plp), ('kPlattenecken', ple), ('kBodenkopf', fk), ('kBodenpunkte', fp), ('kBodenecken', fe), ('kKuestenpunkte', [dm(x) for p in F['kueste'] for x in p]), ('kKaien', KAI), ('kKnotenpunkte', [dm(x) for k in sorted(N.K) for x in N.K[k]]), ('kStrassenkopf', st), ('kStrassenpunkte', sp), ('kBlockkopf', bl), ('kBlockpunkte', bp), ('kKanalkopf', wa), ('kKanalpunkte', wp), ('kGleispunkte', [dm(x) for p in list(GLEISE.exterior.coords)[:-1] for x in p]), ('kParkwegkopf', we), ('kParkwegpunkte', wq), ('kHaeuserreihe', ha), ('kAdressen', ad), ('kHafengut', [x for h in HAFENGUT for x in (dm(h[0]), dm(h[1]), int(round(h[2] * 10)) % 3600, h[3])]), ('kFuellung', [x for h in FUELLUNG for x in (dm(h[0]), dm(h[1]), int(round(h[2] * 10)) % 3600, h[3])]), ('kSeiten', [dm(x) for v in SEITEN for p in v for x in p]), ('kStadtbaeume', [x for b in BAEUME for x in (dm(b[0]), dm(b[1]), int(b[2] * 100))]))
assert all(-32768 <= x <= 32767 for _, w in alle for x in w)
text = '// Erzeugt von Tools/stadt_bauen.py, nicht von Hand aendern. Meter mal zehn.\n' + ''.join(reihen(*a) for a in alle)
ECHT = {'Muehlenstrasse': 'Mühlenstraße', 'Suedstrasse': 'Südstraße', 'Boersenallee': 'Börsenallee'}
text += 'const char* const kStrassennamen[] = {%s};\n' % ', '.join('"%s"' % ECHT.get(n, n.replace('strasse', 'straße')) for n in NAMEN)
open('NetzData.inl', 'w', encoding='utf-8-sig').write(text); print('NetzData.inl', len(text) // 1024, 'KB', NAMEN)
