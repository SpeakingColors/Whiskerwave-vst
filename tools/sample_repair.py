"""Repairs known faults in the built-in samples (used by make_sample_pack.py and repair_samples.py).
Aah Stab: the source has a messy stretch 0.12 to 0.20 s after the start: tone blips at about 620 Hz (140 to 165 ms), about 1 kHz
(136 to 147 ms) and about 280 Hz (160 to 184 ms), each 12 to 25 dB above the same frequencies just before and after (MEASURED).
Played away from the root (F#4) they move into the 500 to 600 Hz area and are heard as a click (user reports 2026-12-06).
Spectral repair: in that stretch every bin from 150 Hz to 4 kHz is limited to its level interpolated between just before and
just after the stretch, plus 3 dB; phase kept. Samples outside 0.10 to 0.22 s are untouched."""
import numpy as np
from scipy.signal import stft, istft

def repair_aah(x, sr=48000):
    x = np.asarray(x, dtype=np.float64)
    n, hop = 1024, 128
    f, t, Z = stft(x, sr, nperseg=n, noverlap=n - hop, boundary='even', padded=True)
    fb = (f >= 150) & (f <= 4000)
    ref = lambda a, b: np.abs(Z[np.ix_(fb, (t >= a) & (t < b))]).mean(1) + 1e-9
    r0, r1 = ref(.095, .115), ref(.205, .225); t0, t1 = .115, .205
    fr = (t >= t0) & (t <= t1); tt = (t[fr] - t0) / (t1 - t0)
    lim = np.exp(np.log(r0)[:, None] * (1 - tt) + np.log(r1)[:, None] * tt) * 10 ** (3 / 20)
    M = np.abs(Z[np.ix_(fb, fr)]); g = np.minimum(1, lim / np.maximum(M, 1e-12))
    Z2 = Z.copy(); Z2[np.ix_(fb, fr)] *= g
    _, y = istft(Z2, sr, nperseg=n, noverlap=n - hop, boundary=True)
    y = y[:len(x)]
    a, b = int(.10 * sr), int(.22 * sr); out = x.copy(); fade = 480
    w = np.ones(b - a); w[:fade] = np.linspace(0, 1, fade); w[-fade:] = np.linspace(1, 0, fade)
    out[a:b] = x[a:b] * (1 - w) + y[a:b] * w
    return out
