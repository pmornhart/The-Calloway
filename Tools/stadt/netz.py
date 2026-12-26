import os
"""Strassennetz von Port Halden: jedes Viertel hat sein eigenes Muster, alles zusammen ist ein einziges Netz."""
import json, math, sys
import numpy as np
from shapely.geometry import LineString, Point, Polygon, MultiLineString, box
from shapely.ops import unary_union, polygonize, substring
from shapely.strtree import STRtree
from shapely import affinity, prepared
F = json.load(open('form.json'))
FUSS = {f[0]: ((f[1], f[2]), (f[3], f[4])) for f in F['fuss']}
KUESTE = Polygon(F['kueste']).buffer(0); SEE = Polygon(F['see'])
LAND = KUESTE.difference(SEE)
AUTO = [LineString([(s[0], s[1]) for s in a]) for a in F['auto']]
# Klassen: halbe Fahrbahn, Gehweg, Rang
KL = {'G': (2.4, 1.3, 1), 'T': (1.7, .3, 0), 'N': (4.4, 2.2, 2), 'W': (5.2, 1.6, 2), 'S': (6.0, 2.8, 3), 'K': (6.0, 3.2, 4), 'A': (6.6, 4.4, 4), 'B': (9.8, 4.8, 5)}
rng = np.random.default_rng(1912)

def kurve(P, rund=False, schritt=7.0):
    """Weiche Linie durch die Punkte."""
    P = [np.array(p, float) for p in P]
    if rund:
        P = [P[-1]] + P + [P[0], P[1]]
    else:
        P = [2 * P[0] - P[1]] + P + [2 * P[-1] - P[-2]]
    out = []
    for i in range(1, len(P) - 2):
        a, b, c, d = P[i - 1:i + 3]
        t1 = max(np.linalg.norm(b - a), 1e-3) ** .5; t2 = t1 + max(np.linalg.norm(c - b), 1e-3) ** .5; t3 = t2 + max(np.linalg.norm(d - c), 1e-3) ** .5
        n = max(1, int(np.linalg.norm(c - b) / schritt))
        for k in range(n):
            t = t1 + (t2 - t1) * k / n
            a1 = a + (b - a) * t / t1; a2 = b + (c - b) * (t - t1) / (t2 - t1); a3 = c + (d - c) * (t - t2) / (t3 - t2)
            b1 = a1 + (a2 - a1) * t / t2; b2 = a2 + (a3 - a2) * (t - t1) / (t3 - t1)
            out.append(tuple(b1 + (b2 - b1) * (t - t1) / (t2 - t1)))
    out.append(tuple(P[-2]))
    return LineString(out)

def bogen(m, r, w0, w1, n=None, ey=1.0):
    n = n or max(4, int(abs(w1 - w0) / 57.3 * r / 8))
    return LineString([(m[0] + r * math.cos(math.radians(w)), m[1] + ey * r * math.sin(math.radians(w))) for w in np.linspace(w0, w1, n)])

def strahl(m, w, r0, r1, krumm=0.0):
    """Strasse von m weg im Winkel w, leicht gekruemmt."""
    v = np.array([math.cos(math.radians(w)), math.sin(math.radians(w))]); q = np.array([-v[1], v[0]]); m = np.array(m)
    return LineString([tuple(m + v * r + q * krumm * math.sin((r - r0) / (r1 - r0) * math.pi)) for r in np.linspace(r0, r1, max(3, int((r1 - r0) / 9)))])

ZUEGE = []   # Linie, Klasse, Sackgasse erlaubt, Name
def zug(l, k, sack=False, name=''):
    if isinstance(l, (MultiLineString,)) or l.geom_type == 'GeometryCollection':
        for g in l.geoms:
            if g.geom_type == 'LineString': zug(g, k, sack, name)
    elif l.geom_type == 'LineString' and l.length > 6: ZUEGE.append([l, k, sack, name])

def fuell(linien, k, gebiet, sack=False):
    for l in linien:
        zug(l.intersection(gebiet), k, sack)

# ------------------------------------------------------------------ Hauptstrassen
TURM = (615, 150); OPER = (-75, -70); BHF = (-800, 1120)
MAUER = kurve([(-150, 385), (-40, 358), (62, 412), (165, 490), (240, 560), (222, 650), (168, 728), (196, 832), (112, 872), (25, 925), (-58, 992), (-150, 955), (-238, 930), (-325, 905), (-418, 852), (-396, 742), (-458, 640), (-476, 540), (-385, 475), (-335, 392), (-238, 428)], True)
H = {}
def haupt(n, P, k, rund=False): H[n] = kurve(P, rund); zug(H[n], k, False, n)
ZUEGE.append([MAUER, 'B', False, 'Mauerring'])
haupt('Opernallee', [(-455, 150), (-330, 60), (-200, 5), (-75, -12), (60, 0), (200, 45), (330, 105), (480, 140), TURM], 'B')
haupt('Hafenstrasse', [TURM, (720, 330), (770, 430)], 'B')
haupt('Strip', [(770, 430), (735, 560), (610, 690), (515, 830), (530, 985), (612, 1120), (623, 1295)], 'B')
haupt('Uferpromenade', [(1190, -300), (1110, -190), (1015, -70), (968, 60), (962, 200), (966, 340), (985, 480), (1040, 590), (1130, 655), (1250, 672)], 'K')
haupt('Turmallee', [(648, -585), (655, -430), (628, -200), TURM], 'B')
haupt('Opernstrasse', [(-78, -559), (-88, -470), (-80, -300), OPER], 'A')
haupt('Kanalallee', [(-455, 150), (-560, 90), (-700, 40), (-860, -30), (-1000, -160), (-1080, -260)], 'A')
haupt('Muehlenstrasse', [(-1080, -260), (-1120, -400), (-1190, -560), (-1260, -680)], 'S')
haupt('Westufer', [(-1205, 461), (-1120, 470), (-1010, 500), (-880, 590), (-740, 640), (-600, 650), (-458, 640)], 'A')
haupt('Bahnhofstrasse', [(-335, 905), (-450, 965), (-600, 1030), BHF], 'B')
haupt('Bahnhofsauffahrt', [(-777, 1630), (-765, 1500), (-700, 1370), (-680, 1240), (-800, 1120)], 'S')
haupt('Suedstrasse', [(-150, 955), (-140, 1060), (-60, 1160), (110, 1215), (330, 1205), (480, 1150), (560, 1040)], 'A')
haupt('Brunnenallee', [(222, 650), (330, 665), (450, 650), (600, 700)], 'S')
haupt('Boersenallee', [(165, 490), (290, 400), (450, 280), TURM], 'A')
haupt('Hafenallee', [(530, 985), (700, 960), (860, 905), (1000, 900), (1130, 930), (1250, 985)], 'A')
haupt('Buchtallee', [(628, -200), (780, -235), (930, -255), (1080, -300), (1190, -300)], 'A')
haupt('Klosterstrasse', [(-150, 385), (-120, 250), (-90, 120), (-75, -12)], 'A')
haupt('Nordgasse', [(-1120, -400), (-900, -390), (-700, -420), (-500, -470), (-300, -480), (-88, -470), (150, -470), (400, -460), (655, -430)], 'S')
haupt('Theaterauffahrt', [(-1250, 459), (-1330, 480), (-1400, 560), (-1420, 660)], 'S')
haupt('Strandallee', [(-1180, 1010), (-1290, 1040), (-1370, 1000), (-1420, 900)], 'S')

