#!/usr/bin/env python3
"""Erzeugt alle Geraeusche und die Musik selbst (keine fremden Aufnahmen)."""
import wave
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
def sichern(name, x, pegel=.85):
    x = x / max(1e-9, np.abs(x).max()) * pegel
    with wave.open(str(OUT / f"{name}.wav"), "wb") as w: w.setnchannels(1); w.setsampwidth(2); w.setframerate(SR); w.writeframes((x * 32767).astype("<i2").tobytes())
def schleife(x, s):  # nahtlos: Ende ueber den Anfang blenden
    n = int(s * SR); f = np.linspace(0, 1, n); y = x[:-n].copy(); y[:n] = y[:n] * f ** .5 + x[-n:] * (1 - f) ** .5; return y
def piano(f, d, v):
    x = t(d); y = sum(np.sin(2 * np.pi * f * k * (1 + .0004 * k * k) * x) * np.exp(-x * (1.1 + .5 * k)) / k ** 1.5 for k in range(1, 9)); y[:200] *= np.linspace(0, 1, 200); return v * y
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
    print("Sounds:", ", ".join(sorted(p.stem for p in OUT.glob("*.wav"))))
if __name__ == "__main__": main()
