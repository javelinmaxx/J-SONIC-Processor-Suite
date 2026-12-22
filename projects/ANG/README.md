# ANG Vocal Tuner

ANG tunes one vocal melody in real time. Insert it on a mono or stereo voice track before doubling, delay or reverb. Both stereo channels share a pitch estimate from the mid signal. Chords, multiple singers and vocals panned in opposite polarity can confuse the tracker.

![ANG showing a key change and pitch correction in cents](../../docs/ui-refresh/ANG.png)

## Vibrato preservation

Vibrato controls how much periodic movement is excluded from the pitch error sent to the PID controller. It looks for two similar cycles at roughly 3.5–9 Hz on the same target. The detector resets when the target changes or voicing disappears. Short notes and vibrato that crosses scale targets may therefore still be corrected. Zero keeps the original tuning behavior and skips this analysis.

## First take

Start with **Utility → Chromatic Start**. Tune sets the strength of correction. Retune sets the baseline correction time. Try 60–120 ms for exposed vocals and 5–20 ms for tighter tuning. The display shows the detected frequency, target note and four seconds of correction history. Positive cents raise the pitch. The graph spans ±100 cents and the readout shows the full value. Middle C is labeled C3.

**Retune takes priority.** From 1 to 20 ms the controller uses the selected time directly, even after sustained vibrato. For a robotic effect, try **Showcase → Step Machine** with 1 ms Retune and 100% Tune. Retune sets the controller time scale. At 48 kHz ANG acquires a pitch target every 5.33 ms. It divides each hop into eight 0.67 ms intervals and integrates the controller’s frequency ratio to advance harmonic phase. The final ratio determines where the harmonics land in the spectrum. This preserves differences between fast attack curves even when they reach the same endpoint. The FFT rate and reported latency stay the same.

Above 20 ms, ANG gradually allows more adaptation to expressive pitch movement. The default 35 ms setting can reach 37.22 ms. From 60 ms upward, adaptation can add at most 20%, with a 300 ms overall limit. The pitch estimate adapts after half a second of voiced input, glides over 150 ms and resets after two seconds of silence.

**Curve** shapes the start of each correction when ANG acquires a new target. Turn left toward −100% for a quicker catch or right toward +100% for a softer glide. Zero advances the controller at a uniform rate. Retune controls the time scale and Tune controls the final pitch.

**Inertia** changes the damping of the PID pitch controller. Low values allow the pitch to overshoot and settle back. At 50% the response is close to critical damping. Higher values approach the target more gradually. The mint trail on the piano shows the estimated corrected pitch including global transposition, before dry blending and transient protection. The target key remains the selected scale note. The live pitch and target clear when voicing disappears or the DAW stops sending audio. The correction plot holds the last four seconds of voiced history until singing resumes.

## Key changes

The six-octave piano beneath the banks shows the active scale. Blue keys are on and grey keys are off. A left arrow on a key sends that note down, and a right arrow sends it up. Above the keys, large blue markers show the root and a mint marker shows the live target. Thin teal and violet stripes show the register fades. Click a key or its marker to change that pitch class in every octave. Each click advances from **On → Off → Tune Down → Tune Up → On**.

| State | What ANG does |
| --- | --- |
| On | Allows this note as a tuning target. |
| Off | Excludes this note and selects the nearest enabled note. |
| ← Tune Down | Sends notes in this semitone to the next enabled note below, skipping excluded notes. |
| → Tune Up | Sends notes in this semitone to the next enabled note above. |

If no notes are enabled, pitch correction pauses. The four banks store their edits independently in presets, A/B snapshots and DAW sessions. Edits transpose with the root and override the selected base scale until cleared. An asterisk marks an edited bank. **Reset** clears only the current bank's edits and keeps its root and scale.

Set the root and scale under each of the four numbered buttons. Edit an inactive bank to prepare the next section without changing the current one. In Logic, select **ANG → Key bank** in track automation. Draw stepped changes at section boundaries or use Touch mode and click the numbered buttons during playback. Switch back to Read to play the changes. All four roots, scales and the active bank are saved in the session. Chromatic allows every note regardless of root.