# ------------------------------------------------------------------ Gebiete
def fl(*P): return Polygon(P).buffer(0)
KERNRAND = LAND.buffer(-26).difference(unary_union(AUTO).buffer(38))
G = {}
altstadt = Polygon(MAUER.coords)
G['altstadt'] = altstadt
G['oper'] = fl((-455, 150), (-390, -100), (-470, -300), (-500, -470), (-88, -475), (300, -468), (330, -250), (340, 108), (290, 400), (165, 490), (-150, 385), (-385, 475), (-458, 300)).difference(altstadt)
G['turm'] = fl((300, -468), (900, -470), (1010, -250), (1010, 560), (770, 560), (735, 545), (450, 650), (222, 650), (165, 490), (290, 400), (340, 108), (330, -250)).difference(altstadt)
G['kanal'] = fl((-455, 150), (-390, -100), (-470, -300), (-500, -470), (-1190, -400), (-1190, 480), (-1010, 500), (-740, 640), (-458, 640), (-458, 300)).difference(altstadt)
G['bahnhof'] = fl((-1200, 461), (-1010, 500), (-740, 640), (-458, 640), (-440, 780), (-325, 905), (-150, 955), (-140, 1060), (-60, 1160), (-120, 1330), (-560, 1600), (-900, 1600), (-1200, 1400)).difference(altstadt)
G['casino'] = fl((222, 650), (450, 650), (735, 545), (1010, 540), (1040, 590), (1130, 655), (1130, 930), (1080, 1270), (-60, 1270), (-60, 1160), (-150, 955)).difference(altstadt)
G['hafen'] = fl((1130, 640), (1960, 560), (1960, 1300), (1080, 1330), (1130, 930))
G['speicher'] = fl((1010, -30), (1010, -300), (1100, -700), (1800, -760), (1850, -40))
G['galerie'] = Point(-300, -960).buffer(345)
G['villen'] = Point(-1450, -960).buffer(400)
G['theater'] = Point(-1660, 800).buffer(380)
G['kessel'] = Point(1790, -1420).buffer(380)
for k in G: G[k] = G[k].intersection(KERNRAND)

# Wasser im Kanalviertel: ein gewundener Kanal von der Muendung, dazu ein Arm, der eine Insel umschliesst
KANAL = [kurve([(-1420, 150), (-1290, 100), (-1170, 118), (-1060, 210), (-940, 220), (-850, 150), (-740, 130), (-640, 195), (-560, 290), (-520, 400)]),
         kurve([(-1060, 210), (-1010, 330), (-900, 400), (-780, 385), (-690, 320), (-640, 195)]),
         kurve([(-850, 150), (-880, 40), (-830, -70), (-720, -120), (-610, -90), (-545, -190), (-560, -330)])]
WASSER = unary_union([k.buffer(10.5, cap_style=2, join_style=1) for k in KANAL])
WASSER = WASSER.buffer(4).buffer(-4)
GLEISE = kurve([(-845, 1165), (-930, 1255), (-1010, 1350), (-1075, 1450)]).buffer(40, cap_style=2).union(Point(-845, 1165).buffer(24))

# ------------------------------------------------------------------ Muster je Viertel
def voronoi(gebiet, abstand, saat, streu=.42):
    r = np.random.default_rng(saat); x0, y0, x1, y1 = gebiet.buffer(90).bounds; P = []
    for j, y in enumerate(np.arange(y0, y1, abstand * .87)):
        for x in np.arange(x0 + (j % 2) * abstand / 2, x1, abstand): P.append((x + r.normal(0, streu * abstand * .55), y + r.normal(0, streu * abstand * .55)))
    from scipy.spatial import Voronoi
    V = Voronoi(np.array(P)); L = []
    for a, b in V.ridge_vertices:
        if a >= 0 and b >= 0:
            p, q = V.vertices[a], V.vertices[b]; n = np.linalg.norm(q - p)
            if n < 2 or n > abstand * 3: continue
            m = (p + q) / 2 + np.array([-(q - p)[1], (q - p)[0]]) / n * r.normal(0, n * .07)
            L.append(kurve([p, m, q], schritt=6))
    return L

