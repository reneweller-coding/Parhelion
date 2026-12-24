"""Parhelion's piano partial by partial against several reference pianos at once (24.12.2026; the user: "versuche, es deutlich
natürlicher klingen zu lassen, so dass wir mindestens auf Pianoteq-Niveau sind").

compare.py gives a note one number per property; this follows each partial of each of the 48 notes of notes_mid.py through
four windows, takes the mean of the references in dB and says how far ours is from it -- next to how far one reference is
from the others, which is the measure: closer than that is one more piano, not a worse one.

    python Tools/pianoref/partials.py law ref1.wav ref2.wav ...
        the decay law of PianoSpec::m_law: the two decays and the aftersound's share over key and frequency
    python Tools/pianoref/partials.py compare ours.wav ref1.wav ref2.wav ...
        level, balance over the blows and decay of the partials, ours against the references' mean
    python Tools/pianoref/partials.py voice table.txt --probe parh_pianoprobe.exe --instrument 0 --rounds 4 ref1.wav ... -- [flags]
        fits the voicing table (PianoSpec::m_voice): renders the 48 notes, moves every cell by what the partials round it
        lack, and again; the flags after -- go to the probe (--loss-model 2 --law file ...)

Only numbers are written; the references' audio stays outside the repository.
"""
import argparse
import subprocess
import sys
import tempfile
import warnings
from pathlib import Path

import numpy as np

sys.path.insert(0, str(Path(__file__).resolve().parent))
from compare import onset, read_wav   # noqa: E402
from notes_mid import notes   # noqa: E402

PARTIALS = 24   # followed per note
WINDOWS = [(0.02, 0.27), (0.3, 0.8), (1.0, 1.5), (2.2, 2.9)]   # seconds from the onset
KEYS = [24, 36, 43, 48, 55, 60, 64, 67, 72, 79, 84, 96]   # PianoVoiceKey
CELLS = [1, 2, 3, 4, 5, 6, 8, 10, 13, 17, 24, 40]   # PianoVoicePartial
NOTES = notes()
PITCH = np.array([n[1] for n in NOTES])
BLOW = np.array([n[2] for n in NOTES])


def follow(path):
    """[note, partial, (frequency, level per window in dB)] of a rendering of notes_mid.py's notes."""
    x, sr = read_wav(str(path))
    mono, size, out = 0.5 * (x[:, 0] + x[:, 1]), 131072, []
    f = np.fft.rfftfreq(size, 1.0 / sr)
    for t0, pitch, _, _ in NOTES:
        t, f0, stretch, row, spectra = onset(mono, sr, t0), 440.0 * 2 ** ((pitch - 69) / 12), 1.0, [], []
        for a, b in WINDOWS:
            seg = x[int((t + a) * sr):int((t + b) * sr), :2]   # both channels' power: their sum has holes of its own
            w = np.hanning(len(seg))
            power = sum(np.abs(np.fft.rfft(seg[:, c] * w, size)) ** 2 for c in (0, 1)) / 2
            spectra.append(np.sqrt(power) / w.sum() * 2)
        for k in range(1, PARTIALS + 1):
            c = k * f0 * stretch
            if c > 15000:
                row.append([np.nan] * (1 + len(WINDOWS)))
                continue
            wide = min(max(0.02 * c, 0.25 * f0 if k < 3 else 0.0), 0.45 * f0)
            near = (f > c - wide) & (f < c + 1.3 * wide)
            fk = f[np.argmax(np.where(near, spectra[1] + 0.3 * spectra[0], 0))]
            if k >= 2:
                stretch = fk / (k * f0)
            lobe = (f > fk - 8) & (f < fk + 8)
            row.append([fk] + [20 * np.log10(s[lobe].max() + 1e-9) for s in spectra])
        out.append(row)
    return np.array(out)


def references(paths):
    """The references' partials, each file's levels against its own C4 at velocity 96."""
    c4 = int(np.where((PITCH == 60) & (BLOW == 96))[0][0])
    out = [follow(p) for p in paths]
    for a in out:
        a[:, :, 1:] -= np.nanmax(a[c4, :3, 1])
    return np.array(out)


def against(ours, refs):
    """Ours minus the references' mean, after the one gain that evens the two middle blows; the mean, that gain."""
    o, m = ours.copy(), np.nanmean(refs, 0)
    ok = np.isfinite(o[:, :12, 1]) & (m[:, :12, 1] > -55) & (BLOW[:, None] >= 64) & (BLOW[:, None] <= 96)
    gain = float(np.mean((o - m)[:, :12, 1][ok]))
    o[:, :, 1:] -= gain
    return o - m, m, gain


def report(d, m, refs):
    """Prints how far ours is, and how far one reference is from the others."""
    ok = np.isfinite(d[:, :16, 1]) & (m[:, :16, 1] > -55)
    one = [np.sqrt(np.nanmean((r[:, :16, 1] - np.nanmean(np.delete(refs, i, 0), 0)[:, :16, 1])[ok] ** 2))
           for i, r in enumerate(refs)] if len(refs) > 1 else [np.nan]
    c = d[:, :16, 1] - np.nanmedian(d[:, :16, 1][ok])
    print(f"partials 1..16: rms {np.sqrt(np.mean(c[ok] ** 2)):.1f} dB "
          f"(a reference against the others {np.mean(one):.1f})")
    for v in (32, 64, 124):
        a, b = (d[BLOW == v] - d[BLOW == 96])[:, :10, 1], (m[BLOW == v] > -62)[:, :10, 1]
        print(f"  blow {v:3d} against 96, by key", " ".join(
            f"{k}:{np.nanmean(a[i][b[i]]):+.0f}" if b[i].any() else f"{k}:." for i, k in enumerate(KEYS)))
    for w, (a, b) in enumerate(WINDOWS[1:], 2):
        q = (d[:, :12, w] - d[:, :12, 1])[(m[:, :12, w] > -60) & np.isfinite(d[:, :12, w])]
        print(f"  fallen by {a}..{b} s: rms {np.sqrt(np.mean(q ** 2)):.1f} dB, mean {np.mean(q):+.1f}")


