#!/usr/bin/env python3
"""Baut aus Story/*.txt die C++-Tabelle Core/StoryData.inl und die Sprecherliste Story/stimmen.json.
Umlaute werden als Oktal-Escapes geschrieben, damit jeder Windows-Compiler sie richtig liest."""
import json, re, sys, hashlib
from pathlib import Path
ROOT = Path(__file__).resolve().parent.parent
ORTE, LAGE = [], ["villen", "galerie", "oper", "speicher", "theater", "altstadt", "turm", "hafen", "kessel", "bahnhof", "casino", "kanal"]
PHASEN = [("Erste Spur", "g:1 w:30 f:6 c:2 g:2 f:5"), ("Der Kurier", "g:2 h f:5 c:3 r:0"), ("Unter Schutz", "g:A d:60 h g:1 f:7"), ("Das Lager", "g:B w:30 f:9 c:5 d:40"),
          ("Die Antwort", "g:0 f:7 r:2 d:55 h"), ("Der Überläufer", "g:2 w:25 f:7 h r:1 d:40"), ("Alle Mann", "g:0 f:8 g:1 f:8 g:B f:8 c:3")]
GANGS = ["kraehen", "saal", "maskierte"]
BANDEN = ["Krähen", "Saal-Syndikat", "Maskierte"]
KLASSEN = ["leibwaechter", "scharfschuetze", "schlaeger", "sanitaeter"]
ARTEN = ["Goto", "Talk", "Call", "Fight", "Collect", "Defend", "Race", "Watch", "Chase"]  # Reihenfolge wie EStep
EFF = ["money", "respect", "loyal", "falk"]

def fehler(nr, text): sys.exit(f"story.txt Zeile {nr}: {text}")

def parse(text):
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
            if len(t) != 5: fehler(nr, "Mission braucht 5 Felder")
            mission = dict(id=t[0].split()[1], titel=t[1], geld=int(t[2]), respekt=int(t[3]), kurz=t[4], kapitel=len(kapitel), schritte=[], sms=[], own=[], guard=None)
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
        elif w[0] == "watch" and len(w) == 2: schritt = neu("Watch", n=int(w[1])); wahl = None
        elif w[0] == "chase" and len(w) == 2: schritt = neu("Chase", gang=GANGS.index(w[1])); wahl = None
        elif w[0] in ("talk", "call"): schritt = neu(w[0].title(), wer=t[0].split(" ", 1)[1]); wahl = None
        elif w[0] in ("fight", "defend") and len(w) == 3:
            if w[2] not in GANGS: fehler(nr, f"Gang {w[2]} unbekannt")
            schritt = neu(w[0].title(), n=int(w[1]), gang=GANGS.index(w[2])); wahl = None
        elif w[0] == "collect" and len(w) == 2: schritt = neu("Collect", n=int(w[1])); wahl = None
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
                if not schritt or schritt["art"] not in ("Talk", "Call"): fehler(nr, "Dialog ohne Gespräch")
                schritt["zeilen"].append(l)
    return kapitel, missionen

def zeile(roh):
    m = re.match(r"([A-ZÄÖÜ][\w ]+?): (.+)", roh.strip())
    if not m: sys.exit(f"nicht verstanden: {roh}")
    return dict(bed="", wer=m[1], text=m[2])

def leer(art, ziel="", **k):
    s = dict(art=art, ziel=ziel, bed="", ort=-1, n=0, gang=0, wer="", zeilen=[], wahl=[]); s.update(k); return s

