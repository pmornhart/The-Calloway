"""Baut alles, was man im Spiel einsammelt: Geldkoffer, Kassetten, Kisten, Papiere, Schluessel und mehr. Eigene Modelle, mit Blender (bpy).

Aufruf: python Tools/beute_bauen.py zielordner [Name ...] [bild]
Masse in Metern, oben +Z, Ursprung mitten unter dem Stueck auf dem Boden, Schauseite +X. Kleines liegt nie allein auf der Strasse, sondern in oder auf etwas Groesserem.
Welches Stueck zu welchem Text gehoert, steht in BEUTE in Tools/story_bauen.py.
"""
import math, os, random, sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import bpy
from mathutils import Vector
import autos_bauen as A
import requisiten_bauen as Q
from autos_bauen import netz, kasten, drehteil, rohr, zusammen, ausgeben, STOFFE
from requisiten_bauen import stelle, kissen

STOFFE.update({"Packpapier": ((.045, .060, .115), 0, .55), "Band_Rot": ((.42, .02, .03), 0, .35), "Geldschein": ((.20, .27, .17), 0, .75), "Gelddruck": ((.035, .085, .045), 0, .75), "Segeltuch": ((.052, .056, .042), 0, .9), "Karton": ((.30, .19, .10), 0, .85), "Kreuzgruen": ((.01, .22, .07), 0, .4), "Signalrot": ((.62, .02, .015), 0, .35), "Alu": ((.42, .43, .45), 1, .32), "Weisslack": ((.50, .50, .47), 0, .35),
               "Porzellan": ((.70, .69, .65), 0, .14), "Teig": ((.42, .20, .065), 0, .7), "Rosa": ((.60, .13, .27), 0, .55), "Tauwerk": ((.22, .165, .095), 0, .9), "Kistenholz": ((.24, .135, .06), 0, .7)})
OBEN = (0, 0, 1)
EULE = 0.0  # die Maske schaut nach +X


def buendel(ort=(0, 0, 0), dreh=0.0, kippe=(0, 0), hoch=.030):
    """Ein Packen Scheine mit Banderole. 16 x 7 cm, leicht verrutschte Lagen, oben Rahmen, Kopf und Zahl"""
    def bau():
        z = random.Random(int(abs(ort[0] * 9100 + ort[1] * 3700 + ort[2] * 5300)) + 7)
        n = max(4, int(hoch / .005))
        for i in range(n): kasten("Lage", (z.uniform(-.0014, .0014), z.uniform(-.0014, .0014), hoch * (i + .5) / n), (.158, .068, hoch / n * .86), "Geldschein", 0)
        t = hoch + .0004
        for x, y, a, b in ((0, .0285, .146, .0022), (0, -.0285, .146, .0022), (.072, 0, .0022, .057), (-.072, 0, .0022, .057)): kasten("Rahmen", (x, y, t), (a, b, .0008), "Gelddruck", 0)
        for s in (-1, 1): drehteil("Kopf", [(0, .0010), (.0165, .0010), (.0165, 0)], (s * .042, 0, hoch), OBEN, "Gelddruck", 20)
        for s in (-1, 1): kasten("Banderole", (0, s * .0348, hoch / 2), (.030, .0014, hoch + .003), "Papier", 0)
        kasten("Banderole", (0, 0, hoch + .0014), (.030, .071, .0012), "Papier", 0); kasten("Streifen", (0, 0, hoch + .0021), (.006, .0705, .0006), "Signalrot", 0)
    vorher = set(bpy.data.objects); stelle(bau, ort, dreh)
    if any(kippe):
        M = A.Matrix.Translation(ort) @ A.Euler((kippe[0], kippe[1], 0)).to_matrix().to_4x4() @ A.Matrix.Translation(-Vector(ort))
        for o in set(bpy.data.objects) - vorher: o.matrix_world = M @ o.matrix_world


def schale(l, b, h, d, s, innen, ort=(0, 0, 0)):
    """Offener Kasten mit Wandstaerke d"""
    x, y, z = ort; kasten("Boden", (x, y, z + d / 2), (l, b, d), s, .006); kasten("Futter", (x, y, z + d + .001), (l - 2 * d, b - 2 * d, .003), innen, 0)
    for k in (-1, 1): kasten("Seite", (x + k * (l - d) / 2, y, z + h / 2), (d, b, h), s, .006); kasten("Seite", (x, y + k * (b - d) / 2, z + h / 2), (l, d, h), s, .006); kasten("Futter", (x + k * (l / 2 - d - .001), y, z + h / 2), (.003, b - 2 * d, h - .012), innen, 0); kasten("Futter", (x, y + k * (b / 2 - d - .001), z + h / 2), (l - 2 * d, .003, h - .012), innen, 0)


def geldkoffer():
    """Offener Lederkoffer voller Geld, der Deckel steht nach hinten"""
    l, b, h = .36, .54, .115  # x tief, y breit
    schale(l, b, h, .012, "Leder", "Samt")
    for i in range(2):
        for k in range(3):
            for e in range(2 + (i + k) % 2): buendel((-.088 + i * .172, -.168 + k * .168, .014 + e * .033), 0 if (i + k + e) % 5 else .10)
    buendel((-.09, -.085, .080), 1.25); buendel((.10, .09, .082), 1.45)
    # Deckel: um 105 Grad aufgeklappt
    vorher = set(bpy.data.objects); schale(l, b, .075, .012, "Leder", "Samt"); kasten("Tasche", (.03, 0, .020), (.20, b - .05, .012), "Leder", .004)
    M = A.Matrix.Translation((-l / 2, 0, h)) @ A.Euler((0, math.radians(-105), 0)).to_matrix().to_4x4() @ A.Matrix.Translation((l / 2, 0, 0)) @ A.Euler((math.pi, 0, 0)).to_matrix().to_4x4() @ A.Matrix.Translation((0, 0, -.075)) @ A.Euler((0, 0, 0)).to_matrix().to_4x4()
    M = A.Matrix.Translation((-l / 2, 0, h)) @ A.Euler((0, math.radians(-108), 0)).to_matrix().to_4x4() @ A.Matrix.Translation((l / 2, 0, .075)) @ A.Euler((math.pi, 0, 0)).to_matrix().to_4x4()
    for o in set(bpy.data.objects) - vorher: o.matrix_world = M @ o.matrix_world
    for s in (-1, 1):
        kasten("Schloss", (l / 2 + .004, s * .15, h - .022), (.010, .046, .034), "Messing", .004); drehteil("Knopf", [(0, .007), (.007, .006), (.008, 0)], (l / 2 + .008, s * .15, h - .026), (1, 0, 0), "Messing", 14)
        for z in (.012, h - .010): kasten("Ecke", (l / 2 - .012, s * (b / 2 - .012), z), (.034, .034, .026), "Messing", .005)
    rohr("Griff", [(l / 2 + .004, -.075, h - .050), (l / 2 + .040, -.070, h - .056), (l / 2 + .046, 0, h - .058), (l / 2 + .040, .070, h - .056), (l / 2 + .004, .075, h - .050)], .0095, "Leder")
    for s in (-1, 1): kasten("Oese", (l / 2 + .003, s * .076, h - .050), (.012, .022, .026), "Messing", .004)


