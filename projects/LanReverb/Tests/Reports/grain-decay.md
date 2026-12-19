# Grain feedback decay

The test compares a stereo impulse at 48 kHz with Time at 90 ms, Decay at 10 seconds, Pre-delay at zero, Auto off and Mix fully wet. Each value is the level drop in dB between the 0.3–0.6 s and 2.3–2.6 s windows. Larger values mean faster decay. These are two-second measurements, not RT60 estimates.

| Mode | Grain | Before (a49bf17722) | After |
|---|---:|---:|---:|
| Classic | 0% | 12.24 | 12.24 |
| Classic | 25% | 59.78 | 12.33 |
| Classic | 50% | 83.08 | 12.47 |
| Classic | 75% | 52.44 | 13.01 |
| Classic | 100% | 16.91 | 12.26 |
| Bloom | 0% | 13.01 | 13.01 |
| Bloom | 25% | 60.96 | 13.04 |
| Bloom | 50% | 84.86 | 13.34 |
| Bloom | 75% | 53.32 | 14.17 |
| Bloom | 100% | 16.96 | 12.71 |
| Plate | 0% | 19.59 | 19.59 |
| Plate | 25% | 100.08 | 21.06 |
| Plate | 50% | 139.71 | 19.61 |
| Plate | 75% | 80.47 | 18.95 |
| Plate | 100% | 20.85 | 15.33 |

The previous linear blend lost about 3 dB per pass at 50% for uncorrelated signals. The old overlap cap compounded this loss. Constant-power blending and linked compensation bring the tail closer to Grain Off. The largest remaining difference is Plate at 100% Grain, which drops 4.25 dB less than Off.

Run `LanReverbTests --grain-decay` to repeat the sweep. The regression test requires a falling tail within 6 dB of each mode’s Off reference. The full processor suite also checks that a sustained two-tone input decays after release at 40 seconds Decay and full Grain.
