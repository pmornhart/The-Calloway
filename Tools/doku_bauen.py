#!/usr/bin/env python3
"""Baut Doku/The-Calloway-Handbuch.docx (mit Bildern und Grafiken) aus ANLEITUNG.txt und den Bildern in Doku/Bilder."""
import glob, math, os, re, shutil, subprocess, sys, tempfile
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
        subprocess.run(["g++", "-std=c++20", "-O1", "-I" + kern, *sorted(glob.glob(os.path.join(kern, "*.cpp"))), os.path.join(W, "Tests", "core_test.cpp"), "-o", prog], check=True)
        text = subprocess.run([prog, "zeit"], check=True, capture_output=True, text=True, cwd=W).stdout
        grafik_stadtplan(os.path.join(B, "stadtplan.jpg"), subprocess.run([prog, "karte"], check=True, capture_output=True, text=True, cwd=W).stdout)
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
    """Gemalte Karte aus dem Spiel (Tools/karte_bauen.py) mit nummerierten Laeden, Verstecken, Clubs und Wohnungen. Orte in Metern der echten Stadt."""
    z = [k.split(" ", 1) for k in daten.splitlines()]; rahmen = [float(w) for w in next(w for a, w in z if a == "bild").split()]  # Mitte X, Mitte Y, Kantenlaenge
    seite, kopf, links = 1500, 80, 1540; karte = Image.open(os.path.join(W, "Rohdaten", "Bilder", "Karte_Plan.jpg")).convert("RGB").resize((seite, seite), Image.LANCZOS)
    punkte = {a: [] for a in ("laden", "versteck", "club", "wohnung")}
    for a, w in z:
        if a in punkte:
            x, y, name = w.split(" ", 2); punkte[a].append(((float(x) - rahmen[0]) / rahmen[2] * seite + seite / 2, (float(y) - rahmen[1]) / rahmen[2] * seite + seite / 2 + kopf, name))
    laeden = punkte["laden"]; bild = Image.new("RGB", (links + 420, seite + kopf), (16, 18, 26)); bild.paste(karte, (0, kopf)); d = ImageDraw.Draw(bild)
    d.text((30, 22), "Port Halden: %d Läden, %d Verstecke, %d Clubs, %d Wohnungen" % tuple(len(punkte[a]) for a in ("laden", "versteck", "club", "wohnung")), font=schrift(32, True), fill=(230, 200, 120))
    farben = (("Versteck", "versteck", (222, 72, 92)), ("Club", "club", (190, 80, 230)), ("Wohnung", "wohnung", (70, 190, 170)))
    for _, a, farbe in farben:
        for x, y, _n in punkte[a]: d.rectangle((x - 9, y - 9, x + 9, y + 9), fill=farbe, outline=(16, 18, 26), width=2)
    # Liegen Laeden dicht beieinander, ruecken die Nummern auseinander und zeigen mit einem Strich auf ihre Stelle
    stellen = [[x, y] for x, y, _n in laeden]
    for _ in range(200):
        for i, p in enumerate(stellen):
            for q in stellen[i + 1:]:
                dx, dy = q[0] - p[0], q[1] - p[1]; weit = math.hypot(dx, dy)
                if weit < 31: k = (31 - weit) / 2; ux, uy = (dx / weit, dy / weit) if weit > .01 else (1, 0); p[0] -= ux * k; p[1] -= uy * k; q[0] += ux * k; q[1] += uy * k
    for (x, y, _n), (mx, my) in zip(laeden, stellen): d.line((x, y, mx, my), fill=(201, 162, 75), width=3)
    for i, ((_x, _y, name), (mx, my)) in enumerate(zip(laeden, stellen), 1):
        d.ellipse((mx - 14, my - 14, mx + 14, my + 14), fill=(201, 162, 75), outline=(16, 18, 26), width=2); d.text((mx, my), str(i), font=schrift(16, True), fill=(16, 18, 26), anchor="mm")
        ly = kopf + 40 * (i - 1) + 24; d.ellipse((links, ly - 14, links + 28, ly + 14), fill=(201, 162, 75)); d.text((links + 14, ly), str(i), font=schrift(16, True), fill=(16, 18, 26), anchor="mm"); d.text((links + 42, ly), name, font=schrift(20), fill=(225, 225, 230), anchor="lm")
    for i, (name, _a, farbe) in enumerate(farben): ly = kopf + 40 * len(laeden) + 44 + 34 * i; d.rectangle((links + 5, ly - 9, links + 23, ly + 9), fill=farbe); d.text((links + 42, ly), name, font=schrift(20), fill=(225, 225, 230), anchor="lm")
    bild.save(pfad, quality=86)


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
                bild("stadtplan.jpg", 17, "Port Halden mit allen Läden, Verstecken, Clubs und Wohnungen, gemalt aus den Spieldaten")
                bild("laeden_aussen_vorschau.jpg", 17, "Jeder Laden hat sein eigenes Haus. In Blender gerendert, keine Aufnahme aus dem Spiel")
                bild("laeden_innen_vorschau.jpg", 17, "Innen: zum Hineingehen und Einkaufen. In Blender gerendert, keine Aufnahme aus dem Spiel")
            if zeile.startswith("Handy, Wohnungen"):
                bild("handy.jpg", 17, "Chats, Hafenblick, Radio und Immobilien. Nachgebaute Vorschau mit den echten Texten, keine Spielaufnahme")
                bild("icons.jpg", 13, "Die App-Icons des Telefons. In Blender gerendert, keine Aufnahme aus dem Spiel")
                bild("telefon_haltung_vorschau.jpg", 16, "So hält Lucian das Telefon, vor dem Gesicht und am Ohr. Vorschau aus Blender, keine Aufnahme aus dem Spiel")
                bild("pflaster_vorschau.jpg", 15, "Kopfsteinpflaster, Gehweg, Rinne und nasser Asphalt. Vorschau der Shader, keine Aufnahme aus dem Spiel")
                bild("haare_vorschau.jpg", 15, "Neue Gesichter und Haare. Links oben das alte echte Spielbild, der Rest ist eine Vorschau aus Blender, keine Spielaufnahme")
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