def muster_altstadt():
    g = G['altstadt'].buffer(-2); M1, M2 = Polygon([(-190, 615), (-95, 590), (-60, 665), (-120, 730), (-205, 700)]), Polygon([(20, 740), (85, 715), (105, 780), (45, 815)])
    for m in (M1, M2): zug(LineString(m.exterior.coords), 'N')
    innen = g.difference(M1).difference(M2)
    fuell(voronoi(g, 74, 7, .5), 'G', innen)
    fuell([kurve([(-150, 385), (-165, 480), (-125, 560), (-95, 592)]), kurve([(-205, 700), (-290, 690), (-370, 730), (-452, 700)]), kurve([(-60, 665), (20, 640), (110, 660), (222, 650)]), kurve([(-120, 730), (-110, 830), (-160, 900), (-150, 955)]), kurve([(105, 780), (150, 790), (178, 800)])], 'N', innen)
    # zweiter, alter Ring, nur noch in Stuecken
    r = LineString(MAUER.coords); alt = Polygon(r.coords).buffer(-92).exterior
    for a, b in ((.05, .34), (.45, .62), (.70, .93)): fuell([substring(alt, a, b, normalized=True)], 'N', innen)

def muster_oper():
    g = G['oper'].buffer(3)
    for R, k in ((125, 'S'), (215, 'A'), (310, 'S'), (400, 'N')): fuell([bogen((-75, -12), R, 172, 372, ey=1.0 if R < 300 else .98)], k, g)
    for w, a, b, k in ((198, 125, 470, 'S'), (222, 125, 520, 'N'), (243, 215, 520, 'N'), (293, 125, 520, 'N'), (316, 125, 540, 'S'), (341, 125, 470, 'N'), (257, 310, 480, 'N'), (281, 310, 480, 'N'), (330, 215, 420, 'N')): fuell([strahl((-75, -12), w, a, b, rng.normal(0, 5))], k, g)
    # Sueden: der Halbkreis geht als Facher schiefer Gassen bis zum Mauerring weiter
    fuell([kurve([(-455, 150), (-340, 205), (-215, 190), (-120, 225), (0, 205), (140, 255), (250, 235), (340, 330)])], 'S', g)
    for P in ([(-330, 60), (-300, 130), (-345, 205), (-400, 330), (-380, 470)], [(-235, 18), (-190, 100), (-215, 190), (-290, 300), (-280, 410)], [(-90, 0), (-140, 110), (-120, 225), (-190, 320), (-190, 415)], [(75, 5), (30, 95), (60, 225), (10, 300), (40, 400)], [(190, 42), (160, 150), (140, 255), (190, 340), (120, 450)], [(290, 90), (240, 160), (250, 235), (300, 300), (290, 400)], [(-430, 330), (-370, 290), (-290, 300), (-200, 330)], [(10, 300), (90, 330), (180, 335)]): fuell([kurve(P)], 'N', g)

def muster_turm():
    g = G['turm'].buffer(3); W = [(12, 'B', 420), (113, 'A', 560), (148, 'x', 0), (232, 'A', 520), (318, 'A', 520), (192, 'x', 0)]
    for w, k, r in W:
        if k != 'x': fuell([strahl(TURM, w, 0, r, 0)], k, g)
    alle = sorted([12, 62, 113, 148, 187, 232, 274, 318])
    for R, k in ((135, 'S'), (262, 'S'), (385, 'S')):
        P = [(TURM[0] + R * (1 + .06 * math.sin(i * 2.1 + R)) * math.cos(math.radians(w)), TURM[1] + R * (1 + .06 * math.sin(i * 2.1 + R)) * math.sin(math.radians(w))) for i, w in enumerate(alle)]
        for i in range(len(P)): fuell([LineString([P[i], P[(i + 1) % len(P)]])], k, g)
    for w, a, b in ((37, 262, 385), (88, 262, 430), (340, 135, 262), (210, 262, 440), (253, 262, 460), (296, 262, 420), (165, 262, 400), (130, 262, 420)): fuell([strahl(TURM, w, a, b)], 'N', g)

def nebenher(l, k, abst, gebiet, seite=(1, -1)):
    for s in seite:
        o = l.offset_curve(abst * s)
        fuell([o], k, gebiet)

def muster_casino():
    g = G['casino'].buffer(3); s = H['Strip']
    nebenher(s, 'S', 175, g); nebenher(s, 'N', 330, g)
    n = int(s.length / 92)
    for i in range(1, n):
        d = s.length * i / n; p, q = np.array(s.interpolate(d - 3).coords[0]), np.array(s.interpolate(d + 3).coords[0]); v = (q - p) / np.linalg.norm(q - p); r = np.array([-v[1], v[0]]); m = (p + q) / 2
        for k in (1, -1):
            if (i + (k > 0)) % 4 == 0: continue
            w = m + r * k * 177 + v * rng.normal(0, 26); fuell([kurve([m, (m + w) / 2 + v * rng.normal(0, 9), w])], 'N', g)
    for a, b in (((222, 700), (420, 740)), ((178, 800), (380, 850)), ((90, 890), (400, 960)), ((770, 560), (1000, 560)), ((720, 700), (1090, 640)), ((690, 830), (1120, 790)), ((800, 1230), (830, 920)), ((980, 1260), (985, 900)), ((640, 1120), (1090, 1090)), ((-20, 940), (20, 1190)), ((180, 860), (240, 1210)), ((330, 860), (370, 1200))):
        m = np.array([(a[0] + b[0]) / 2, (a[1] + b[1]) / 2]) + rng.normal(0, 18, 2); fuell([kurve([a, m, b])], 'N', g)

