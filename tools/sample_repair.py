"""Repairs known faults in the built-in samples (used by make_sample_pack.py and repair_samples.py).
Aah Stab: the source has a short tone blip at about 620 Hz, 140 to 165 ms after the start (MEASURED: about 10 to 17 dB above the
sound just before and after it). On a C4 chord it lands at 500 to 650 Hz and is heard as a click (user report 2026-12-06).
Spectral repair: in the frames of the blip, the 520 to 720 Hz bins are limited to the level of the same bins just before and after
(phase kept); the rest of the sample is untouched (checked: samples outside 0.10 to 0.20 s are identical)."""
import numpy as np
from scipy.signal import stft, istft

def repair_aah(x, sr=48000):
    x = np.asarray(x, dtype=np.float64)
    n, hop = 1024, 128
    f, t, Z = stft(x, sr, nperseg=n, noverlap=n - hop, boundary='even', padded=True)
    fb = (f >= 520) & (f <= 720)
    ref = lambda a, b: np.abs(Z[np.ix_(fb, (t >= a) & (t < b))]).mean(1)
    lim = np.maximum(ref(.105, .128), ref(.178, .2))
    fr = (t >= .132) & (t <= .172)
    M = np.abs(Z[np.ix_(fb, fr)]); g = np.minimum(1, lim[:, None] / np.maximum(M, 1e-12))
    Z2 = Z.copy(); Z2[np.ix_(fb, fr)] *= g
    _, y = istft(Z2, sr, nperseg=n, noverlap=n - hop, boundary=True)
    y = y[:len(x)]
    a, b = int(.10 * sr), int(.20 * sr); out = x.copy(); fade = 480
    w = np.ones(b - a); w[:fade] = np.linspace(0, 1, fade); w[-fade:] = np.linspace(1, 0, fade)
    out[a:b] = x[a:b] * (1 - w) + y[a:b] * w
    return out
