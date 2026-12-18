"""Compare ANGTests --vocals-inertia outputs on shared voiced frames."""
import argparse
from pathlib import Path

import matplotlib.pyplot as plt
from matplotlib.backends.backend_pdf import PdfPages
import numpy as np

from plot_vocals import contour

SETTINGS = (0, 25, 50, 75, 100)
COLOURS = ('#ce4528', '#b77a00', '#008879', '#176ac3', '#774bc3')


def sweep(path, count, fast):
    pitches = []
    prefix = '.fast' if fast else ''
    for setting in SETTINGS:
        signal = np.fromfile(f'{path}{prefix}.i{setting}', '<f4')[2109:2109+count]
        assert len(signal) == count and np.isfinite(signal).all()
        pitches.append(contour(signal))
    return pitches


def compare(path, pdf, fast, paired):
    dry = np.fromfile(path, '<f4')
    cents = np.array([contour(dry)] + sweep(path, len(dry), fast))
    if paired is not None:
        both = np.vstack([cents, sweep(path, len(dry), False)])
        shared = np.isfinite(both).all(axis=0)
        if not shared.any():
            raise ValueError(f'No paired measurements for {path}')
        paired.append(np.median(abs((both[:, shared]+50) % 100-50), axis=1))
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
    fig.text(.035, .905, f'VocalSet {row[1:]}    •    Retune {1 if fast else 35} ms    •    '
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
        suffix = '-1ms' if fast else ''
        fig.savefig(f'{row}-inertia{suffix}.png', dpi=130)
    plt.close(fig)
    return scores


if __name__ == '__main__':
    parser = argparse.ArgumentParser()
    parser.add_argument('--fast', action='store_true', help='Plot 1 ms renders')
    parser.add_argument('--paired', action='store_true', help='Also compare both sweeps on identical frames')
    parser.add_argument('files', type=Path, nargs='+')
    args = parser.parse_args()
    matched = []
    files = sorted(args.files, key=lambda p: int(p.stem.split('-')[0][1:]))
    with PdfPages('VocalInertia-1ms.pdf' if args.fast or args.paired else 'VocalInertia.pdf') as pages:
        results = [compare(p, pages, args.fast or args.paired, matched if args.paired else None) for p in files]
    print('| Median across clips | | ' + ' | '.join(f'{s:.1f}' for s in np.median(results, axis=0)) + ' |')

    if matched:
        summary = np.median(matched, axis=0)
        print('Matched dry, 1 ms and 35 ms:', summary)
        fig, ax = plt.subplots(figsize=(9, 4.6))
        for values, label, colour in [(summary[6:], '35 ms', '#176ac3'), (summary[1:6], '1 ms', '#b44216')]:
            ax.plot(SETTINGS, values, 'o-', lw=2, color=colour, label=label)
            for x, y in zip(SETTINGS, values):
                ax.annotate(f'{y:.1f}', (x,y), xytext=(0, 9), textcoords='offset points', ha='center', color=colour)
        ax.axhline(summary[0], color='#657587', ls='--', label=f'Dry ({summary[0]:.1f} ct)')
        ax.set(xticks=SETTINGS, ylim=(0, max(summary)+3), xlabel='Inertia (%)',
               ylabel='Distance to nearest semitone (cents)')
        ax.set_title('ANG   /   Retune and Inertia across ten vocals', loc='left', weight='bold', pad=14)
        ax.grid(axis='y', alpha=.25)
        ax.spines[:].set_visible(False)
        ax.legend(loc='center right', frameon=False)
        fig.tight_layout()
        fig.savefig('Inertia-comparison.png', dpi=150)
