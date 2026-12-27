#!/usr/bin/env python3
"""Baut aus Story/*.txt die C++-Tabelle Core/StoryData.inl und die Sprecherliste Story/stimmen.json.
Umlaute werden als Oktal-Escapes geschrieben, damit jeder Windows-Compiler sie richtig liest."""
import json, re, sys, hashlib
from pathlib import Path
sys.path.insert(0, str(Path(__file__).resolve().parent))
import filme_bauen
ROOT = Path(__file__).resolve().parent.parent
FILME = {}  # Kennung: Filmszene aus Story/filme.txt
ORTE, LAGE = [], ["villen", "galerie", "oper", "speicher", "theater", "altstadt", "turm", "hafen", "kessel", "bahnhof", "casino", "kanal"]
# Je Schritt im Kampf um einen Bezirk mehrere Ablaeufe, damit sich die zwoelf Bezirke verschieden spielen. Der Kern (Kurier: Verfolgung, Unter Schutz: halten, Lager: einsammeln) bleibt.
PHASEN = [("Erste Spur", ["g:1 w:30 f:6 c:2 g:2 f:5", "g:1 w:40 g:2 c:3", "g:1 c:2 w:25 h", "g:2 w:30 r:1 f:7 c:2"]),
          ("Der Kurier", ["g:2 h f:5 c:3 r:0", "g:2 w:30 h c:3 r:0", "r:2 h h c:2", "g:1 c:2 h f:6 r:0"]),
          ("Unter Schutz", ["g:A d:60 h g:1 f:7", "r:A f:5 d:70", "g:A w:25 d:60 r:1 f:6", "g:A d:45 r:1 d:45"]),
          ("Das Lager", ["g:B w:30 f:9 c:5 d:40", "g:B w:45 c:5 h", "r:B f:8 c:4 d:45", "g:B f:6 c:3 f:6 c:3"]),
          ("Die Antwort", ["g:0 f:7 r:2 d:55 h", "r:0 d:60 r:2 f:7", "g:0 w:25 h f:7 r:2", "r:2 f:6 r:0 f:7 h"]),
          ("Der Überläufer", ["g:2 w:25 f:7 h r:1 d:40", "g:2 w:40 r:1 d:50", "g:2 w:30 h r:1 c:2", "r:2 f:7 r:1 d:45 h"]),
          ("Alle Mann", ["g:0 f:8 g:1 f:8 g:B f:8 c:3", "g:0 f:8 h g:B f:10 c:3", "r:1 f:8 d:60 g:B f:9 c:3", "g:0 d:50 g:1 f:9 r:B f:9"])]
GANGS = ["kraehen", "saal", "maskierte"]
BANDEN = ["Krähen", "Saal-Syndikat", "Maskierte"]
KLASSEN = ["leibwaechter", "scharfschuetze", "schlaeger", "sanitaeter"]
# Was beim Einsammeln daliegt (Modelle aus Tools/beute_bauen.py, Reihenfolge wie kBeute in CallowayCore.h). Das erste passende Wort im Ziel gewinnt.
BEUTE = [("Geldkoffer", "Wettgeld|Beute|gehört|Jetons|Schmuck"), ("Geldtasche", "Geldtasche"), ("Geldkassette", "kasse|Kasse"), ("Eulenmaske", "Eulenmaske|Requisiten"), ("Einladungen", "Einladung|Zugangskarten|Erpresser|gezinkte"),
         ("Buecher", "Notizb|Tageb|Zeitungsb|Notenbl"), ("Kleider", "Anz[üu]ge"), ("Bauplan", "Turmplan|Leinw"), ("Druckplatten", "Druckplatten"), ("Spaten", "Grab"), ("Sicherungen", "Sicherungen|Ventile|Uhrwerke|Zugbauteile"), ("Arznei", "Medikamente"),
         ("Ladung", "Spreng"), ("Schluessel", "[Ss]chlüssel"), ("Torte", "Kuchen"), ("Anker", "Anker"), ("Geigenkasten", "Geigenkasten"), ("Wurst", "Wurst"), ("Milchkannen", "Kannen"),
         ("Akten", "brief|papiere|Seite des|vertrag|Pläne|Wichtige"), ("Holzkiste", "")]
def beute(ziel): return next(i for i, (_, w) in enumerate(BEUTE) if re.search(w, ziel))
ARTEN = ["Goto", "Talk", "Call", "Fight", "Collect", "Defend", "Race", "Watch", "Chase", "Enter", "Sit", "Ride", "Film"]  # Reihenfolge wie EStep
def lohn(bezirk, mal): return max(5, round(45 * 1.42 ** bezirk * mal / 5) * 5)  # Lucian faengt arm an: in der Altstadt gibt es Kleingeld, am Turm richtiges Geld
EFF = ["money", "respect", "loyal", "falk"]

def fehler(nr, text): sys.exit(f"story.txt Zeile {nr}: {text}")