def law(x, f, k):
    """PianoSpec::m_law: the prompt's and the aftersound's decay (1/s), the aftersound's share of the power."""
    after = np.exp(x[0] + x[1] * k) + np.exp(x[2]) * f ** x[3]
    prompt = after + np.exp(x[4] + x[5] * k) + np.exp(x[6]) * f ** x[7]
    return prompt, after, 1.0 / (1.0 + np.exp(-(x[8] + x[9] * k + x[10] * np.log2(f))))


def fit_law(refs):
    """The law's eleven numbers for the mean of @p refs."""
    from scipy.optimize import least_squares
    times, mean = np.array([0.145, 0.55, 1.25, 2.55]), np.nanmean(refs, 0)
    level = np.moveaxis(mean[:, :, 1:], 2, 0)
    ok = np.isfinite(mean[:, :, 0]) & (level[0] > -75) & (level[0] > np.nanmax(level[0], 1)[:, None] - 55)
    ok &= BLOW[:, None] >= 64
    f = (mean[:, :, 0] / 1000.0)[ok]
    k = np.repeat(((PITCH - 60) / 12.0)[:, None], PARTIALS, 1)[ok]
    y, use = level[:, ok], (level > np.maximum(-100, level[0] - 60))[:, ok]

    def miss(x):
        s1, s2, share = law(x, f, k)
        q = np.array([10 * np.log10((1 - share) * np.exp(-2 * s1 * t) + share * np.exp(-2 * s2 * t)) for t in times])
        return np.where(use[1:], ((q - q[0]) - (y - y[0]))[1:], 0).ravel()

    r = least_squares(miss, [-.7, .1, -1, 1, 0, .1, 0, 1, -2, 0, 0], loss="soft_l1", f_scale=3)
    print(" ".join("%.3f" % z for z in r.x))
    print(f"left: {np.sqrt(np.mean(miss(r.x) ** 2)):.1f} dB", file=sys.stderr)


def move(table, d, m):
    """The table moved by what each cell's partials lack: early windows, the loudest and softest blows half counted."""
    weight, asked = np.zeros((12, 12)), np.zeros((12, 12))
    for i in range(len(NOTES)):
        key, w = KEYS.index(PITCH[i]), {32: 0.5, 64: 1.0, 96: 1.0, 124: 0.7}[int(BLOW[i])]
        for n in range(PARTIALS):
            if not np.isfinite(d[i, n, 1]) or m[i, n, 1] < -60:
                continue
            x = np.interp(np.log2(n + 1), np.log2(CELLS), range(12))
            j, u, miss = int(x), x - int(x), 0.6 * d[i, n, 1] + 0.4 * d[i, n, 2]
            for c, share in ((j, 1 - u), (min(j + 1, 11), u)):
                weight[key, c] += w * share
                asked[key, c] += w * share * miss
    wide, sums = weight.copy(), asked.copy()
    for a, b in ((slice(1, 12), slice(0, 11)), (slice(0, 11), slice(1, 12))):   # a third of each neighbour's key
        wide[a] += 0.35 * weight[b]
        sums[a] += 0.35 * asked[b]
    step = np.where(wide > 0.3, sums / np.maximum(wide, 1e-9), np.nan)
    for row in step:   # what no partial speaks for follows the cell below it, halved
        last = 0.0
        for j in range(12):
            row[j] = last = 0.5 * last if np.isnan(row[j]) else row[j]
    return np.clip(table - 0.85 * step, -30, 24)


def main():
    """The command line."""
    warnings.filterwarnings("ignore", category=RuntimeWarning)
    argv, flags = sys.argv[1:], []
    if "--" in argv:
        argv, flags = argv[:argv.index("--")], argv[argv.index("--") + 1:]
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("what", choices=["law", "compare", "voice"])
    ap.add_argument("files", nargs="+")
    ap.add_argument("--probe", default="parh_pianoprobe")
    ap.add_argument("--instrument", type=int, default=0)
    ap.add_argument("--rounds", type=int, default=4)
    a = ap.parse_args(argv)
    if a.what == "law":
        return fit_law(references(a.files))
    refs = references(a.files[1:])
    if a.what == "compare":
        d, m, _ = against(follow(a.files[0]), refs)
        return report(d, m, refs)
    path = Path(a.files[0])
    table = np.loadtxt(path).reshape(12, 12) if path.exists() else np.zeros((12, 12))
    played = ",".join("%d:%.3f:%.1f" % (p, v / 127, h) for _, p, v, h in NOTES)
    with tempfile.TemporaryDirectory() as tmp:
        for r in range(a.rounds + 1):
            np.savetxt(path, table, fmt="%.2f")
            wav = Path(tmp) / "ours.wav"
            subprocess.run([a.probe, "--instrument", str(a.instrument), *flags, "--voice", str(path), "--notes", played,
                            "--lead", "0.5", "--gap", "2", "--out", str(wav)], check=True, stdout=subprocess.DEVNULL)
            d, m, gain = against(follow(wav), refs)
            print(f"round {r}, {-gain:.1f} dB under the references")
            report(d, m, refs)
            if r < a.rounds:
                table = move(table, d, m)


if __name__ == "__main__":
    main()
