"""Klang der eigenen Wagen. Motor und Quietschen sind echte Aufnahmen (CC0, siehe Rohdaten/Sounds/QUELLEN.txt): Ein Stueck wird auf gleiche Drehzahl gezogen
und zur nahtlosen Schleife geschnitten. Das Spiel mischt die fuenf Schleifen nach Drehzahl und Gas (FMotor::Spur in CallowayFahrt.h, dort stehen dieselben Drehzahlen).
Knallen beim Schalten, Fahrtwind und der dumpfe Schlag bei Unfaellen sind errechnet.
Aufruf: python3 Tools/motor_bauen.py [ordner mit caprice.ogg muscle.ogg burnout.ogg]   Ohne Ordner entstehen nur die errechneten Klaenge."""
import subprocess, sys, wave
from pathlib import Path
import numpy as np
SR = 44100
OUT = Path(__file__).resolve().parent.parent / "Rohdaten/Sounds"
G = np.random.default_rng(88)
# Name: Aufnahme, von, bis (s), Zuendungen je Sekunde von, bis, Ziel, Laenge der Schleife. Ein V8 zuendet viermal je Umdrehung: Ziel * 15 = Drehzahl.
STUECKE = {"Motor_Leer": ("caprice", 18.5, 24.5, 56, 68, 62, 3.6), "Motor_Tief": ("caprice", 62.5, 66, 88, 103, 97, 2.4), "Motor_Mitte": ("muscle", 165, 167.7, 150, 230, 185, 1.7),
           "Motor_Hoch": ("muscle", 170.3, 172, 180, 300, 250, 1.2), "Motor_Schub": ("caprice", 11.8, 14.2, 85, 115, 103, 1.8)}

