"""Plot the archived curves, or regenerate them from before.csv and after.csv."""

from pathlib import Path
import csv, gzip, sys
import numpy as np
import matplotlib.pyplot as plt

out = Path(__file__).resolve().parent / 'Reports'
data = out / 'grain-decay.csv.gz'
modes = ['Classic', 'Bloom', 'Plate']
grains = [0, 25, 50, 75, 100]
colors = ['#182e48', '#007db9', '#d84926', '#8854ba', '#00836b']
times = np.arange(2001) / 100


def integrate(path):
    with open(path) as f:
        rows = csv.DictReader(f)
        for mode in modes:
            for grain in grains:
                energy = []
                for ms in range(0, 40000, 10):
                    row = next(rows)
                    assert (row['mode'], int(row['grain_percent']), int(row['start_ms'])) == (mode, grain, ms)
                    energy.append(float(row['energy']))
                remaining = np.cumsum(energy[::-1])[::-1]
                assert remaining[0] > 0 and np.isfinite(remaining[0])
                drop = 10 * np.log10(sum(energy[30:60]) / sum(energy[230:260]))
                print(path, mode, grain, round(drop, 2))
                yield 10 * np.log10(np.maximum(remaining[:len(times)] / remaining[0], 1e-80))


if len(sys.argv) == 3:
    with gzip.open(data, 'wt') as f:
        writer = csv.writer(f)
        writer.writerow(['mode', 'grain_percent', 'seconds', 'before_db', 'after_db'])
        for i, (before, after) in enumerate(zip(*map(integrate, sys.argv[1:]))):
            if i % 5 == 0:
                np.testing.assert_array_equal(before, after)
            for t, b, a in zip(times, before, after):
                writer.writerow([modes[i // 5], grains[i % 5], f'{t:.2f}', f'{b:.5f}', f'{a:.5f}'])

curves = np.loadtxt(data, delimiter=',', skiprows=1, usecols=(3, 4)).reshape(3, 5, len(times), 2)
ink = '#182e48'
plt.rcParams.update({'text.color': ink, 'axes.labelcolor': ink, 'xtick.color': ink, 'ytick.color': ink})
fig, axes = plt.subplots(3, 3, figsize=(14, 9), width_ratios=[1, 1, .53])
fig.subplots_adjust(left=.082, right=.98, top=.84, bottom=.09, wspace=.16, hspace=.29)
fig.text(.028, .943, 'Lan Reverb   /   Grain and tail decay', fontsize=22, weight='bold')
fig.text(.029, .905, '48 kHz stereo impulse    •    Time 90 ms    •    Decay 10 s    •    Auto off    •    100% wet', fontsize=11)
for col, title in enumerate(['Before fix', 'After fix', 'Time to −60 dB']):
    axes[0, col].set_title(title, loc='left', weight='bold', fontsize=14, pad=13)
for row, mode in enumerate(modes):
    left, right, table = axes[row]
    left.set_ylabel(mode, weight='bold', fontsize=13, labelpad=10)
    table.axis('off')
    for x, title in zip([.16, .57, .92], ['Grain', 'Before', 'After']):
        table.text(x, .91, title, ha='center', weight='bold')
    for j, (grain, color) in enumerate(zip(grains, colors)):
        y = .75 - j * .17
        table.text(.16, y, f'{grain}%', ha='center', color=color, weight='bold', fontsize=11)
        for k, ax in enumerate([left, right]):
            curve = curves[row, j, :, k]
            t = times[np.flatnonzero(curve <= -60)[0]]
            table.text([.57, .92][k], y, f'{t:.2f} s', ha='center', fontsize=11)
            ax.plot(times, curve, color=color, lw=1.9 if j else 2.6,
                    ls='--' if not j else '-', zorder=5 if not j else 3)
            ax.scatter(t, -60, color=color, s=25, edgecolor='white', linewidth=.5, zorder=6)
    for ax in (left, right):
        ax.set(xlim=(0, 20), ylim=(-80, 0), xticks=np.arange(0, 21, 2), yticks=np.arange(-80, 1, 20))
        ax.set_facecolor('#f5f8fb')
        ax.grid(color='#dce5ec', linewidth=.7)
        ax.axhline(-60, color='#859aae', ls=':', lw=1.3)
        ax.spines[:].set_visible(False)
        ax.tick_params(length=0, pad=5)
fig.text(.015, .47, 'Remaining energy (dB)', rotation=90, va='center', fontsize=11)
fig.text(.42, .027, 'Seconds after impulse', ha='center', fontsize=11)
fig.savefig(out / 'grain-decay.png', dpi=160)
