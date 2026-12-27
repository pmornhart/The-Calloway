#!/usr/bin/env python3
"""Erzeugt Geraeusche und Musik. Was es als echte Aufnahme gibt, bleibt unangetastet, siehe Rohdaten/Sounds/QUELLEN.txt."""
import shutil, subprocess, wave  # nosec B404 - nur ffmpeg mit festen Angaben
from pathlib import Path
import numpy as np
SR = 44100
OUT = Path(__file__).resolve().parent.parent / "Rohdaten/Sounds"
R = np.random.default_rng(1912)
def t(s): return np.arange(int(s * SR)) / SR
def tief(x, f):  # Tiefpass im Frequenzraum
    X = np.fft.rfft(x); fr = np.fft.rfftfreq(len(x), 1 / SR); return np.fft.irfft(X / (1 + (fr / f) ** 4) ** .5, len(x))
def hoch(x, f): return x - tief(x, f)
def hall(x, s=1.2, m=.25):
    n = int(s * SR); ir = R.normal(size=n) * np.exp(-np.linspace(0, 7, n)); ir = tief(ir, 3500); ir /= np.abs(ir).sum() ** .5 * 6
    L = len(x) + n; return np.concatenate([x, np.zeros(n)]) + m * np.fft.irfft(np.fft.rfft(x, L) * np.fft.rfft(ir, L), L)
def sichern(name, x, pegel=.85, neu=False):
    if not neu and (OUT / f"{name}.ogg").exists(): return  # dafuer gibt es eine echte Aufnahme, die gewinnt immer
    x = x / max(1e-9, np.abs(x).max()) * pegel
    with wave.open(str(OUT / f"{name}.wav"), "wb") as w: w.setnchannels(1); w.setsampwidth(2); w.setframerate(SR); w.writeframes((x * 32767).astype("<i2").tobytes())
def schleife(x, s):  # nahtlos: Ende ueber den Anfang blenden
    n = int(s * SR); f = np.linspace(0, 1, n); y = x[:-n].copy(); y[:n] = y[:n] * f ** .5 + x[-n:] * (1 - f) ** .5; return y
def piano(f, d, v):
    x = t(d); y = sum(np.sin(2 * np.pi * f * k * (1 + .0004 * k * k) * x) * np.exp(-x * (1.1 + .5 * k)) / k ** 1.5 for k in range(1, 9)); y[:200] *= np.linspace(0, 1, 200); return v * y