def parse(text, mehr=0):
    """mehr: so viele Felder haben @mission-Zeilen zusaetzlich (Straenge: nach; Strasse: Wer, Aussehen, Bezirk)."""
    kapitel, missionen, mission, schritt, wahl = [], [], None, None, None
    for nr, roh in enumerate(text.splitlines(), 1):
        z = roh.strip()
        if not z or z.startswith("#"): continue
        bed = ""
        m = re.match(r"\[(!?\w+)\]\s*(.*)", z)
        if m: bed, z = m.groups()
        t = [x.strip() for x in z.split("|")]
        if z.startswith("@chapter"):
            kapitel.append((t[1], int(t[2]))); continue
        if z.startswith("@mission"):
            if len(t) != 5 + mehr: fehler(nr, f"Mission braucht {5 + mehr} Felder")
            mission = dict(id=t[0].split()[1], titel=t[1], geld=int(t[2]), respekt=int(t[3]), kurz=t[4], kapitel=len(kapitel), schritte=[], sms=[], own=[], guard=None, mehr=t[5:])
            missionen.append(mission); schritt = wahl = None; continue
        if mission is None: fehler(nr, "Text vor der ersten Mission")
        w = t[0].split()
        ziel = t[1] if len(t) > 1 else ""
        def neu(art, **k):
            s = dict(art=art, ziel=ziel, bed=bed, ort=-1, n=0, gang=0, wer="", zeilen=[], wahl=[]); s.update(k); mission["schritte"].append(s); return s
        if w[0] == "goto" and len(w) == 2:
            if w[1] not in ORTE: fehler(nr, f"Ort {w[1]} unbekannt")
            schritt = neu("Goto", ort=ORTE.index(w[1])); wahl = None
        elif w[0] == "race" and len(w) == 2:
            if w[1] not in ORTE: fehler(nr, f"Ort {w[1]} unbekannt")
            schritt = neu("Race", ort=ORTE.index(w[1])); wahl = None
        elif w[0] == "enter" and len(w) == 2:
            if w[1] not in ORTE: fehler(nr, f"Ort {w[1]} unbekannt")
            schritt = neu("Enter", ort=ORTE.index(w[1]), wer=t[2] if len(t) > 2 else ""); wahl = None
        elif w[0] == "sit" and (len(w) == 2 or w[2:] == ["oben"]): schritt = neu("Sit", n=int(w[1]), gang=len(w) - 2); wahl = None
        elif w[0] == "film" and len(w) == 2:
            if w[1] not in FILME: fehler(nr, f"Film {w[1]} steht nicht in filme.txt")
            x = FILME[w[1]]; x["benutzt"] = True; ziel = x["titel"]; neu("Film", wer=w[1], zeilen=[dict(l) for l in x["zeilen"]]); schritt = wahl = None
        elif w[0] == "ride" and len(t) == 3:
            if t[1] not in ORTE: fehler(nr, f"Ort {t[1]} unbekannt")
            ziel = t[2]; schritt = neu("Ride", wer=t[0].split(" ", 1)[1], ort=ORTE.index(t[1])); wahl = None
        elif w[0] == "rest" and len(w) == 2: mission["pause"] = int(w[1])
        elif w[0] == "start" and len(w) == 2: mission["start"] = ORTE.index(w[1])
        elif w[0] == "uhr" and len(w) == 2 and re.fullmatch(r"([01]\d|2[0-3]):[0-5]\d", w[1]): mission["uhr"] = int(w[1][:2]) * 60 + int(w[1][3:])
        elif w[0] == "watch" and len(w) == 2: schritt = neu("Watch", n=int(w[1]), gang=-1); wahl = None
        elif w[0] == "chase" and len(w) == 2: schritt = neu("Chase", gang=GANGS.index(w[1])); wahl = None
        elif w[0] in ("talk", "call"): schritt = neu(w[0].title(), wer=t[0].split(" ", 1)[1]); wahl = None
        elif w[0] in ("ruf", "kommt"): schritt = neu("Call", wer=t[0].split(" ", 1)[1], gang=1 + (w[0] == "kommt")); wahl = None  # wie ECall
        elif w[0] in ("fight", "defend") and len(w) == 3:
            if w[2] not in GANGS: fehler(nr, f"Gang {w[2]} unbekannt")
            schritt = neu(w[0].title(), n=int(w[1]), gang=GANGS.index(w[2])); wahl = None
        elif w[0] == "collect" and len(w) == 2: schritt = neu("Collect", n=int(w[1]), gang=beute(ziel)); wahl = None
        elif w[0] == "own": mission["own"].append(ORTE.index(w[1]))
        elif w[0] == "guard": mission["guard"] = (t[0].split(" ", 1)[1], KLASSEN.index(t[1]))
        elif w[0] == "sms":
            wer, txt = t[0].split(" ", 1)[1].split(": ", 1); mission["sms"].append(dict(bed=bed, wer=wer, text=txt))
        elif z.startswith("?"):
            if not schritt or schritt["art"] != "Talk": fehler(nr, "Antwort ohne Gespräch")
            e = dict(p.split("=") for p in ziel.split())
            unb = set(e) - set(EFF) - {"flag"}
            if unb: fehler(nr, f"Wirkung unbekannt: {unb}")
            wahl = dict(text=t[0][1:].strip(), flag=e.get("flag", ""), zeilen=[], **{k: int(e.get(k, 0)) for k in EFF}); schritt["wahl"].append(wahl)
        else:
            antwort = z.startswith(">")
            m = re.match(r"([A-ZÄÖÜ][\w ]+?): (.+)", z.lstrip("> "))
            if not m: fehler(nr, f"nicht verstanden: {z}")
            l = dict(bed=bed, wer=m[1], text=m[2])
            if antwort:
                if not wahl: fehler(nr, "Reaktion ohne Antwort")
                wahl["zeilen"].append(l)
            else:
                if not schritt: fehler(nr, "Dialog ohne Schritt")
                schritt["zeilen"].append(l)
    # Wen man belauscht, gegen den geht es gleich danach: die Bande des naechsten Kampfes in derselben Mission.
    for m in missionen:
        for i, s in enumerate(m["schritte"]):
            if s["art"] == "Watch": s["gang"] = next((x["gang"] for x in m["schritte"][i:] if x["art"] in ("Fight", "Defend", "Chase")), 2)
    return kapitel, missionen

def zeile(roh):
    m = re.match(r"([A-ZÄÖÜ][\w ]+?): (.+)", roh.strip())
    if not m: sys.exit(f"nicht verstanden: {roh}")
    return dict(bed="", wer=m[1], text=m[2])

def leer(art, ziel="", **k):
    s = dict(art=art, ziel=ziel, bed="", ort=-1, n=0, gang=0, wer="", zeilen=[], wahl=[]); s.update(k); return s

def ablauf(code, orte, gang, bande, ware, wo, kunde=""):
    """Kurzschrift wie "g:hafen f:6 h" in echte Missionsschritte uebersetzen."""
    aus = []
    for c in code.split():
        a, _, x = c.partition(":")
        if a in "gr":
            o = wo.get(x, x)
            if o not in ORTE: sys.exit(f"{code}: Ort {o} unbekannt")
            aus.append(leer("Goto" if a == "g" else "Race", ("Fahr zum Ziel: " if a == "g" else "Beeil dich: ") + orte[o]["name"], ort=ORTE.index(o)))
        elif a == "m":
            if not kunde or x not in ORTE: sys.exit(f"{code}: niemand zum Mitnehmen oder Ort {x} unbekannt")
            aus.append(leer("Ride", f"Nimm {kunde} mit: " + orte[x]["name"], ort=ORTE.index(x), wer=kunde))
        elif a == "f": aus.append(leer("Fight", "Schalte die Gegner aus: " + bande, n=int(x), gang=gang))
        elif a == "d": aus.append(leer("Defend", "Halte die Stellung: " + bande, n=int(x), gang=gang))
        elif a == "c": aus.append(leer("Collect", "Einsammeln: " + ware, n=int(x), gang=beute(ware)))
        elif a == "w": aus.append(leer("Watch", "Beobachte aus der Entfernung", n=int(x)))
        elif a == "h": aus.append(leer("Chase", "Stopp den Fluchtwagen", gang=gang))
        else: sys.exit(f"Ablauf nicht verstanden: {c}")
    return aus