def lade(f): return np.frombuffer(subprocess.run(["ffmpeg", "-v", "error", "-i", str(f), "-ac", "1", "-ar", str(SR), "-f", "f32le", "-"], capture_output=True, check=True).stdout, "<f4")
def zuendung(x, a, b, lo, hi, hop=.02, win=.16, zaeh=.012):
    """Wie oft es je Sekunde zuendet, Zeitpunkt fuer Zeitpunkt: Summe der Obertoene, dann der glatteste Weg durch alle Bilder."""
    n = int(win * SR); w = np.hanning(n); fs = np.arange(lo, hi, (hi - lo) / 400); wann = np.arange(a, b, hop); m = []; fr = SR / 65536
    for z in wann:
        s = x[int(z * SR) - n // 2:int(z * SR) - n // 2 + n]; s = np.pad(s, (0, n - len(s))); X = np.log(np.abs(np.fft.rfft(s * w, 65536)) + 1e-4); X = X - np.convolve(X, np.ones(101) / 101, "same")
        m.append(sum(X[(fs * k / fr).round().astype(int)] / k ** .3 for k in range(1, 7)) - .5 * sum(X[(fs * (k - .5) / fr).round().astype(int)] for k in (1, 2, 3)))
    m = np.array(m); teuer = (np.abs(np.subtract.outer(np.log(fs), np.log(fs))) / zaeh) ** 2; k = m[0]; zurueck = []
    for z in m[1:]: q = k[None, :] - teuer; zurueck.append(q.argmax(1)); k = q.max(1) + z
    i = k.argmax(); weg = [i]
    for q in zurueck[::-1]: i = q[i]; weg.append(i)
    return wann, fs[np.array(weg[::-1])]
def gleich(x, a, b, lo, hi, ziel):  # gleiche Drehzahl von vorn bis hinten
    wann, f = zuendung(x, a, b, lo, hi); f = np.array([np.median(f[max(0, i - 4):i + 5]) for i in range(len(f))]); f = np.convolve(np.pad(f, 3, "edge"), np.ones(7) / 7, "valid")
    t = np.arange(int(a * SR), int(b * SR)) / SR; ph = np.cumsum(np.interp(t, wann, f)) / SR; n = int(ph[-1] / ziel * SR); return np.interp(np.interp(np.arange(n) / SR * ziel, ph, t) * SR, np.arange(len(x)), x)
def schleife(y, lang, blende=.22):
    """Sucht die Stelle, an der das Ende dem Anfang am aehnlichsten ist, und blendet dort ueber."""
    n = int(blende * SR); kopf = y[:n]; beste = (-2, 0)
    for d in range(int(lang * SR * .85), min(len(y) - n, int(lang * SR * 1.15)), 3):
        s = y[d:d + n]; c = (kopf * s).sum() / np.sqrt((kopf ** 2).sum() * (s ** 2).sum() + 1e-9)
        if c > beste[0]: beste = (c, d)
    c, d = beste; g = np.linspace(0, 1, n); w = np.sqrt(g * g + (1 - g) ** 2 + 2 * max(0, c) * g * (1 - g)); z = y[:d].copy(); z[:n] = (y[:n] * g + y[d:d + n] * (1 - g)) / w; return z, c
def ebne(y): h = np.sqrt(np.convolve(y * y, np.ones(8820) / 8820, "same")) + 1e-4; return y / h * h.mean()
def ohne_brummen(y, f=32): X = np.fft.rfft(y); r = np.fft.rfftfreq(len(y), 1 / SR); return np.fft.irfft(X * ((r / f) ** 2 / (1 + (r / f) ** 4) ** .5), len(y))
def echte(ordner):
    for name, (datei, a, b, lo, hi, ziel, lang) in STUECKE.items():
        z, c = schleife(ebne(ohne_brummen(gleich(lade(ordner / f"{datei}.ogg"), a, b, lo, hi, ziel))), lang); z = np.tanh(z / z.std() * .24 * 1.15) / 1.15; schreibe(name, z, .92 if name != "Motor_Schub" else .8); print(name, round(len(z) / SR, 2), "s, Naht", round(c, 2), ", laut", round(z.std() / np.abs(z).max() * .92, 2))
    y = lade(ordner / "burnout.ogg"); z, c = schleife(ebne(ohne_brummen(y[int(4.1 * SR):int(7.0 * SR)], 120)), 2.2, .3); schreibe("Quietschen", z, .8); print("Quietschen", round(len(z) / SR, 2), "s, Naht", round(c, 2))

def rauschen(n, tief, hoch, fr):
    X = np.fft.rfft(G.normal(size=n)) * (1 / (1 + (fr / hoch) ** 4) ** .5) * ((fr / tief) ** 2 / (1 + (fr / tief) ** 4) ** .5); y = np.fft.irfft(X, n); return y / y.std()

def schreibe(name, x, spitze=.9):
    x = x / max(1e-9, np.abs(x).max()) * spitze
    with wave.open(str(OUT / f"{name}.wav"), "wb") as w: w.setnchannels(1); w.setsampwidth(2); w.setframerate(SR); w.writeframes((x * 32767).astype("<i2").tobytes())

def hall(x, s, menge):
    n = int(s * SR); ir = G.normal(size=n) * np.exp(-np.linspace(0, 7, n)); fr = np.fft.rfftfreq(n, 1 / SR); ir = np.fft.irfft(np.fft.rfft(ir) / (1 + (fr / 3000) ** 2), n); ir /= np.sqrt((ir ** 2).sum()); L = len(x) + n
    return np.concatenate([x, np.zeros(n)]) + menge * np.fft.irfft(np.fft.rfft(x, L) * np.fft.rfft(ir, L), L)

def knallen():
    """Unverbranntes Benzin im heissen Auspuff: zwei, drei trockene Schlaege, wenn unter Last geschaltet oder das Gas losgelassen wird."""
    x = np.zeros(int(.55 * SR))
    for wann, kraft in ((.012, 1.0), (.074, .55), (.118, .72), (.205, .30)):
        p = np.arange(int(.12 * SR)) / SR; fr = np.fft.rfftfreq(len(p), 1 / SR); r = np.fft.irfft(np.fft.rfft(G.normal(size=len(p))) / (1 + (fr / 2100) ** 2), len(p)); r /= r.std()
        y = np.minimum(1, p / .0004) * (r * .55 * np.exp(-p * 95) + 1.2 * np.sin(2 * np.pi * (128 * p - 160 * p * p)) * np.exp(-p * 48)); a = int(wann * SR); x[a:a + len(y)] += kraft * y[:len(x) - a]
    schreibe("Motor_Knall", hall(np.tanh(x * 1.5), .5, .35), .85)

def wind():
    n = int(6 * SR); fr = np.fft.rfftfreq(n, 1 / SR); y = rauschen(n, 90, 480, fr) + .30 * rauschen(n, 700, 2600, fr) * np.clip(1 + .35 * rauschen(n, .3, 2.5, fr), .2, 2); schreibe("Fahrtwind", y, .6)

def wucht():
    """Zwei Tonnen Blech treffen auf etwas Festes. Liegt unter der Aufnahme des Unfalls."""
    p = np.arange(int(1.3 * SR)) / SR; fr = np.fft.rfftfreq(len(p), 1 / SR); tief = lambda f: np.fft.irfft(np.fft.rfft(G.normal(size=len(p))) / (1 + (fr / f) ** 4) ** .5, len(p))
    y = 1.6 * np.sin(2 * np.pi * (44 * p + 2.6 * (1 - np.exp(-p * 26)))) * np.exp(-p * 6.5) + tief(260) * 6 * np.exp(-p * 13) + tief(1500) * 1.6 * np.exp(-p * 30)
    aechzt = tief(900) * 3 * np.exp(-((p - .34) / .16) ** 2) * (.5 + .5 * np.sin(2 * np.pi * (52 * p + 30 * p * p))); schreibe("Crash_Wucht", hall(np.tanh((y + .5 * aechzt) * 1.1) * np.minimum(1, p / .001), 1.1, .25), .95)

def main():
    if len(sys.argv) > 1: echte(Path(sys.argv[1]))
    knallen(); wind(); wucht()
if __name__ == "__main__": main()