def geldtasche():
    """Sporttasche, Reissverschluss offen, oben schauen Buendel heraus"""
    kissen("Bauch", (0, 0, .150), (.34, .66, .300), "Segeltuch", eck=3.4, dicke=3.0, n=36, m=14)
    kasten("Oeffnung", (0, 0, .290), (.150, .46, .030), "Dunkel", .014)
    for s in (-1, 1):
        rohr("Lippe", [(0 + s * .010, -.25, .300), (s * .078, -.15, .305), (s * .090, 0, .306), (s * .078, .15, .305), (s * .010, .25, .300)], .009, "Segeltuch"); rohr("Zaehne", [(s * .006, -.246, .306), (s * .070, -.15, .311), (s * .081, 0, .312), (s * .070, .15, .311), (s * .006, .246, .306)], .0032, "Messing")
        rohr("Henkel", [(s * .172, -.15, .10), (s * .168, -.145, .245), (s * .150, -.10, .335), (s * .150, .10, .335), (s * .168, .145, .245), (s * .172, .15, .10)], .012, "Leder")
        kasten("Seitentasche", (s * .160, 0, .125), (.040, .24, .130), "Segeltuch", .016); kasten("Naht", (s * .181, 0, .178), (.004, .23, .006), "Leder", 0); drehteil("Kappe", [(0, .012), (.095, .010), (.110, 0)], (0, s * .318, .15), (0, s, 0), "Leder", 28)
    z = random.Random(4)
    for i in range(9): buendel((-.030 + (i % 2) * .062, -.17 + i * .0425, .288 + z.uniform(0, .022)), 1.2 + z.uniform(-.5, .5), (z.uniform(-.35, .35), z.uniform(-.35, .35)))


def geldkassette():
    """Stahlkassette mit Muenzeinsatz, Schluessel steckt, Scheine und Rollen"""
    schale(.28, .40, .105, .006, "Rot", "Dunkel")
    for i in range(3): buendel((-.055, -.115 + i * .115, .010), 0); buendel((-.055, -.115 + i * .115, .043), .05 * (i - 1))
    kasten("Einsatz", (.070, 0, .055), (.105, .375, .012), "Dunkel", .003)
    for i in range(6):
        y = -.150 + i * .060; drehteil("Muenzen", [(0, .030 + .006 * (i % 3)), (.0135, .030 + .006 * (i % 3)), (.0140, .028), (.0140, 0)], (.070, y, .061), OBEN, "Messing" if i % 2 else "Alu", 22)
        kasten("Steg", (.070, y + .030, .068), (.100, .004, .018), "Dunkel", .001)
    kasten("Deckel", (-.140 - .052, 0, .105 + .128), (.010, .400, .268), "Rot", .006, (0, math.radians(-22), 0)); kasten("Deckelrand", (-.180, 0, .232), (.012, .380, .245), "Dunkel", .003, (0, math.radians(-22), 0))
    kasten("Schild", (.141, 0, .060), (.004, .052, .052), "Alu", .003); drehteil("Zylinder", [(0, .006), (.010, .006), (.011, 0)], (.143, 0, .060), (1, 0, 0), "Messing", 18); drehteil("Reide", [(.006, -.0015), (.013, -.0015), (.013, .0015), (.006, .0015), (.006, -.0015)], (.166, 0, .060), (0, 1, 0), "Messing", 18); kasten("Schaft", (.152, 0, .060), (.018, .003, .004), "Messing", 0)


def holzkiste(l=.62, b=.86, h=.50, voll=True):
    d = .020
    for z0 in (0, 1, 2):
        z = .055 + z0 * (h - .05) / 3 + .055; hb = (h - .05) / 3 - .012
        for s in (-1, 1): kasten("Brett", (s * l / 2, 0, z), (d, b, hb), "Kistenholz", .004); kasten("Brett", (0, s * b / 2, z), (l, d, hb), "Kistenholz", .004)
    for i in range(4): kasten("Boden", (-l / 2 + (i + .5) * l / 4, 0, .040), (l / 4 - .008, b, .022), "Kistenholz", .003)
    for x in (-1, 1):
        for y in (-1, 1): kasten("Pfosten", (x * (l / 2 - .032), y * (b / 2 - .032), h / 2 + .015), (.046, .046, h - .02), "Holz", .004); kasten("Winkel", (x * (l / 2 + .003), y * (b / 2 + .003), h - .03), (.05, .05, .055), "Stahl", .003)
        kasten("Kufe", (x * (l / 2 - .06), 0, .014), (.08, b - .04, .028), "Holz", .004)
        rohr("Tau", [(-.10, x * (b / 2 + .014), h - .12), (-.09, x * (b / 2 + .05), h - .17), (0, x * (b / 2 + .06), h - .20), (.09, x * (b / 2 + .05), h - .17), (.10, x * (b / 2 + .014), h - .12)], .011, "Tauwerk")
    kasten("Schild", (l / 2 + .012, 0, h * .52), (.004, .30, .15), "Papier", .002); kasten("Schrift", (l / 2 + .0145, 0, h * .55), (.002, .22, .026), "Dunkel", 0); kasten("Schrift", (l / 2 + .0145, -.03, h * .47), (.002, .15, .014), "Signalrot", 0)
    if voll:  # Stroh und Flaschenhaelse
        z = random.Random(9)
        for i in range(150): x, y = z.uniform(-l / 2 + .06, l / 2 - .06), z.uniform(-b / 2 + .06, b / 2 - .06); w = z.uniform(0, math.pi); a = z.uniform(.05, .10); rohr("Halm", [(x - math.cos(w) * a, y - math.sin(w) * a, h - .06 + z.uniform(-.01, .02)), (x, y, h - .035 + z.uniform(0, .035)), (x + math.cos(w) * a, y + math.sin(w) * a, h - .06 + z.uniform(-.01, .02))], .0022, "Stroh", fein=0)
        kasten("Stroh", (0, 0, h - .075), (l - .06, b - .06, .03), "Stroh", .01)
        for i in range(2):
            for k in range(4): drehteil("Flasche", [(0, .205), (.013, .205), (.0145, .195), (.0135, .185), (.014, .12), (.034, .085), (.038, .06), (.038, 0)], (-.11 + i * .22, -.27 + k * .18, h - .13), (z.uniform(-.14, .14), z.uniform(-.14, .14), 1), "Flaschengruen" if (i + k) % 3 else "Bernstein", 18); drehteil("Kork", [(0, .214), (.0118, .213), (.0118, .195)], (-.11 + i * .22, -.27 + k * .18, h - .13), OBEN, "Holz", 12)


