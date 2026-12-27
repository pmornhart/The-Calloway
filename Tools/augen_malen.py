"""Faerbt die Iris der Figuren natuerlich um. Die MakeHuman-Vorlage ist fuer alle dieselbe und dunkelrot.
Aufruf: python Tools/augen_malen.py [ordner]      Darf beliebig oft laufen, das Ergebnis bleibt gleich."""
import glob, os, sys
import numpy as np
from PIL import Image

BRAUN, DUNKEL, HASEL, GRUEN, GRAU, BLAU = (66, 43, 27), (46, 31, 22), (70, 56, 36), (58, 63, 46), (60, 65, 68), (54, 66, 77)
FARBEN = {"Lucian": GRAU, "Mann1": BLAU, "Mann2": BRAUN, "Mann3": HASEL, "Mann4": GRAU, "Frau1": BRAUN, "Frau2": GRUEN, "Frau3": DUNKEL, "Frau4": HASEL, "Frau5": BLAU,
          "Leib1": DUNKEL, "Leib2": BRAUN, "LeibF": DUNKEL, "Gang1": BRAUN, "Gang2": HASEL, "Gang3": BLAU}
# Mitte beider Augen und Radien im Bild, als Anteil der Kantenlaenge
MITTEN, IRIS, PUPILLE = ((.7041, .2969), (.2881, .7090)), .117, .040


def main(pfad, name):
    bild = Image.open(pfad).convert("RGBA"); a = np.asarray(bild).astype(float); n = a.shape[0]; y, x = np.mgrid[0:n, 0:n] / n
    for cx, cy in MITTEN:
        r = np.hypot(x - cx, y - cy); rot, gruen = a[(r < .09) & (r > .06)][:, :2].mean(0)
        if rot < 3 * gruen: continue  # schon gemalt
        ring = (r < IRIS) & (r > PUPILLE)
        hell = a[..., :3].max(2); mittel = hell[ring].mean(); maser = np.clip(hell / mittel, .35, 1.7) ** .8          # Fasern bleiben, nur die Farbe wechselt
        t = np.clip((r - PUPILLE) / (IRIS - PUPILLE), 0, 1); tiefe = (1.12 - .22 * t) * np.clip((1 - t) / .16, .30, 1)     # aussen der dunkle Ring
        neu = np.array(FARBEN[name], float) * (maser * tiefe)[..., None]; neu *= np.clip((r - PUPILLE * .8) / (PUPILLE * .35), .06, 1)[..., None]
        m = np.clip((IRIS - r) / .008, 0, 1)[..., None]; a[..., :3] = a[..., :3] * (1 - m) + np.clip(neu, 0, 255) * m
    # Augapfel ist nie reinweiss: etwas dunkler und waermer, zum Rand hin mehr
    weiss = np.clip((a[..., :3].min(2) - 95) / 60, 0, 1)[..., None]; r = np.minimum(*(np.hypot(x - cx, y - cy) for cx, cy in MITTEN)); rand = np.clip((r - IRIS) / .16, 0, 1)[..., None]; ziel = np.array((186, 176, 168.)) * (1 - .24 * rand); a[..., :3] = a[..., :3] * (1 - weiss) + np.minimum(a[..., :3], ziel) * weiss
    Image.fromarray(a.round().astype(np.uint8), "RGBA").save(pfad)


if __name__ == "__main__":
    ordner = sys.argv[1] if len(sys.argv) > 1 else os.path.join(os.path.dirname(__file__), "..", "Rohdaten", "Modelle")
    for p in sorted(glob.glob(os.path.join(ordner, "T_*_Augen.png"))): main(p, os.path.basename(p)[2:-10])