**Harmony → Modal Turn** sets up D Dorian, G Mixolydian, C major and A harmonic minor in that order. The other scale options are natural minor and major and minor pentatonic.

## Consonants and articulation

- **Harmonics** raises the narrowness and persistence required for a spectral peak to be tuned. Raise it to reduce tuning of breaths and consonants. Lower it if fast runs or vibrato lose tone. At every setting, frequencies at and above 8 kHz stay on the delayed dry path. Tuning tapers off over the final three FFT bins below 8 kHz. If a shift would move a partial above the ceiling, ANG leaves it at its original pitch. The mask is an estimate, so a sustained whistle may be treated as tonal.
- **Transient** uses Kuo's spectral onset detector to reduce pitch and formant changes during attacks.
- **Phase** uses Xuan's 24-band phase interpolation to align partials near an attack. Set this independently of transient protection.
- **Formants** controls how much of the original spectral envelope is retained during tuning. At zero the envelope moves with pitch. At 100% ANG estimates and compensates for that movement.

## Formant morph

**Global → Formant** moves the formants of voiced harmonics by up to ±12 semitones across the whole range. Positive values brighten the voice and negative values darken it. The default is zero. Formants controls how much pitch correction moves the envelope, so the global formant shift still works with Formants at 100% or Tune at zero.

**Low Morph** and **High Morph** add to the global formant shift below Low Edge and above High Edge. **Low Fade** and **High Fade** independently set the distance from each boundary to full strength, from 1 to 24 semitones. Both default to 4 st. Each morph reaches half strength halfway through its fade. For example, with High Edge at C4 and High Fade at 12 st, High Morph reaches half strength at F♯4 and full strength at C5. The keyboard shows these transitions in teal and violet even when both amounts are zero. For a subtle effect, start with ±0.5 st. Try **Showcase → Round the Edges** or **Utility → Morph Only**.

Drag a boundary key horizontally or use the teal **Low Edge** and violet **High Edge** handles below the keys. The square handles set the boundaries. Drag a round handle to set the span of its gradient, or click the track away from that handle to move the boundary. Use the fade knobs for spans extending beyond the visible keyboard. A simple key click still edits the scale. Both edges snap to semitones from C0 to C6 (MIDI 24–96) and follow host automation. If the handles meet, each track remains independently draggable. If Low Edge passes High Edge, both morphs apply in the overlap and their semitone shifts add together.

Existing presets and saved states store note numbers. Check previously recorded normalized automation after updating because the expanded knob ranges change how those values map to notes.

## Global

**Pitch** adds up to ±12 semitones to the tuned harmonics, even with Tune at zero. **Formant** shifts the spectral envelope independently. **Mix** blends against the time-aligned original. The old output gain remains available to existing host automation and sessions. The bypassed signal keeps the same latency and the detector continues to run.

## Bender Detail

**Bender** in the Global panel shifts the resonances of voiced harmonics down toward M or up toward F. The center bypasses and greys out the detail controls. Bender Detail starts collapsed. Each instance remembers its layout when you reopen the editor or reload the session. Click the Bender Detail title to collapse or expand the panel at any setting. Pitch remains independent. Older presets with Bender engaged will sound different with the new defaults.

| Control | What to listen for |
| --- | --- |
| Warp | At zero the maximum shift is three semitones across the spectrum before register compensation. At 100%, the low, middle and high regions shift by up to 2.91, 2.57 and 2.20 semitones respectively. |
| Width | Negative settings sharpen envelope peaks. Positive settings broaden them by blending adjacent envelope samples. Zero keeps the original width treatment. |
| Source | Changes the glottal spectral slope using a variable low-pass corner and adjusts the fundamental relative to upper harmonics. Reduce it to isolate the resonance changes. |
| Register | Gradually protects low resonances as the input rises from 250 to 750 Hz. At maximum it leaves the lowest region unchanged above 750 Hz. |
| Breath | Adjusts the existing nonharmonic component during voiced frames. The effect fades in from 1.2 to 3 kHz and tapers out below 8 kHz. Full Bender allows approximately ±6 dB. |
| Match | Smooths a stereo-linked estimate of the harmonic energy change over 45 ms and compensates by up to about ±6 dB. The reference includes your other formant settings. Breath remains independent. This is an energy estimate, not a LUFS meter. |

