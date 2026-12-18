"""Run after ANGTests --vocals and --vocals-fast on the same .raw files."""
from pathlib import Path
import sys

import matplotlib.pyplot as plt
from matplotlib.backends.backend_pdf import PdfPages
import numpy as np
from scipy.signal import resample_poly

from vocal_metrics import pitch


def contour(samples):
    x = resample_poly(samples.astype(float), 1, 4)
    return np.array([pitch(x[i:i+720]) for i in range(0, len(x)-719, 240)])


def compare(path, pdf):
    dry = np.fromfile(path, '<f4')
    signals = [dry]
    for suffix in ('.tuned', '.fast'):
        rendered = np.fromfile(str(path) + suffix, '<f4')[2109:2109+len(dry)]
        assert len(rendered) == len(dry) and np.isfinite(rendered).all()
        signals.append(rendered)
    cents = np.array([contour(x) for x in signals])
    t = .03 + .02*np.arange(cents.shape[1])
    common = np.isfinite(cents).all(axis=0)
    distance = np.abs((cents+50) % 100 - 50)
    scores = np.median(distance[:, common], axis=1)
    row, style = path.stem.split('-', 1)
    style = style.replace('_', ' ').title()
    print(f'| {row[1:]} · {style} | {common.mean():.0%} | ' +
          ' | '.join(f'{s:.1f}' for s in scores) + ' |')

    # Show the 1.2 s interval with the most jointly measurable frames.
    start = np.argmax(np.convolve(common.astype(int), np.ones(60), mode='valid'))
    window = slice(start, start+60)
    fig, grid = plt.subplots(2, 2, figsize=(14, 7), sharex='col', sharey='col',
                             gridspec_kw={'width_ratios': [2, 1]})
    axes = grid[:, 0]
    fig.subplots_adjust(left=.085, right=.97, top=.81, bottom=.14, hspace=.34, wspace=.15)
    fig.text(.085, .925, f'ANG   /   {style}', fontsize=21, weight='bold', color='#16263b')
    fig.text(.085, .87, f'VocalSet row {row[1:]}    •    Chromatic    •    48 kHz    •    '
             f'Common pitch coverage {common.mean():.0%}    •    Dry median {scores[0]:.1f} cents', color='#435974')
    for i, (ax, label, colour) in enumerate(zip(axes, ('35 ms', '1 ms'), ('#1265bd', '#b44216')), 1):
        ax.set_title(f'Retune {label}    /    Median deviation {scores[i]:.1f} cents',
                     loc='left', fontsize=11, weight='bold', color=colour)
        ax.set_axisbelow(True)
        ax.grid(color='#dde6ef', linewidth=.7)
        ax.spines[:].set_visible(False)
        ax.set_ylabel('Pitch (MIDI note)')
        ax.set_xlim(0, len(dry)/48000)
        zoom = grid[i-1, 1]
        zoom.set_title(f'Detail   /   {t[start]:.2f}–{t[start+59]:.2f} s', loc='left', fontsize=11)
        zoom.set_xlim(t[start], t[start+59])
        zoom.grid(color='#dde6ef')
        zoom.spines[:].set_visible(False)
        zoom.set_axisbelow(True)
        ax.axvspan(t[start], t[start+59], color='#e4edf7', alpha=.6)
        for j, name, c in [(0, 'Dry', '#657587'), (i, 'Processed', colour)]:
            midi = 69+cents[j]/100
            zoom.plot(t[window], midi[window], color=c, lw=2, marker='.', ms=3)
            # Break lines at large jumps so octave ambiguities don't look like slides.
            gaps = np.where(np.abs(np.diff(midi)) > 3)[0]+1
            ax.plot(np.insert(t, gaps, np.nan), np.insert(midi, gaps, np.nan),
                    color=c, lw=1.6, marker='.', ms=2, label=name)
        ax.yaxis.set_major_locator(plt.MaxNLocator(nbins=8, integer=True))
        ax.legend(loc='upper right', bbox_to_anchor=(1, 1.18), ncol=2, fontsize=9, frameon=False)
    grid[1, 1].set_xlabel('Time (seconds)')
    axes[-1].set_xlabel('Time (seconds)')
    fig.text(.085, .035, 'Gaps indicate uncertain pitch or large jumps. Medians use only frames measurable in all three signals.',
             fontsize=10, color='#435974')
    pdf.savefig(fig)
    if row in ('v700', 'v1250', 'v0'):
        fig.savefig(row+'-pitch.png', dpi=130)
    plt.close(fig)
    return scores


if __name__ == '__main__':
    files = sorted(map(Path, sys.argv[1:]), key=lambda p: int(p.stem.split('-')[0][1:]))
    with PdfPages('VocalPitch.pdf') as pages:
        values = [compare(p, pages) for p in files]
    print('Median across clips:', np.median(values, axis=0))