def muster_kanal():
    g = G['kanal'].buffer(3).difference(WASSER.buffer(1)); ufer = WASSER.buffer(15.5)
    for r in (ufer.geoms if hasattr(ufer, 'geoms') else [ufer]):
        for ring in [r.exterior] + list(r.interiors):
            l = LineString(ring.coords).simplify(1.2); fuell([l], 'N', G['kanal'].buffer(3))
    for r in ([WASSER.buffer(78)]): fuell([LineString(r.exterior.coords).simplify(2)] + [LineString(i.coords).simplify(2) for i in r.interiors], 'N', g)
    # Querstrassen, viele davon als kleine Bruecken
    for c, k in enumerate(KANAL):
        n = int(k.length / 105)
        for i in range(1 if c else 2, n + (c != 0)):
            d = k.length * (i + .15 * rng.normal()) / n; d = min(max(d, 12), k.length - 12); p, q = np.array(k.interpolate(d - 4).coords[0]), np.array(k.interpolate(d + 4).coords[0]); v = (q - p) / np.linalg.norm(q - p); r = np.array([-v[1], v[0]]); m = (p + q) / 2
            fuell([kurve([m + r * 84 + v * rng.normal(0, 14), m + r * 26, m - r * 26, m - r * 84 + v * rng.normal(0, 14)])], 'N', G['kanal'])
    fuell([kurve([(-1130, -30), (-1060, 20), (-1000, 90), (-985, 210)]), kurve([(-1170, 330), (-1090, 340), (-1010, 330)]), kurve([(-470, 420), (-560, 470), (-700, 480), (-850, 500), (-960, 470)]), kurve([(-1000, -160), (-940, -260), (-900, -390)]), kurve([(-860, -30), (-800, -200), (-760, -300), (-700, -420)]), kurve([(-1080, -120), (-1160, -60), (-1190, 40)]),
           kurve([(-455, 150), (-480, 0), (-455, -150), (-480, -300), (-500, -470)]), kurve([(-900, -270), (-780, -240), (-680, -260), (-600, -300)]), kurve([(-460, 280), (-510, 250), (-560, 90)]), kurve([(-880, 590), (-870, 500), (-850, 400)]), kurve([(-620, 650), (-640, 560), (-650, 480), (-660, 330)])], 'N', g)

def muster_bahnhof():
    g = G['bahnhof'].buffer(3).difference(GLEISE.buffer(8))
    for w, r, k, c in ((-128, 640, 'N', 12), (-104, 560, 'S', 0), (-84, 540, 'N', 12), (-64, 560, 'S', -14), (-45, 520, 'N', -10), (33, 700, 'S', 26), (12, 720, 'S', 30), (56, 560, 'N', 16), (-150, 440, 'N', 10), (172, 420, 'S', -12)): fuell([strahl(BHF, w, 0 if k == 'S' else 95, r, c)], k, g)
    for R, a, b, k in ((95, -165, 75, 'N'), (190, -175, 80, 'N'), (300, -178, 70, 'S'), (415, -165, 52, 'N'), (520, -60, 40, 'N')): fuell([bogen(BHF, R, a, b)], k, g)
    fuell([GLEISE.buffer(16).exterior], 'S', g)
    fuell([kurve([(-1180, 760), (-1150, 900), (-1160, 1060), (-1180, 1240), (-1150, 1370)]), kurve([(-640, 1590), (-480, 1500), (-330, 1420), (-160, 1310), (-60, 1160)])], 'S', g)

def muster_galerie():
    g = G['galerie']; m = np.array([-300, -960]); r = np.random.default_rng(4)
    rand = Polygon([(m[0] + 300 * (1 + .10 * math.sin(3 * w + 1) + .07 * math.sin(5 * w)) * math.cos(w), m[1] + 300 * (1 + .10 * math.sin(3 * w + 1) + .07 * math.sin(5 * w)) * math.sin(w)) for w in np.linspace(0, 2 * math.pi, 60)])
    G['galerie'] = rand
    zug(LineString(rand.exterior.coords), 'S')
    for w, ab, k in ((14, (-215, -120, 10, 95, 215), 'N'), (71, (-225, -95, -5, 130, 230), 'N'), (128, (-190, -60, 75, 200), 'N')):
        for i, a in enumerate(ab):
            q = math.radians(w + r.normal(0, 5)); v = np.array([math.cos(q), math.sin(q)]); n = np.array([-v[1], v[0]]); c = m + n * a; fuell([LineString([tuple(c - v * 500), tuple(c + v * 500)])], 'S' if i == 2 else k, rand)
    zug(kurve([(-275, -1466), (-262, -1380), (-275, -1290), (-285, -1235)]), 'S', False, 'Museumsauffahrt'); zug(kurve([(-76, -605), (-90, -660), (-150, -720)]), 'S', False, 'Galerieauffahrt')

def muster_villen():
    haupt('Villenring', [(-1974, -957), (-1870, -900), (-1770, -930), (-1730, -1040), (-1800, -1140), (-1770, -1250), (-1640, -1290), (-1540, -1210), (-1440, -1190), (-1350, -1270), (-1210, -1260), (-1120, -1150), (-1160, -1030), (-1090, -920), (-1110, -790), (-1230, -730), (-1330, -790), (-1450, -740), (-1530, -640), (-1670, -650), (-1730, -760), (-1770, -930)], 'S')
    haupt('Villenstrasse', [(-1260, -680), (-1230, -730)], 'S')
    for P in ([(-1330, -790), (-1300, -890), (-1370, -970), (-1330, -1080), (-1440, -1190)], [(-1730, -1040), (-1620, -1010), (-1560, -910), (-1460, -890), (-1370, -970)], [(-1160, -1030), (-1250, -1010), (-1330, -1080)], [(-1730, -760), (-1630, -790), (-1560, -910)]): zug(kurve(P), 'N')
    for P in ([(-1640, -1290), (-1620, -1200), (-1660, -1130), (-1610, -1090)], [(-1540, -1210), (-1520, -1130), (-1450, -1080), (-1470, -1010)], [(-1450, -740), (-1440, -810), (-1500, -840)], [(-1800, -1140), (-1880, -1160), (-1910, -1230), (-1870, -1290)], [(-1350, -1270), (-1370, -1340), (-1300, -1390)], [(-1210, -1260), (-1150, -1330), (-1070, -1320)], [(-1120, -1150), (-1040, -1160), (-1010, -1220)], [(-1090, -920), (-1010, -900), (-960, -960), (-900, -940)], [(-1110, -790), (-1040, -740), (-960, -770)], [(-1670, -650), (-1720, -590), (-1800, -610)], [(-1530, -640), (-1510, -560), (-1430, -540)], [(-1300, -890), (-1220, -870), (-1190, -920)], [(-1620, -1010), (-1590, -1070), (-1530, -1050)], [(-1870, -900), (-1860, -820), (-1810, -770)]): zug(kurve(P), 'N', True)