def blatt(ort, dreh, l=.297, b=.21, s="Papier", zeilen=9, saat=1, stempel=False):
    def bau():
        kasten("Blatt", (0, 0, 0), (l, b, .0012), s, 0); z = random.Random(saat)
        kasten("Kopf", (-l / 2 + .032, -.01, .0010), (.012, b * .55, .0006), "Dunkel", 0)
        for i in range(zeilen): w = b * z.uniform(.45, .78); kasten("Zeile", (-l / 2 + .062 + i * (l - .10) / zeilen, -(b * .80 - w) / 2, .0010), (.0034, w, .0005), "Dunkel", 0)
        if stempel: drehteil("Stempel", [(.017, .0016), (.022, .0016), (.022, .0008), (.017, .0008)], (l / 2 - .055, .05, 0), OBEN, "Signalrot", 24); drehteil("Punkt", [(0, .0016), (.009, .0016), (.009, .0008)], (l / 2 - .055, .05, 0), OBEN, "Signalrot", 16)
    stelle(bau, ort, dreh)


def akten():
    """Aktentasche, darauf ein aufgeschlagener Ordner mit gestempelten Papieren"""
    kissen("Tasche", (0, 0, .045), (.32, .46, .09), "Leder", eck=9, dicke=5, n=36, m=10); kasten("Klappe", (.075, 0, .092), (.16, .45, .008), "Schuhleder" if "Schuhleder" in STOFFE else "Leder", .004)
    for s in (-1, 1): kasten("Riemen", (.07, s * .13, .098), (.19, .030, .006), "Leder", .002); kasten("Schnalle", (.140, s * .13, .102), (.030, .040, .006), "Messing", .002)
    rohr("Griff", [(.165, -.07, .06), (.200, -.06, .065), (.205, 0, .066), (.200, .06, .065), (.165, .07, .06)], .008, "Leder")
    kasten("Mappe", (-.040, -.02, .103), (.33, .25, .006), "Karton", .001, (0, 0, .16)); kasten("Mappe", (-.075, .23, .101), (.33, .25, .003), "Karton", .001, (.05, 0, .16))
    for i in range(5): blatt((-.045 + i * .004, -.018 - i * .003, .1075 + i * .0016), .16 + (i - 2) * .05, saat=i, stempel=i == 4)
    blatt((-.10, .235, .110), .32, saat=8, stempel=True); rohr("Klammer", [(-.17, -.05, .1165), (-.13, -.045, .1165), (-.13, -.034, .1165), (-.172, -.038, .1165)], .0011, "Messing", weich=False)


def buecher():
    """Drei alte Buecher mit Lederruecken, das oberste mit Leseband"""
    for i, (l, b, h, s, w) in enumerate(((.30, .22, .050, "Leder", .05), (.27, .20, .042, "Gruen", -.22), (.25, .18, .046, "Rot", .16))):
        z = (0, .052, .096)[i]
        def bau(l=l, b=b, h=h, s=s):
            kasten("Seiten", (.004, 0, h / 2), (l - .016, b - .012, h - .010), "Papier", .001)
            for k in (0, 1): kasten("Deckel", (0, 0, .003 + k * (h - .006)), (l, b, .006), s, .002)
            kasten("Ruecken", (0, -b / 2 + .003, h / 2), (l, .010, h), s, .005)
            for x in (-.36, -.12, .12, .36): kasten("Bund", (x * l, -b / 2 - .002, h / 2), (.008, .008, h * .96), "Messing", .002)
            for x in (-1, 1):
                for y in (-1, 1): kasten("Ecke", (x * (l / 2 - .014), y * (b / 2 - .014), h - .002), (.030, .030, .0065), "Messing", .002)
            drehteil("Praegung", [(.030, h + .0008), (.034, h + .0008), (.034, h - .001), (.030, h - .001)], (0, 0, 0), OBEN, "Messing", 28)
        stelle(bau, (0, 0, z), w)
    netz("Leseband", [(.12, .03, .120), (.12, .042, .120), (.17, .046, .116), (.17, .034, .116), (.20, .05, .070), (.20, .038, .070)], [(0, 1, 2, 3), (3, 2, 4, 5)], ["Signalrot"])


def kleider():
    """Zwei Anzuege in Kleiderhuellen mit Buegeln, ordentlich uebereinander"""
    for i, w in ((0, -.05), (1, .11)):
        def bau():
            kissen("Huelle", (0, 0, .035), (1.02, .56, .066), "Dunkel" if i == 0 else "Segeltuch", eck=7, dicke=3, n=40, m=8); kasten("Verschluss", (0, 0, .070), (.96, .008, .004), "Messing", .001); kasten("Fenster", (-.28, .13, .068), (.12, .16, .006), "Papier", .003); rohr("Haken", [(-.50, 0, .04), (-.555, 0, .045), (-.590, .018, .045), (-.590, .045, .045), (-.560, .058, .045)], .0045, "Alu")
            kasten("Schildchen", (-.28, .13, .072), (.05, .10, .002), "Messing", 0)
        stelle(bau, (0, 0, i * .064), w)
    # Der Aermel schaut heraus: Nadelstreifen
    kissen("Aermel", (.50, -.10, .085), (.24, .12, .05), "Stoff" if "Stoff" in STOFFE else "Dunkel", (0, .1, .3), eck=5, dicke=3); kissen("Manschette", (.615, -.135, .078), (.035, .10, .038), "Weisswand", (0, .1, .3), eck=5, dicke=3)


