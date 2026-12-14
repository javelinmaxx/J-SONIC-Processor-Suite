# Audio stream stability audit

The shared `--stream-stability` probe exercises all ten processors through their
JUCE host entry points. It runs at 44.1, 48, and 96 kHz with blocks of 0, 1, 17,
64, 127, 256, and 512 samples. Each instance is released and prepared again
between rates.

- While prepared, each processor receives corrupt binary state, a truncated
  saved state, and a valid XML blob for an unrelated plugin. The probe verifies
  that the saved configuration remains intact.
- The effects process stereo tones with periodic overload pulses and switch
  between normal and host bypass processing. Qin receives a 16-note MIDI chord.
- The effects then receive NaN, positive infinity, and negative infinity.
  The probe allows time for those samples to traverse the delay path, then
  checks that both output channels produce finite, audible signal during the
  subsequent clean-input phase.

Run the probe with the same executable as the existing processor suite.

```bash
cmake --build <build-directory> --target KuoStereoTests
<build-directory>/KuoStereoTests --stream-stability
```

Use a desktop display or Xvfb for the Linux test executables. The probe reports
the number of failing sample rates and returns a nonzero status on failure.

## Results

All ten processors preserved their saved configuration after malformed state
loads and completed the finite-input stream and lifecycle checks. No processor
threw an exception or crashed during the probe. All nine effects were checked for recovery after fault injection. Qin is a
MIDI instrument, so it has no audio input for that test.

| Plugin | NaN and infinity injection | Subsequent clean stream |
| --- | --- | --- |
| Kuo Stereo | Failed at all three rates | Failed at all three rates |
| Kuo Velvet | Failed at all three rates | Failed at all three rates |
| Lan Reverb | Pass | Pass |
| Nian Saturator | Pass | Pass |
| Qin Synth | N/A | MIDI stream passed |
| Ren Transformer | Pass | Pass |
| Shun De-Esser | Pass | Pass |
| Xuan Phase | Pass | Pass |
| Yinyang Compressor | Pass | Pass |
| Zao Drive | Pass | Pass |

Both Kuo processors pass raw channel samples into their dry delay and the
shared Velvet stage. A non-finite sample can enter the recursive detector and
band filters, where subsequent finite samples do not clear it. The stream
remained non-finite in the clean phase, which lasted about 25,000 samples.
[Velvet stage](../projects/KuoStereo/Source/VelvetStage.h)

The ten existing processor suites also passed. Kuo Stereo’s adaptive Haas
settling assertion failed during the concurrent run and passed when rerun in
isolation. The non-finite recovery failure is a separate finding.

These checks ran on Linux against the suite's existing Release DSP libraries.
They cover the processor callbacks, state loader, and reinitialization.
Logic Pro, Audio Unit validation, and real-time deadline performance require
separate host measurements.
