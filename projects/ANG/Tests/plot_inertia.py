"""Compare ANGTests --vocals-inertia outputs on shared voiced frames."""
import sys
from pathlib import Path

import matplotlib.pyplot as plt
from matplotlib.backends.backend_pdf import PdfPages
import numpy as np

from plot_vocals import contour

SETTINGS = (0, 25, 50, 75, 100)
COLOURS = ('#ce4528', '#b77a00', '#008879', '#176ac3', '#774bc3')


def compare(path, pdf):
    dry = np.fromfile(path, '<f4')
    pitches = [contour(dry)]
    for setting in SETTINGS:
        signal = np.fromfile(f'{path}.i{setting}', '<f4')[2109:2109+len(dry)]
        assert len(signal) == len(dry) and np.isfinite(signal).all()
        pitches.append(contour(signal))
    cents = np.array(pitches)
    common = np.isfinite(cents).all(axis=0)
    if not common.any():
        raise ValueError(f'No shared measurements for {path}')
    scores = np.median(abs((cents[:, common]+50) % 100 - 50), axis=1)
    row, style = path.stem.split('-', 1)
    style = style.replace('_', ' ').title()
    print(f'| {row[1:]} · {style} | {common.mean():.0%} | ' +
          ' | '.join(f'{s:.1f}' for s in scores) + ' |')

    time = .03 + np.arange(len(common))*.02
    length = min(75, len(common))
    start = np.argmax(np.convolve(common.astype(int), np.ones(length), mode='valid'))
    end = start+length-1
    fig, axes = plt.subplots(5, 2, figsize=(13, 10), sharex='col', sharey='col',
                             gridspec_kw={'width_ratios': [2, 1]})
    fig.subplots_adjust(left=.115, right=.97, top=.86, bottom=.1, wspace=.15, hspace=.15)
    fig.text(.035, .944, f'ANG   /   Inertia   •   {style}', fontsize=20, weight='bold', color='#16263b')
    fig.text(.035, .905, f'VocalSet {row[1:]}    •    Retune 35 ms    •    '
             f'Grey = dry ({scores[0]:.1f} ct)    •    Colour = processed    •    Shared coverage {common.mean():.0%}',
             color='#455a72', fontsize=12)
    axes[0, 0].set_title('Full recording   /   MIDI pitch', loc='left', fontsize=11)
    axes[0, 1].set_title('Detail of shaded interval', loc='left', fontsize=11)
    for i, (setting, colour) in enumerate(zip(SETTINGS, COLOURS)):
        full, zoom = axes[i]
        full.set_ylabel(f'{setting}%\n{scores[i+1]:.1f} ct', rotation=0, labelpad=30,
                        color=colour, weight='bold', va='center')
        full.axvspan(time[start], time[end], color='#edf4fc')
        for ax, first, last in [(full, 0, len(time)-1), (zoom, start, end)]:
            ax.set_xlim(time[first], time[last])
            ax.set_axisbelow(True)
            ax.grid(color='#dae3ef', linewidth=.65)
            ax.spines[:].set_visible(False)
            ax.tick_params(labelsize=9, length=0)
            for idx, c, width in [(0, '#808b99', 2.3), (i+1, colour, 1.45)]:
                pitch = 69+cents[idx, first:last+1]/100
                gaps = np.where(abs(np.diff(pitch)) > 3)[0]+1
                ax.plot(np.insert(time[first:last+1], gaps, np.nan), np.insert(pitch, gaps, np.nan),
                        color=c, lw=width, marker='.', ms=1.8)
    for ax in axes[-1]:
        ax.set_xlabel('Time (seconds)')
    fig.text(.035, .025, 'Labels show median distance to the nearest semitone over shared frames. '
             'Gaps mark uncertain pitch or jumps over three semitones.', color='#455a72')
    pdf.savefig(fig)
    if row in ('v0', 'v700', 'v1250'):
        fig.savefig(f'{row}-inertia.png', dpi=130)
    plt.close(fig)
    return scores


if __name__ == '__main__':
    files = sorted(map(Path, sys.argv[1:]), key=lambda p: int(p.stem.split('-')[0][1:]))
    with PdfPages('VocalInertia.pdf') as pages:
        results = [compare(p, pages) for p in files]
    print('| Median across clips | | ' + ' | '.join(f'{s:.1f}' for s in np.median(results, axis=0)) + ' |')