def rollen():
    """Bauplaene: eine offen ausgerollt, zwei Rollen im Koecher daneben"""
    kasten("Plan", (0, .03, .010), (.42, .62, .0016), "Wandblau", 0)
    for s in (-1, 1): drehteil("Rand", [(.013, -.21), (.016, -.21), (.016, .21), (.013, .21), (.013, -.21)], (0, .03 + s * .312, .017), (1, 0, 0), "Wandblau", 20)
    z = random.Random(5)
    for x, y, a, b in ((0, .03, .30, .004), (0, .20, .30, .004), (0, -.12, .30, .004), (-.15, .04, .004, .33), (.15, .04, .004, .33), (-.05, .04, .004, .33), (.06, -.04, .004, .16), (.10, .12, .10, .004), (-.10, .10, .10, .004)): kasten("Linie", (x, y, .0114), (a, b * 1.0, .0008), "Weisswand", 0)
    for i in range(7): kasten("Mass", (-.17 + z.uniform(0, .33), -.20 + z.uniform(0, .05) + (i % 2) * .43, .0114), (.004, .03, .0008), "Weisswand", 0)
    drehteil("Kreis", [(.040, .0122), (.043, .0122), (.043, .011), (.040, .011)], (.105, .20, 0), OBEN, "Weisswand", 30)
    drehteil("Koecher", [(0, -.36), (.052, -.36), (.056, -.35), (.056, -.30), (.050, -.30), (.050, .30), (.056, .30), (.056, .36), (0, .36)], (-.30, .02, .056), (.10, 1, 0), "Leder", 28)
    for y in (-.33, .33): drehteil("Beschlag", [(.057, -.012), (.059, -.010), (.059, .010), (.057, .012)], (-.30 + y * .10, .02 + y, .056), (.10, 1, 0), "Messing", 28)
    rohr("Gurt", [(-.33, -.28, .06), (-.40, -.18, .012), (-.43, .02, .010), (-.38, .22, .012), (-.27, .32, .06)], .007, "Leder"); drehteil("Rolle", [(.010, -.24), (.022, -.24), (.022, .24), (.010, .24)], (.27, .05, .022), (.12, 1, 0), "Papier", 24); drehteil("Gummi", [(.0225, -.006), (.024, 0), (.0225, .006)], (.27, .05, .022), (.12, 1, 0), "Signalrot", 24)


def platten():
    """Druckplatten im offenen Holzkasten, eine lehnt davor"""
    schale(.34, .46, .12, .014, "Holz", "Samt")
    for i in range(7): kasten("Platte", (-.115 + i * .038, 0, .085), (.007, .40, .150), "Kupfer" if i % 2 else "Alu", .002, (0, .10, 0))
    def bau():
        kasten("Platte", (0, 0, 0), (.010, .36, .18), "Alu", .003)
        for y, z, a, b in ((0, .078, .33, .003), (0, -.078, .33, .003), (.165, 0, .003, .156), (-.165, 0, .003, .156)): kasten("Gravur", (.0055, y, z), (.002, a, b), "Dunkel", 0)
        drehteil("Gravur", [(.040, .0070), (.045, .0070), (.045, .005), (.040, .005)], (0, -.08, 0), (1, 0, 0), "Dunkel", 28); drehteil("Kopf", [(0, .0068), (.026, .0066), (.030, .005)], (0, -.08, 0), (1, 0, 0), "Dunkel", 20)
        for i in range(5): kasten("Gravur", (.0055, .07, .045 - i * .022), (.002, .12 - .015 * (i % 3), .006), "Dunkel", 0)
    vorher = set(bpy.data.objects); bau(); M = A.Matrix.Translation((.225, .02, .090)) @ A.Euler((0, -.30, .08)).to_matrix().to_4x4()
    for o in set(bpy.data.objects) - vorher: o.matrix_world = M @ o.matrix_world
    for s in (-1, 1): kasten("Griff", (0, s * .236, .070), (.10, .012, .022), "Messing", .004)


def umschlaege():
    """Schwere Einladungen mit Siegel auf einem Silbertablett"""
    drehteil("Tablett", [(0, .014), (.19, .014), (.215, .026), (.222, .026), (.215, .016), (.195, .004), (0, .004)], (0, 0, 0), OBEN, "Alu", 48)
    for s in (-1, 1): rohr("Griff", [(-.05, s * .212, .022), (-.04, s * .250, .030), (.04, s * .250, .030), (.05, s * .212, .022)], .006, "Alu")
    for i in range(4):
        def bau():
            kasten("Umschlag", (0, 0, 0), (.150, .215, .005), "Weisswand", .001); netz("Klappe", [(-.074, -.106, .0027), (-.074, .106, .0027), (.022, 0, .0052)], [(0, 2, 1), (0, 1, 2)], ["Papier"], glatt=False)
            drehteil("Siegel", [(0, .0085), (.010, .0080), (.013, .0092), (.017, .0060), (.018, .0036)], (.018, 0, 0), OBEN, "Rot", 22); kasten("Band", (.0, .075, .0030), (.150, .006, .001), "Messing", 0)
        stelle(bau, (.012 * i - .018, .006 * i - .01, .018 + i * .0072), .30 - i * .21)


def spaten():
    """Schaufel im Erdhaufen, Laterne daneben"""
    z = random.Random(3); e, f = [], []; n = 26
    for j in range(8):
        for i in range(n): w = math.tau * i / n; r = (.52 - j * .066) * (1 + .10 * math.sin(3 * w + j) + z.uniform(-.03, .03)); e.append((r * math.cos(w) - .05, r * math.sin(w), .34 * (j / 7) ** .8 + z.uniform(-.008, .008)))
    for j in range(7):
        for i in range(n): f.append((j * n + i, j * n + (i + 1) % n, (j + 1) * n + (i + 1) % n, (j + 1) * n + i))
    netz("Erde", e, f + [tuple(range(7 * n, 8 * n))], ["Erde"])
    for i in range(34): w, r = z.uniform(0, math.tau), z.uniform(.42, .72); kissen("Brocken", (r * math.cos(w) - .05, r * math.sin(w), .02), (z.uniform(.03, .09), z.uniform(.03, .08), z.uniform(.03, .06)), "Erde", (z.uniform(0, 3), z.uniform(0, 3), 0), eck=2.4, dicke=2.2, n=9, m=5)
    a = Vector((.06, .05, .22)); k = Vector((.22, .10, 1)).normalized(); rohr("Stiel", [a, a + k * .95], .018, "Holz", weich=False); q = a + k * .95; t = Vector((0, 1, 0)); rohr("Griff", [q - t * .06, q + t * .06], .016, "Holz", weich=False)
    for s in (-1, 1): rohr("Buegel", [q - k * .10, q + t * s * .055], .009, "Stahl", weich=False)
    kasten("Blatt", a - k * .06, (.022, .22, .30), "Stahl", .010, (0, .21, 0))
    drehteil("Laterne", [(0, .02), (.085, .02), (.09, .0), (.09, .05), (.07, .065)], (.58, -.34, 0), OBEN, "Stahl", 24); drehteil("Glas", [(.055, .065), (.066, .12), (.060, .20), (.045, .23)], (.58, -.34, 0), OBEN, "Glas", 24); drehteil("Flamme", [(0, .185), (.012, .15), (.016, .12), (.008, .09), (0, .085)], (.58, -.34, 0), OBEN, "Laternenlicht", 14)
    drehteil("Haube", [(.050, .23), (.075, .235), (.060, .27), (.022, .29), (.022, .31), (0, .315)], (.58, -.34, 0), OBEN, "Stahl", 24); rohr("Buegel", [(.58, -.43, .10), (.58, -.45, .28), (.58, -.34, .42), (.58, -.23, .28), (.58, -.25, .10)], .005, "Stahl")


