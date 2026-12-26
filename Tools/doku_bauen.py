#!/usr/bin/env python3
"""Baut Doku/The-Calloway-Handbuch.docx (mit Bildern und Grafiken) aus ANLEITUNG.txt und den Bildern in Doku/Bilder."""
import os, re, shutil, subprocess, sys, tempfile
from docx import Document
from docx.enum.text import WD_ALIGN_PARAGRAPH
from docx.shared import Cm, Pt, RGBColor
from PIL import Image, ImageDraw, ImageFont

W = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
B = os.path.join(W, "Doku", "Bilder")
NAMEN = {"Hauptstory": "Hauptgeschichte", "Bezirkskriege": "Bezirkskriege", "Einzelauftraege": "Aufträge", "Bodyguard-Geschichten": "Leibwächter", "Geschaefte": "Geschäfte",
         "Kopfgelder": "Kopfgelder", "Kurierfahrten": "Kurierfahrten", "Grosse Coups": "Coups", "Strassenrennen": "Straßenrennen", "Kampfabende": "Kampfabende", "Bekannte": "Bekannte", "120 Buchseiten": "Buchseiten"}


def komma(x):
    return ("%.1f" % x).replace(".", ",")


def spielzeit():
    """Baut den Spielkern, laesst den Test "zeit" laufen und liest die Stunden daraus. So stimmt die Grafik immer mit der Simulation ueberein."""
    if not shutil.which("g++"):
        sys.exit("g++ fehlt: Die Spielzeit-Grafik kommt aus der Simulation des Spielkerns.")
    with tempfile.TemporaryDirectory() as t:
        kern = os.path.join(W, "Source", "TheCalloway", "Core"); prog = os.path.join(t, "test")
        subprocess.run(["g++", "-std=c++20", "-O1", "-I" + kern, os.path.join(kern, "CallowayCore.cpp"), os.path.join(kern, "CallowayStadt.cpp"), os.path.join(kern, "CallowayHandy.cpp"), os.path.join(kern, "CallowayFilm.cpp"), os.path.join(W, "Tests", "core_test.cpp"), "-o", prog], check=True)
        text = subprocess.run([prog, "zeit"], check=True, capture_output=True, text=True, cwd=W).stdout
        grafik_stadtplan(os.path.join(B, "stadtplan.png"), subprocess.run([prog, "karte"], check=True, capture_output=True, text=True, cwd=W).stdout)
    teile, gesamt = [], 0.0
    for name, wert in re.findall(r"^  (\S[^:,]*?) +([\d.]+) h$", text, re.M):
        if name == "GESAMT":
            gesamt = float(wert)
        elif name in NAMEN:
            teile.append((NAMEN[name], float(wert)))
        else:
            sys.exit("Unbekannte Zeile in der Simulation: %s (in NAMEN ergaenzen)" % name)
    nur_story = float(re.search(r"Nur der Story nach .*?: ([\d.]+) h", text).group(1))
    if len(teile) < 5 or gesamt <= 0:
        sys.exit("Die Ausgabe der Simulation passt nicht:\n" + text)
    return sorted(teile, key=lambda t: -t[1]), gesamt, nur_story


def schrift(groesse, fett=False):
    for pfad in ("/usr/share/fonts/truetype/dejavu/DejaVuSans%s.ttf" % ("-Bold" if fett else ""), "C:/Windows/Fonts/%s.ttf" % ("arialbd" if fett else "arial")):
        if os.path.exists(pfad):
            return ImageFont.truetype(pfad, groesse)
    return ImageFont.load_default()


def grafik_spielzeit(pfad, zeit, gesamt):
    b, h, links = 1400, 70 + 54 * len(zeit) + 80, 300
    bild = Image.new("RGB", (b, h), (16, 18, 26)); d = ImageDraw.Draw(bild)
    d.text((40, 22), "Simulierte Spielzeit: %s Stunden" % komma(gesamt), font=schrift(30, True), fill=(230, 200, 120))
    laengste = max(w for _, w in zeit) * 1.05
    for i, (name, wert) in enumerate(zeit):
        y = 86 + 54 * i
        d.text((40, y + 6), name, font=schrift(24), fill=(225, 225, 230))
        d.rounded_rectangle((links, y, links + int(wert / laengste * (b - links - 160)), y + 38), 6, fill=(201, 162, 75))
        d.text((links + int(wert / laengste * (b - links - 160)) + 14, y + 6), komma(wert) + " h", font=schrift(24, True), fill=(255, 255, 255))
    d.text((40, h - 52), "Rechnung mit einem Spieler, der nie sucht und nie stirbt. Gemessen wird erst im fertigen Spiel.", font=schrift(24), fill=(190, 194, 206))
    bild.save(pfad)


