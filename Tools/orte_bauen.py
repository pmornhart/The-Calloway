"""Baut die eigenen Haeuser aller Orte, Laeden und Clubs mit ihrem Inneren (Tools/orte/*.py), dazu gemeinsame Moebel und die Tabelle Source/TheCalloway/Core/OrteData.inl.

Aufruf: python Tools/orte_bauen.py [Kennung ...] [bild=ordner [nuraussen|nurinnen]] [alles] [tabelle]
  Kennungen allein: nur bauen und zaehlen; bild=ordner: Nachtbild von aussen und Bild von innen; alles: FBX nach Rohdaten/Modelle schreiben
"""
import importlib, json, math, os, sys, time
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__))); sys.path.insert(1, os.path.join(os.path.dirname(os.path.abspath(__file__)), "orte"))
import bpy
import orte_teile as T
import orte_moebel  # noqa: F401
W = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
ORTE = {}


def ort(kennung, breite, tiefe, vor, reihe=False, kamera=None, innen=None, begehbar=True, grund=""):
    """kamera: (von, nach, Brennweite) fuer das Aussenbild, innen: dasselbe fuer das Innere, auch als Liste"""
    def an(f): ORTE[kennung] = dict(f=f, b=breite, t=tiefe, vor=vor, reihe=reihe, kamera=kamera, innen=innen, begehbar=begehbar, grund=grund); return f
    return an


def baue(id_):
    o = ORTE[id_]; g = T.neu(id_, o["b"], o["t"], o["vor"]); o["f"]()
    for x0, x1, y0, y1, h in g.raeume:  # grosse Raeume brauchen mehr Licht: hoechstens 13 qm je Einheit, in dunklen Saelen 30
        l = [i for i, q in enumerate(g.lichter) if x0 <= q[0] <= x1 and y0 <= q[1] <= y1]; s = sum(g.lichter[i][4] for i in l)
        if s: m = min(4., max(1. if g.dunkel else 1.4, (x1 - x0) * (y1 - y0) / (30. if g.dunkel else 13.) / s)); g.lichter = [(*q[:4], q[4] * m, *q[5:]) if i in l else q for i, q in enumerate(g.lichter)]
    return g


def bilder(id_, ordner):
    import orte_vorschau as V
    o = ORTE[id_]; g = baue(id_); r = V.aufbauen(g) + V.umfeld(g, o["reihe"]); b, h = o["b"], max(g.hoch, 5)
    ab = max(b * .95, h * 1.25) + 3; von, nach, weit = o["kamera"] or ((-ab * .42, -ab, 1.9), (0, 2, h * .42), 24); r += V.setze_figur(1.7 if b < 16 else 2.6, -1.6 if o["vor"] < 4 else -2.4, -70)
    f = []
    if "nurinnen" not in sys.argv: V.kamera(von, nach, weit, True); V.bild(f"{ordner}/{id_}_aussen.png", .6)
    if o["begehbar"] and o["innen"] and "nuraussen" not in sys.argv:
        for i, (von, nach, weit, fig) in enumerate(o["innen"] if isinstance(o["innen"], list) else [o["innen"]]):
            f = V.setze_figur(*fig); V.kamera(von, nach, weit); V.bild(f"{ordner}/{id_}_innen{i or ''}.png", .5); V.weg(f)
    V.weg(r); return g


def main():
    for n in sorted(os.listdir(os.path.join(W, "Tools", "orte"))):
        if n.endswith(".py") and n != "gemeinsam.py": importlib.import_module(n[:-3])
    a = sys.argv[1:]; ordner = next((x[5:] for x in a if x.startswith("bild=")), None); nur = [x for x in a if x in ORTE] or list(ORTE)
    if ordner:
        import orte_vorschau as V
        V.einrichten(); os.makedirs(ordner, exist_ok=True)
    else: bpy.ops.wm.read_factory_settings(use_empty=True)
    if "alles" in a or "tabelle" in a: import orte_ausgeben; orte_ausgeben.schreibe(sys.modules[__name__], W, nur, "alles" in a); return
    for i in nur:
        t = time.time(); g = bilder(i, ordner) if ordner else baue(i); n = {q: sum(len(p) for p, _, _ in g.netze[q]) for q in g.netze}; print("##", i, n, "Moebel", len(g.moebel), "hoch", round(g.hoch, 1), f"{time.time() - t:.0f}s", flush=True)


if __name__ == "__main__": sys.modules["orte_bauen"] = sys.modules["__main__"]; main()