def sicherungen():
    """Werkzeugkiste mit grossen Porzellansicherungen"""
    schale(.38, .50, .13, .006, "Blauschild" if "Blauschild" in STOFFE else "Blau", "Dunkel"); rohr("Griff", [(0, -.24, .12), (0, -.235, .22), (0, -.15, .25), (0, .15, .25), (0, .235, .22), (0, .24, .12)], .009, "Stahl")
    for i in range(2):
        for k in range(4):
            p = (-.092 + i * .184, -.165 + k * .110, .115)
            drehteil("Sicherung", [(0, -.075), (.022, -.075), (.022, -.050), (.032, -.048), (.032, .048), (.022, .050), (.022, .075), (0, .075)], p, (1, .22 if k % 2 else -.12, .10), "Porzellan", 24)
            q = Vector((1, .22 if k % 2 else -.12, .10)).normalized()
            for s in (-1, 1): drehteil("Kappe", [(0, .012), (.024, .012), (.024, -.012), (0, -.012)], Vector(p) + q * s * .066, q, "Messing", 20)
            drehteil("Ring", [(.0325, -.006), (.0335, 0), (.0325, .006)], p, q, "Signalrot", 24)


def arznei():
    """Weisser Arztkoffer mit gruenem Apothekenkreuz, Flaeschchen davor"""
    kasten("Koffer", (0, 0, .155), (.20, .44, .29), "Weisslack", .024); kasten("Fuge", (0, 0, .20), (.204, .444, .006), "Alu", .002)
    for s in (-1, 1): kasten("Kreuz", (s * .102, 0, .125), (.004, .030, .100), "Kreuzgruen", 0); kasten("Kreuz", (s * .1022, 0, .125), (.0042, .100, .030), "Kreuzgruen", 0)
    for s in (-1, 1): kasten("Schnalle", (.104, s * .15, .200), (.012, .040, .050), "Alu", .004)
    rohr("Griff", [(0, -.08, .300), (0, -.075, .345), (0, .075, .345), (0, .08, .300)], .011, "Leder")
    for i, (x, y, r, h, s) in enumerate(((.20, -.12, .024, .085, "Bernstein"), (.24, -.05, .020, .070, "Bernstein"), (.19, .02, .028, .060, "Glas"))): drehteil("Flasche", [(0, h), (r * .55, h), (r * .55, h * .82), (r, h * .70), (r, 0), (0, 0)], (x, y, 0), OBEN, s, 22); drehteil("Kappe", [(0, h + .016), (r * .66, h + .015), (r * .66, h - .003)], (x, y, 0), OBEN, "Weisswand", 18); drehteil("Etikett", [(r + .0006, h * .56), (r + .0006, h * .14)], (x, y, 0), OBEN, "Papier", 22)
    kasten("Schachtel", (.21, .13, .022), (.075, .12, .044), "Weisswand", .003, (0, 0, .35)); kasten("Streifen", (.21, .13, .045), (.076, .024, .002), "Gruen", 0, (0, 0, .35))


def ladung():
    """Sprengladung: gebuendelte Stangen, Zuender mit Anzeige, Kabel. Nur Kulisse"""
    kasten("Platte", (0, 0, .014), (.36, .46, .028), "Kistenholz", .004)
    for i in range(5): drehteil("Stange", [(0, -.17), (.026, -.17), (.028, -.165), (.028, .165), (.026, .17), (0, .17)], (-.115 + i * .057, 0, .057), (0, 1, 0), "Signalrot", 20)
    for i in range(4): drehteil("Stange", [(0, -.17), (.026, -.17), (.028, -.165), (.028, .165), (.026, .17), (0, .17)], (-.087 + i * .057, 0, .106), (0, 1, 0), "Signalrot", 20)
    for y in (-.10, .10): kasten("Band", (0, y, .080), (.300, .036, .122), "Dunkel", .012)
    kasten("Zuender", (0, 0, .158), (.17, .12, .05), "Dunkel", .008); kasten("Anzeige", (.012, 0, .1845), (.075, .100, .004), "Anzeige" if "Anzeige" in STOFFE else "Neon", .002); drehteil("Lampe", [(0, .012), (.006, .009), (.008, 0)], (-.060, .035, .183), OBEN, "Signalrot", 14)
    for s, w in ((-1, "Signalrot"), (1, "Messing"), (0, "Gruen")): rohr("Draht", [(-.07, s * .035, .185), (-.13, s * .05, .20), (-.165, s * .09, .14), (-.15, s * .15 + .02, .10), (-.115, s * .165, .062)], .0035, w)


def schluessel():
    """Schluesselkasten mit vier Autoschluesseln und Anhaengern"""
    kasten("Kasten", (0, 0, .020), (.30, .42, .040), "Holz", .008); kasten("Futter", (0, 0, .0405), (.26, .38, .003), "Samt", 0)
    for i in range(4):
        y = -.14 + i * .093
        kasten("Funk", (-.045, y, .053), (.075, .040, .018), "Dunkel", .008); kasten("Klinge", (.025, y, .053), (.070, .009, .0035), "Alu", .001); drehteil("Zeichen", [(0, .0035), (.008, .003), (.009, 0)], (-.050, y, .062), OBEN, "Alu", 18)
        for k in range(3): kasten("Zahn", (.018 + k * .013, y + .0055, .053), (.007, .005, .0035), "Alu", 0)
        rohr("Ring", [(-.082 + .014 * math.cos(w), y + .014 * math.sin(w), .053) for w in (math.tau * j / 10 for j in range(11))], .0018, "Alu"); kasten("Anhaenger", (-.112, y + .004, .049), (.040, .024, .006), "Leder", .004)


def torte():
    """Kuchen unter der offenen Schachtel"""
    kasten("Schachtel", (0, 0, .004), (.34, .34, .008), "Weisswand", 0)
    for s in (-1, 1): kasten("Wand", (s * .17, 0, .030), (.003, .34, .055), "Rosa", 0); kasten("Wand", (0, s * .17, .030), (.34, .003, .055), "Rosa", 0)
    drehteil("Platte", [(0, .012), (.145, .012), (.145, .008)], (0, 0, 0), OBEN, "Papier", 40); drehteil("Boden", [(.128, .012), (.130, .040), (.130, .052)], (0, 0, 0), OBEN, "Teig", 40); drehteil("Creme", [(.130, .052), (.133, .058), (.130, .066), (.130, .092), (.126, .104), (0, .106)], (0, 0, 0), OBEN, "Weisswand", 40)
    for i in range(12): w = math.tau * i / 12; p = (.104 * math.cos(w), .104 * math.sin(w), .104); drehteil("Tupfen", [(0, .026), (.006, .020), (.015, .010), (.017, 0)], p, OBEN, "Weisswand", 14); drehteil("Kirsche", [(0, .020), (.008, .017), (.011, .010), (.008, .003), (0, 0)], (p[0], p[1], .124), OBEN, "Signalrot", 14)
    for i in range(3): w = 2.1 * i; p = (.035 * math.cos(w), .035 * math.sin(w)); drehteil("Kerze", [(0, .06), (.004, .06), (.004, 0)], (*p, .105), OBEN, "Rosa", 10); drehteil("Flamme", [(0, .020), (.004, .008), (0, 0)], (*p, .168), OBEN, "Laternenlicht", 10)
    kasten("Deckel", (-.255, .02, .105), (.006, .345, .30), "Rosa", 0, (0, -.55, 0)); kasten("Fenster", (-.250, .02, .108), (.006, .22, .18), "Weisswand", 0, (0, -.55, 0))