def muster_theater():
    # Am Hang: Strassen folgen den Hoehenlinien, dazwischen Kehren und Treppengassen
    haupt('Theaterring', [(-1420, 660), (-1370, 780), (-1420, 900), (-1400, 1040), (-1500, 1150), (-1640, 1130), (-1760, 1190), (-1890, 1120), (-1960, 980), (-1910, 850), (-1883.9, 702.6), (-1862, 585), (-1760, 540), (-1650, 590), (-1540, 510), (-1430, 560), (-1420, 660)], 'S')
    zug(kurve([(-1420, 660), (-1500, 640), (-1590, 670), (-1690, 640), (-1780, 650), (-1795, 755), (-1780, 860), (-1830, 960), (-1760, 1060), (-1640, 1030), (-1530, 1060), (-1480, 980), (-1510, 890), (-1420, 900)]), 'N')
    # die Kehren hinauf zum Zirkusplatz
    zug(kurve([(-1500, 640), (-1490, 710), (-1560, 745), (-1680, 700), (-1750, 730), (-1725, 790), (-1640, 780), (-1560, 810), (-1570, 860), (-1660, 850), (-1740, 890), (-1720, 960), (-1650, 950), (-1590, 960), (-1530, 1060)]), 'N')
    for a, b, k in (((-1370, 780), (-1500, 760), 'N'), ((-1500, 760), (-1555, 747), 'N'), ((-1760, 540), (-1750, 650), 'N'), ((-1884, 703), (-1790, 725), 'T'), ((-1640, 1130), (-1640, 1030), 'N'), ((-1590, 670), (-1610, 790), 'T'), ((-1910, 850), (-1795, 850), 'N'), ((-1735, 790), (-1790, 790), 'T'), ((-1510, 890), (-1575, 850), 'T'), ((-1660, 850), (-1650, 780), 'T'), ((-1650, 950), (-1655, 850), 'T'), ((-1760, 1060), (-1760, 1190), 'T'), ((-1830, 960), (-1960, 980), 'N')): zug(LineString([a, b]), k)
    for P in ([(-1910, 850), (-1990, 860), (-2040, 930)], [(-1760, 1190), (-1790, 1280), (-1720, 1330)], [(-1500, 1150), (-1470, 1230), (-1380, 1270)], [(-1862, 585), (-1930, 505), (-2040, 500)], [(-1650, 590), (-1650, 500), (-1580, 440)]): zug(kurve(P), 'N', True)

def kai(k, a, b, abst, klasse, gebiet):
    """Strasse im festen Abstand hinter der Kueste."""
    r = KUESTE_GLATT.buffer(-abst - 60).buffer(60)
    for t in (r.geoms if hasattr(r, 'geoms') else [r]):
        l = LineString(t.exterior.coords); m = max(8, int(l.length / 75)); P = [l.interpolate(i / m, normalized=True).coords[0] for i in range(m)]; fuell([kurve(P, True)], klasse, gebiet)

def muster_speicher():
    # Kai am Wasser, dahinter schraege Gleisgassen zwischen langen Speichern
    g = G['speicher']; kai(0, 0, 0, 44, 'K', g)
    haupt('Speicherallee', [(1190, -300), (1290, -335), (1400, -290), (1530, -260), (1640, -310), (1740, -350), (1843, -331)], 'S')
    haupt('Kesselstrasse', [(1729, -845), (1700, -740), (1610, -650), (1590, -540), (1630, -430), (1640, -310)], 'S')
    for P in ([(1100, -160), (1200, -190), (1330, -170), (1450, -190), (1580, -165), (1700, -200), (1740, -350)], [(1290, -335), (1270, -430), (1330, -520), (1450, -560), (1590, -540)], [(1150, -420), (1270, -430)], [(1400, -290), (1430, -400), (1520, -440), (1610, -470)], [(1240, -80), (1225, -180), (1290, -335)], [(1390, -90), (1370, -175), (1400, -290)], [(1530, -90), (1560, -165), (1530, -260)], [(1670, -90), (1700, -200)], [(1080, -300), (1130, -350), (1150, -420), (1110, -500)], [(1330, -520), (1290, -610), (1370, -670), (1500, -660), (1610, -650)], [(1740, -350), (1760, -470), (1720, -580), (1610, -650)]): zug(kurve(P), 'W')

def muster_hafen():
    g = G['hafen']; kai(0, 0, 0, 50, 'K', g.intersection(box(1100, 540, 1905, 1150)))
    haupt('Zollstrasse', [(1929, 933), (1850, 915), (1740, 850), (1600, 820), (1470, 850), (1350, 830), (1250, 760), (1140, 700)], 'S')
    haupt('Werftstrasse', [(1250, 985), (1370, 1010), (1480, 1080), (1600, 1090), (1730, 1040), (1850, 915)], 'S')
    zug(kurve([(1250, 672), (1290, 780), (1240, 880), (1250, 985), (1210, 1100), (1270, 1230), (1390, 1290), (1530, 1270), (1640, 1200), (1730, 1040)]), 'W')
    for P in ([(1420, 630), (1440, 740), (1410, 845)], [(1600, 620), (1570, 720), (1600, 820)], [(1770, 640), (1790, 750), (1740, 850)], [(1470, 850), (1500, 960), (1480, 1080)], [(1640, 825), (1660, 940), (1600, 1090)], [(1480, 1080), (1440, 1180), (1390, 1290)]): zug(kurve(P), 'W')
    for P in ([(1000, 800), (1110, 810), (1240, 880)], [(1090, 1090), (1210, 1100)], [(1270, 1230), (1130, 1240), (1000, 1230), (860, 1215)], [(1130, 930), (1120, 1080), (1130, 1240)]): zug(kurve(P), 'N')

