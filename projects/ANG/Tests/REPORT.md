# ANG verification

Linux x86-64 release build, 48 kHz stereo unless stated otherwise. The processor suite uses synthetic signals and a fixed noise seed. These results describe those inputs. They do not establish accuracy on singers or a ranking against other trackers.

## Harmonic separation and key automation

The input combines a 225 Hz fundamental, its second harmonic, harmonics at 7,875 and 9,000 Hz and broadband noise. The key changes after one second without restarting processing. The test uses 5 ms retune, 55% harmonic selectivity and zero formant compensation to isolate translation. Audio runs through the **192 kHz** tuning engine in 128-sample host blocks.

| Active bank | Tracked input | Target | Fundamental amplitude at target | 9 kHz amplitude | Amplitude at predicted shifted frequency | Noise residual |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| I · Chromatic | 225.031 Hz | 220 Hz | 0.2452 | 0.02497 | 0.000081 | 5.5% |
| II · G♯ major | 225.031 Hz | 233.08 Hz | 0.2384 | 0.02504 | 0.000042 | 4.7% |

Input amplitudes were 0.25 and 0.025 for the fundamental and 40th partial. The residual is the RMS magnitude of the difference from the delayed input divided by the input RMS, measured at 40 Hz intervals from 1,100 to 3,980 Hz. The measurement uses the final 500 ms of each bank and a Hann window. This region contains noise between the test tones. The 7,875 Hz tone shifted down to 7,700 Hz (0.0101 versus 0.0034 remaining at the source). On the upward shift its destination exceeded 8 kHz, so the source stayed at 0.0250 with only 0.00012 at the predicted destination.

## Other checks

- The embedded neural tracker measured 82, 110, 220, 440 and 880 Hz sine waves within 1%. Period refinement was within 0.2%.
- Low and high morph applied to synthetic vowels increased amplitude at the expected 2,112 Hz and 1,320 Hz partials by factors of 3.99 and 3.24. With a 142 Hz vowel tuned down to 130.81 Hz, formant compensation increased the 13th-to-12th harmonic amplitude ratio from 0.83 to 1.20.
- On a 140-sample synthetic strike over a vowel, full protection reduced summed absolute error against the delayed input from 21.80 to 0.029 with Phase off. Turning Phase on produced an independent change in the attack.
- Bypass placed an impulse exactly at sample 2,109. Real-time and offline stability tests passed at 44.1, 48 and 96 kHz, including variable blocks, overload, non-finite samples, recovery, state and all 12 factory sounds.
- Linux VST3 and Standalone builds succeeded. Software and OpenGL editor smoke tests passed on a virtual display at 50% and 120%. macOS AU, Logic and Windows validation remain untested.

## Custom scales

The processor tests cover the four-state cycle, pitch-class edits across octaves, directional targeting across octave boundaries, transposition, an empty scale, session and preset recall, and independent reset. The preview test clicks a black key at 50% size and both black and white keys at 120%, then checks that the highlights follow automated bank and scale changes.

## Correction onset and morph display

The controller test applies a one-semitone step at 0%, 50% and 100% Inertia. All settings must settle within 0.001 st. The lowest damping must overshoot by more than 15% and the highest must stay within 0.1% above target. The Curve test checks the ordering of the controller time steps. A synthetic vowel checks octave transposition with Tune disabled. The editor checks both fade handles and the clearing of the target after callbacks stop.

A snapshot comparison verifies that both shaded keyboard regions change when the host moves the boundaries to MIDI 28 and 96.

The morph test checks zero, half and full depth at zero, two and four semitones from both edges at the default settings. It also checks simultaneous 1 st low and 24 st high fades, independent changes to keyboard shading and recall of the 4 st defaults in older presets. Synthetic vowels exercise ±4 st of Global Shift inside the neutral range with pitch correction disabled and formant preservation at 100%. A further test combines +4 st of Low Morph with −4 st of Global Shift and checks that the 2,112 Hz partial returns to its original amplitude within 0.00001.

The editor test drags both handles at 50% and 120% zoom, moves them to a shared pitch, crosses them onto an accidental and drags the boundary keys beyond the keyboard limits. It verifies that drags leave scale rules intact and a click on a boundary key still changes the scale.

## Worker and audio timing