def anker():
    """Schiffsanker mit Kette, liegt auf einer Palette"""
    for i in range(6): kasten("Brett", (-.50 + i * .20, 0, .13), (.15, 1.10, .024), "Kistenholz", .004)
    for y in (-.45, 0, .45): kasten("Balken", (0, y, .059), (1.16, .09, .118), "Kistenholz", .005)
    g = "Rost" if "Rost" in STOFFE else "Stahl"; h = .21; rohr("Schaft", [(-.52, 0, h), (.44, 0, h)], .042, g, weich=False); rohr("Stock", [(-.36, -.36, h + .01), (-.36, .36, h + .01)], .024, g, weich=False)
    for s in (-1, 1): drehteil("Kugel", [(0, .04), (.028, .028), (.04, 0), (.028, -.028), (0, -.04)], (-.36, s * .37, h + .01), OBEN, g, 16)
    rohr("Arm", [(.14, -.44, h), (.30, -.33, h), (.42, -.15, h), (.46, 0, h), (.42, .15, h), (.30, .33, h), (.14, .44, h)], .038, g)
    for s in (-1, 1): netz("Flunke", [(.02, s * .47, h + .012), (.22, s * .30, h + .012), (.24, s * .48, h + .012), (.02, s * .47, h - .03), (.22, s * .30, h - .03), (.24, s * .48, h - .03)], [(0, 1, 2), (3, 5, 4), (0, 3, 4, 1), (1, 4, 5, 2), (2, 5, 3, 0)] if s > 0 else [(0, 2, 1), (3, 4, 5), (0, 1, 4, 3), (1, 2, 5, 4), (2, 0, 3, 5)], [g], glatt=False)
    for i in range(9):
        c = Vector((-.56 - .02 * math.sin(i), .04 + i * .055, .165 + (.045 if i < 1 else 0))); w = i * 1.57; u = Vector((.0, 1, 0)); v = Vector((math.cos(w), 0, abs(math.sin(w)))); rohr("Glied", [c + u * (.045 * math.cos(t)) + v * (.026 * math.sin(t)) for t in (math.tau * j / 10 for j in range(11))], .010, g)


def geigenkasten():
    """Geschlossener Geigenkasten, stehend fast flach, mit Beschlaegen"""
    def schnitt(x):  # halbe Breite je Laenge
        for (a, u), (b, v) in zip(P, P[1:]):
            if a <= x <= b: t = (x - a) / (b - a); t = t * t * (3 - 2 * t); return u + (v - u) * t
        return P[-1][1]
    P = [(-.41, .055), (-.37, .085), (-.16, .085), (.02, .125), (.12, .110), (.24, .155), (.36, .150), (.41, .095)]; n, e, f = 44, [], []
    lagen = ((0, -.010), (.008, 0), (.052, .003), (.056, -.002), (.100, -.004), (.112, -.018))
    for z, zu in lagen:
        ring = [(-.41 + .82 * i / n, 1) for i in range(n + 1)] + [(.41 - .82 * i / n, -1) for i in range(n + 1)]
        for x, s in ring: e.append((s * (schnitt(x) + zu), x, z))
    m = 2 * (n + 1)
    for j in range(len(lagen) - 1):
        for i in range(m): f.append((j * m + i, j * m + (i + 1) % m, (j + 1) * m + (i + 1) % m, (j + 1) * m + i))
    def quer(j, umg): return [tuple(reversed(q)) if umg else q for q in ((j * m + i, j * m + i + 1, j * m + m - 2 - i, j * m + m - 1 - i) for i in range(n))]
    netz("Kasten", e, f + quer(0, True) + quer(len(lagen) - 1, False), ["Leder"])
    for y in (-.25, 0, .27): x = schnitt(y) + .003; kasten("Schloss", (x, y, .055), (.010, .032, .040), "Messing", .003)
    rohr("Griff", [(schnitt(-.04), -.10, .055), (schnitt(-.04) + .035, -.09, .055), (schnitt(-.04) + .040, -.03, .055), (schnitt(-.04) + .035, .03, .055), (schnitt(.02), .045, .055)], .008, "Leder")
    drehteil("Aufkleber", [(0, .0008), (.045, .0008)], (0, .27, .112), OBEN, "Signalrot", 24); drehteil("Aufkleber", [(0, .0016), (.030, .0016)], (0, .27, .112), OBEN, "Weisswand", 24); kasten("Schild", (0, -.24, .113), (.045, .085, .003), "Messing", .002)


def wurst():
    """Ein Ring Fleischwurst und zwei Wuerstchen auf Metzgerpapier"""
    kasten("Papier", (0, 0, .003), (.34, .42, .003), "Papier", 0, (0, 0, .2)); kasten("Papier", (.03, -.02, .006), (.30, .36, .002), "Weisswand", 0, (0, 0, -.25))
    rohr("Ring", [(.10 * math.cos(w), .11 * math.sin(w) - .04, .030) for w in (.35 + 5.6 * j / 11 for j in range(12))], .024, "Rosa"); 
    for s in (0, 1): w = .35 + 5.6 * s; drehteil("Zipfel", [(0, .02), (.006, .012), (.018, .0), (.024, -.012)], (.10 * math.cos(w), .11 * math.sin(w) - .04, .030), (math.sin(w) * (1 if s == 0 else -1), -math.cos(w) * (1 if s == 0 else -1), 0), "Rosa", 16); 
    for i in range(3): rohr("Wuerstchen", [(-.08 + i * .030, .10 + i * .036, .021), (-.01 + i * .022, .122 + i * .036, .021), (.07 + i * .012, .112 + i * .036, .021)], .0135, "Rot")


