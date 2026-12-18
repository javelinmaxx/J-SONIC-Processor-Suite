"""Compare ANG inertia sweeps from two directories of identical VocalSet inputs."""
import argparse
import csv
from pathlib import Path

import matplotlib.pyplot as plt
from matplotlib.backends.backend_pdf import PdfPages
import numpy as np

from plot_inertia import SETTINGS, sweep
from plot_vocals import contour

SPEEDS = (1, 35)
COLOURS = ('#c4511e', '#006bae')


def measure(before, after):
    if before.read_bytes() != after.read_bytes():
        raise ValueError(f'Different input audio for {before.name}')
    samples = np.fromfile(before, '<f4')
    dry = contour(samples)
    pitch = np.array([[sweep(path, len(samples), ms == 1) for ms in SPEEDS]
                      for path in (before, after)])
    shared = np.isfinite(dry) & np.isfinite(pitch).all(axis=(0, 1, 2))
    if not shared.any():
        raise ValueError(f'No common frames for {before.name}')

    def score(cents):
        return np.median(abs((cents[..., shared]+50) % 100-50), axis=-1)

    return dry, pitch, shared, score(dry), score(pitch)


def detail(pdf, name, result):
    dry, pitch, shared, baseline, scores = result
    width = min(len(shared), 75)
    start = np.argmax(np.convolve(shared.astype(int), np.ones(width), mode='valid'))
    region = slice(start, start+width)
    t = (.03 + .02*np.arange(len(dry)))[region]
    # Anchor to an actual note so horizontal grid lines represent semitones.
    anchor = round(np.nanmedian(dry[region])/100)
    fig, axes = plt.subplots(5, 2, figsize=(11, 10), sharex=True, sharey=True)
    fig.subplots_adjust(top=.87, bottom=.10, left=.095, right=.97, hspace=.38, wspace=.08)
    fig.suptitle(f'ANG   /   {name}     •     Retune and Inertia', y=.98, fontsize=17)
    fig.text(.5, .935, f'Shared frames {shared.sum()} of {len(shared)}   •   '
             f'Dry median {baseline:.2f} cents   •   Scores cover the full clip', ha='center')
    for i, setting in enumerate(SETTINGS):
        for j, ms in enumerate(SPEEDS):
            ax = axes[i, j]
            ax.plot(t, dry[region]/100-anchor, color='#9ba4ad', lw=2.7, label='Dry')
            for k, label in enumerate(('Before', 'After')):
                ax.plot(t, pitch[k, j, i, region]/100-anchor, color=COLOURS[k],
                        ls='--' if k == 0 else '-', lw=1.4, zorder=4-k, label=label)
            ax.set_title(f'{ms} ms     {scores[0,j,i]:.2f} → {scores[1,j,i]:.2f} cents', fontsize=10)
            ax.grid(alpha=.2)
            ax.spines[['top', 'right']].set_visible(False)
            if j == 0:
                ax.set_ylabel(f'{setting}%')
    fig.legend(*axes[0, 0].get_legend_handles_labels(), loc='upper center',
               bbox_to_anchor=(.5, .935), ncol=3, frameon=False)
    fig.text(.5, .047, f'Time (seconds)    •    Pitch in semitones relative to MIDI {69+anchor}', ha='center')
    fig.text(.5, .02, 'Rows show Inertia. The excerpt starts at the first window with maximum shared coverage.', ha='center')
    pdf.savefig(fig)
    plt.close(fig)


def summary(scores, baseline):
    fig, axes = plt.subplots(1, 2, figsize=(11, 4.8))
    fig.subplots_adjust(left=.08, right=.97, top=.74, bottom=.22, wspace=.22)
    fig.suptitle('ANG   /   Distance to the nearest semitone', y=.97, fontsize=18)
    fig.text(.5, .855, f'Median across clips   •   Dry {baseline:.2f} cents   •   Lower values indicate tighter tuning', ha='center')
    for j, ms in enumerate(SPEEDS):
        ax = axes[j]
        for k, label in enumerate(('Before', 'After')):
            ax.plot(SETTINGS, scores[k, j], 'o--' if k == 0 else 's-', color=COLOURS[k],
                    lw=2, label=label, ms=6)
        ax.set_title(f'{ms} ms Retune')
        ax.set_xticks(SETTINGS)
        ax.set_xlabel('Inertia (%)')
        ax.set_ylabel('Cents')
        ax.grid(alpha=.23)
        ax.spines[['top', 'right']].set_visible(False)
        ax.margins(y=.17)
    fig.legend(*axes[0].get_legend_handles_labels(), loc='lower center', ncol=2, frameon=False)
    fig.savefig('ANG-revisions.png', dpi=180)
    plt.close(fig)


def changes(scores, names):
    change = np.array([new-old for old, new in scores])
    limit = max(.01, np.max(abs(change)))
    fig, axes = plt.subplots(1, 2, figsize=(11, 6), sharey=True)
    fig.subplots_adjust(left=.17, right=.98, top=.79, bottom=.13, wspace=.06)
    fig.suptitle('ANG   /   Change in distance to the nearest semitone', fontsize=17, y=.97)
    fig.text(.5, .88, 'After minus before, in cents     •     Blue = closer     •     Red = farther', ha='center')
    for j, ax in enumerate(axes):
        ax.imshow(change[:, j], cmap='RdBu_r', vmin=-limit, vmax=limit, aspect='auto')
        ax.set_xticks(range(len(SETTINGS)), SETTINGS)
        ax.set_yticks(range(len(names)), names)
        ax.set_title(f'{SPEEDS[j]} ms Retune')
        ax.set_xlabel('Inertia (%)')
        ax.tick_params(length=0, pad=6)
        for spine in ax.spines.values():
            spine.set_visible(False)
        for (row, col), value in np.ndenumerate(change[:, j]):
            ax.text(col, row, f'{value:+.2f}', ha='center', va='center',
                    color='white' if abs(value) > limit*.58 else '#152332')
    fig.savefig('ANG-changes.png', dpi=160)
    plt.close(fig)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('before', type=Path)
    parser.add_argument('after', type=Path)
    args = parser.parse_args()
    scores, dry = [], []
    with PdfPages('ANG-revisions.pdf') as pdf, open('ANG-revisions.csv', 'w', newline='') as out:
        writer = csv.writer(out, lineterminator='\n')
        writer.writerow(['clip', 'shared_frames', 'total_frames', 'retune_ms', 'inertia_pct',
                         'dry_ct', 'before_ct', 'after_ct', 'change_ct'])
        paths = sorted(args.before.glob('*.raw'), key=lambda p: int(p.stem.split('-')[0][1:]))
        for path in paths:
            result = measure(path, args.after/path.name)
            _, _, shared, baseline, values = result
            scores.append(values)
            dry.append(baseline)
            detail(pdf, path.stem.replace('_', ' '), result)
            for j, ms in enumerate(SPEEDS):
                for i, setting in enumerate(SETTINGS):
                    old, new = values[:, j, i]
                    writer.writerow([path.stem, shared.sum(), len(shared), ms, setting,
                                     *[round(x, 4) for x in (baseline, old, new, new-old)]])
    medians = np.median(scores, axis=0)
    summary(medians, np.median(dry))
    changes(scores, [p.stem.split("-", 1)[1].replace("_", " ").title() for p in paths])
    print('Dry', np.median(dry), 'Before and after', medians)


if __name__ == '__main__':
    main()
