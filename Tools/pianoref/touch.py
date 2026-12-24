"""What a piano's note is besides its partials (24.12.2026): the noise between them, how wide it stands, how it begins, how
it ends, how it wavers. Ours against several reference pianos, with their own spread in brackets.

    python Tools/pianoref/touch.py ours.wav ref1.wav ref2.wav ...

Per register (C1-G2, C3-G4, C5-C7), the two soft and the two loud blows apart, dB:
  - noise: the power outside the partials' lines against the note's, in five bands, in the first 60 ms and at 0.1..0.4 s
    (the hammer's and the key's noise, the board, the room);
  - width: side over mid in four bands;
  - start: the level at 0..5, 5..20 and 20..50 ms against that at 50..150 ms;
  - end: the level 60, 150 and 400 ms after the key comes up, against the one before;
  - waver: the fundamental's deviation from a smooth decay over 0.3..2.8 s.
"""
import sys
import warnings
from pathlib import Path

import numpy as np
from scipy.signal import butter, sosfiltfilt

sys.path.insert(0, str(Path(__file__).resolve().parent))
from compare import onset, read_wav   # noqa: E402
from notes_mid import notes   # noqa: E402

NOISE = [(30, 120), (120, 400), (400, 1200), (1200, 4000), (4000, 12000)]
WIDTH = [(40, 250), (250, 1000), (1000, 4000), (4000, 12000)]
NAMES = ([f"noise 0-60 ms {a}-{b} Hz" for a, b in NOISE] + [f"noise 0.1-0.4 s {a}-{b} Hz" for a, b in NOISE]
         + [f"width {a}-{b} Hz" for a, b in WIDTH] + ["start 0-5 ms", "start 5-20 ms", "start 20-50 ms"]
         + ["end 60 ms", "end 150 ms", "end 400 ms", "waver"])
NOTES = notes()


def measure(path):
    """[note, figure of NAMES] of a rendering of notes_mid.py's notes."""
    x, sr = read_wav(str(path))
    mid, side, out = x.mean(1), 0.5 * (x[:, 0] - x[:, 1]), []
    for t0, pitch, _, hold in NOTES:
        t, f0, row = onset(mid, sr, t0), 440.0 * 2 ** ((pitch - 69) / 12), []

        def part(q, a, b):
            return q[int((t + a) * sr):int((t + b) * sr)]

        def level(a, b):
            return 10 * np.log10(np.mean(part(mid, a, b) ** 2) + 1e-20)

        k = np.arange(1, 60)
        lines = k * f0 * np.sqrt(1 + (3e-4 if pitch < 72 else 1e-3) * k * k)
        for a, b in ((-0.01, 0.06), (0.1, 0.4)):
            y = part(mid, a, b)
            w, res = np.hanning(len(y)), 4.4 / (b - max(a, 0.0))
            power = np.abs(np.fft.rfft(y * w, 65536)) ** 2 / np.sum(w ** 2) / 65536 * 2
            f, free = np.fft.rfftfreq(65536, 1 / sr), np.ones(32769, bool)
            for q in lines:
                free &= np.abs(f - q) > max(res, 0.012 * q)
            for lo, hi in NOISE:
                band = (f >= lo) & (f < hi)
                clear = band & free
                row.append(10 * np.log10(power[clear].mean() * band.sum() + 1e-20) - level(0, 0.5)
                           if f0 > 1.3 * res and clear.sum() > 20 else np.nan)
        m, s = (np.abs(np.fft.rfft(part(q, 0, 1))) ** 2 for q in (mid, side))
        f = np.fft.rfftfreq(len(part(mid, 0, 1)), 1 / sr)
        for lo, hi in WIDTH:
            band = (f >= lo) & (f < hi)
            row.append(10 * np.log10(s[band].sum() / m[band].sum()))
        row += [level(a, b) - level(0.05, 0.15) for a, b in ((0, 0.005), (0.005, 0.02), (0.02, 0.05))]
        row += [level(hold + q - 0.02, hold + q + 0.02) - level(hold - 0.08, hold - 0.01) for q in (0.06, 0.15, 0.4)]
        y = sosfiltfilt(butter(2, [0.8 * f0, 1.25 * f0], "band", fs=sr, output="sos"), part(mid, -0.1, 2.95))
        step = int(0.05 * sr)
        env = [10 * np.log10(np.mean(y[i:i + step] ** 2) + 1e-20) for i in range(int(0.4 * sr), len(y) - step, step)]
        q = np.arange(len(env))
        row.append(np.std(env - np.polyval(np.polyfit(q, env, 2), q)))
        out.append(row)
    return np.array(out)


def main():
    """The command line."""
    warnings.filterwarnings("ignore", category=RuntimeWarning)
    ours, refs = measure(sys.argv[1]), np.array([measure(p) for p in sys.argv[2:]])
    pitch, blow = (np.array([n[i] for n in NOTES]) for i in (1, 2))
    d, spread = ours - np.nanmean(refs, 0), np.nanstd(refs, 0)
    print(f"{'ours - references (their spread)':<34}" + "".join(f"{r:>22}" for r in ("C1-G2", "C3-G4", "C5-C7")))
    print(f"{'':<34}" + f"{'soft  loud':>22}" * 3)
    for i, name in enumerate(NAMES):
        cells = []
        for reg in (pitch <= 43, (pitch >= 48) & (pitch <= 67), pitch >= 72):
            a, b = (np.nanmean(d[reg & np.isin(blow, v), i]) for v in ((32, 64), (96, 124)))
            cells.append(f"{a:+6.1f}{b:+6.1f} ({np.nanmean(spread[reg, i]):4.1f})")
        print(f"{name:<34}" + "".join(f"{c:>22}" for c in cells))


if __name__ == "__main__":
    main()