def milchkannen():
    """Zwei Kannen aus Blech mit Buegel"""
    for x, y, w in ((0, -.16, 0), (.04, .17, .7)):
        drehteil("Kanne", [(0, .60), (.075, .598), (.095, .585), (.098, .565), (.085, .56), (.082, .50), (.10, .47), (.150, .42), (.160, .39), (.160, .03), (.152, .008), (0, .006)], (x, y, 0), OBEN, "Alu", 40); drehteil("Knauf", [(0, .035), (.018, .030), (.020, .012), (.010, 0)], (x, y, .598), OBEN, "Alu", 18)
        for z in (.06, .37): drehteil("Reif", [(.160, z - .012), (.1655, z), (.160, z + .012)], (x, y, 0), OBEN, "Stahl", 40)
        for s in (-1, 1): p, q = x + s * .10 * math.cos(w), y + s * .10 * math.sin(w); a, b = x + s * .175 * math.cos(w), y + s * .175 * math.sin(w); rohr("Henkel", [(p, q, .52), (a, b, .53), (a, b, .44), (x + s * .15 * math.cos(w), y + s * .15 * math.sin(w), .41)], .010, "Stahl")


def eulenbrief():
    """Die Eulenmaske, daneben ein versiegelter Brief"""
    kasten("Tuch", (0, 0, .004), (.36, .52, .006), "Samt", .002, (0, 0, .12))
    vorher = set(bpy.data.objects); Q.maske(); neu = set(bpy.data.objects) - vorher; bpy.context.view_layer.update(); p = [o.matrix_world @ Vector(c) for o in neu for c in o.bound_box]; u, o_ = Vector(map(min, zip(*p))), Vector(map(max, zip(*p))); g = .26 / max(o_ - u); m = (u + o_) / 2
    M = A.Matrix.Translation((-.01, -.10, .10)) @ A.Euler((0, -.55, 0)).to_matrix().to_4x4() @ A.Matrix.Rotation(EULE, 4, "Z") @ A.Matrix.Scale(g, 4) @ A.Matrix.Translation(-m)
    for o in neu: o.matrix_world = M @ o.matrix_world
    kasten("Umschlag", (.03, .15, .011), (.15, .215, .005), "Weisswand", .001, (0, 0, .35)); drehteil("Siegel", [(0, .0085), (.010, .0080), (.013, .0092), (.017, .0060), (.018, .0036)], (.03, .15, .010), OBEN, "Rot", 22)


# --- Was Leute in der Hand tragen. Ursprung dort, wo die Hand zugreift, +X zeigt nach vorn, +Z nach oben.
def handkoffer():
    """Geschlossener Aktenkoffer, haengt am Griff"""
    kasten("Koffer", (0, 0, -.215), (.43, .115, .32), "Leder", .014); kasten("Fuge", (0, 0, -.215), (.434, .006, .324), "Dunkel", .012)
    for s in (-1, 1):
        kasten("Schloss", (s * .13, .008, -.052), (.040, .030, .012), "Messing", .003); kasten("Oese", (s * .062, 0, -.046), (.018, .020, .018), "Messing", .003)
        for z in (-.070, -.360): kasten("Ecke", (s * .204, 0, z), (.030, .121, .034), "Messing", .006)
    rohr("Griff", [(-.062, 0, -.044), (-.054, 0, -.012), (0, 0, -.002), (.054, 0, -.012), (.062, 0, -.044)], .0095, "Leder")
def handgeige():
    """Geigenkasten, haengt laengs am Griff"""
    def bau(): geigenkasten()
    vorher = set(bpy.data.objects); bau(); bpy.context.view_layer.update()
    M = A.Matrix.Translation((.03, .056, -.135)) @ A.Euler((math.radians(90), 0, 0)).to_matrix().to_4x4() @ A.Matrix.Rotation(math.radians(90), 4, "Z")
    for o in set(bpy.data.objects) - vorher: o.matrix_world = M @ o.matrix_world
def handumschlag():
    """Dicker Briefumschlag, liegt flach in den Fingern"""
    kasten("Umschlag", (.055, 0, .006), (.215, .112, .012), "Weisswand", .003); kasten("Lasche", (.012, 0, .0126), (.070, .108, .0012), "Papier", 0)
def handmappe():
    """Mappe mit Papieren"""
    kasten("Deckel", (.10, 0, .001), (.33, .24, .003), "Karton", .001); kasten("Deckel", (.10, 0, .019), (.33, .24, .003), "Karton", .001); kasten("Papier", (.106, .003, .010), (.315, .225, .014), "Papier", .001)
def handbuch(seiten=(-1, 1)):
    """Aufgeschlagenes Notizbuch. seiten: nur eine Haelfte, damit es sich im Spiel auf- und zuklappen laesst"""
    for s in seiten:
        kasten("Deckel", (0, s * .052, .002), (.150, .102, .004), "Leder", .001); kasten("Seite", (0, s * .050, .008), (.140, .094, .008), "Papier", .001)
        for i in range(8 if s < 0 else 5): kasten("Zeile", (-.054 + i * .015, s * .050 - .006 * (i % 3), .0124), (.0016, .074 - .012 * (i % 3), .0006), "Dunkel", 0)
def handschluessel():
    """Schluesselbund mit Anhaenger"""
    rohr("Ring", [(.017 * math.sin(w), 0, -.017 * math.cos(w) + .004) for w in (6.2832 * i / 16 for i in range(17))], .0016, "Chrom", weich=False)
    for i, w in enumerate((-.35, .05, .42)):
        x, z = math.sin(w), -math.cos(w); kasten("Schluessel", (x * .052, (i - 1) * .004, z * .052 - .008), (.009, .003, .060), "Chrom", .001, (0, -w, 0)); drehteil("Kopf", [(0, .002), (.014, .0015), (.015, 0)], (x * .024, (i - 1) * .004, z * .024 - .008), (0, 1, 0), "Dunkel" if i == 1 else "Messing", 16)
# Hutschachtel mit hohem Stuelpdeckel. Masse wie schachtel:: in Core/CallowaySzene.h. Ursprung mitten unter dem Boden.
SCHACHTEL = dict(r=.180, unten=.050, oben=.190)
def schachtelboden():
    """Flacher Boden, darin ein Kragen aus Pappe, auf dem der Hut liegt, und Seidenpapier"""
    r = SCHACHTEL["r"] - .006; drehteil("Boden", [(0, 0), (r, 0), (r, SCHACHTEL["unten"]), (r - .003, SCHACHTEL["unten"]), (r - .003, .004), (0, .004)], (0, 0, 0), OBEN, "Packpapier", 40)
    drehteil("Kragen", [(.072, .004), (.066, .062), (.063, .062), (.069, .004)], (0, 0, 0), OBEN, "Papier", 32)
    for i in range(26):
        w = i * 2.399; q = .088 + .068 * ((i * 7) % 11) / 11; kissen("Seide", (q * math.cos(w), q * math.sin(w), .016 + .004 * (i % 4)), (.052, .034, .026), "Papier", n=8, m=5)