def ablauf(code, orte, gang, bande, beute, wo):
    """Kurzschrift wie "g:hafen f:6 h" in echte Missionsschritte uebersetzen."""
    aus = []
    for c in code.split():
        a, _, x = c.partition(":")
        if a in "gr":
            o = wo.get(x, x)
            if o not in ORTE: sys.exit(f"{code}: Ort {o} unbekannt")
            aus.append(leer("Goto" if a == "g" else "Race", ("Fahr zum Ziel: " if a == "g" else "Beeil dich: ") + orte[o]["name"], ort=ORTE.index(o)))
        elif a == "f": aus.append(leer("Fight", "Schalte die Gegner aus: " + bande, n=int(x), gang=gang))
        elif a == "d": aus.append(leer("Defend", "Halte die Stellung: " + bande, n=int(x), gang=gang))
        elif a == "c": aus.append(leer("Collect", "Einsammeln: " + beute, n=int(x)))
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
        elif w == "ort": b["orte"].append(dict(id=t[0].split()[1], name=t[1], art=t[2], preis=int(t[3]), geld=max(1, round(int(t[4]) / 4))))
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
            jobs.append(dict(id=f"{b['id']}_{n + 1}", titel=f"{b['name']}: {titel}", geld=700 + 260 * i + 90 * n, respekt=18, kurz=b["vor"][n][0]["text"], art=1, bezirk=i, nach=nach, freund="", sms=[], own=[], guard=None, schritte=[anruf] + ablauf(code, orte, g, b["bande"], b["ware"], wo)))
            nach = jobs[-1]["id"]
        jobs.append(dict(id=f"{b['id']}_8", titel=f"{b['name']}: {b['chef']}", geld=3000 + 900 * i, respekt=80, kurz=f"Die Bande {b['bande']} hat nur noch einen Ort. Danach gehört dir dieser Bezirk.", art=1, bezirk=i, nach=nach, freund="", sms=b["sms"], own=[ORTE.index(E)], guard=None,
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
            jobs.append(dict(id=f"auftrag_{wer}_{n}", titel=t[1], geld=1400 + 380 * i, respekt=20, kurz=t[3], art=2, bezirk=i, nach=f"{wer}_8", freund="", own=[], guard=None, sms=[dict(bed="", wer=kunde, text=t[6])],
                             schritte=[leer("Call", wer=kunde, zeilen=[dict(bed="", wer=kunde, text=t[3]), luc(t[4])])] + ablauf(t[5], orte, gang, BANDEN[gang], "alles Wichtige", {})))
        elif w == "treue":
            kurzid = re.sub(r"\W", "", wer.split()[0].lower()); gang = 1 + k % 2
            jobs.append(dict(id=f"treue_{kurzid}_{n}", titel=f"{wer}: {t[1]}", geld=1500 + 1200 * n, respekt=25, kurz=t[2], art=3, bezirk=-1, nach=f"treue_{kurzid}_{n - 1}" if n > 1 else "", freund=wer, own=[], guard=None, sms=[dict(bed="", wer=wer, text=t[7])],
                             schritte=[leer("Call", wer=wer, zeilen=[dict(bed="", wer=wer, text=t[2]), luc(t[3])])] + ablauf(t[4], orte, gang, BANDEN[gang], "alles Wichtige", {}) + [leer("Talk", "Sprich mit " + wer, wer=wer, zeilen=[dict(bed="", wer=wer, text=t[5]), luc(t[6])])]))
        else: sys.exit(f"auftraege.txt nicht verstanden: {roh}")
    return jobs

AUFBAU = [("Die Lieferung", ["g:X f:6 c:3 h r:S d:40", "g:S w:30 h f:7 c:3 r:S", "r:X f:6 g:Y f:6 c:4 r:S", "g:X w:30 f:8 c:3 r:S d:35"]),
          ("Die Konkurrenz", ["g:X w:35 f:7 h f:5 g:S", "g:Y f:8 c:3 r:X f:6", "g:X h g:Y w:30 f:9", "g:Y w:30 f:7 r:X f:7 c:2"]),
          ("Der Überfall", ["g:S f:9 d:70 h", "r:S f:8 g:X f:8 c:3", "r:S d:60 f:9 h f:5", "g:S f:10 g:Y f:8 r:S d:45"])]
JAGD = ["g:X w:35 f:7 h f:5", "g:Y f:6 r:X w:30 f:8", "g:X h f:7 g:Y f:6 c:2", "r:Y w:30 h h f:8"]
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
            jobs.append(dict(id=f"laden_{t[0]}_{n + 1}", titel=f"{o['name']}: {titel}", geld=700 + 180 * i + 250 * n, respekt=12, kurz=sie, art=4, bezirk=i, nach=nach, freund="", ort=k, sms=[], own=[], guard=None, schritte=[ruf] + ablauf(plan[k % 4], orte, gang, BANDEN[gang], "alles, was uns gehört", wo)))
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
            jobs.append(dict(id=f"kopfgeld_{b}_{n}", titel="Gesucht: " + t[1], geld=1100 + 260 * i, respekt=12, kurz=t[2], art=5, bezirk=i, nach=f"{b}_3", freund="", sms=[], own=[], guard=None, schritte=[ruf] + ablauf(JAGD[(k + i) % 4], orte, gang, t[1] + " und Begleitung", "die Beute", wo)))
        elif w == "kurier":
            sie, ich = t[2].split(" // "); ziele = [ORTE[(i * 5 + n + d) % 60] for d in ((7, 23, 41, 58) if n == 1 else (13, 34, 26, 49))]
            ruf = leer("Call", wer=t[1], zeilen=[dict(bed="", wer=t[1], text=sie), dict(bed="", wer="Lucian", text=ich)])
            jobs.append(dict(id=f"kurier_{b}_{n}", titel="Kurierfahrt für " + t[1], geld=1200 + 200 * i, respekt=12, kurz=sie, art=6, bezirk=i, nach=f"{b}_1", freund="", sms=[], own=[], guard=None, schritte=[ruf] + ablauf(f"g:{ORTE[i * 5 + n]} c:2 " + " ".join("r:" + z for z in ziele), orte, gang, "", "die Lieferung", {})))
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
            j = dict(id=f"coup_{t[0]}_{n}", titel=f"{t[1]}: " + ("Ausspähen", "Vorbereiten", "Das Ding")[n - 1], geld=(2 + 2 * n) * (900 + 250 * i), respekt=20 * n, kurz=z[0]["text"], art=7, bezirk=i, nach=nach, freund="", sms=[], own=[], guard=None,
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
            jobs.append(dict(id=f"rennen_{b}_{n}", titel="Rennen: " + t[1], geld=900 + 250 * i, respekt=12, kurz=z[0]["text"], art=8, bezirk=i, nach=f"{b}_{2 * n}", freund="", sms=[], own=[], guard=None,
                schritte=[leer("Goto", "Fahr zum Start: " + orte[o[2 * n - 2]]["name"], ort=i * 5 + 2 * n - 2), leer("Talk", "Sprich mit " + z[0]["wer"], wer=z[0]["wer"], zeilen=z)] + ablauf(" ".join("r:" + x for x in runde), orte, 0, "", "", {})))
        elif w == "ring":
            n = int(b); z = [dict(bed="", wer=("Emil Kranich", "Lucian")[k % 2], text=x) for k, x in enumerate(t[2].split(" // "))]; k = ORTE.index("boxhalle")
            jobs.append(dict(id=f"ring_{n}", titel=f"Kampfabend {n}: {t[1]}", geld=1200 * n, respekt=10 + 2 * n, kurz=z[0]["text"], art=9, bezirk=k // 5, nach="casino_2" if n == 1 else f"ring_{n - 1}", freund="", sms=[], own=[], guard=None,
                schritte=[leer("Goto", "Fahr zur Boxhalle Kranich", ort=k), leer("Talk", "Sprich mit Emil Kranich", wer="Emil Kranich", zeilen=z)] + ablauf(RING[(n - 1) // 3], orte, 1 + n % 2, "Herausforderer", "", {})))
        else: sys.exit(f"freizeit.txt nicht verstanden: {roh}")
    return jobs

def alle_zeilen(missionen):
    for m in missionen:
        for s in m["schritte"]:
            yield from ((m, l) for l in s["zeilen"])
            for w in s["wahl"]:
                yield m, w  # Lucian spricht die gewaehlte Antwort
                yield from ((m, l) for l in w["zeilen"])

def vo_id(wer, text): return "VO_" + hashlib.sha1(f"{wer}|{text}".encode(), usedforsecurity=False).hexdigest()[:10]  # nur Dateiname, keine Sicherheit

def c(s): return '"' + "".join(ch if 32 <= ord(ch) < 127 and ch not in '"\\' else "".join(f"\\{b:03o}" for b in ch.encode()) for ch in s) + '"'

def main():
    lies = lambda n: (ROOT / "Story" / n).read_text(encoding="utf-8")
    bezirke = welt(lies("welt.txt")); ORTE.extend(o["id"] for b in bezirke for o in b["orte"])
    kapitel, missionen = parse(lies("story.txt"))
    jobs, orte = krieg(bezirke); jobs += auftraege(lies("auftraege.txt"), bezirke, orte) + geschaefte(lies("geschaefte.txt"), bezirke, orte) + extra(lies("extra.txt"), bezirke, orte) + coups(lies("coups.txt"), bezirke, orte) + freizeit(lies("freizeit.txt"), bezirke, orte)  # nosec B610 - eigene Funktion extra(), kein Datenbankzugriff
    for m in missionen: m.update(art=0, bezirk=-1, nach="", freund="")
    ids = [m["id"] for m in missionen + jobs]
    if len(set(ids)) != len(ids) or len(set(ORTE)) != 60: sys.exit("doppelte Kennung")
    if schlecht := [j["id"] for j in jobs if j["nach"] and j["nach"] not in ids]: sys.exit(f"Vorgaenger fehlt: {schlecht}")
    stimmen = []
    for m, l in alle_zeilen(missionen + jobs):
        wer = l.get("wer", "Lucian"); l["vo"] = vo_id(wer, l["text"])
        if l["vo"] not in {s["id"] for s in stimmen}: stimmen.append(dict(id=l["vo"], sprecher=wer, text=l["text"], mission=m["id"]))
    # Flache Liste statt verschachtelter C++-Tabelle: uebersetzt in Sekunden und braucht keinen Stapelspeicher.
    f = []
    def liste(xs, schreib): f.append(len(xs)); [schreib(x) for x in xs]
    line = lambda l: f.extend([l["bed"], l["wer"], l["text"], l.get("vo", "")])
    def wahl(w): f.extend([w["text"], w["vo"], *(w[k] for k in EFF), w["flag"]]); liste(w["zeilen"], line)
    def schritt(s): f.extend([ARTEN.index(s["art"]), s["bed"], s["ziel"], s["ort"], s["n"], s["gang"], s["wer"]]); liste(s["zeilen"], line); liste(s["wahl"], wahl)
    def mission(m):
        g = m["guard"] or ("", 0)
        f.extend([m["id"], m["titel"], m["kurz"], m.get("kapitel", 0), m["geld"], m["respekt"]]); liste(m["schritte"], schritt); liste(m["sms"], line); liste(m["own"], f.append)
        f.extend([g[0], g[1], m["art"], m["bezirk"], m["nach"], m["freund"], m.get("ort", -1)])
    liste(kapitel, f.extend)
    liste(bezirke, lambda b: f.extend([b["id"], b["name"], b["bande"], b["chef"], b["seite"]]))
    liste([o for b in bezirke for o in b["orte"]], lambda o: f.extend([o["id"], o["name"], o["x"], o["y"], o["art"], o["preis"], o["geld"], o["bezirk"]]))
    liste(missionen, mission); liste(jobs, mission)
    o = ["// Automatisch erzeugt von Tools/story_bauen.py - nicht von Hand aendern.", "static const char* const GData[] = {"]
    o += [",".join(c(str(x)) for x in f[i:i + 8]) + "," for i in range(0, len(f), 8)] + ["};"]
    ziel = {ROOT / "Source/TheCalloway/Core/StoryData.inl": "\n".join(o) + "\n",
            ROOT / "Story/stimmen.json": json.dumps(stimmen, ensure_ascii=False, indent=1) + "\n"}
    if "--check" in sys.argv:
        alt = [str(p) for p, t in ziel.items() if not p.exists() or p.read_text(encoding="utf-8") != t]
        sys.exit("veraltet: " + ", ".join(alt) if alt else 0)
    for p, t in ziel.items(): p.write_text(t, encoding="utf-8", newline="\n")
    zeichen = sum(len(s["text"]) for s in stimmen)
    print(f"{len(kapitel)} Kapitel, {len(missionen)} Story-Missionen, {len(jobs)} weitere Missionen, {len(bezirke)} Bezirke, {len(ORTE)} Orte, {len(stimmen)} Sprachzeilen, {zeichen} Zeichen, {len({s['sprecher'] for s in stimmen})} Sprecher")
if __name__ == "__main__": main()
