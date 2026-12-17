# ANG verification

Linux x86-64 release build, 48 kHz stereo unless stated otherwise. The processor suite uses synthetic signals and a fixed noise seed. These results describe those inputs. They do not establish accuracy on singers or a ranking against other trackers.

## Harmonic separation and key automation

The input combines a 225 Hz fundamental, its second harmonic, a 9 kHz fortieth harmonic and broadband noise. The key changes after one second without restarting processing. The test uses 5 ms retune, 55% harmonic selectivity and zero formant compensation to isolate translation. Audio runs through the **192 kHz** tuning engine in 128-sample host blocks.

| Active bank | Tracked input | Target | Fundamental amplitude at target | 40th partial destination | Amplitude at destination | Noise residual |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| I · Chromatic | 225.007 Hz | 220 Hz | 0.2453 | 8,800 Hz | 0.0196 | 7.1% |
| II · G♯ major | 225.012 Hz | 233.08 Hz | 0.2384 | 9,323.28 Hz | 0.0208 | 4.3% |

Input amplitudes were 0.25 and 0.025 for the fundamental and 40th partial. The residual is the RMS magnitude of the difference from the delayed input divided by the input RMS, measured at 40 Hz intervals from 1,100 to 3,980 Hz. The measurement uses the final 500 ms of each bank and a Hann window. This region contains noise between the test tones. The original 9 kHz partial dropped below 0.007 in both cases. A fixed high-frequency bypass would have left it in place.

## Other checks

- The embedded neural tracker measured 82, 110, 220, 440 and 880 Hz sine waves within 1%. Period refinement was within 0.2%.
- Low and high morph applied to synthetic vowels increased amplitude at the expected 2,112 Hz and 1,320 Hz partials by factors of 3.99 and 3.37. With a 142 Hz vowel tuned down to 130.81 Hz, formant compensation increased the 13th-to-12th harmonic amplitude ratio from 0.83 to 1.20.
- On a 140-sample synthetic strike over a vowel, full protection reduced summed absolute error against the delayed input from 22.81 to 0.016 with Phase off. Turning Phase on produced an independent change in the attack.
- Bypass placed an impulse exactly at sample 2,109. Real-time and offline stability tests passed at 44.1, 48 and 96 kHz, including variable blocks, overload, non-finite samples, recovery, state and all 12 factory sounds.
- Linux VST3 and Standalone builds succeeded. Software and OpenGL editor smoke tests passed on a virtual display at 50% and 120%. macOS AU, Logic and Windows validation remain untested.

## Custom scales

The processor tests cover the four-state cycle, pitch-class edits across octaves, directional targeting across octave boundaries, transposition, an empty scale, session and preset recall, and independent reset. The preview test clicks a black key at 50% size and both black and white keys at 120%, then checks that the highlights follow automated bank and scale changes.