def schachteldeckel():
    """Hoher Deckel mit rotem Band ueber Kreuz und Schleife. Er liegt in derselben Lage wie der Boden, also genau darauf"""
    r, u, o = SCHACHTEL["r"], .012, SCHACHTEL["oben"]; drehteil("Deckel", [(r - .003, u), (r, u), (r, o - .004), (r - .004, o), (0, o), (0, o - .004), (r - .004, o - .004), (r - .003, u)], (0, 0, 0), OBEN, "Packpapier", 40)
    drehteil("Kante", [(r + .0005, o - .030), (r + .0025, o - .029), (r + .0025, o - .003), (r - .003, o + .0015)], (0, 0, 0), OBEN, "Packpapier", 40)
    for quer in (0, 1):
        ort = lambda x, z: (0, x, z) if quer else (x, 0, z)
        for s in (-1, 1): kasten("Band", ort(s * (r + .0015), (u + o) / 2), (.030, .003, o - u) if quer else (.003, .030, o - u), "Band_Rot", .0008)
        kasten("Band", (0, 0, o + .0015), (.030, 2 * r + .006, .003) if quer else (2 * r + .006, .030, .003), "Band_Rot", .0008)
    z = o + .003
    for s in (-1, 1):
        for d in (-.008, 0, .008): rohr("Schleife", [(d, 0, z + .004), (d + .014, s * .030, z + .030), (d + .004, s * .066, z + .026), (d - .008, s * .044, z + .008), (d, 0, z + .004)], .0055, "Band_Rot")
        rohr("Ende", [(0, 0, z + .004), (.036, s * .024, z + .006), (.076, s * .046, z + .004)], .005, "Band_Rot")
    kissen("Knoten", (0, 0, z + .008), (.026, .022, .018), "Band_Rot", n=12, m=8)
def handpaket():
    """Dasselbe Geschenk geschlossen, so traegt man es mit beiden Haenden"""
    schachtelboden(); schachteldeckel()
def handschirm():
    """Zusammengeklappter Regenschirm. Die Faust haelt den Griff bei null, der Stock zeigt nach unten"""
    r = .030; rohr("Griff", [(0, 0, -.085), (0, 0, -.03), (0, 0, .03)] + [(r - r * math.cos(w), 0, .03 + r * math.sin(w)) for w in (math.pi * i / 9 for i in range(1, 10))] + [(2 * r, 0, .012)], .0125, "Edelholz")
    drehteil("Huelse", [(.0130, -.078), (.0145, -.080), (.0145, -.098), (.0100, -.102)], (0, 0, 0), OBEN, "Messing", 16)
    n, e, f = 24, [], []; hoch = [(-.098, .011), (-.135, .034), (-.20, .038), (-.40, .031), (-.58, .020), (-.70, .009), (-.715, .006)]
    for z, w in hoch:
        for i in range(n): a = math.tau * i / n; q = w * (1 + .16 * math.cos(8 * a + z * 5)); e.append((q * math.cos(a), q * math.sin(a), z))
    for j in range(len(hoch) - 1): f += [(j * n + i, j * n + (i + 1) % n, (j + 1) * n + (i + 1) % n, (j + 1) * n + i) for i in range(n)]
    netz("Tuch", e, [q[::-1] for q in f], ["Schirmtuch"]); drehteil("Riemen", [(.0405, -.300), (.0410, -.302), (.0410, -.322), (.0395, -.324)], (0, 0, 0), OBEN, "Dunkel", 24); drehteil("Spitze", [(.0065, -.700), (.0060, -.765), (.0030, -.775), (0, -.776)], (0, 0, 0), OBEN, "Stahl", 12)
def handkiste():
    """Kiste, die ein Mann allein tragen kann. Ursprung mitten unter dem Boden, lang quer zur Laufrichtung"""
    b, l, h = .44, .32, .27
    kasten("Innen", (0, 0, h / 2), (l - .03, b - .03, h - .02), "Dunkel", 0)
    for k in range(4):
        z = .034 + k * .0665
        for s in (-1, 1): kasten("Brett", (s * (l / 2 - .007), 0, z), (.014, b, .060), "Kistenholz", .003); kasten("Brett", (0, s * (b / 2 - .007), z), (l - .030, .014, .060), "Kistenholz", .003)
    for k in range(5): kasten("Deckel", (-l / 2 + .032 + k * .064, 0, h + .004), (.058, b, .012), "Kistenholz", .003)
    for s in (-1, 1):
        for q in (-1, 1): kasten("Leiste", (s * (l / 2 + .006), q * (b / 2 - .035), h / 2), (.012, .045, h), "Kistenholz", .003)
        kasten("Griffloch", (0, s * (b / 2 + .0005), h * .72), (.095, .003, .028), "Dunkel", 0)

TEILE = {"HandKoffer": handkoffer, "HandGeige": handgeige, "HandUmschlag": handumschlag, "HandMappe": handmappe, "HandBuch": handbuch, "BuchLinks": lambda: handbuch((-1,)), "BuchRechts": lambda: handbuch((1,)), "HandSchluessel": handschluessel, "HandKiste": handkiste, "HandPaket": handpaket, "Schachtelboden": schachtelboden, "Schachteldeckel": schachteldeckel, "HandSchirm": handschirm, "Geldkoffer": geldkoffer, "Geldtasche": geldtasche, "Geldkassette": geldkassette, "Holzkiste": holzkiste, "Akten": akten, "Buecher": buecher, "Kleider": kleider, "Bauplan": rollen, "Druckplatten": platten, "Einladungen": umschlaege, "Spaten": spaten, "Sicherungen": sicherungen,
         "Arznei": arznei, "Ladung": ladung, "Schluessel": schluessel, "Torte": torte, "Anker": anker, "Geigenkasten": geigenkasten, "Wurst": wurst, "Milchkannen": milchkannen, "Eulenmaske": eulenbrief}

if __name__ == "__main__":
    bpy.ops.wm.read_factory_settings(use_empty=True); ordner = os.path.abspath(sys.argv[1]); nur = [a for a in sys.argv[2:] if a in TEILE]
    for name in nur or TEILE:
        A.MAT.clear(); TEILE[name](); o = zusammen("SM_Beute_" + name, blech=False); print("##", name, len(o.data.polygons), [round(x, 2) for x in o.dimensions], sorted(m.name for m in o.data.materials))
        if "bild" in sys.argv: Q.schnappschuss(o, f"{ordner}/{name}.png")
        ausgeben(o, ordner); bpy.context.scene.unit_settings.scale_length = 1
        for x in list(bpy.data.objects): bpy.data.objects.remove(x)
        for x in list(bpy.data.materials): bpy.data.materials.remove(x)
