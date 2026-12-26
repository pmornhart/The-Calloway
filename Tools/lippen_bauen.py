"""Liest aus jeder Aufnahme, wie weit und wie breit der Mund steht und wie laut sie ist, und schreibt Source/TheCalloway/Core/LippenData.inl.

Aufruf: python3 Tools/lippen_bauen.py          neu bauen (nach jeder neuen Stimme)
        python3 Tools/lippen_bauen.py pruefe   nur nachsehen, ob jede Aufnahme Lippen hat
25 Bilder je Sekunde, je Bild zwei Ziffern: Oeffnung 0-9 aus der Lautstaerke, Breite 0-9 aus dem Klang (0 = rund wie bei U, 9 = breit wie bei I).
Dazu ein Faktor fuer die Lautstaerke, damit niemand untergeht oder schreit. Die Aufnahmen selbst bleiben, wie sie sind.
Braucht numpy und ffmpeg.
"""
import glob
import os
import subprocess
import sys
from concurrent.futures import ThreadPoolExecutor

WURZEL = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
ZIEL = os.path.join(WURZEL, "Source/TheCalloway/Core/LippenData.inl")
TAKT, RATE, ZIEL_DB = 25, 16000, -19


def aufnahmen():
    alle = {}
    for f in sorted(glob.glob(os.path.join(WURZEL, "Rohdaten/Stimmen/VO_*.*"))):
        k, e = os.path.splitext(os.path.basename(f))
        if e in (".ogg", ".wav"): alle.setdefault(k, f)
    return alle


def faktor(ton):
    """Gleicht die Lautstaerke an. Gemessen wird nur, wo gesprochen wird. Fluestern bleibt etwas leiser, Rufen etwas lauter, nichts uebersteuert."""
    import numpy as np
    teile = ton[:len(ton) // 1600 * 1600].reshape(-1, 1600)
    kraft = np.sqrt((teile ** 2).mean(1)) if len(teile) else np.array([0.])
    wach = kraft[kraft > kraft.max() * .1]
    if not len(wach) or kraft.max() < 1e-4: return 1.
    db = ZIEL_DB - 20 * np.log10(np.sqrt((wach ** 2).mean()))
    db = min(max(db * .75, -6), 10, -1 - 20 * np.log10(np.abs(ton).max()))
    return round(float(10 ** (db / 20)), 2)


def lippen(datei):
    import numpy as np
    roh = subprocess.run(["ffmpeg", "-v", "error", "-nostdin", "-i", datei, "-ac", "1", "-ar", str(RATE), "-f", "s16le", "-"], capture_output=True, check=True).stdout
    ton = np.frombuffer(roh, "<i2").astype(float) / 32768
    laut_x = faktor(ton)
    schritt, fenster = RATE // TAKT, 800
    n = len(ton) // schritt + 1
    ton = np.concatenate([np.zeros(fenster // 2), ton, np.zeros(fenster + schritt)])
    teile = np.stack([ton[i * schritt:i * schritt + fenster] for i in range(n)]) * np.hanning(fenster)
    spek = np.abs(np.fft.rfft(teile, 1024)) ** 2
    hz = np.fft.rfftfreq(1024, 1 / RATE)
    band = lambda a, b: spek[:, (hz >= a) & (hz < b)].sum(1) + 1e-9
    # Nur Stimmhaftes oeffnet den Mund. Zischlaute sind laut, der Mund bleibt dabei fast zu.
    stimme = np.sqrt(band(250, 3200)); zischen = band(4000, 7900) / (band(250, 3200) + band(4000, 7900))
    laut = np.percentile(stimme, 92) + 1e-6
    offen = np.clip((stimme / laut - .06) / .94, 0, 1) ** .6 * (1 - .75 * np.clip(zischen * 1.6 - .3, 0, 1))
    klang = np.log(band(1700, 3200) / band(300, 1000))
    wach = stimme > laut * .12
    mitte, streu = (np.median(klang[wach]), klang[wach].std() + .3) if wach.any() else (0, 1)
    breit = np.where(wach, np.clip(.5 + (klang - mitte) / streu * .28, 0, 1), .5)
    glatt = lambda x: np.convolve(np.pad(x, 1, "edge"), [.2, .6, .2], "valid")
    offen, breit = glatt(offen), glatt(glatt(breit))
    return "".join(f"{min(9, int(o * 9.99))}{min(9, int(b * 9.99))}" for o, b in zip(offen, breit)), laut_x


def main():
    alle = aufnahmen()
    if sys.argv[1:] == ["pruefe"]:
        da = set()
        with open(ZIEL, encoding="utf-8") as f:
            for z in f:
                if z.startswith('{"VO_'): da.add(z.split('"')[1])
        fehlt, zuviel = set(alle) - da, da - set(alle)
        if fehlt or zuviel: sys.exit(f"Lippen passen nicht zu den Aufnahmen: {len(fehlt)} fehlen, {len(zuviel)} zu viel. Bitte Tools/lippen_bauen.py laufen lassen.")
        print(f"OK (lippen): {len(da)} Aufnahmen mit Mundbewegung"); return
    with ThreadPoolExecutor(os.cpu_count()) as p: fertig = list(p.map(lippen, alle.values()))
    with open(ZIEL, "w", encoding="utf-8", newline="\n") as f:
        f.write("// Erzeugt von Tools/lippen_bauen.py. Nicht von Hand aendern. Sortiert nach Kennung.\n")
        for k, (w, x) in zip(alle, fertig): f.write(f'{{"{k}", "{w}", {x:.2f}f}},\n')
    print(len(fertig), "Aufnahmen,", os.path.getsize(ZIEL) // 1024, "KB")


if __name__ == "__main__":
    main()