def muster_kessel():
    # Eine grosse Werkszufahrt, daran zwei Hoefe und viel Platz fuer Hallen und Schlote
    haupt('Werksallee', [(1729, -845), (1690, -930), (1680, -1040), (1720, -1150), (1760, -1290), (1730, -1440), (1770, -1590), (1880, -1700), (1890, -1830)], 'A')
    haupt('Werksring', [(1720, -1150), (1590, -1190), (1510, -1290), (1540, -1410), (1620, -1450), (1730, -1440)], 'W')
    haupt('Schlackenweg', [(1760, -1290), (1890, -1240), (2040, -1270), (2130, -1390), (2110, -1540), (2010, -1640), (1880, -1700)], 'W')
    zug(kurve([(2040, -1270), (2100, -1190), (2080, -1100)]), 'W', True); zug(kurve([(1540, -1410), (1490, -1510), (1530, -1620), (1650, -1660), (1770, -1590)]), 'W'); zug(kurve([(2110, -1540), (1990, -1510), (1930, -1430)]), 'W', True)

def muster_fugen():
    for P, k in (([(-1010, 500), (-1090, 620), (-1150, 760)], 'S'), ([(-880, 590), (-900, 700), (-870, 800)], 'N'), ([(-600, 650), (-590, 740), (-560, 830)], 'N'), ([(-740, 640), (-720, 740), (-640, 860)], 'N'), ([(-60, 1160), (-140, 1240), (-260, 1300)], 'N'), ([(110, 1215), (120, 1120), (60, 1030), (25, 925)], 'N'), ([(330, 1205), (300, 1100), (330, 960), (400, 960)], 'N'),
                 ([(-1080, -120), (-1150, -190), (-1080, -260)], 'N'), ([(-1160, -60), (-1190, 40)], 'N'), ([(330, -460), (345, -330), (420, -230)], 'N'), ([(655, -430), (780, -470), (900, -420), (930, -255)], 'N'), ([(780, -235), (800, -360), (780, -470)], 'N'), ([(1080, -300), (1020, -400), (900, -420)], 'N'), ([(400, -460), (480, -380), (628, -330)], 'N')): zug(kurve(P), k)
    for P in ([(200, 1212), (230, 1260), (330, 1262)], [(-420, 1480), (-440, 1540)], [(-900, -390), (-920, -440), (-850, -462)], [(-300, -480), (-290, -520), (-220, -527)], [(150, -470), (170, -510), (260, -515)]): zug(kurve(P), 'N', True)

def muster_luecken():
    # Quer durch die grossen Gaerten der Villen und das freie Land zwischen Theaterviertel und Autobahn
    for P in ([(-1230, -1262), (-1212, -1190), (-1250, -1105), (-1240, -1012)], [(-1240, -1140), (-1310, -1165), (-1386, -1136)], [(-1190, -920), (-1150, -935), (-1091, -912)], [(-1190, -920), (-1200, -970), (-1241, -1011)], [(-1222, -871), (-1185, -810), (-1160, -768)],
              [(-1470, -1010), (-1500, -950), (-1486, -893)], [(-1462, -1040), (-1410, -1015), (-1354, -1027)], [(-1500, -840), (-1550, -850), (-1590, -845)], [(-1550, -850), (-1590, -755), (-1650, -735), (-1722, -720)], [(-1677, -1030), (-1672, -920), (-1650, -780)], [(-1804, -1200), (-1730, -1170), (-1645, -1140)], [(-1730, -1170), (-1712, -1100), (-1700, -1035)],
              [(-1316, 468), (-1303, 560), (-1308, 650), (-1335, 710), (-1384, 728)], [(-1392, 822), (-1335, 832), (-1303, 890), (-1308, 965), (-1318, 1040)], [(-1150, 466), (-1158, 560), (-1182, 660), (-1168, 772)]): zug(kurve(P), 'N')
r_ = KUESTE.buffer(-40).buffer(40).buffer(40).buffer(-40); KUESTE_GLATT = max(r_.geoms, key=lambda a: a.area) if hasattr(r_, 'geoms') else r_
for f in (muster_altstadt, muster_oper, muster_turm, muster_casino, muster_kanal, muster_bahnhof, muster_galerie, muster_villen, muster_theater, muster_speicher, muster_hafen, muster_kessel, muster_fugen, muster_luecken): f()

# ------------------------------------------------------------------ zu einem Netz verknuepfen
class Netz:
    def __init__(s): s.K = {}; s.E = {}; s.n = 0
    def knoten(s, p):
        s.n += 1; s.K[s.n] = np.array(p, float); return s.n
    def an(s, k): return [e for e, v in s.E.items() if k in (v[0], v[1])]
def verknuepfen(zuege):
    L = [z[0] for z in zuege]; U = unary_union(L); T = STRtree(L); N = Netz(); ix = {}
    teile = list(U.geoms)
    def kn(p):
        k = (round(p[0], 2), round(p[1], 2))
        if k not in ix: ix[k] = N.knoten(p)
        return ix[k]
    for i, t in enumerate(teile):
        m = t.interpolate(.5, normalized=True); best = None
        for j in T.query(m.buffer(.3)):
            z = zuege[j]
            if z[0].distance(m) < .05 and (best is None or KL[z[1]][2] > KL[best[1]][2]): best = z
        if best is None: continue
        N.E[i] = [kn(t.coords[0]), kn(t.coords[-1]), t, best[1], best[2], best[3]]
    return N
def anschliessen(zuege, weit=42):
    """Enden, die knapp vor einer anderen Strasse aufhoeren, werden verlaengert."""
    L = [z[0] for z in zuege]
    for i, z in enumerate(zuege):
        c = list(z[0].coords)
        for ende in (0, -1):
            if z[2] and ende == -1: continue
            p = Point(c[ende]); T = [(o.distance(p), j) for j, o in enumerate(L) if j != i and o.distance(p) < weit]
            if not T: continue
            d, j = min(T)
            if d < 1e-6 or d < 1 and L[j].intersects(z[0]): continue
            q = L[j].interpolate(L[j].project(p)).coords[0]; v = np.array(q) - np.array(c[ende]); q = tuple(np.array(q) + v / max(np.linalg.norm(v), 1e-6) * .4)
            if d < 5: c[ende] = q
            elif ende == 0: c.insert(0, q)
            else: c.append(q)
        z[0] = LineString(c); L[i] = z[0]