# --- Radio: vier eigene Stuecke, jedes eine nahtlose Schleife. Eigener Zufall, damit die Geraeusche gleich bleiben. ---
Z = np.random.default_rng(98)
def midi(n): return 440 * 2 ** ((n - 69) / 12)
def huelle(n, an, ab): e = np.ones(n); a, b = min(n, int(an * SR)), min(n, int(ab * SR)); e[:a] = np.linspace(0, 1, a); e[n - b:] *= np.linspace(1, 0, b); return e
def saege(f, x, k=14): return sum(np.sin(2 * np.pi * f * i * x) / i for i in range(1, k) if f * i < 9000)
def rhodes(f, d): x = t(d); return np.sin(2 * np.pi * f * x + 1.6 * np.exp(-x * 5) * np.sin(2 * np.pi * f * x) + .25 * np.exp(-x * 22) * np.sin(2 * np.pi * 14 * f * x)) * np.exp(-x * 1.5) * (1 + .12 * np.sin(2 * np.pi * 4.6 * x)) * huelle(len(x), .004, .1)
def bass(f, d, w=.35): x = t(d); return np.tanh(1.5 * (np.sin(2 * np.pi * f * x) + w * np.sin(4 * np.pi * f * x) + w / 2 * np.sin(6 * np.pi * f * x))) * np.exp(-x * 1.3) * huelle(len(x), .006, .05)
def kick(tief_=46): x = t(.42); return np.tanh(2.2 * np.sin(2 * np.pi * (tief_ * x + 9 * (1 - np.exp(-x * 34)) / 3.4))) * np.exp(-x * 8.5)
def snare(l=.24): x = t(l); return .8 * hoch(Z.normal(size=len(x)), 1500) * np.exp(-x * 5 / l) * .4 + .7 * np.sin(2 * np.pi * 187 * x) * np.exp(-x * 26)
def hut(l=.05): x = t(l); return hoch(Z.normal(size=len(x)), 7500) * np.exp(-x * 4.5 / l) * .32
def flaeche(f, d): x = t(d); return sum(saege(f * q, x + Z.uniform(0, .02), 9) for q in (.996, 1, 1.004)) / 3 * huelle(len(x), .35, .4)
def balg(f, d): x = t(d); return sum(np.sin(2 * np.pi * f * q * i * x) / i ** .9 for q in (1, 1.006) for i in range(1, 9)) * huelle(len(x), .02, .05) * .35
def geige(f, d): x = t(d); v = .006 * f * np.sin(2 * np.pi * 5.6 * x) * np.minimum(1, x * 3); return tief(saege(1, np.cumsum(f + v) / SR, 12), 3400) * huelle(len(x), .07, .09) * .6
class Band:
    def __init__(s, bpm, takte, zaehler=4): s.b = 60 / bpm; s.L = int(takte * zaehler * s.b * SR); s.m = np.zeros(s.L)
    def rein(s, y, beat, v=1.): s.m += v * np.bincount((int(beat * s.b * SR) + np.arange(len(y))) % s.L, y, s.L)  # laeuft ueber das Ende in den Anfang
    def fertig(s, name, dunkel=9000, raum=.2):
        x = np.tile(tief(s.m, dunkel), 2); x = hall(x, 1.6, raum)[s.L:2 * s.L]; x /= np.abs(x).max(); x = np.tanh(1.7 * x); sichern(name, x, .72, True)
        if shutil.which("ffmpeg"):  # als OGG, sonst waeren es je 5 MB
            w = OUT / f"{name}.wav"; subprocess.run(["ffmpeg", "-y", "-v", "error", "-i", str(w), "-c:a", "libvorbis", "-q:a", "5", "-bitexact", str(w.with_suffix(".ogg"))], check=True); w.unlink()  # nosec B603 B607
def reifen():
    """Platzender Reifen und die blanke Felge auf dem Asphalt. Eigener Zufall, die anderen Toene bleiben gleich."""
    G = np.random.default_rng(37); x = t(1.7); n = lambda: G.normal(size=len(x))
    knall = 1.5 * tief(n(), 900) * np.exp(-x * 34) + .9 * np.sin(2 * np.pi * (70 * x + 2.2 * (1 - np.exp(-x * 30)))) * np.exp(-x * 17) + .5 * hoch(n(), 2500) * np.exp(-x * 75)
    zisch = hoch(tief(n(), 8500), 2300) * np.minimum(1, x / .03) * np.exp(-x * 1.9) * (.75 + .25 * np.sin(2 * np.pi * (31 - 9 * x) * x))  # die Luft geht raus, der Gummi flattert
    sichern("Reifen_Knall", hall((knall + .5 * zisch) * huelle(len(x), .0005, .25), .5, .12), .85)
    x = t(4.8); n = lambda: G.normal(size=len(x)); reib = hoch(tief(n(), 5200), 700); klirr = sum(np.sin(2 * np.pi * f * x + 5 * tief(n(), 14)) * a for f, a in ((1130, .30), (1710, .24), (2540, .17), (3890, .10)))
    rau = np.abs(tief(n(), 46)); rau /= rau.mean(); schlag = .55 + .45 * np.maximum(0, np.sin(2 * np.pi * 9.25 * x)) ** 3  # die Felge laeuft unrund
    sichern("Felge", schleife((reib + klirr * (.4 + .6 * rau)) * (.45 + .4 * rau) * schlag, .8), .55)
