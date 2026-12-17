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