def ziehen(l, a, b):
    """Linie mit neuen Endpunkten, der Rest wandert weich mit."""
    c = np.array(l.coords); s = np.r_[0, np.cumsum(np.hypot(*np.diff(c, axis=0).T))]; t = s / s[-1]; w = min(40 / s[-1], .5)
    u = np.clip(1 - t / w, 0, 1); v = np.clip(1 - (1 - t) / w, 0, 1); u, v = u * u * (3 - 2 * u), v * v * (3 - 2 * v)
    return LineString(c + (np.array(a) - c[0]) * u[:, None] + (np.array(b) - c[-1]) * v[:, None])
def gezweigt(N):
    g = {}
    for e, v in N.E.items(): g.setdefault(v[0], []).append(e); g.setdefault(v[1], []).append(e)
    return g
def aufraeumen(N, fest=()):
    fest = {k for k, p in N.K.items() if any(math.hypot(p[0] - f[0], p[1] - f[1]) < 3 for f in fest)}
    for runde in range(30):
        neu = False
        # kurze Stuecke zusammenziehen
        for e in sorted(N.E, key=lambda e: N.E[e][2].length):
            if e not in N.E: continue
            a, b, l, k, *_ = N.E[e]; mind = 13 if k in 'GT' else 24
            if l.length > mind * 1.6: break
            if a == b:
                del N.E[e]; neu = True; continue
            if l.length < mind:
                g = gezweigt(N); wa, wb = sum(KL[N.E[x][3]][2] for x in g[a]), sum(KL[N.E[x][3]][2] for x in g[b])
                if a in fest and b in fest: continue
                if b in fest or (wb > wa and a not in fest): a, b = b, a
                del N.E[e]; neu = True
                for x in g[b]:
                    if x in N.E:
                        v = N.E[x]; v[0], v[1] = (a if v[0] == b else v[0]), (a if v[1] == b else v[1]); v[2] = ziehen(v[2], N.K[v[0]], N.K[v[1]])
                N.K.pop(b, None)
        # doppelte Strecken zwischen denselben Knoten, wenn sie eng beieinander liegen
        P = {}
        for e in list(N.E):
            v = N.E[e]; s = (min(v[0], v[1]), max(v[0], v[1])); P.setdefault(s, []).append(e)
        for s, es in P.items():
            es.sort(key=lambda e: -KL[N.E[e][3]][2])
            for i in range(1, len(es)):
                if any(j in N.E and N.E[j][2].hausdorff_distance(N.E[es[i]][2]) < 26 for j in es[:i]): del N.E[es[i]]; neu = True
        # Stummel weg
        g = gezweigt(N)
        for k, es in list(g.items()):
            if len(es) == 1 and k not in fest and es[0] in N.E and not N.E[es[0]][4] : del N.E[es[0]]; neu = True
        # spitze Winkel: die kleinere Strasse faellt weg
        g = gezweigt(N)
        for k, es in g.items():
            es = [e for e in es if e in N.E]; w = []
            for e in es:
                v = N.E[e]; l = v[2] if v[0] == k else LineString(v[2].coords[::-1]); p = l.interpolate(min(22, l.length * .6)).coords[0]; w.append((math.atan2(p[1] - N.K[k][1], p[0] - N.K[k][0]), e))
            w.sort()
            for i in range(len(w)):
                d = (w[(i + 1) % len(w)][0] - w[i][0]) % (2 * math.pi)
                if len(w) > 1 and d < math.radians(27):
                    a, b = w[i][1], w[(i + 1) % len(w)][1]
                    if a in N.E and b in N.E and a != b:
                        x = min((a, b), key=lambda e: (KL[N.E[e][3]][2], -N.E[e][2].length))
                        if N.E[x][5]: continue
                        del N.E[x]; neu = True; break
        # Knoten mit zwei gleichen Armen aufloesen
        g = gezweigt(N)
        for k, es in list(g.items()):
            if len(es) == 2 and k not in fest and es[0] in N.E and es[1] in N.E and es[0] != es[1]:
                A, B = N.E[es[0]], N.E[es[1]]
                if A[3] != B[3] or A[0] == A[1] or B[0] == B[1]: continue
                la = list(A[2].coords) if A[1] == k else list(A[2].coords)[::-1]; lb = list(B[2].coords) if B[0] == k else list(B[2].coords)[::-1]; a = A[0] if A[1] == k else A[1]; b = B[1] if B[0] == k else B[0]
                if a == b and len(la) + len(lb) < 6: continue
                N.E[es[0]] = [a, b, LineString(la + lb[1:]), A[3], A[4] or B[4], A[5] or B[5]]; del N.E[es[1]]; N.K.pop(k, None); neu = True; g = gezweigt(N)
        # winzige und schmale Flaechen verlieren ihre kleinste Strasse
        for f in polygonize([v[2] for v in N.E.values()]):
            i = f.buffer(-7)
            if f.area < 900 or i.is_empty or i.area < 420:
                k = [e for e, v in N.E.items() if v[2].interpolate(.5, normalized=True).distance(f.exterior) < .05]
                k = [e for e in k if KL[N.E[e][3]][2] < 4 and not N.E[e][5]]
                if k: x = min(k, key=lambda e: (KL[N.E[e][3]][2], -N.E[e][2].length)); del N.E[x]; neu = True
        g = gezweigt(N); N.K = {k: p for k, p in N.K.items() if k in g}
        if not neu: break
    return N