The two-worker tracker and synchronous tracker agreed within 0.001 Hz and 0.00001 confidence on a 225 Hz tone. Offline rendering gave identical samples whether the host switched to offline before or after preparation. With a left-only input the right channel stayed below 0.000001 peak.

Run `ANGTests --benchmark` in a release build. Each run processes three seconds of paced stereo input with a vibrato tone and different harmonics on each channel at 48 kHz and 128 samples per block. Process CPU counts all threads. Callback times exclude pacing and signal generation. The table gives the median of five alternating runs per build on the same Linux cloud machine.

| Build | CPU as % of one core | Mean callback | 99th percentile callback |
| --- | ---: | ---: | ---: |
| Previous (37f0576a8c) | 37.32% | 967 µs | 3,630 µs |
| Two workers and packed stereo FFT | 21.63% | 243 µs | 937 µs |

Total CPU fell by 42% and mean callback time fell by 75%. The new 99th percentile ranged from 750 to 2,691 µs across runs. One run exceeded the 2,667 µs buffer budget at that percentile. Scheduling and machine load affect these timings, so they cannot guarantee dropout-free playback on a particular host.

## Public solo vocal recordings

Ten solo excerpts from [VocalSet](https://doi.org/10.5281/zenodo.1442513) by Julia Wilkins, Prem Seetharaman, Alison Sevier and Bryan Pardo, accessed through the [CC BY 4.0 mirror](https://huggingface.co/datasets/Bill13579/vocalset-mirror). The number after v identifies the train row. These are isolated voice samples without an added effects chain. Room acoustics were not independently measured. The [listening files](Audio/) include the ten dry vocals and 200 aligned ANG renders.

ANG rendered each recording offline with fixed 35 ms Retune and chromatic settings, 48 kHz mono, 256 samples per block. All outputs were finite and adding silence after each clip left the plot position unchanged. The editor snapshot test checks that plotted pixels persist while the live target clears.

| Clip | Seconds | Paired frames | Dry cents | Tuned cents | Peak dBFS |
|---|---:|---:|---:|---:|---:|
| v0-belt | 7.28 | 80% | 23.3 | 14.4 | -7.6 |
| v65-vocal_fry | 8.17 | 24% | 27.3 | 19.3 | -35.5 |
| v160-slow_piano | 12.63 | 89% | 25.4 | 24.5 | -12.8 |
| v410-slow_forte | 8.92 | 88% | 26.3 | 20.7 | -10.8 |
| v560-breathy | 6.43 | 81% | 23.2 | 5.1 | -44.2 |
| v700-vibrato | 6.91 | 84% | 24.7 | 22.4 | -16.1 |
| v1020-fast_forte | 4.15 | 75% | 23.4 | 16.8 | -10.7 |
| v1250-straight | 12.43 | 89% | 31.0 | 6.3 | -10.3 |
| v1400-fast_piano | 4.94 | 80% | 23.4 | 17.7 | -8.8 |
| v1700-forte | 9.52 | 35% | 22.1 | 13.6 | -19.4 |

Cents are the median absolute distance to the nearest equal-tempered semitone, A4 = 440 Hz. The independent autocorrelation measurement uses 60 ms frames every 20 ms after removing 2,109 samples of latency. Paired frames passed the energy and periodicity thresholds on both signals. The metric improved in all ten clips, most on straight singing and least on slow piano. Coverage was low on vocal fry and forte. The metric cannot identify a wrong but in-tune note, judge artifacts or distinguish intentional expression from pitch errors.

To reproduce, download the listed train rows from the mirror, converting each audio file with `ffmpeg -i input.wav -ar 48000 -ac 1 -f f32le clip.raw`. Run `ANGTests --vocals *.raw`, then `python3 vocal_metrics.py *.raw` with NumPy and SciPy installed.

## Automatic PID and Bender morph

The automated test uses a 220 Hz carrier with ±5 Hz vibrato at 5 Hz. After two seconds of vibrato, the test verifies bounded adaptation at 60 and 35 ms, then switches to 20, 12, 5 and 1 ms on consecutive analysis frames. Each fast setting must take effect immediately without adaptive slowdown. On the final frame, a scale edit redirects A to G♯. The controller must reach the new correction within one cent in a single 256-sample hop at 48 kHz. This checks controller timing separately from audio resynthesis and host latency. Synthetic vowels test both Bender extremes with Tune disabled, checking increased upper partial energy for positive values and increased lower partial energy for negative values.

### Historical comparison before the Retune priority change

The same ten recordings were rendered again with the original unrestricted background adaptation at the default 35 ms baseline and Bender off. The metric and column definitions match the fixed 35 ms table above. Auto PID allowed more deviation than fixed Retune on all ten recordings. Nine showed a smaller median deviation than dry. Slow piano increased by 0.7 cents. This measures pitch quantization, not perceived naturalness. Frame inclusion depends on both dry and processed periodicity, so the dry medians can vary slightly between tables.

| Clip | Seconds | Paired frames | Dry cents | Auto cents | Peak dBFS |
|---|---:|---:|---:|---:|---:|
| v0-belt | 7.28 | 80% | 23.3 | 19.7 | -7.4 |
| v1020-fast_forte | 4.15 | 75% | 23.4 | 21.8 | -9.5 |
| v1250-straight | 12.43 | 89% | 31.0 | 10.5 | -10.4 |
| v1400-fast_piano | 4.94 | 80% | 23.4 | 20.5 | -8.9 |
| v160-slow_piano | 12.63 | 89% | 25.4 | 26.1 | -12.6 |
| v1700-forte | 9.52 | 35% | 22.4 | 21.9 | -19.3 |
| v410-slow_forte | 8.92 | 88% | 26.3 | 25.7 | -10.8 |
| v560-breathy | 6.43 | 81% | 23.2 | 8.9 | -44.9 |
| v65-vocal_fry | 8.17 | 27% | 27.5 | 24.4 | -35.5 |
| v700-vibrato | 6.91 | 83% | 24.8 | 23.3 | -16.2 |

## Retune priority comparison

[All ten pitch plots with close-ups](VocalPitch.pdf) · [Belt](v0-pitch.png) · [Straight](v1250-pitch.png) · [Vibrato](v700-pitch.png)

ANG rendered each VocalSet recording twice using the revised controller, changing only Retune. Grey traces show the input. Blue shows the default 35 ms pass and orange shows 1 ms. The shaded interval marks the first 1.2 s window with maximal common coverage. Each panel plots pitch measured from the audio after latency compensation.

Median absolute distance to the nearest semitone in cents, using the same measurable frames across all three signals. This stricter inclusion criterion can change dry scores relative to earlier tables.

| Row and technique | Common frames | Dry | 35 ms | 1 ms |
|---|---:|---:|---:|---:|
| 0 · Belt | 78% | 23.2 | 14.7 | 2.2 |
| 65 · Vocal Fry | 20% | 25.6 | 16.6 | 5.4 |
| 160 · Slow Piano | 89% | 25.4 | 24.6 | 22.1 |
| 410 · Slow Forte | 88% | 26.3 | 21.0 | 12.8 |
| 560 · Breathy | 81% | 23.2 | 5.2 | 0.9 |
| 700 · Vibrato | 79% | 24.7 | 22.4 | 12.8 |
| 1020 · Fast Forte | 70% | 22.8 | 16.4 | 4.3 |
| 1250 · Straight | 89% | 31.0 | 6.3 | 0.9 |
| 1400 · Fast Piano | 80% | 23.2 | 17.6 | 5.1 |
| 1700 · Forte | 30% | 18.6 | 11.6 | 2.3 |
| **Median of clip medians** | | **24.0** | **16.5** | **4.7** |

The 1 ms pass produced tighter quantization on every clip. Vocal fry and forte have especially low common coverage. Results only describe measurable portions and cannot establish correct note choice or naturalness. The 60 ms analysis window cannot resolve 1 ms settling times.

Run `ANGTests --vocals *.raw` and `ANGTests --vocals-fast *.raw` on the original ten clips, then `python3 plot_vocals.py *.raw` with NumPy, SciPy and Matplotlib.

## Inertia sweep at 35 ms Retune

[All ten pitch graphs](VocalInertia.pdf) · [Belt](v0-inertia.png) · [Straight](v1250-inertia.png) · [Vibrato](v700-inertia.png) · [Controller step graph](Inertia.png)

The controller test applies a +100-cent step with zero Curve at 48 kHz, sampled once per 256-sample hop. Settling is the first hop after which the controller stays within ±2 cents for the remainder of the 150-hop test. These times exclude tracking, resynthesis and host latency.

| Inertia | Peak overshoot | Settling time |
|---:|---:|---:|
| 0% | 30.5 ct | 192 ms |
| 25% | 9.4 ct | 101 ms |
| 50% | 0 ct | 107 ms |
| 75% | 0 ct | 213 ms |
| 100% | 0 ct | 373 ms |

The vocal sweep renders each of the ten VocalSet clips five times with default chromatic tuning and adaptive timing enabled. Only Inertia changes. Values below are median distances to the nearest semitone in cents, measured from latency-aligned audio. Each row uses the intersection of valid pitch frames across dry and all five outputs. This stricter frame selection can change scores relative to the Retune comparison. The shaded detail shows the first 1.5-second interval with maximal common coverage.

| Clip | Common frames | Dry | 0% | 25% | 50% | 75% | 100% |
|---|---:|---:|---:|---:|---:|---:|---:|
| 0 · Belt | 78% | 23.5 | 12.4 | 12.6 | 14.7 | 16.5 | 17.5 |
| 65 · Vocal Fry | 20% | 28.0 | 17.7 | 18.6 | 19.0 | 21.9 | 23.5 |
| 160 · Slow Piano | 89% | 25.4 | 23.0 | 24.4 | 24.6 | 24.9 | 25.7 |
| 410 · Slow Forte | 88% | 26.3 | 21.3 | 20.1 | 21.0 | 22.5 | 23.8 |
| 560 · Breathy | 81% | 23.2 | 4.7 | 4.4 | 5.2 | 6.8 | 8.2 |
| 700 · Vibrato | 83% | 24.8 | 24.5 | 24.1 | 22.4 | 23.2 | 23.7 |
| 1020 · Fast Forte | 75% | 23.4 | 18.2 | 17.3 | 17.1 | 18.2 | 20.0 |
| 1250 · Straight | 89% | 31.0 | 4.7 | 4.9 | 6.3 | 8.1 | 10.3 |
| 1400 · Fast Piano | 80% | 23.7 | 18.3 | 17.6 | 18.0 | 19.6 | 19.9 |
| 1700 · Forte | 33% | 21.8 | 12.6 | 11.6 | 13.6 | 15.9 | 18.1 |
| Median across clips | | 24.2 | 18.0 | 17.4 | 17.6 | 18.9 | 20.0 |

At 25% the median across clips was just 0.2 cents lower than at 50%, while 50% avoided overshoot on the step. This small difference cannot establish an audible preference. Coverage was particularly low for vocal fry and forte. The distance metric cannot distinguish intentional vibrato from tuning errors or detect incorrect note choices.

To reproduce, run `ANGTests --vocals-inertia *.raw` followed by `python3 plot_inertia.py *.raw` using the same input files and Python dependencies as the Retune comparison.

## Inertia sweep at 1 ms Retune

[All ten pitch graphs](VocalInertia-1ms.pdf) · [Belt](v0-inertia-1ms.png) · [Straight](v1250-inertia-1ms.png) · [Vibrato](v700-inertia-1ms.png) · [Matched comparison with 35 ms](Inertia-comparison.png)

The same ten VocalSet clips were rendered 50 times in total. Only Retune changed from the previous sweep. At 1 ms, adaptive slowdown is disabled. All other settings including transient protection remained at their defaults.

The +100-cent controller step uses the same 48 kHz host rate, zero Curve and ±2-cent settling band as the 35 ms test. These are values at analysis hops, excluding intermediate integration steps, tracking, resynthesis and host latency. A 1 ms setting is shorter than the 5.33 ms interval between updates.

| Inertia | Peak overshoot at hop boundaries | Settling time |
|---:|---:|---:|
| 0% | 1.97 ct | 5.33 ms |
| 25% | 0.05 ct | 5.33 ms |
| 50% | 0 ct | 5.33 ms |
| 75% | 0 ct | 10.67 ms |
| 100% | 0 ct | 10.67 ms |

The following table measures median distance to the nearest semitone in cents, restricted to frames with a valid pitch estimate for the dry input and all five 1 ms renders. The 60 ms analysis windows measure pitch accuracy over phrases and cannot resolve single-hop transitions.

| Clip | Common frames | Dry | 0% | 25% | 50% | 75% | 100% |
|---|---:|---:|---:|---:|---:|---:|---:|
| 0 · Belt | 77% | 23.3 | 2.0 | 2.1 | 2.1 | 2.2 | 2.5 |
| 65 · Vocal Fry | 22% | 25.0 | 5.8 | 5.9 | 5.9 | 5.9 | 6.5 |
| 160 · Slow Piano | 89% | 25.4 | 22.0 | 22.1 | 22.1 | 21.9 | 21.9 |
| 410 · Slow Forte | 88% | 26.3 | 12.7 | 12.8 | 12.8 | 12.7 | 12.7 |
| 560 · Breathy | 81% | 23.2 | 0.9 | 0.9 | 0.9 | 0.9 | 0.9 |
| 700 · Vibrato | 79% | 24.7 | 12.6 | 12.8 | 12.8 | 12.9 | 12.9 |
| 1020 · Fast Forte | 70% | 22.8 | 4.3 | 4.3 | 4.3 | 4.4 | 5.0 |
| 1250 · Straight | 89% | 31.0 | 0.9 | 0.9 | 0.9 | 0.9 | 1.0 |
| 1400 · Fast Piano | 80% | 23.2 | 5.0 | 5.1 | 5.1 | 5.2 | 5.8 |
| 1700 · Forte | 31% | 18.6 | 2.3 | 2.3 | 2.3 | 2.4 | 2.9 |
| Median across clips | | 24.0 | 4.6 | 4.7 | 4.7 | 4.8 | 5.4 |

For a direct comparison, the summary graph uses only frames shared across all eleven signals per clip. On those matched frames the median across clips ranged from 4.6 to 5.4 cents at 1 ms, versus 15.2 to 19.4 cents at 35 ms. Inertia had little effect on this pitch metric at 1 ms. Low coverage for vocal fry and forte limits interpretation. This metric does not establish audible quality.

Run `ANGTests --vocals-inertia-fast *.raw` then `python3 plot_inertia.py --fast *.raw`. To generate the matched comparison, also render the 35 ms sweep and use `--paired` instead of `--fast`.

## Harmonic tracking and phase integration comparison

[Pitch traces for all ten vocals](ANG-revisions.pdf) · [Matched scores and coverage](ANG-revisions.csv)

The baseline is `d3c4f2c68d`. Revision `de68dcc1b5` adds fundamental-guided harmonic tracking and integrates the correction ratio over eight intervals per hop. Both changes are active together, so this test cannot separate their effects.

Both builds rendered the ten VocalSet inputs listed above offline at 48 kHz mono with 256-sample blocks, default chromatic tuning, 1 and 35 ms Retune, and five Inertia settings. The independent pitch estimator uses 60 ms windows every 20 ms after removing 2,109 samples of latency. Each clip contributes the same frames across **all 21 signals** including the dry input. This stricter intersection can change the baseline relative to the previous tables.

Each score measures median absolute distance to the nearest chromatic semitone in cents. Summary points are medians of the ten clip scores. Lower values indicate tighter tuning. They cannot establish intended note choice, naturalness, harmonic coherence or absence of artifacts. The PDF shows a 1.5-second excerpt per clip with full-clip scores. The CSV includes usable frame counts.

![Median pitch distances before and after](ANG-revisions.png)

![Per-clip changes by Retune and Inertia](ANG-changes.png)

The dry median was 24.03 cents. After the update, median distance increased at every setting. At 1 ms it increased by 0.08–0.84 cents and at 35 ms by 0.55–2.08 cents. Individual clips moved closer in 14 of 50 comparisons at 1 ms and 3 of 50 at 35 ms. Interpret vocal fry and forte cautiously because shared coverage was only 17% and 27%, respectively.

To reproduce, place identical copies of the ten raw inputs in two directories. In each directory run the corresponding revision’s ANGTests executable with both `--vocals-inertia *.raw` and `--vocals-inertia-fast *.raw` in separate invocations. From this Tests folder run `python3 plot_revisions.py /path/to/before /path/to/after`.
