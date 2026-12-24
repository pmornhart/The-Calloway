#!/usr/bin/env python3
"""Prueft die Regie fuer die Sprachaufnahmen (Story/regie.json).

Jede Zeile aus Story/stimmen.json kann eine Regie-Fassung haben: derselbe Text, dazu Anweisungen in eckigen
Klammern, zum Beispiel "[softly] Mara. [short pause] Ich habe zwoelf Jahre ...". ElevenLabs (Modell eleven_v4)
spricht die Klammern nicht mit, sondern spielt sie: leiser, mit Pause, mit einem Schmunzeln.
Der gesprochene Text bleibt Zeichen fuer Zeichen gleich, deshalb passen Untertitel und Aufnahme immer zusammen.

  python3 Tools/regie_pruefen.py                  prueft Story/regie.json
  python3 Tools/regie_pruefen.py --alle           zusaetzlich: jede Zeile braucht eine Regie
  python3 Tools/regie_pruefen.py --teil AUS.json --soll EIN.json    prueft eine Teildatei (genau die Zeilen aus EIN)
  python3 Tools/regie_pruefen.py --liste          zeigt die erlaubten Anweisungen
"""
import argparse, collections, json, os, re, sys

WURZEL = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))

# Haltung und Gefuehl
HALTUNG = """calm warmly dryly amused mischievously sarcastic tired weary serious cold stern angry annoyed irritated
nervous anxious worried relieved sad bitter proud confident cheerful excited curious surprised shocked suspicious
skeptical disbelieving threatening pleading tender wistful matter-of-fact businesslike impatient hesitant embarrassed
defiant respectful formal casual deadpan gently firmly resigned smug grateful apologetic frightened desperate urgent
thoughtful sincere playful teasing mocking grim reassuring commanding solemn delighted hopeful flattering
conspiratorial confidential flirtatious indignant sheepish stunned""".split()
# Sprechweise
WEISE = ["softly", "quietly", "low voice", "whispers", "slowly", "quickly", "emphatically", "under breath", "loudly",
         "shouting", "calling out", "breathless", "mumbling", "hoarse", "raspy", "slurred"]
# Laute ohne Worte: sparsam, hoechstens einer je Zeile
LAUTE = ["sighs", "exhales", "chuckles", "laughs softly", "laughs", "clears throat", "scoffs", "gasps", "groans",
         "sniffs", "coughs", "hums"]
PAUSEN = ["short pause", "pause", "long pause"]
ERLAUBT = set(HALTUNG) | set(WEISE) | set(LAUTE) | set(PAUSEN)
MAX_TAGS, MAX_PAUSEN, MAX_LAUTE, MAX_ZUSATZ = 5, 2, 1, 70
KLAMMER = re.compile(r"\[([^\[\]]*)\]")
SATZZEICHEN = ".!?,;:\u2026\u2013\u2014-\u201c\u201d\"'"


def glatt(text):
    return re.sub(r"\s+", " ", text).strip()


def ohne_regie(prompt):
    return glatt(KLAMMER.sub(" ", prompt))


def pruefe_zeile(text, prompt):
    """Gibt eine Liste von Fehlern zurueck (leer = in Ordnung)."""
    fehler = []
    if not isinstance(prompt, str) or not prompt.strip():
        return ["leer"]
    if prompt != prompt.strip() or "  " in prompt or "\n" in prompt:
        fehler.append("ueberfluessige Leerzeichen oder Zeilenumbruch")
    tags = KLAMMER.findall(prompt)
    if "[" in KLAMMER.sub("", prompt) or "]" in KLAMMER.sub("", prompt):
        fehler.append("Klammer nicht geschlossen")
    ist, soll = ohne_regie(prompt), glatt(text)
    if ist != soll:
        k = next((n for n, (a, b) in enumerate(zip(ist, soll)) if a != b), min(len(ist), len(soll)))
        fehler.append("gesprochener Text veraendert ab Zeichen %d: steht '%s', muss '%s'" % (k, ist[max(0, k - 12):k + 18], soll[max(0, k - 12):k + 18]))
    for m in KLAMMER.finditer(prompt):
        davor = KLAMMER.sub("", prompt[:m.start()]).rstrip()
        if davor and davor[-1] not in SATZZEICHEN:
            fehler.append("Anweisung [%s] steht mitten im Satz (nur am Zeilenanfang oder nach einem Satzzeichen)" % m.group(1))
            break
    for t in tags:
        if t not in ERLAUBT:
            fehler.append("unbekannte Anweisung [%s]" % t)
    if not tags:
        fehler.append("keine Anweisung")
    if len(tags) > MAX_TAGS:
        fehler.append("mehr als %d Anweisungen" % MAX_TAGS)
    if sum(t in PAUSEN for t in tags) > MAX_PAUSEN:
        fehler.append("mehr als %d Pausen" % MAX_PAUSEN)
    if sum(t in LAUTE for t in tags) > MAX_LAUTE:
        fehler.append("mehr als ein Laut (chuckles, sighs ...)")
    if prompt.rstrip().endswith("]"):
        fehler.append("Anweisung am Ende wirkt auf nichts")
    if re.match(r"\[(%s)\]" % "|".join(PAUSEN), prompt):
        fehler.append("Pause am Anfang")
    if re.search(r"\[(?:%s)\]\s*\[(?:%s)\]" % ("|".join(PAUSEN), "|".join(PAUSEN)), prompt):
        fehler.append("zwei Pausen hintereinander")
    if re.search(r"\]\S", prompt) or re.search(r"[^\s]\[", prompt):
        fehler.append("Leerzeichen vor und nach jeder Klammer")
    if len(prompt) - len(glatt(text)) > MAX_ZUSATZ:
        fehler.append("Regie laenger als %d Zeichen" % MAX_ZUSATZ)
    return fehler