### Research and model limits

I calculated median F1, F2 and F3 for each adult group and vowel from the [Hillenbrand et al. (1995) data distributed with Praat](https://github.com/praat/praat/blob/master/dwtools/Table_dataSets.cpp) ([paper](https://doi.org/10.1121/1.411872)). The calculation used 1,116 adult tokens and ignored zero entries for missing formants. For each of the 12 vowels I converted the women-to-men median ratio to semitones using 12 log2(ratio). The median and range across vowels were as follows.

| Resonance | Median | Range in semitones |
| --- | ---: | ---: |
| F1 | 2.91 | 1.05–4.41 |
| F2 | 2.57 | 1.25–3.24 |
| F3 | 2.20 | 1.95–2.56 |

These are speech group averages with substantial vowel dependence. They cannot predict an individual singer’s anatomy or gender. ANG interpolates across frequency regions as a proxy for the first three resonances. It does not identify vowels or directly measure individual formant centers and bandwidths.

[UNSW singing research](https://newt.phys.unsw.edu.au/jw/soprane.html) reports that high sopranos often align the first resonance with the fundamental and some belters align it with the second harmonic. Register reduces displacement where a fixed shift could disrupt that tuning. It does not classify singing techniques. [UNSW’s source-filter overview](https://newt.phys.unsw.edu.au/jw/voice.html) motivates separate control of excitation and resonance. [Csound’s vowel tables](https://csound.com/docs/manual/MiscFormants.html) illustrate how bandwidth varies by vowel and voice. The register thresholds, width, source, noise and compensation settings are engineering choices. Perceptual realism on individual singers remains unvalidated.

## Signal path and latency

The stereo tuning engine runs at **4× the host rate** using two FIR half-band stages. The tracker resamples a filtered mid signal to the 16 kHz input expected by [CREPE Tiny](https://github.com/marl/crepe). A normalized periodicity estimator with parabolic interpolation refines the pitch on each hop. The neural pitch prior helps resolve ambiguous periods. Two worker threads split the heaviest neural layers during real-time playback. ANG checks each result 22 ms after submitting the analysis window. When a result arrives late, periodicity tracking continues on its own. Offline bounces compute the same model synchronously and apply its results at the same sample positions. All inference runs locally.

At 48 kHz, ANG analyses an 8,192-sample Hann window at 192 kHz with a 1,024-sample hop. For each narrow spectral peak, ANG predicts its previous position using harmonic order and the change in fundamental frequency. It allows one bin of drift around that prediction. Peaks between expected harmonics receive less correction, especially at high Harmonics settings. Tracking history resets on unvoiced frames and fundamental jumps of at least 12% of the current frequency. The linked mask controls phase alignment, harmonic translation and envelope shaping. Only the correction signal is downsampled and added to a delayed copy of the original vocal. This keeps unprocessed noise out of the resynthesis path.

At 48 kHz the host is told about **2,109 samples (43.94 ms)** of processing latency, including the rate converters. The DAW can compensate during playback. Live singers will hear the delay if they monitor through the plugin. Use direct monitoring when recording if that is distracting.

## Build and test

From the repository root with the usual JUCE dependencies installed, run

```sh
cmake -S projects/ANG -B build/ang -DCMAKE_BUILD_TYPE=Release
cmake --build build/ang --config Release --target ANG_VST3 ANGTests
ctest --test-dir build/ang -C Release --output-on-failure
```

On macOS the Audio Unit target is `ANG_AU`. The [tests](Tests/ProcessorTests.cpp) exercise pitch, high harmonics mixed with broadband noise, register morph, formants, attack protection, key switching, state recall, latency and offline rendering. See [model provenance and licensing](Model/README.md).
