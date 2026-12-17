"""Compare ANGTests --vocals renders with their 48 kHz mono float32 inputs."""
from pathlib import Path
import sys
import numpy as np
from scipy.signal import resample_poly, correlate, find_peaks


def pitch(x):
    """Normalized autocorrelation on 60 ms windows at 12 kHz."""
    x = x - x.mean()
    if np.mean(x*x) < 1e-6:
        return np.nan
    ac = correlate(x, x, method="fft")[len(x)-1:len(x)+200]
    energy = np.r_[0, np.cumsum(x*x)]
    score = 2*ac / (energy[-1] - energy[:201] + energy[-1:-202:-1])
    peaks = find_peaks(score, height=.75)[0]
    peaks = peaks[peaks >= 10]
    if not peaks.size:
        return np.nan
    lag = peaks[score[peaks] >= .93*max(score[peaks])][0]
    a, b, c = score[lag-1:lag+2]
    lag = lag + .5*(a-c)/(a-2*b+c)
    return 1200*np.log2(12000/lag/440)


def measure(path):
    dry = np.fromfile(path, '<f4')
    wet = np.fromfile(path+'.tuned', '<f4')[2109:2109+len(dry)]
    assert len(wet) == len(dry) and np.isfinite(wet).all()
    pairs = []
    for signal in (dry, wet):
        x = resample_poly(signal.astype(float), 1, 4)
        pairs.append([pitch(x[i:i+720]) for i in range(0, len(x)-719, 240)])
    pairs = np.asarray(pairs)
    valid = np.isfinite(pairs).all(axis=0)
    before, after = np.median(abs((pairs[:,valid]+50)%100-50), axis=1)
    print(f'| {Path(path).stem} | {len(dry)/48000:.2f} | {valid.mean():.0%} | '
          f'{before:.1f} | {after:.1f} | {20*np.log10(max(abs(wet))):.1f} |')


if __name__ == '__main__':
    for filename in sys.argv[1:]:
        measure(filename)