KREISEL = [(TURM, 46, 'B'), (BHF, 34, 'S'), ((-455, 150), 24, 'S'), ((530, 985), 26, 'S'), ((1190, -300), 22, 'S'), ((-1420, 660), 18, 'S'), ((1250, 985), 20, 'S'), ((-1230, -730), 17, 'S'), ((770, 430), 26, 'S'), ((1720, -1150), 20, 'S')]
def kreisel(zuege):
    for p, R, k in KREISEL:
        d = Point(p).buffer(R, quad_segs=10); neu = []
        for z in zuege:
            if not z[0].intersects(d): neu.append(z); continue
            r = z[0].difference(Point(p).buffer(R - .8, quad_segs=10))
            for t in (r.geoms if hasattr(r, 'geoms') else [r]):
                if t.length > 8 and t.distance(Point(p)) + t.length > R + 6: neu.append([t] + z[1:])
        zuege[:] = neu + [[LineString(d.exterior.coords), k, False, 'Kreisel']]
anschliessen(ZUEGE); kreisel(ZUEGE); anschliessen(ZUEGE, 6)
N = verknuepfen(ZUEGE); print('roh', len(N.K), len(N.E))
FEST = [(-1883.9, 702.6)] + [p for f in FUSS.values() for p in f] + [(-1080, -260)]
N = aufraeumen(N, FEST); 
def glaetten(N):
    for v in N.E.values():
        l = v[2]
        if v[5] == 'Kreisel' or l.length < 26: continue
        n = max(3, int(round(l.length / 8))); c = np.array([l.interpolate(i / n, normalized=True).coords[0] for i in range(n + 1)])
        for _ in range(5): c[1:-1] = (c[:-2] + 2 * c[1:-1] + c[2:]) / 4
        v[2] = LineString(c)
GROSS = {'altstadt': 8500, 'oper': 14000, 'kanal': 13000, 'galerie': 13000, 'bahnhof': 16000, 'casino': 17000, 'turm': 21000, 'theater': 21000, 'speicher': 30000}
def teilen(N):
    """Zu grosse Bloecke bekommen eine krumme Gasse, bis die Groesse zum Viertel passt."""
    tabu = unary_union([WASSER.buffer(12), GLEISE.buffer(8)])
    for runde in range(5):
        neu = []
        for f in polygonize([v[2] for v in N.E.values()]):
            q = f.representative_point(); v = min(GROSS, key=lambda v: G[v].distance(q))
            if G[v].distance(q) > 40 or f.area < GROSS[v] * 1.35 or any(f.contains(Point(p)) for p in FREI): continue
            e = f.exterior; n = int(e.length / 14); P = [np.array(e.interpolate(i * e.length / n).coords[0]) for i in range(n)]; best = None; H_ = [LineString([P[i - 1], P[(i + 1) % n]]) for i in range(n)]
            ecken = [N.K[k] for k in N.K if f.exterior.distance(Point(N.K[k])) < 1]
            gut = [i for i in range(n) if min([np.linalg.norm(P[i] - c) for c in ecken] or [99]) > 27]
            for a in gut:
                for b in gut:
                    if b <= a + 2: continue
                    d = P[b] - P[a]; L = np.linalg.norm(d)
                    if L < 45: continue
                    u = d / L; sa, sb = (P[(i + 1) % n] - P[i - 1] for i in (a, b)); wa, wb = (abs(u @ (t / np.linalg.norm(t))) for t in (sa, sb))
                    if max(wa, wb) > .62: continue
                    bogen_ = min(b - a, n - b + a) / n; k = L * (1 + .8 * (wa + wb)) + 420 * (.5 - bogen_) ** 2 * 4 + 30 * rng.random()
                    if best and k >= best[0]: continue
                    if not f.contains(LineString([P[a] + u * 2, P[b] - u * 2])) or LineString([P[a], P[b]]).intersects(tabu): continue
                    best = (k, a, b)
            if not best: continue
            a, b = P[best[1]], P[best[2]]; d = b - a; r = np.array([-d[1], d[0]]); l = kurve([a - d * .004, a + d * .33 + r * rng.normal(0, .07), a + d * .66 + r * rng.normal(0, .07), b + d * .004])
            neu.append([l, 'G' if v == 'altstadt' else 'N', False, ''])
        print('geteilt', len(neu))
        if not neu: break
        N = aufraeumen(verknuepfen([[v[2], v[3], v[4], v[5]] for v in N.E.values()] + neu), FEST)
    return N
FREI = [(-125, 660), (62, 765), (-75, 90), TURM, (-330, 130), (830, 0), (-500, 1300), (900, 30)] + [p for p, *_ in KREISEL]
N = teilen(N)
glaetten(N); print('sauber', len(N.K), len(N.E), round(sum(v[2].length for v in N.E.values()) / 1000, 1), 'km')
if __name__ == '__main__' and os.environ.get('BILD'):
    from PIL import Image, ImageDraw
    S = .8; X0, Y0 = -2450, -2250; im = Image.new('RGB', (int(4900 * S), int(4750 * S)), (24, 46, 66)); z = ImageDraw.Draw(im); f = lambda c: [((x - X0) * S, (y - Y0) * S) for x, y in c]
    z.polygon(f(KUESTE.exterior.coords), fill=(70, 98, 66)); z.polygon(f(SEE.exterior.coords), fill=(24, 46, 66))
    for w in (WASSER.geoms if hasattr(WASSER, 'geoms') else [WASSER]): z.polygon(f(w.exterior.coords), fill=(40, 90, 120)); [z.polygon(f(i.coords), fill=(70, 98, 66)) for i in w.interiors]
    z.polygon(f(GLEISE.exterior.coords), fill=(80, 70, 60))
    for a in AUTO: z.line(f(a.coords), fill=(240, 180, 60), width=int(19 * S))
    FA = {'G': (190, 170, 140), 'T': (150, 200, 150), 'N': (215, 205, 185), 'W': (180, 160, 170), 'S': (240, 230, 200), 'K': (150, 200, 230), 'A': (200, 230, 150), 'B': (255, 235, 140)}
    for v in sorted(N.E.values(), key=lambda v: KL[v[3]][2]): z.line(f(v[2].coords), fill=FA[v[3]], width=max(2, int(2 * KL[v[3]][0] * S)), joint='curve')
    im.save('n.png'); im.resize((im.width // 2, im.height // 2), Image.LANCZOS).save('n_klein.png')