def lade(pfad):
    with open(pfad, encoding="utf-8") as f:
        return json.load(f)


def main():
    p = argparse.ArgumentParser(description=__doc__.split("\n")[0])
    p.add_argument("--alle", action="store_true")
    p.add_argument("--teil")
    p.add_argument("--soll")
    p.add_argument("--liste", action="store_true")
    a = p.parse_args()
    if a.liste:
        for name, w in (("Haltung", HALTUNG), ("Sprechweise", WEISE), ("Laute", LAUTE), ("Pausen", PAUSEN)):
            print("%s: %s" % (name, ", ".join("[%s]" % x for x in w)))
        return 0
    zeilen = {z["id"]: z for z in lade(os.path.join(WURZEL, "Story", "stimmen.json"))}
    pfad = a.teil or os.path.join(WURZEL, "Story", "regie.json")
    try:
        regie = lade(pfad)
    except OSError:
        if a.teil or a.alle:
            print("FEHLER: %s fehlt" % pfad)
            return 1
        print("Regie: keine Story/regie.json, alle Zeilen werden ohne Regie gesprochen.")
        return 0
    except ValueError as e:
        print("FEHLER: %s ist kein gueltiges JSON: %s" % (pfad, e))
        return 1
    if not isinstance(regie, dict):
        print("FEHLER: erwartet wird {\"VO_...\": \"Text mit [Anweisung]\"}")
        return 1
    soll = set(zeilen)
    if a.soll:
        soll = {z["id"] for z in lade(a.soll)}
    fehler = []
    for i, prompt in regie.items():
        if i not in zeilen:
            fehler.append("%s: diese Zeile gibt es nicht (mehr)" % i)
            continue
        if a.soll and i not in soll:
            fehler.append("%s: gehoert nicht in diese Teildatei" % i)
            continue
        for f in pruefe_zeile(zeilen[i]["text"], prompt):
            fehler.append("%s (%s): %s" % (i, zeilen[i]["sprecher"], f))
    fehlt = [i for i in zeilen if i in soll and i not in regie]
    if (a.alle or a.soll) and fehlt:
        fehler.append("%d Zeilen ohne Regie, z. B. %s" % (len(fehlt), ", ".join(fehlt[:5])))
    for f in fehler[:60]:
        print("FEHLER:", f)
    if len(fehler) > 60:
        print("... und %d weitere" % (len(fehler) - 60))
    gut = [i for i in regie if i in zeilen]
    text = sum(len(zeilen[i]["text"]) for i in gut)
    mit = sum(len(regie[i]) for i in gut)
    alle_tags = [t for i in gut for t in KLAMMER.findall(regie[i])]
    laute = sum(1 for i in gut if any(t in LAUTE for t in KLAMMER.findall(regie[i])))
    haeufig = ", ".join("%s %d" % kv for kv in collections.Counter(alle_tags).most_common(8))
    print("Regie: %d von %d Zeilen, %.1f Anweisungen je Zeile, %d statt %d Zeichen (+%d %%), Laute in %d Zeilen."
          % (len(gut), len(soll), len(alle_tags) / max(1, len(gut)), mit, text, round(100 * (mit - text) / max(1, text)), laute))
    if haeufig:
        print("Am haeufigsten:", haeufig)
    if fehler:
        print("%d Fehler." % len(fehler))
        return 1
    return 0


if __name__ == "__main__":
    sys.exit(main())