def grafik_stadtplan(pfad, daten):
    """Zeichnet Port Halden aus den echten Spieldaten: Bezirke, eigene Laeden (nummeriert) und Verstecke."""
    z = [k.split(" ", 1) for k in daten.splitlines()]; feld = [[int(n) for n in w.split()] for a, w in z if a == "feld"]; namen = [w for a, w in z if a == "bezirk"]
    punkte = lambda art: [(int(p[0]), int(p[1]), p[2] if len(p) > 2 else "") for p in (w.split(" ", 2) for a, w in z if a == art)]
    g, rand, kopf = 34, 40, 90; nx, ny = len(feld[0]), len(feld); links = rand + nx * g + 40; laeden, verstecke, clubs, wohnungen = punkte("laden"), punkte("versteck"), punkte("club"), punkte("wohnung")
    b, h = links + 470, kopf + max(ny * g, 32 * (len(laeden) + 5)) + 40
    bild = Image.new("RGB", (b, h), (16, 18, 26)); d = ImageDraw.Draw(bild)
    d.text((rand, 26), "Port Halden: %d Läden, %d Verstecke, %d Clubs, %d Wohnungen" % tuple(map(len, (laeden, verstecke, clubs, wohnungen))), font=schrift(30, True), fill=(230, 200, 120))
    mitte = {}
    for y in range(ny):
        for x in range(nx):
            n = feld[y][x]; hell = 38 + 13 * ((n % 4 + n // 4) % 2); mitte.setdefault(n, []).append((x, y))
            d.rectangle((rand + x * g + 2, kopf + y * g + 2, rand + (x + 1) * g - 3, kopf + (y + 1) * g - 3), fill=(hell - 6, hell, hell + 18))
    for x, y, _ in punkte("ort"): d.rectangle((rand + x * g + 9, kopf + y * g + 9, rand + (x + 1) * g - 10, kopf + (y + 1) * g - 10), fill=(110, 116, 136))
    for x, y, _ in verstecke: d.rectangle((rand + x * g + 4, kopf + y * g + 4, rand + (x + 1) * g - 5, kopf + (y + 1) * g - 5), outline=(222, 72, 92), width=4)
    for liste, farbe in ((clubs, (190, 80, 230)), (wohnungen, (70, 190, 170))):
        for x, y, _ in liste: d.rounded_rectangle((rand + x * g + 6, kopf + y * g + 6, rand + (x + 1) * g - 7, kopf + (y + 1) * g - 7), 6, fill=farbe)
    for n, f in mitte.items():
        x, y = min(p[0] for p in f), min(p[1] for p in f); d.text((rand + x * g + 6, kopf + y * g + 6), namen[n], font=schrift(19, True), fill=(235, 236, 242), stroke_width=3, stroke_fill=(16, 18, 26))
    for i, (x, y, name) in enumerate(laeden, 1):
        mx, my = rand + x * g + g // 2, kopf + y * g + g // 2; d.ellipse((mx - 15, my - 15, mx + 15, my + 15), fill=(201, 162, 75)); d.text((mx, my), str(i), font=schrift(17, True), fill=(16, 18, 26), anchor="mm")
        ly = kopf + 32 * (i - 1) + 14; d.ellipse((links, ly - 13, links + 26, ly + 13), fill=(201, 162, 75)); d.text((links + 13, ly), str(i), font=schrift(15, True), fill=(16, 18, 26), anchor="mm"); d.text((links + 38, ly), name, font=schrift(20), fill=(225, 225, 230), anchor="lm")
    ly = kopf + 32 * len(laeden) + 26; d.rectangle((links, ly - 12, links + 24, ly + 12), outline=(222, 72, 92), width=4); d.text((links + 38, ly), "Versteck", font=schrift(20), fill=(225, 225, 230), anchor="lm")
    d.rectangle((links + 5, ly + 25, links + 19, ly + 39), fill=(110, 116, 136)); d.text((links + 38, ly + 32), "Ort oder Geschäft", font=schrift(20), fill=(225, 225, 230), anchor="lm")
    for i, (name, farbe) in enumerate((("Club", (190, 80, 230)), ("Wohnung", (70, 190, 170)))): d.rounded_rectangle((links + 2, ly + 54 + 32 * i, links + 22, ly + 74 + 32 * i), 6, fill=farbe); d.text((links + 38, ly + 64 + 32 * i), name, font=schrift(20), fill=(225, 225, 230), anchor="lm")
    bild.save(pfad)


def grafik_ablauf(pfad):
    schritte = [("1", "Einrichten.bat", "einmal, 5-15 Min."), ("2", "Starten.bat", "spielen"), ("3", "Menschen.bat", "echte Menschen"), ("4", "Stimmen.bat", "Sprache"), ("5", "Update.bat", "neue Version")]
    b, h = 1400, 250
    bild = Image.new("RGB", (b, h), (16, 18, 26)); d = ImageDraw.Draw(bild); breite = (b - 60) // len(schritte)
    for i, (nr, name, text) in enumerate(schritte):
        x = 30 + i * breite
        d.rounded_rectangle((x + 8, 40, x + breite - 8, 210), 14, fill=(30, 34, 48), outline=(201, 162, 75), width=3)
        d.ellipse((x + 22, 54, x + 70, 102), fill=(201, 162, 75)); d.text((x + 38, 62), nr, font=schrift(28, True), fill=(16, 18, 26))
        d.text((x + 24, 118), name, font=schrift(25, True), fill=(255, 255, 255)); d.text((x + 24, 160), text, font=schrift(21), fill=(170, 175, 190))
    bild.save(pfad)


def spalten(zeilen):
    """Spaltenanfaenge: Stellen, an denen in einer Zeile nach mindestens drei Leerzeichen etwas beginnt und in allen anderen ein Leerzeichen davor steht."""
    kandidaten = {m.end() for z in zeilen for m in re.finditer(r" {3,}(?=\S)", z)}
    return [0] + sorted(k for k in kandidaten if all(len(z) <= k or z[k - 1] == " " for z in zeilen))


def tabelle(doc, zeilen):
    anf = spalten(zeilen); tab = doc.add_table(rows=len(zeilen), cols=len(anf)); tab.style = "Table Grid"
    for r, z in enumerate(zeilen):
        for c, a in enumerate(anf):
            text = z[a:anf[c + 1] if c + 1 < len(anf) else None].strip().removeprefix("-> ")
            lauf = tab.cell(r, c).paragraphs[0].add_run(text); lauf.font.size = Pt(10); lauf.bold = c % 2 == 0
    doc.add_paragraph().paragraph_format.space_after = Pt(2)


def main():
    zeit, gesamt, nur_story = spielzeit()
    grafik_spielzeit(os.path.join(B, "spielzeit.png"), zeit, gesamt); grafik_ablauf(os.path.join(B, "ablauf.png"))
    doc = Document()
    stil = doc.styles["Normal"]; stil.font.name = "Calibri"; stil.font.size = Pt(11)
    for s in doc.sections:
        s.left_margin = s.right_margin = Cm(2); s.top_margin = s.bottom_margin = Cm(1.8)

    def bild(name, breite=17.0, text=None):
        pfad = os.path.join(B, name)
        if not os.path.exists(pfad):
            return
        doc.add_picture(pfad, width=Cm(breite)); doc.paragraphs[-1].alignment = WD_ALIGN_PARAGRAPH.CENTER
        if text:
            p = doc.add_paragraph(text); p.alignment = WD_ALIGN_PARAGRAPH.CENTER; p.runs[0].italic = True; p.runs[0].font.size = Pt(9); p.runs[0].font.color.rgb = RGBColor(110, 110, 110)

    t = doc.add_heading("THE CALLOWAY", 0); t.alignment = WD_ALIGN_PARAGRAPH.CENTER
    p = doc.add_paragraph("Handbuch. Gangsterboss-Story-Game in Unreal Engine 5."); p.alignment = WD_ALIGN_PARAGRAPH.CENTER
    bild("strasse.jpg", 16.5, "Port Halden bei Nacht (Konzeptbild)")
    doc.add_heading("Die Hauptfigur", 1)
    bild("lucian.jpg", 14.5, "Lucian Calloway am Bahnhof von Port Halden. Konzeptbild aus einem KI-Bildgenerator, keine Aufnahme aus dem Spiel. Im Spiel trägt er denselben Anzug und Hut als eigenes 3D-Modell.")
    bild("autos_vorschau.jpg", 14, "Die sieben Wagen, eigene Entwürfe im Stil von 2015. In Blender gerendert, keine Aufnahme aus dem Spiel.")
    bild("einsteigen_vorschau.jpg", 16, "Einsteigen, am Steuer telefonieren, aus dem Wagen schießen. In Blender gerendert, keine Aufnahme aus dem Spiel.")
    bild("modelle.jpg", 15.5, "Eigene Modelle: Straßenmöbel, Hüte und Waffen. In Blender gerendert, keine Aufnahme aus dem Spiel.")
    doc.add_heading("In fünf Schritten", 1); bild("ablauf.png", 17)

    i = 0
    quell = open(os.path.join(W, "ANLEITUNG.txt"), encoding="utf-8").read().split("\n")[3:]
    while i < len(quell):
        zeile = quell[i]
        if zeile.startswith("Verfasst mit Claude"):
            break
        if i + 1 < len(quell) and re.fullmatch(r"-{4,}", quell[i + 1].strip()):
            doc.add_heading(zeile.strip(), 1); i += 2
            if zeile.startswith("Worum es geht"):
                bild("schuldbuch.jpg", 15, "Das Schuldbuch: 120 Seiten zum Sammeln")
            if zeile.startswith("Offene Stadt"):
                bild("Spiel/29_skyline.jpg", 16, "Die Skyline bei Nacht. Echte Spielaufnahme vom 26.12.2026")
                bild("himmel_haeuser_karte_vorschau.jpg", 16, "Gebogene Stadt mit Parks und Ufer, Handykarte und Navi. Vorschau aus den Materialien des Spiels, keine Aufnahme aus dem Spiel")
                bild("bruecke_vorschau.jpg", 15, "Die Westbrücke bei Tag und Nacht. Vorschau, keine Aufnahme aus dem Spiel")
                bild("wahrzeichen_vorschau.jpg", 16, "Stahlwerk, Kraftwerk, Werft und Bahnhof. In Blender gerendert, keine Aufnahme aus dem Spiel")
                bild("stadtplan.png", 17, "Port Halden mit allen Läden und Verstecken, gezeichnet aus den Spieldaten")
            if zeile.startswith("Handy, Wohnungen"):
                bild("handy.jpg", 17, "Chats, Hafenblick, Radio und Immobilien. Nachgebaute Vorschau mit den echten Texten, keine Spielaufnahme")
                bild("icons.jpg", 13, "Die App-Icons des Telefons. In Blender gerendert, keine Aufnahme aus dem Spiel")
                bild("telefon_haltung_vorschau.jpg", 16, "So hält Lucian das Telefon, vor dem Gesicht und am Ohr. Vorschau aus Blender, keine Aufnahme aus dem Spiel")
                bild("pflaster_vorschau.jpg", 15, "Kopfsteinpflaster, Gehweg, Rinne und nasser Asphalt. Vorschau der Shader, keine Aufnahme aus dem Spiel")
                bild("haare_vorschau.jpg", 15, "Neue Frisuren. Links oben das alte echte Spielbild, der Rest ist eine Vorschau aus Blender")
                bild("hut_vorschau.jpg", 16, "Lucian nimmt den Hut vorn an der Krempe ab. In Blender gerendert, keine Spielaufnahme")
                bild("koerper_vorschau.jpg", 16, "Entspannt stehen, getroffen werden, zuschlagen, zielen. Vorschau aus Blender, keine Aufnahme aus dem Spiel")
                bild("mund_vorschau.jpg", 14, "Lucian spricht: Mund und Zähne. Vorschau aus Blender, keine Aufnahme aus dem Spiel")
            if zeile.startswith("Launcher"):
                bild("setup.jpg", 13, "Das Setup lädt den Launcher und zeigt Tempo und Restzeit")
                bild("launcher.jpg", 16, "Der Launcher mit großem Startknopf und Neuigkeiten")
            if zeile.startswith("Stadt in Kinoqualität"):
                bild("penthouse.jpg", 15, "Ziel der Reise: das Penthouse über der Stadt (Konzeptbild)")
            continue
        block = i
        while block < len(quell) and re.search(r"\S {3,}\S", quell[block]) and not quell[block].startswith(" "):
            block += 1
        if block - i >= 2:                      # mehrere Zeilen in Spalten: echte Tabelle statt Leerzeichen
            tabelle(doc, quell[i:block]); i = block; continue
        start = re.fullmatch(r" {4}(\S+\.bat) {3,}(.*?)\s*", zeile)
        if start:                               # Datei zum Doppelklicken
            p = doc.add_paragraph(); r = p.add_run(start.group(1)); r.bold = True; r.font.color.rgb = RGBColor(139, 30, 45); p.add_run(" " + start.group(2)); p.paragraph_format.space_after = Pt(4)
        elif zeile.strip():
            fest = zeile.startswith("    ")
            p = doc.add_paragraph(); r = p.add_run(zeile.rstrip()); p.paragraph_format.space_after = Pt(1 if fest else 4)
            if fest:
                r.font.name = "Consolas"; r.font.size = Pt(9)
        i += 1
    doc.add_heading("Wie lange spielt man?", 1); bild("spielzeit.png", 16.5)
    doc.add_paragraph("Die Hauptgeschichte mit den Bezirken, die sie verlangt, dauert rund %s Stunden. Wer alles macht, kommt auf %s." % (komma(nur_story), komma(gesamt)))
    p = doc.add_paragraph("Verfasst mit Claude 🤖"); p.alignment = WD_ALIGN_PARAGRAPH.CENTER
    ziel = os.path.join(W, "Doku", "The-Calloway-Handbuch.docx"); doc.save(ziel); print("geschrieben:", ziel)


if __name__ == "__main__":
    main()
