"""Every key's own level (PianoSpec::m_key, 24.12.2026): partials.py fits the voicing at twelve keys, and between them one key
stood up to 7 dB beside the next, where a Steinway's stand 1 dB apart. This plays all 88 keys, takes each one's level over
its first half second and moves it onto the line the references draw through the twelve keys of notes_mid.py.

    python Tools/pianoref/evenkeys.py table.txt --probe parh_pianoprobe.exe --instrument 0 ref1.wav ref2.wav ... -- [flags]
        writes the 88 numbers (dB, from A0) and says how uneven the keys were and are; the flags after -- go to the probe
    python Tools/pianoref/evenkeys.py table.txt --what over ...
        the same for every key's own brightness from C4 on (PianoSpec::m_keyOver): its partials 2 to 5 against the first

Only numbers are written; the references' audio stays outside the repository.
"""
import argparse
import subprocess
import sys
import tempfile
from pathlib import Path

import numpy as np

sys.path.insert(0, str(Path(__file__).resolve().parent))
from compare import onset, read_wav   # noqa: E402
from notes_mid import notes   # noqa: E402

KEYS = np.arange(21, 109)
MIDDLE = (KEYS >= 48) & (KEYS <= 84)
BLOW, HOLD, GAP, LEAD = 96, 0.7, 0.6, 0.5
SHARE = 0.9    # of the difference taken away in a round
KEPT = 0.2     # of each key's own that stays in the end: a Steinway's keys stand 1 dB from the line, not on it
OVER = False   # --what over


def level(x, sr, t, key):
    """The power of both channels over half a second from @p t, dB; with OVER the partials 2 to 5 against the first."""
    if not OVER:
        return 10 * np.log10(np.mean(x[int(t * sr):int((t + 0.5) * sr), :2] ** 2) + 1e-18)
    seg = x[int((t + 0.02) * sr):int((t + 0.42) * sr), :2]
    power = (np.abs(np.fft.rfft(seg * np.hanning(len(seg))[:, None], 2 * len(seg), axis=0)) ** 2).sum(1)
    f, f0 = np.fft.rfftfreq(2 * len(seg), 1 / sr), 440.0 * 2 ** ((key - 69) / 12)
    # (Up to a tenth sharp: the stiffness of the shortest strings puts the second partial 60 cents over the octave.)
    at = [power[(f > 0.97 * n * f0) & (f < (1.0 + 0.025 * n) * n * f0) & (f < 18000)].sum() for n in range(1, 6)]
    return 10 * np.log10((sum(at[1:]) + 1e-18) / (at[0] + 1e-18))


def line(refs):
    """The references' level over the 88 keys, dB against their middle (with OVER as it is): the mean at the twelve keys,
    straight between."""
    want = [(t0, p) for t0, p, v, _ in notes() if v == BLOW]
    rows = []
    for path in refs:
        x, sr = read_wav(str(path))
        mono = x[:, :2].mean(1)
        rows.append([level(x, sr, onset(mono, sr, t0), p) for t0, p in want])
    pitch = np.array([p for _, p in want], float)
    mean = np.mean(rows, 0) if OVER else np.mean([np.array(r) - np.mean(r) for r in rows], 0)
    out = np.interp(KEYS, pitch, mean)
    slope = (mean[-1] - mean[-2]) / (pitch[-1] - pitch[-2])
    out[KEYS > pitch[-1]] += slope * (KEYS[KEYS > pitch[-1]] - pitch[-1])
    return out if OVER else out - out[MIDDLE].mean()


def ours(probe, instrument, flags, table):
    """Our level at the 88 keys, dB."""
    with tempfile.TemporaryDirectory() as tmp:
        wav, numbers = Path(tmp) / "keys.wav", Path(tmp) / "key.txt"
        numbers.write_text(" ".join("%.3f" % v for v in table))
        subprocess.run([probe, "--instrument", str(instrument), *flags, "--key-over" if OVER else "--key", str(numbers), "--notes",
                        ",".join("%d:%.4f:%.2f" % (k, BLOW / 127, HOLD) for k in KEYS), "--lead", str(LEAD), "--gap",
                        str(GAP), "--out", str(wav)], check=True, stdin=subprocess.DEVNULL, stdout=subprocess.DEVNULL)
        x, sr = read_wav(str(wav))
    got = np.array([level(x, sr, LEAD + i * (HOLD + GAP), k) for i, k in enumerate(KEYS)])
    return got if OVER else got - got[MIDDLE].mean()


def uneven(got, want):
    """How far the keys stand from the line (standard deviation) and the greatest step between two neighbours, dB."""
    d, up = got - want, KEYS >= (60 if OVER else 0)
    return "%.1f dB from the line (middle %.1f, treble %.1f), the greatest step %.1f" % (
        np.sqrt(np.mean(d[up] ** 2)), np.sqrt(np.mean(d[MIDDLE & up] ** 2)), np.sqrt(np.mean(d[KEYS > 84] ** 2)),
        np.abs(np.diff(got[up])).max())


def main():
    global OVER
    argv = sys.argv[1:]
    flags = argv[argv.index("--") + 1:] if "--" in argv else []
    argv = argv[:argv.index("--")] if "--" in argv else argv
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("table")
    ap.add_argument("refs", nargs="+")
    ap.add_argument("--probe", default="parh_pianoprobe")
    ap.add_argument("--instrument", type=int, default=0)
    ap.add_argument("--rounds", type=int, default=3)
    ap.add_argument("--what", choices=["level", "over"], default="level")
    a = ap.parse_args(argv)
    OVER = a.what == "over"
    want, table = line(a.refs), np.zeros(len(KEYS))
    print("the references' line:", " ".join("%d:%+.0f" % (k, v) for k, v in zip(KEYS[::6], want[::6])))
    for r in range(a.rounds + 1):
        got = ours(a.probe, a.instrument, flags, table)
        print("round %d: %s" % (r, uneven(got, want)))
        if r < a.rounds:
            table = np.clip(table + SHARE * (want - got), -15, 15)
            table[KEYS < 60] *= 0.0 if OVER else 1.0
    table *= 1 - KEPT
    print("written:  %s" % uneven(ours(a.probe, a.instrument, flags, table), want))
    Path(a.table).write_text(" ".join("%.2f" % v for v in table) + "\n")


if __name__ == "__main__":
    main()