def tuer():
    """Eine Ladentuer faellt ins Schloss: dumpfer Anschlag im Rahmen, dann die Falle. Eigener Zufall."""
    G = np.random.default_rng(41); x = t(.7); n = lambda: G.normal(size=len(x))
    an = 1.2 * tief(n(), 420) * np.exp(-x * 42) * np.minimum(1, x / .003) + .55 * np.sin(2 * np.pi * (88 * x - 20 * x * x)) * np.exp(-x * 24)
    y = np.maximum(0, x - .046); falle = (x > .046) * (.34 * hoch(tief(n(), 6200), 1500) * np.exp(-y * 170) + .10 * np.sin(2 * np.pi * 2350 * y) * np.exp(-y * 85) + .07 * np.sin(2 * np.pi * 3610 * y) * np.exp(-y * 120))
    sichern("Tuer_zu", hall((an + falle) * huelle(len(x), .0005, .2), .35, .10), .6)
def radio():
    # Samt und Suende: langsamer Soul, schleppende Trommeln
    s = Band(74, 16); akk = [(41, (60, 64, 67, 72)), (40, (59, 62, 67, 71)), (38, (57, 60, 65, 69)), (43, (58, 62, 65, 69)), (41, (60, 64, 67, 72)), (45, (60, 64, 67, 71)), (38, (60, 65, 69, 72)), (43, (59, 65, 69, 74))]
    for k in range(16):
        g, a = akk[k % 8]; o = 4 * k
        for i, n in enumerate(a): s.rein(rhodes(midi(n), 2.6), o + .02 * i, .2); s.rein(rhodes(midi(n), 1.1), o + 2.62 + .015 * i, .12)
        for w, n, l in ((0, g, 1.2), (1.66, g + 7, .4), (2, g + 12, .5), (3.33, g - 1 if k % 2 else g + 5, .5)): s.rein(bass(midi(n), l), o + w, .5)
        for w in (0, 1.66, 2.33): s.rein(kick(), o + w, .75)
        for w in (1.03, 3.03): s.rein(snare(.2), o + w, .5)
        for i in range(8): s.rein(hut(.09 if i == 5 else .04), o + i / 2 + (.13 if i % 2 else 0), .35 + .2 * (i % 2 == 0))
        if k % 4 >= 2:
            for w, n in zip((.66, 1.33, 2, 3), Z.permutation([72, 74, 77, 79, 81])[:4]): s.rein(rhodes(midi(n), 1.4), o + w, .2)
    s.fertig("Radio_Samt", 6500, .3)
    # Asphalt 98: dunkler Beat, tiefer Bass, drei Klaviertoene
    s = Band(86, 16); lauf = (38, 38, 34, 33)
    for k in range(16):
        g = lauf[k % 4]; o = 4 * k
        for w, l in ((0, 1.1), (1.75, .5), (2.5, .9)): x = t(l); s.rein(np.tanh(2.4 * np.sin(2 * np.pi * np.cumsum(midi(g) * (1 + 1.2 * np.exp(-x * 45))) / SR)) * np.exp(-x * 1.6) * huelle(len(x), .002, .08), o + w, .72); s.rein(kick(50), o + w, .7)
        for w in (1, 3): s.rein(snare(.28), o + w, .8); s.rein(hoch(Z.normal(size=int(.09 * SR)), 1100) * np.exp(-t(.09) * 40), o + w + .015, .25)
        for i in range(16):
            if i % 2 == 0 or i in (7, 11): s.rein(hut(.035), o + i / 4 + (.045 if i % 4 == 2 else 0), .7 if i % 4 == 0 else .42)
        if k % 4 == 3:
            for i in range(6): s.rein(hut(.03), o + 3.5 + i / 12, .3 + .06 * i)
        for w, n in ((0, 74), (.75, 77), (1.5, 81), (2.5, 80 if k % 4 == 3 else 77), (3.25, 74)): s.rein(piano(midi(n), 1.6, .5), o + w, .42 if k % 8 < 4 or w < 2 else .25)
        if k >= 8: s.rein(flaeche(midi(62), 4 * s.b), o, .07); s.rein(flaeche(midi((65, 65, 65, 64)[k % 4]), 4 * s.b), o, .07)
    s.fertig("Radio_Asphalt", 8500, .14)
    # Neonwelle: laufender Bass, Arpeggio, breite Flaechen
    s = Band(104, 24); akk = [(33, (57, 60, 64)), (29, (57, 60, 65)), (36, (55, 60, 64)), (31, (55, 59, 62))]
    for k in range(24):
        g, a = akk[k % 4]; o = 4 * k
        for i in range(8): x = t(s.b * .46); s.rein(tief(saege(midi(g + (12 if i % 4 == 3 else 0)), x), 700) * np.exp(-x * 5), o + i / 2, .55)
        for n in a: s.rein(tief(flaeche(midi(n), 4.4 * s.b), 2200), o, .16)
        if k >= 4:
            for i in range(16): n = (a + (a[0] + 12, a[1] + 12))[(i * 2 + i // 5) % 5] + 12; x = t(.2); s.rein(tief(saege(midi(n), x, 8), 3800) * np.exp(-x * 13), o + i / 4, .2); s.rein(tief(saege(midi(n), x, 5), 2200) * np.exp(-x * 13), o + i / 4 + .75, .07)
        for w in range(4): s.rein(kick(52), o + w, .8); s.rein(hut(.07), o + w + .5, .6)
        if k >= 4:
            for w in (1, 3): s.rein(snare(.34), o + w, .75)
        if k >= 8 and k % 8 < 7:
            for w, n, l in (((0, 76, 1.5), (1.5, 74, .5), (2, 72, 2)), ((0, 72, 1), (1, 76, 1), (2, 77, 2)), ((0, 79, 1.5), (1.5, 76, .5), (2, 74, 2)), ((0, 74, 1), (1, 71, 1), (2, 69, 2)))[k % 4]: s.rein(tief(flaeche(midi(n), l * s.b + .2), 3400), o + w, .3)
    s.fertig("Radio_Neon", 9500, .22)
    # Tango am Kai: harte Vier, Balg und Geige in d-Moll
    s = Band(118, 16); akk = [(38, (62, 65, 69)), (38, (62, 65, 69)), (43, (62, 67, 70)), (38, (62, 65, 69)), (45, (61, 64, 67)), (45, (61, 64, 69)), (38, (62, 65, 69)), (45, (61, 64, 67))]
    lied = [((0, 81, 1.5), (1.5, 80, .5), (2, 81, 1), (3, 77, 1)), ((0, 74, 3), (3, 76, .5), (3.5, 77, .5)), ((0, 79, 1.5), (1.5, 77, .5), (2, 76, 1), (3, 74, 1)), ((0, 77, 2), (2, 74, 1.5)), ((0, 76, 1), (1, 73, 1), (2, 69, 1), (3, 73, 1)), ((0, 76, 1.5), (1.5, 77, .5), (2, 79, 1.5)), ((0, 77, 1), (1, 76, .5), (1.5, 74, .5), (2, 73, .5), (2.5, 74, 1.5)), ((0, 73, 1), (1, 76, 1), (2, 81, 1.5))]
    for k in range(16):
        g, a = akk[k % 8]; o = 4 * k
        for w in range(4):
            x = t(.3); s.rein(bass(midi(g + (7 if w == 2 else 0)), .32) * np.exp(-x[0] * 1), o + w, .6)
            for n in a: s.rein(balg(midi(n), .17), o + w, .17 if w % 2 == 0 else .12); s.rein(piano(midi(n - 12), .5, .3), o + w, .2)
        if k % 4 == 3:
            for i, n in enumerate((69, 68, 69)): s.rein(balg(midi(n), .14), o + 3.25 + i / 4, .2)
        for w, n, l in lied[k % 8]: s.rein((geige if k < 8 else balg)(midi(n), l * s.b * .95), o + w, .42 if k < 8 else .34); k >= 8 and s.rein(geige(midi(n - 4 if n % 12 in (9, 2) else n - 3), l * s.b * .95), o + w, .14)
    s.fertig("Radio_Tango", 7000, .24)

def wasser():
    # Ins Hafenbecken fallen und schwimmen: ein dumpfer Schlag, aufspritzendes Wasser, danach Blasen. Eigener Zufall, damit die anderen Geraeusche gleich bleiben.
    W = np.random.default_rng(350); x = t(2.2); n = len(x)
    def blasen(viele, von, bis, f0, f1):
        y = np.zeros(n)
        for _ in range(viele):
            a = int(W.uniform(von, bis) ** 1.0 * SR); d = W.uniform(.02, .07); q = t(d); f = W.uniform(f0, f1); b = np.sin(2 * np.pi * (f * q + f * 2.2 * q * q)) * np.exp(-q * 60) * W.uniform(.2, 1); e = min(n, a + len(b)); y[a:e] += b[:e - a]
        return y
    schlag = 1.5 * tief(W.normal(size=n), 260) * np.exp(-x * 9) * 5; gischt = hoch(tief(W.normal(size=n), 6200), 700) * (np.exp(-x * 5.5) * np.minimum(1, x * 60) + .55 * np.exp(-((x - .42) / .16) ** 2))
    sichern("Platsch", (schlag + .9 * gischt + .5 * blasen(90, .15, 2.0, 280, 900)) * huelle(n, .002, .5), .8)
    x = t(.95); n = len(x); zug = hoch(tief(W.normal(size=n), 2600), 260) * (np.exp(-((x - .16) / .10) ** 2) + .5 * np.exp(-((x - .52) / .2) ** 2)); sichern("Schwimmzug", (zug + .35 * blasen(26, .1, .8, 320, 1100)) * huelle(n, .02, .2), .5)
def buehne():
    """Musik zum kleinen Stueck auf der Buehne, genau so lang wie das Stueck (Core/CallowayStueck.h): Laute und Trommel, wenn sie auftreten, Tupfer beim Reden, am Ende Beifall. Eigener Zufall."""
    G = np.random.default_rng(1603); L = 56.; m = np.zeros(int((L + 3) * SR))
    def rein(y, s, v): a = int(s * SR); m[a:a + len(y)] += v * y[:len(m) - a]
    def laute(f, d=1.8):  # gezupfte Saite nach Karplus und Strong
        p = int(SR / f); n = int(d * SR); y = np.empty(n); y[:p] = tief(G.uniform(-1, 1, p), 4200); y[:p] -= y[:p].mean()
        for a in range(p, n, p - 1): e = min(n, a + p - 1); q = y[a - p:e - p + 1] if a - p >= 0 else y[:e - a + 1]; y[a:e] = .4975 * (q[:e - a] + np.concatenate([q[1:], q[-1:]])[:e - a])
        return y * huelle(n, .001, .2)
    def trommel(): x = t(.35); return np.sin(2 * np.pi * (92 * x + 1.4 * (1 - np.exp(-x * 40)))) * np.exp(-x * 13) + .25 * tief(G.normal(size=len(x)), 1500) * np.exp(-x * 45)
    tanz = [(69, 1), (72, .5), (74, .5), (76, 1), (74, .5), (72, .5), (71, 1), (67, 1), (69, 1), (72, .5), (71, .5), (69, 1), (68, 1), (69, 2)]; grund = [45, 45, 43, 43, 41, 40, 45, 45]; b = .46
    def lied(s, bis, v, hoch_=0):
        z = 0.
        while s + z < bis:
            for n, d in tanz:
                if s + z >= bis: break
                rein(laute(midi(n + hoch_)), s + z, v); rein(laute(midi(n + hoch_ - 12), 1.2), s + z + .012, v * .35); z += d * b
        for i in range(int((bis - s) / (1.5 * b))):
            rein(laute(midi(grund[i % 8]), 2.2), s + i * 1.5 * b, v * .8); rein(trommel(), s + i * 1.5 * b, v * .55)
    lied(.6, 6.6, .5); lied(10.6, 15., .42, 12); lied(24.2, 30.4, .45); lied(44.8, 52.5, .5)
    for s, n in ((12.4, 45), (15.6, 57), (19.6, 64), (27.5, 60), (33.2, 69), (36.0, 65), (39.4, 57)): rein(laute(midi(n), 2.6), s, .28); rein(laute(midi(n + 7), 2.6), s + .13, .2)
    x = t(11.); n = len(x); beifall = np.zeros(n)  # viele Haende, jede klatscht in ihrem eigenen Takt
    for _ in range(70):
        s, takt, laut, f = G.uniform(0, 1.6), G.uniform(.19, .29), G.uniform(.25, 1), G.uniform(900, 2300); ende = G.uniform(6.5, 10.4)
        while s < ende: a = int(s * SR); d = np.arange(1400) / SR; q = (G.normal(size=1400) * np.sin(2 * np.pi * f * d + 1)) * np.exp(-d * 190) * laut * min(1, (ende - s) / 2.5); beifall[a:a + 1400] += q[:n - a]; s += takt * G.uniform(.9, 1.1)
    rein(hoch(tief(beifall, 5200), 350), 41.2, .16); y = hall(m[:int(L * SR)], 1.3, .30)[:int(L * SR)]; y *= huelle(len(y), .01, 1.5)
    sichern("Buehne", y, .6, True)
    if shutil.which("ffmpeg"): w = OUT / "Buehne.wav"; subprocess.run(["ffmpeg", "-y", "-v", "error", "-i", str(w), "-c:a", "libvorbis", "-q:a", "4", "-bitexact", str(w.with_suffix(".ogg"))], check=True); w.unlink()  # nosec B603 B607
def main():
    OUT.mkdir(parents=True, exist_ok=True)
    x = t(.5); knall = R.normal(size=len(x)) * np.exp(-x * 38) + 1.3 * np.sin(2 * np.pi * 70 * x * np.exp(-x * 5)) * np.exp(-x * 20) + .8 * hoch(R.normal(size=len(x)), 3000) * np.exp(-x * 120)
    sichern("Schuss", hall(np.tanh(knall * 1.6), 1.3, .3))
    x = t(.07); sichern("Tippen", np.sin(2 * np.pi * 1250 * x) * np.exp(-x * 90), .35)
    x = t(.8); sichern("Kasse", sum(np.sin(2 * np.pi * f * x) * np.exp(-x * 7) * (x > d) for f, d in ((1568, 0), (2093, .07), (2637, .14))), .5)
    x = t(1.6); sichern("Erfolg", hall(sum(piano(f, 1.6, .5) * 1 for f in (220, 261.6, 329.6, 493.9)), 1.4, .3), .55)
    x = t(3); motor = tief(np.sign(np.sin(2 * np.pi * np.cumsum(38 + 34 * np.sin(np.pi * x / 3)) / SR)) + .5 * R.normal(size=len(x)), 260); sichern("Wagen", motor * np.sin(np.pi * x / 3), .6)
    x = t(4); dreh = 2 * np.pi * 42 * x; sichern("Motor", schleife(tief(sum(np.sin(dreh * k + k) / k ** .8 for k in (.5, 1, 1.5, 2, 3, 4, 6)) + .5 * tief(R.normal(size=len(x)), 300), 420), 1), .5)
    ring = np.zeros(int(2.4 * SR))
    for i, f in enumerate((659.3, 784, 987.8, 784, 659.3, 987.8)): n = piano(f, .5, 1); a = int(i * .16 * SR); ring[a:a + len(n)] += n
    sichern("Klingeln", ring, .6)
    x = t(3.4); sichern("Freizeichen", np.sin(2 * np.pi * 425 * x) * np.clip(np.minimum(x - 1.2, 2.2 - x) * 60, 0, 1), .22)  # Es klingelt beim anderen
    n = 14 * SR; regen = tief(hoch(R.normal(size=n), 500), 6500) * (1 + .15 * tief(R.normal(size=n), .5) * 60)
    for _ in range(1500): a = R.integers(0, n - 900); regen[a:a + 900] += R.uniform(.5, 3) * np.sin(2 * np.pi * R.uniform(900, 3800) * np.arange(900) / SR) * np.exp(-np.arange(900) / R.uniform(40, 160))
    sichern("Regen", schleife(regen, 2), .5)
    # Noir-Jazz in a-Moll: gestrichener Bass, Besen, spaetes Piano
    beat = 60 / 66; takte = 16; L = int(takte * 4 * beat * SR); mus = np.zeros(L + 4 * SR)
    def rein(y, s, v=1): a = int(s * SR); mus[a:a + len(y)] += v * y[:len(mus) - a]
    akk = [(110, (261.6, 329.6, 392, 493.9)), (73.4, (261.6, 349.2, 440, 329.6)), (82.4, (246.9, 293.7, 415.3, 349.2)), (110, (246.9, 261.6, 329.6, 415.3))]
    for b in range(takte):
        g, a = akk[b % 4]; s0 = b * 4 * beat
        for k, m in enumerate((1, 1.5, 1.2, 1.335 if b % 2 else 1.5)):
            x = t(beat * 1.1); f = g * m / 2; rein((np.sin(2 * np.pi * f * x) + .45 * np.sin(4 * np.pi * f * x) + .15 * np.sin(6 * np.pi * f * x)) * np.exp(-x * 2.4) * np.minimum(1, x * 90), s0 + k * beat, .55)
            besen = hoch(R.normal(size=int(.3 * SR)), 4200) * np.exp(-t(.3) * (16 if k % 2 else 26)); rein(besen, s0 + k * beat, .07); rein(besen, s0 + (k + .66) * beat, .035)
        for f in a: rein(piano(f, 3.2, .16), s0 + (beat * .66 if b % 2 else 0) + R.uniform(0, .02))
        if b % 4 in (1, 3):
            for k in range(3): rein(piano(R.choice([440, 523.3, 587.3, 659.3, 784]), 2, .22), s0 + (1.66 + k * .66 + R.uniform(0, .04)) * beat)
    mus = hall(tief(mus, 5200), 1.8, .3); y = mus[:L].copy(); y[:len(mus) - L] += mus[L:]; sichern("Musik", y, .7)
    # Offene Stadt. Neues immer hier unten anfuegen, sonst aendern sich die alten Geraeusche.
    x = t(.9); knall = R.normal(size=len(x)) * np.exp(-x * 17) + 1.7 * np.sin(2 * np.pi * 48 * x * np.exp(-x * 3)) * np.exp(-x * 11); sichern("Flinte", hall(np.tanh(knall * 1.8), 1.8, .35))
    x = t(.22); sichern("Plopp", tief(R.normal(size=len(x)), 1400) * np.exp(-x * 45) + .3 * np.sin(2 * np.pi * 190 * x) * np.exp(-x * 60), .45)
    klick = lambda f, d: hoch(R.normal(size=int(d * SR)), f) * np.exp(-t(d) * 140) + .4 * np.sin(2 * np.pi * f * t(d)) * np.exp(-t(d) * 110)
    lade = np.zeros(int(.62 * SR))
    for s0, f in ((0, 1900), (.2, 1300), (.44, 2300)): k = klick(f, .14); a = int(s0 * SR); lade[a:a + len(k)] += k
    sichern("Nachladen", lade, .5)
    x = t(4); hoehe = 620 + 260 * np.sin(2 * np.pi * x / 4 - np.pi / 2); phase = 2 * np.pi * np.cumsum(hoehe) / SR; phase *= np.round(phase[-1] / 2 / np.pi) * 2 * np.pi / phase[-1]  # Handkurbel-Sirene, nahtlos
    sichern("Sirene", tief(np.sin(phase) + .4 * np.sin(2 * phase) + .2 * np.sin(3 * phase), 2600), .4)
    # --- Wagen: Anlasser, Reifen auf nassem Asphalt, Hupe zum Halten (alles selbst erzeugt)
    A = np.random.default_rng(2015); x = t(1.0); wuergen = np.cumsum(9.5 + 1.5 * np.sin(2 * np.pi * 4.75 * x)) / SR
    anker = tief(saege(1, np.cumsum(310 * (1 - .10 * np.abs(np.sin(np.pi * wuergen)))) / SR, 20), 3200) * (.55 + .45 * np.abs(np.sin(np.pi * wuergen))); anker *= huelle(len(x), .02, .10)
    y = t(1.5); dreh = 46 * np.exp(-((y - .22) / .26) ** 2) + 21; phase = np.cumsum(dreh) / SR; fang = sum(np.sin(2 * np.pi * k * phase + k * k) / k ** .75 for k in (1, 2, 3, 4, 5, 6, 8, 10)); fang = np.tanh(1.3 * tief(fang + .5 * A.normal(size=len(y)) * (1 + np.sin(2 * np.pi * phase)), 900)) * np.minimum(1, y / .06) * np.exp(-np.maximum(0, y - .45) * 3.2) * huelle(len(y), .01, .25)
    an = np.zeros(int(2.25 * SR)); an[:len(anker)] += .42 * anker + .10 * hoch(tief(A.normal(size=len(anker)), 5200), 1400) * huelle(len(anker), .01, .1); an[int(.72 * SR):int(.72 * SR) + len(fang)] += .8 * fang; sichern("Anlassen", hall(an, .5, .10), .7)
    x = t(7); rausch = A.normal(size=len(x)); roll = 1.0 * hoch(tief(rausch, 420), 60) + .55 * hoch(tief(A.normal(size=len(x)), 2600), 900) + .30 * hoch(tief(A.normal(size=len(x)), 9000), 4200); roll *= 1 + .10 * np.sin(2 * np.pi * x * 3 / 7) + .06 * np.sin(2 * np.pi * x * 11 / 7); sichern("Rollen", schleife(roll, 1.5), .5)
    x = t(2)  # zwei Fanfaren, 405 und 511 Hz: ganze Schwingungen, darum ohne Naht. Die Membran schnarrt, der Trichter hebt 1 bis 3 kHz.
    horn = sum(np.tanh(3.2 * np.sin(2 * np.pi * f * x + .06 * np.sin(2 * np.pi * 6 * x)) + .9 * np.sin(4 * np.pi * f * x + .7)) for f in (405, 511)); X = np.fft.rfft(horn); fr = np.fft.rfftfreq(len(horn), 1 / SR)
    sichern("Hupe_Ton", np.fft.irfft(X * (.35 + 1.0 * np.exp(-((fr - 1250) / 520) ** 2) + .75 * np.exp(-((fr - 2700) / 800) ** 2)) / (1 + (fr / 6500) ** 6) * (fr > 180), len(horn)), .7)
    reifen(); tuer(); wasser(); buehne(); radio()
    print("Sounds:", ", ".join(sorted(p.stem for p in OUT.iterdir())))
if __name__ == "__main__": main()