def welt(text):
    bezirke, b, wahl = [], None, None
    for roh in text.splitlines():
        z = roh.strip()
        if not z or z.startswith("#"): continue
        t = [x.strip() for x in z.split("|")]; w, _, rest = z.partition(" ")
        if w == "@bezirk": b = dict(id=t[0].split()[1], name=t[1], bande=t[2], chef=t[3], ware=t[4], nach=t[5], orte=[], vor=[], ende=leer("Talk", "Stell " + t[3], wer=t[3]), sms=[], seite=""); bezirke.append(b)
        elif w == "plan": b["plan"] = rest.split()
        elif w == "ort": b["orte"].append(dict(id=t[0].split()[1], name=t[1], art=t[2], preis=int(t[3]), geld=max(1, round(int(t[4]) / 12))))
        elif w == "vor": b["vor"].append([zeile(x) for x in rest.split(" // ")])
        elif w == "ende": b["ende"]["zeilen"].append(zeile(rest))
        elif w == "?":
            e = dict(p.split("=") for p in t[1].split()); wahl = dict(text=t[0][1:].strip(), flag=e.get("flag", ""), zeilen=[], **{k: int(e.get(k, 0)) for k in EFF}); b["ende"]["wahl"].append(wahl)
        elif w == ">": wahl["zeilen"].append(zeile(rest))
        elif w == "sms": x = zeile(rest); b["sms"].append(dict(bed="", wer=x["wer"], text=x["text"]))
        elif w == "seite": b["seite"] = rest
        else: sys.exit(f"welt.txt nicht verstanden: {z}")
    for i, b in enumerate(bezirke):
        if len(b["orte"]) != 5 or len(b["vor"]) != 7 or len(b["plan"]) != 3: sys.exit(f"Bezirk {b['id']} ist unvollstaendig")
        f = LAGE.index(b["id"]); s = i % 3 - 1  # Lage im Stadtraster: 4 x 3 Bezirke mit je 8 x 8 Blocks
        for o, (x, y) in zip(b["orte"], ((4, 4), (1, 1 + (s > 0)), (6, 2 - (s < 0)), (2 + s, 6), (6, 6 - (s > 0)))): o.update(x=f % 4 * 8 + x, y=f // 4 * 8 + y, bezirk=i)
    return bezirke

def krieg(bezirke):
    orte = {o["id"]: o for b in bezirke for o in b["orte"]}; jobs = []
    for i, b in enumerate(bezirke):
        A, B, E = b["plan"]; frei = [o["id"] for o in b["orte"] if o["id"] not in (A, B)]
        wo = {"A": A, "B": B, **{str(k): frei[(k + i) % len(frei)] for k in range(3)}}; g, nach = 3 + i, b["nach"]
        for n, (titel, code) in enumerate(PHASEN):
            anruf = leer("Call", wer=b["vor"][n][0]["wer"], zeilen=b["vor"][n])
            jobs.append(dict(id=f"{b['id']}_{n + 1}", titel=f"{b['name']}: {titel}", geld=lohn(i, 1 + n / 10), respekt=18, kurz=b["vor"][n][0]["text"], art=1, bezirk=i, nach=nach, freund="", sms=[], own=[], guard=None, schritte=[anruf] + ablauf(code[(i + n) % len(code)], orte, g, b["bande"], b["ware"], wo)))
            nach = jobs[-1]["id"]
        jobs.append(dict(id=f"{b['id']}_8", titel=f"{b['name']}: {b['chef']}", geld=lohn(i, 4), respekt=80, kurz=f"Die Bande {b['bande']} hat nur noch einen Ort. Danach gehört dir dieser Bezirk.", art=1, bezirk=i, nach=nach, freund="", sms=b["sms"], own=[ORTE.index(E)], guard=None,
                         schritte=ablauf(f"g:{E} f:10 d:60", orte, g, b["bande"], b["ware"], wo) + [b["ende"]]))
    return jobs, orte

def auftraege(text, bezirke, orte):
    jobs, zahl, bid = [], {}, [b["id"] for b in bezirke]
    for roh in text.splitlines():
        if not roh.strip() or roh.startswith("#"): continue
        t = [x.strip() for x in roh.split("|")]; w, _, wer = t[0].partition(" "); n = zahl[wer] = zahl.get(wer, 0) + 1; k = len(jobs)
        luc = lambda s: dict(bed="", wer="Lucian", text=s)
        if w == "auftrag":
            i = bid.index(wer); kunde = t[2]; gang = 1 + k % 2
            jobs.append(dict(id=f"auftrag_{wer}_{n}", titel=t[1], geld=lohn(i, 2), respekt=20, kurz=t[3], art=2, bezirk=i, nach=f"{wer}_8", freund="", own=[], guard=None, sms=[dict(bed="", wer=kunde, text=t[6])],
                             schritte=[leer("Call", wer=kunde, zeilen=[dict(bed="", wer=kunde, text=t[3]), luc(t[4])])] + ablauf(t[5], orte, gang, BANDEN[gang], "alles Wichtige", {}, kunde)))
        elif w == "treue":
            kurzid = re.sub(r"\W", "", wer.split()[0].lower()); gang = 1 + k % 2
            jobs.append(dict(id=f"treue_{kurzid}_{n}", titel=f"{wer}: {t[1]}", geld=80 * n * n, respekt=25, kurz=t[2], art=3, bezirk=-1, nach=f"treue_{kurzid}_{n - 1}" if n > 1 else "", freund=wer, own=[], guard=None, sms=[dict(bed="", wer=wer, text=t[7])],
                             schritte=[leer("Call", wer=wer, zeilen=[dict(bed="", wer=wer, text=t[2]), luc(t[3])])] + ablauf(t[4], orte, gang, BANDEN[gang], "alles Wichtige", {}) + [leer("Talk", "Sprich mit " + wer, wer=wer, zeilen=[dict(bed="", wer=wer, text=t[5]), luc(t[6])])]))
        else: sys.exit(f"auftraege.txt nicht verstanden: {roh}")
    return jobs

AUFBAU = [("Die Lieferung", ["g:X c:3 h r:S", "g:S w:30 h f:7 c:3 r:S", "r:X f:6 g:Y f:6 c:4 r:S", "g:X c:4 g:Y c:3 r:S",
                             "g:Y w:30 c:4 r:S", "g:X c:3 r:Y c:3 g:S d:40", "g:Y h c:3 g:S", "r:Y c:2 r:X c:3 w:25 r:S"]),
          ("Die Konkurrenz", ["g:X w:35 f:7 h f:5 g:S", "g:Y f:8 c:3 r:X f:6", "g:X h g:Y w:30 f:9", "g:Y w:30 f:7 r:X f:7 c:2",
                              "g:X w:40 r:Y h g:S", "g:Y c:3 w:30 g:X f:8", "g:X w:30 r:Y w:30 f:8 c:2", "r:X f:7 h g:Y c:4"]),
          ("Der Überfall", ["g:S f:9 d:70 h", "r:S f:8 g:X f:8 c:3", "r:S d:60 f:9 h f:5", "g:S f:10 g:Y f:8 r:S d:45",
                            "g:S w:30 f:9 h", "r:S c:3 d:60 r:X f:8", "g:X w:35 r:S d:70 c:2", "r:S f:7 h g:Y w:30 f:8"])]
JAGD = ["g:X w:35 f:7 h f:5", "g:Y f:6 r:X w:30 f:8", "g:X h f:7 g:Y f:6 c:2", "r:Y w:30 h h f:8",
        "g:X w:40 h g:Y f:6", "g:Y c:2 w:30 r:X h f:6", "r:X h w:30 f:8", "g:X w:30 g:Y w:30 f:7 h"]
SPRUCH = ["Dann stelle ich mich mal vor.", "Hat er wenigstens Manieren? Nein? Dann wird es kurz.", "Isaak, wir machen einen kleinen Umweg.", "Solche Leute gab es früher auch. Aber sie hatten bessere Hüte.", "Schade. Aus so viel Energie hätte man etwas machen können.",
          "Ich bringe das in Ordnung. Und danach Kuchen.", "In Tanger hat mich so jemand mal unterschätzt. Einmal.", "Dieses Verhalten sollte man nicht belohnen. Kopfgeld ist etwas anderes.", "Gut. Ich hatte heute noch keinen Ärger. Es fühlte sich falsch an.", "Dann soll es ein lehrreicher Abend werden.", "Ich höre genau zu. Und dann höre ich auf, höflich zu sein.", "Port Halden ist zu klein für so jemanden. Und für mich eigentlich auch."]

def geschaefte(text, bezirke, orte):
    jobs, da = [], set()
    for roh in text.splitlines():
        if not roh.strip() or roh.startswith("#"): continue
        t = [x.strip() for x in roh.split("|")]; o = orte[t[0]]; k = ORTE.index(t[0]); da.add(t[0])
        if len(t) != 5: sys.exit(f"geschaefte.txt: {t[0]} braucht drei Anrufe")
        wo = {"S": t[0], "X": ORTE[k // 5 * 5 + (k + 1) % 5], "Y": ORTE[k // 5 * 5 + (k + 3) % 5]}; i = o["bezirk"]; nach = ""
        for n, (titel, plan) in enumerate(AUFBAU):
            sie, ich = t[2 + n].split(" // "); gang = 1 + (k + n) % 2
            ruf = leer("Call", wer=t[1], zeilen=[dict(bed="", wer=t[1], text=sie), dict(bed="", wer="Lucian", text=ich)])
            jobs.append(dict(id=f"laden_{t[0]}_{n + 1}", titel=f"{o['name']}: {titel}", geld=lohn(i, 1 + n / 4), respekt=12, kurz=sie, art=4, bezirk=i, nach=nach, freund="", ort=k, sms=[], own=[], guard=None, schritte=[ruf] + ablauf(plan[(k + k // 5) % len(plan)], orte, gang, BANDEN[gang], "alles, was uns gehört", wo)))
            nach = jobs[-1]["id"]
    if da != set(ORTE): sys.exit(f"geschaefte.txt: es fehlen {set(ORTE) - da}")
    return jobs

def extra(text, bezirke, orte):
    jobs, zahl, bid = [], {}, [b["id"] for b in bezirke]
    for roh in text.splitlines():
        if not roh.strip() or roh.startswith("#"): continue
        t = [x.strip() for x in roh.split("|")]; w, b = t[0].split(); i = bid.index(b); n = zahl[w, b] = zahl.get((w, b), 0) + 1; k = len(jobs); gang = 1 + k % 2
        if w == "kopfgeld":
            wer = "Mara Voss" if i < 2 else "Helene Falk"; wo = {"X": ORTE[i * 5 + (n + i) % 5], "Y": ORTE[i * 5 + (n + i + 2) % 5]}
            ruf = leer("Call", wer=wer, zeilen=[dict(bed="", wer=wer, text=t[2]), dict(bed="", wer="Lucian", text=SPRUCH[k % len(SPRUCH)])])
            jobs.append(dict(id=f"kopfgeld_{b}_{n}", titel="Gesucht: " + t[1], geld=lohn(i, 1.6), respekt=12, kurz=t[2], art=5, bezirk=i, nach=f"{b}_3", freund="", sms=[], own=[], guard=None, schritte=[ruf] + ablauf(JAGD[(k + i) % len(JAGD)], orte, gang, t[1] + " und Begleitung", "die Beute", wo)))
        elif w == "kurier":
            sie, ich = t[2].split(" // "); ziele = [ORTE[(i * 5 + n + d) % 60] for d in ((7, 23, 41, 58) if n == 1 else (13, 34, 26, 49))]
            ruf = leer("Call", wer=t[1], zeilen=[dict(bed="", wer=t[1], text=sie), dict(bed="", wer="Lucian", text=ich)])
            jobs.append(dict(id=f"kurier_{b}_{n}", titel="Kurierfahrt für " + t[1], geld=lohn(i, 1.4), respekt=12, kurz=sie, art=6, bezirk=i, nach=f"{b}_1", freund="", sms=[], own=[], guard=None, schritte=[ruf] + ablauf(f"g:{ORTE[i * 5 + n]} c:2 " + " ".join("r:" + z for z in ziele), orte, gang, "", "die Lieferung", {})))
        else: sys.exit(f"extra.txt nicht verstanden: {roh}")
    return jobs

COUP = ["g:X w:40 r:Y f:7 c:3 g:Z w:45 h f:6 g:X c:2",
        "g:Y f:8 c:4 r:Z d:60 f:7 h r:Y f:8 c:3 g:X w:30",
        "g:X w:25 f:9 c:4 d:75 f:10 h r:Y f:9 d:60 h r:Z f:8 g:X"]
def coups(text, bezirke, orte):
    jobs, bid = [], [b["id"] for b in bezirke]; j = None
    for roh in text.splitlines():
        if not roh.strip() or roh.startswith("#"): continue
        w, rest = roh.split(" ", 1)
        if w == "coup":
            t = [x.strip() for x in rest.split("|")]; i = bid.index(t[0]); nach = t[0] + "_8"
            wo = dict(X=t[4], Y=t[5], Z=t[6]); t[0] = bid[i]
        elif w in "123":
            n = int(w); z = [zeile(x) for x in rest.split(" // ")]; gang = 1 + (i + n) % 2
            j = dict(id=f"coup_{t[0]}_{n}", titel=f"{t[1]}: " + ("Ausspähen", "Vorbereiten", "Das Ding")[n - 1], geld=lohn(i, 3 * (1 + n)), respekt=20 * n, kurz=z[0]["text"], art=7, bezirk=i, nach=nach, freund="", sms=[], own=[], guard=None,
                     schritte=[leer("Goto", "Triff " + t[2] + ": " + orte[t[4]]["name"], ort=ORTE.index(t[4])), leer("Talk", "Sprich mit " + t[2], wer=t[2], zeilen=z)] + ablauf(COUP[n - 1], orte, gang, BANDEN[gang], t[3], wo))
            jobs.append(j); nach = j["id"]
        elif w == "sms": x = zeile(rest); j["sms"].append(dict(bed="", wer=x["wer"], text=x["text"]))
        else: sys.exit(f"coups.txt nicht verstanden: {roh}")
    if len(jobs) != 36: sys.exit("coups.txt: es muessen 12 x 3 Teile sein")
    return jobs

RING = ["f:4 f:5 d:45 f:6 h", "f:5 d:60 f:7 f:5", "f:6 f:6 d:60 f:8", "d:70 f:8 f:6 f:9"]
def freizeit(text, bezirke, orte):
    jobs, zahl, bid = [], {}, [b["id"] for b in bezirke]
    for roh in text.splitlines():
        if not roh.strip() or roh.startswith("#"): continue
        t = [x.strip() for x in roh.split("|")]; w, b = t[0].split()
        if w == "rennen":
            i = bid.index(b); n = zahl[b] = zahl.get(b, 0) + 1; z = [zeile(x) for x in t[2].split(" // ")]; o = ORTE[i * 5:i * 5 + 5]
            runde = [o[k] for k in ((1, 3, 0, 4, 2, 0, 3, 1, 4, 0) if n == 1 else (4, 1, 3, 2, 4, 0, 2, 1, 3, 4))]
            jobs.append(dict(id=f"rennen_{b}_{n}", titel="Rennen: " + t[1], geld=lohn(i, 1.4), respekt=12, kurz=z[0]["text"], art=8, bezirk=i, nach=f"{b}_{2 * n}", freund="", sms=[], own=[], guard=None,
                schritte=[leer("Goto", "Fahr zum Start: " + orte[o[2 * n - 2]]["name"], ort=i * 5 + 2 * n - 2), leer("Talk", "Sprich mit " + z[0]["wer"], wer=z[0]["wer"], zeilen=z)] + ablauf(" ".join("r:" + x for x in runde), orte, 0, "", "", {})))
        elif w == "ring":
            n = int(b); z = [dict(bed="", wer=("Emil Kranich", "Lucian")[k % 2], text=x) for k, x in enumerate(t[2].split(" // "))]; k = ORTE.index("boxhalle")
            jobs.append(dict(id=f"ring_{n}", titel=f"Kampfabend {n}: {t[1]}", geld=150 * n, respekt=10 + 2 * n, kurz=z[0]["text"], art=9, bezirk=k // 5, nach="casino_2" if n == 1 else f"ring_{n - 1}", freund="", sms=[], own=[], guard=None,
                schritte=[leer("Goto", "Fahr zur Boxhalle Kranich", ort=k), leer("Talk", "Sprich mit Emil Kranich", wer="Emil Kranich", zeilen=z)] + ablauf(RING[(n - 1) // 3], orte, 1 + n % 2, "Herausforderer", "", {})))
        else: sys.exit(f"freizeit.txt nicht verstanden: {roh}")
    return jobs

GUT = ["waffe", "munition", "anzug", "hut", "schuhe", "essen", "wagen", "dienst", "lack", "schmuck"]  # Reihenfolge wie EGood
LADEN = ["schuhe", "herren", "hut", "barbier", "waffen", "auto", "essen", "kiosk", "apotheke", "blumen", "schmuck"]  # wie EShop
WAGENFORM = ["limousine", "coupe", "roadster", "lieferwagen", "staatskarosse"]
VERGEHEN = ["schuss", "schuss_nah", "gerammt", "transporter", "schlag", "diebstahl", "angefahren", "angeschossen"]  # wie ECrime
PLATZ = {"$eigen": -2, "$nah": -3, "$fern": -4, "$fern2": -5, "$ort": -6, "$ort2": -7, "$ort3": -8}  # setzt der Kern ein

def stadt(text, orte):
    """Waffen, Wagen, Waren, Laeden, Verstecke, Polizei, Ereignisse und endlose Auftraege."""
    d = {k: [] for k in ("waffe", "wagen", "ware", "laden", "versteck", "auftrag", "ereignis", "ruf", "festnahme", "festnahme_fremd", "handschellen", "warnung", "freikauf", "heim")}; d["vergehen"] = [0] * len(VERGEHEN)
    farbe = lambda t: int("%02x%02x%02x" % tuple(int(x) for x in t.split(",")), 16)
    luc = lambda s: dict(bed="", wer="Lucian", text=s)
    def paar(rest, wer): a, b = rest.split(" // "); return [dict(bed="", wer=wer, text=a), luc(b)]
    def schritte(code):
        aus = []
        for c in code.split():
            a, _, x = c.partition(":")
            if x in PLATZ: aus.append(leer("Goto" if a == "g" else "Race", "Fahr zum Ziel: $" if a == "g" else "Beeil dich: $", ort=PLATZ[x]))
            else: aus += ablauf(c, orte, 0, "%", "die Beute", {})
        return aus
    for nr, roh in enumerate(text.splitlines(), 1):
        z = roh.strip()
        if not z or z.startswith("#"): continue
        w, _, rest = z.partition(" "); t = [x.strip() for x in rest.split("|")]
        try:
            if w == "waffe": d[w].append(t[:2] + [int(x) for x in t[2:]])
            elif w == "wagen": d[w].append([t[0], t[1], int(t[2]), WAGENFORM.index(t[3]), farbe(t[4])] + [int(x) for x in t[5:]])
            elif w == "ware": d[w].append(dict(id=t[0], name=t[1], art=GUT.index(t[2]), preis=int(t[3]), stil=int(t[4]), ref="", farbe=farbe(t[5]) if len(t) > 5 else 0))
            elif w == "laden":
                fest = "," not in t[4]; x, y = (orte[t[4]]["x"], orte[t[4]]["y"]) if fest else map(int, t[4].split(","))
                l = dict(id=t[0], name=t[1], schild=t[2], art=LADEN.index(t[3]), ort=ORTE.index(t[4]) if fest else -1, x=x, y=y, wirt=t[5]); d[w].append(l)
            elif w == "hallo": l["hallo"] = paar(rest, l["wirt"])
            elif w == "kauf": l["dank"] = [dict(bed="", wer=l["wirt"], text=rest)]
            elif w == "waren": l["waren"] = rest.split()
            elif w == "versteck": d[w].append([t[0], t[1], ORTE.index(t[0]), int(t[2])])
            elif w == "vergehen": d[w][VERGEHEN.index(t[0])] = int(t[1])
            elif w in ("ruf", "handschellen", "warnung"): d[w].append(dict(bed="", wer="Wachtmeister Brock", text=rest))
            elif w == "heim": d[w].append(luc(rest))
            elif w in ("festnahme", "festnahme_fremd"): d[w] = paar(rest, "Wachtmeister Brock")
            elif w == "freikauf": d[w].append(paar(rest, "Helene Falk"))
            elif w == "auftrag": d[w].append(dict(titel=t[0], schritte=schritte(t[1])))
            elif w == "ereignis": e = dict(id=t[0], titel=t[1], zahlen=[int(x) for x in t[2:6]], schritte=schritte(t[6]), rufe=[]); d[w].append(e)
            elif w == "anruf": wer, r = rest.split(": ", 1); e["rufe"].append(paar(r, wer))
            else: raise ValueError(w)
        except (ValueError, IndexError, KeyError) as f: sys.exit(f"stadt.txt Zeile {nr}: {f}: {z}")
    # Waffen, Munition und Wagen werden von selbst zu Waren
    for x in d["waffe"][1:]: d["ware"] += [dict(id=x[0], name=x[1], art=0, preis=x[9], stil=0, ref=x[0], farbe=0), dict(id=x[0] + "_munition", name=f"{x[1]}: {x[6]} Schuss", art=1, preis=x[7], stil=0, ref=x[0], farbe=0)]
    for x in d["wagen"]: d["ware"].append(dict(id=x[0], name=x[1], art=6, preis=x[2], stil=x[8], ref=x[0], farbe=x[4]))
    nummer = {x["id"]: i for i, x in enumerate(d["ware"])}
    if len(nummer) != len(d["ware"]): sys.exit("stadt.txt: Ware doppelt")
    for l in d["laden"]:
        if fehlt := [w for w in l["waren"] if w not in nummer]: sys.exit(f"stadt.txt: {l['id']} fuehrt unbekannte Waren {fehlt}")
        l["waren"] = [nummer[w] for w in l["waren"]]
    d["zeilen"] = [z for l in d["laden"] for z in l["hallo"] + l["dank"]] + d["ruf"] + d["festnahme"] + d["festnahme_fremd"] + d["handschellen"] + d["warnung"] + [z for p in d["freikauf"] for z in p] + d["heim"] + [z for e in d["ereignis"] for r in e["rufe"] for z in r]
    return d

def handy(text, missionen, w, belegt):
    """Chats, Beitraege, Radiosender, Wohnungen und Clubs. Wird gelesen, nie gesprochen."""
    d = {k: [] for k in ("chat", "beitrag", "sender", "wohnung", "club")}; ids = {m["id"] for m in missionen}; x = None
    besitz = {g["id"] for g in w["ware"]} | {v[0] for v in w["versteck"]}
    def nach(i, auch=frozenset()):
        if i != "-" and i not in ids | auch: raise ValueError(f"{i} gibt es nicht")
        return "" if i == "-" else i
    def feld(t):
        c = tuple(map(int, t.split(",")))
        if c in belegt or not (0 < c[0] < 31 and 0 < c[1] < 23): raise ValueError(f"Feld {t} ist belegt")
        belegt.add(c); return c
    for nr, roh in enumerate(text.splitlines(), 1):
        z = roh.strip()
        if not z or z.startswith("#"): continue
        a, _, rest = z.partition(" "); t = [y.strip() for y in rest.split("|")]
        try:
            if a == "chat": x = dict(id=t[0], wer=t[1], nach=nach(t[2]), text="", wahl=[]); d[a].append(x)
            elif a == "sie": x["text"] = rest
            elif a == "?":
                e = dict(q.split("=") for q in t[1].split())
                if set(e) - set(EFF): raise ValueError(f"Wirkung unbekannt: {e}")
                x["wahl"].append([t[0], ""] + [int(e.get(k, 0)) for k in EFF])
            elif a == ">": x["wahl"][-1][1] = rest
            elif a == "beitrag": x = dict(id=t[0], wer=t[1], nach=nach(t[2]), herz=int(t[3]), bild=t[4], text=t[5], komm=[], antwort="", mein=0); d[a].append(x)
            elif a == "mein": x = dict(id=t[0], wer="Lucian Calloway", nach=nach(t[1], besitz), herz=int(t[2]), bild=t[3], text=t[4], komm=[], antwort="", mein=1); d["beitrag"].append(x)
            elif a == "kommentar": wer, r = rest.split(": ", 1); x["komm"].append(dict(bed="", wer=wer, text=r))
            elif a == "antwort": x["antwort"] = rest
            elif a == "sender": d[a].append(t)
            elif a == "wohnung": d[a].append([t[0], t[1], 0, *feld(t[2]), int(t[3]), int(t[4]), 0, t[5]])
            elif a == "club": d[a].append([t[0], t[1], 1, *feld(t[2]), int(t[3]), int(t[4]), int(t[5]), t[6]])
            else: raise ValueError(a)
        except (ValueError, IndexError, KeyError) as f: sys.exit(f"handy.txt Zeile {nr}: {f}: {z}")
    for n, l in d.items():
        k = [y["id"] if isinstance(y, dict) else y[0] for y in l]
        if len(set(k)) != len(k): sys.exit(f"handy.txt: {n} doppelt")
    if schlecht := [y["id"] for y in d["chat"] if len(y["wahl"]) < 2 or not y["text"] or not all(q[1] for q in y["wahl"])]: sys.exit(f"handy.txt: Chat unvollstaendig: {schlecht}")
    return d

def alle_zeilen(missionen):
    for m in missionen:
        for s in m["schritte"]:
            yield from ((m, l) for l in s["zeilen"])
            for w in s["wahl"]:
                yield m, w  # Lucian spricht die gewaehlte Antwort
                yield from ((m, l) for l in w["zeilen"])

def vo_id(wer, text): return "VO_" + hashlib.sha1(f"{wer}|{text}".encode(), usedforsecurity=False).hexdigest()[:10]  # nur Dateiname, keine Sicherheit

def c(s): return '"' + "".join(ch if 32 <= ord(ch) < 127 and ch not in '"\\' else "".join(f"\\{b:03o}" for b in ch.encode()) for ch in s) + '"'

STIMMUNG = ["freundlich", "aengstlich", "frech"]
ANLASS = ["rempler", "folgt1", "folgt2", "folgt3", "hupe", "angst", "klau", "schlag", "zeuge"]  # Reihenfolge wie ERuf in CallowayCore.h
PASSANTEN = ["Passant A", "Passant B", "Passantin A", "Passantin B"]
def strassen(text, bezirke):
    """Strassengeschichten und Saetze der Passanten. Die haben vier Stimmen: Gruesse spricht je eine davon, Rufe sprechen alle."""
    gruss, ruf, rest = [[] for _ in STIMMUNG], [[] for _ in ANLASS], []
    for roh in text.splitlines():
        if roh.startswith("gruss "):
            s, satz = [x.strip() for x in roh[6:].split("|")]; s, _, wann = s.partition(" ")
            if wann not in ("", "bekannt") or ("Calloway" in satz and not wann): sys.exit(f"strasse.txt: hier fehlt bekannt oder etwas anderes stimmt nicht: {roh}")
            gruss[STIMMUNG.index(s)].append((satz, int(bool(wann)))); roh = ""
        if roh.startswith("ruf "): s, satz = [x.strip() for x in roh[4:].split("|")]; ruf[ANLASS.index(s)].append(satz); roh = ""
        rest.append(roh)
    missionen = parse("\n".join(rest), 3)[1]
    for m in missionen:
        wer, _, wo = m["mehr"]; m.update(id="strasse_" + m["id"], art=2, bezirk=-1 if wo == "-" else bezirke.index(wo), nach="", freund="", kapitel=0)
        if m["schritte"][0]["art"] != "Talk" or m["schritte"][0]["wer"] != wer: sys.exit(f"strasse.txt: {m['id']} muss mit talk {wer} beginnen")
    if len({m["id"] for m in missionen}) != len(missionen): sys.exit("strasse.txt: Kennung doppelt")
    return missionen, gruss, ruf

# Reihenfolge wie EAnlass in CallowayCore.h
ZWISCHEN = ["unfall", "kratzer", "platt", "regen", "nass", "lange", "nacht", "entkommen", "kampf", "arm", "reich", "weg", "sturz", "herum", "geklaut", "wahrzeichen", "rueckkehr"]
ZWISCHEN_ZEICHEN = 3500  # wird bezahlt eingesprochen
def sprueche(text):
    """Was Lucian zwischendurch sagt: je Anlass Saetze mit 0 = nur Vorgeschichte, 1 = ab der Rueckkehr, 2 = immer, und dem Ort, wenn der Satz nur dort passt."""
    aus = [[] for _ in ZWISCHEN]
    for nr, roh in enumerate(text.splitlines(), 1):
        z = roh.strip()
        if not z or z.startswith("#"): continue
        kopf, _, satz = [x.strip() for x in z.partition("|")]; w = kopf.split(); wann = {"jung": 0, "immer": 2}.get(w[0], 1); w = w[wann != 1:]
        if not w or w[0] not in ZWISCHEN or not satz or len(w) != 1 + (w[0] in ("wahrzeichen", "rueckkehr")): sys.exit(f"sprueche.txt Zeile {nr}: nicht verstanden: {z}")
        if len(w) > 1 and w[1] not in ORTE: sys.exit(f"sprueche.txt Zeile {nr}: Ort {w[1]} unbekannt")
        if wann != 1 and re.search("zwölf Jahre|zurück", satz, re.I): sys.exit(f"sprueche.txt Zeile {nr}: Die zwölf Jahre gibt es erst nach der Rückkehr")
        if re.search("[\u2013\u2014]| - ", satz): sys.exit(f"sprueche.txt Zeile {nr}: bitte ohne Gedankenstrich")
        aus[ZWISCHEN.index(w[0])].append((satz, wann, w[1] if len(w) > 1 else ""))
    alle = [s[0] for a in aus for s in a]
    if len(set(alle)) != len(alle): sys.exit("sprueche.txt: Satz doppelt")
    if leer := [ZWISCHEN[i] for i, a in enumerate(aus) if not a]: sys.exit(f"sprueche.txt: kein Satz fuer {leer}")
    if (n := sum(map(len, alle))) > ZWISCHEN_ZEICHEN: sys.exit(f"sprueche.txt: {n} Zeichen, hoechstens {ZWISCHEN_ZEICHEN}")
    return aus

def main():
    lies = lambda n: (ROOT / "Story" / n).read_text(encoding="utf-8")
    bezirke = welt(lies("welt.txt")); ORTE.extend(o["id"] for b in bezirke for o in b["orte"])
    FILME.update({f["id"]: f for f in filme_bauen.lies(lies("filme.txt"))})
    kapitel, missionen = parse(lies("story.txt"))
    if rest := [k for k, f in FILME.items() if not f.get("benutzt")]: sys.exit(f"filme.txt: kommt in der Geschichte nicht vor: {rest}")
    jobs, orte = krieg(bezirke); jobs += auftraege(lies("auftraege.txt"), bezirke, orte) + geschaefte(lies("geschaefte.txt"), bezirke, orte) + extra(lies("extra.txt"), bezirke, orte) + coups(lies("coups.txt"), bezirke, orte) + freizeit(lies("freizeit.txt"), bezirke, orte)  # nosec B610 - eigene Funktion extra(), kein Datenbankzugriff
    for m in missionen: m.update(art=0, bezirk=-1, nach="", freund="")
    straenge = parse(lies("straenge.txt"), 1)[1]
    for m in straenge: m.update(art=10, bezirk=-1, nach=m["mehr"][0], freund="", kapitel=0)
    jobs += straenge
    strasse, gruss, ruf = strassen(lies("strasse.txt"), [b["id"] for b in bezirke])
    ids = [m["id"] for m in missionen + jobs]
    if len(set(ids)) != len(ids) or len(set(ORTE)) != 60: sys.exit("doppelte Kennung")
    if schlecht := [j["id"] for j in jobs if any(x not in ids for x in j["nach"].split())]: sys.exit(f"Vorgaenger fehlt: {schlecht}")
    welt_neu = stadt(lies("stadt.txt"), orte)
    tel = handy(lies("handy.txt"), missionen, welt_neu, {(o["x"], o["y"]) for o in orte.values()} | {(l["x"], l["y"]) for l in welt_neu["laden"]})
    stimmen = []
    for m, l in alle_zeilen(missionen + jobs):
        wer = l.get("wer", "Lucian"); l["vo"] = vo_id(wer, l["text"])
        if l["vo"] not in {s["id"] for s in stimmen}: stimmen.append(dict(id=l["vo"], sprecher=wer, text=l["text"], mission=m["id"]))
    alt = len(stimmen)
    for l in welt_neu["zeilen"]:
        l["vo"] = vo_id(l["wer"], l["text"])
        if l["vo"] not in {s["id"] for s in stimmen}: stimmen.append(dict(id=l["vo"], sprecher=l["wer"], text=l["text"], mission="stadt"))
    if (n := sum(len(s["text"]) for s in stimmen[alt:])) > 12000: sys.exit(f"stadt.txt: {n} Zeichen Sprechtext, hoechstens 12000")
    for m, l in alle_zeilen(strasse):  # kleine Geschichten von der Strasse
        wer = l.get("wer", "Lucian"); l["vo"] = vo_id(wer, l["text"])
        if l["vo"] not in {s["id"] for s in stimmen}: stimmen.append(dict(id=l["vo"], sprecher=wer, text=l["text"], mission=m["id"]))
    def passant(wer, text): stimmen.append(dict(id=vo_id(wer, text), sprecher=wer, text=text, mission="passanten")); return stimmen[-1]["id"]
    gruss = [[(text, k % 4, passant(PASSANTEN[k % 4], text), kennt) for k, (text, kennt) in enumerate(g)] for g in gruss]
    ruf = [[(text, *(passant(wer, text) for wer in PASSANTEN)) for text in g] for g in ruf]
    spruch = []
    for g in sprueche(lies("sprueche.txt")):
        spruch.append([(text, vo_id("Lucian", text), wann, ort) for text, wann, ort in g])
        for text, vo, *_ in spruch[-1]:
            if vo not in {s["id"] for s in stimmen}: stimmen.append(dict(id=vo, sprecher="Lucian", text=text, mission="sprueche"))
    regie = json.loads(lies("regie.json")) # auch die Anweisungen in Klammern kosten Zeichen
    if (n := sum(len(regie.get(vo, text)) for g in spruch for text, vo, *_ in g)) > ZWISCHEN_ZEICHEN: sys.exit(f"sprueche.txt: samt Regie {n} Zeichen, hoechstens {ZWISCHEN_ZEICHEN}")
    # Aufgenommene Zeilen duerfen nie still verschwinden: Jede Aufnahme kostet Geld.
    fest = set(json.loads(lies("stimmen_fest.json"))); da = {s["id"] for s in stimmen}
    if fest - da: sys.exit(f"{len(fest - da)} schon aufgenommene Zeilen fehlen oder wurden geaendert: {sorted(fest - da)[:5]}")
    if fremd := {s["sprecher"] for s in stimmen} - set(json.loads(lies("besetzung.json"))): sys.exit(f"ohne Eintrag in besetzung.json: {fremd}")
    # Flache Liste statt verschachtelter C++-Tabelle: uebersetzt in Sekunden und braucht keinen Stapelspeicher.
    f = []
    def liste(xs, schreib): f.append(len(xs)); [schreib(x) for x in xs]
    line = lambda l: f.extend([l["bed"], l["wer"], l["text"], l.get("vo", "")])
    def wahl(w): f.extend([w["text"], w.get("vo", ""), *(w[k] for k in EFF), w["flag"]]); liste(w["zeilen"], line)
    def schritt(s): f.extend([ARTEN.index(s["art"]), s["bed"], s["ziel"], s["ort"], s["n"], s["gang"], s["wer"]]); liste(s["zeilen"], line); liste(s["wahl"], wahl)
    def mission(m):
        g = m["guard"] or ("", 0)
        f.extend([m["id"], m["titel"], m["kurz"], m.get("kapitel", 0), m["geld"], m["respekt"]]); liste(m["schritte"], schritt); liste(m["sms"], line); liste(m["own"], f.append)
        f.extend([g[0], g[1], m["art"], m["bezirk"], m["nach"], m["freund"], m.get("ort", -1), m.get("pause", 120), m.get("start", -1), m.get("uhr", -1)])
    liste(kapitel, f.extend)
    liste(bezirke, lambda b: f.extend([b["id"], b["name"], b["bande"], b["chef"], b["seite"]]))
    liste([o for b in bezirke for o in b["orte"]], lambda o: f.extend([o["id"], o["name"], o["x"], o["y"], o["art"], o["preis"], o["geld"], o["bezirk"]]))
    liste(missionen, mission); liste(jobs, mission)
    w = welt_neu; zeilen = lambda z: liste(z, line)
    liste(w["waffe"], f.extend); liste(w["wagen"], f.extend); liste(w["ware"], lambda x: f.extend([x["id"], x["name"], x["art"], x["preis"], x["stil"], x["ref"], x["farbe"]]))
    def laden(l): f.extend([l["id"], l["name"], l["schild"], l["art"], l["ort"], l["x"], l["y"], l["wirt"]]); zeilen(l["hallo"]); zeilen(l["dank"]); liste(l["waren"], f.append)
    liste(w["laden"], laden); liste(w["versteck"], f.extend); liste(w["vergehen"], f.append)
    def auftrag(a): f.append(a["titel"]); liste(a["schritte"], schritt)
    liste(w["auftrag"], auftrag)
    def ereignis(e): f.extend([e["id"], e["titel"], *e["zahlen"]]); liste(e["schritte"], schritt); liste(e["rufe"], zeilen)
    liste(w["ereignis"], ereignis); zeilen(w["ruf"]); zeilen(w["festnahme"]); zeilen(w["festnahme_fremd"]); zeilen(w["handschellen"]); zeilen(w["warnung"]); liste(w["freikauf"], zeilen); zeilen(w["heim"])
    def chat(x): f.extend([x["id"], x["wer"], x["nach"], x["text"]]); liste(x["wahl"], f.extend)
    def beitrag(x): f.extend([x["id"], x["wer"], x["nach"], x["herz"], x["bild"], x["text"], x["antwort"], x["mein"]]); zeilen(x["komm"])
    liste(tel["chat"], chat); liste(tel["beitrag"], beitrag); liste(tel["sender"], f.extend); liste(tel["wohnung"] + tel["club"], f.extend)
    def strassenszene(m): mission(m); f.extend([m["mehr"][0], m["mehr"][1], m["bezirk"]])
    liste(strasse, strassenszene)
    for g in gruss + ruf + spruch: liste(g, f.extend)
    o = ["// Automatisch erzeugt von Tools/story_bauen.py - nicht von Hand aendern.", "static const char* const GData[] = {"]
    o += [",".join(c(str(x)) for x in f[i:i + 8]) + "," for i in range(0, len(f), 8)] + ["};"]
    o += ["static const char* const GWomen[] = {" + ",".join(c(n) for n, b in json.loads(lies("besetzung.json")).items() if b["geschlecht"] == "w") + "};"]
    ziel = {ROOT / "Source/TheCalloway/Core/StoryData.inl": "\n".join(o) + "\n",
            ROOT / "Story/stimmen.json": json.dumps(stimmen, ensure_ascii=False, indent=1) + "\n"}
    if "--check" in sys.argv:
        alt = [str(p) for p, t in ziel.items() if not p.exists() or p.read_text(encoding="utf-8") != t]
        sys.exit("veraltet: " + ", ".join(alt) if alt else 0)
    for p, t in ziel.items(): p.write_text(t, encoding="utf-8", newline="\n")
    zeichen = sum(len(s["text"]) for s in stimmen)
    print(f"{len(kapitel)} Kapitel, {len(missionen)} Story-Missionen, {len(jobs)} weitere Missionen, {len(bezirke)} Bezirke, {len(ORTE)} Orte, {len(welt_neu['laden'])} Läden, {len(tel['chat'])} Chats, {len(tel['beitrag'])} Beiträge, {len(tel['wohnung'])} Wohnungen, {len(tel['club'])} Clubs, {len(stimmen)} Sprachzeilen, {zeichen} Zeichen, {len({s['sprecher'] for s in stimmen})} Sprecher")
if __name__ == "__main__": main()
