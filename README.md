# J-SONIC Processor Suite

Thirteen J-SONIC audio plugins and instruments for synthesis, dynamics, de-essing, stereo width, overdrive,
transformer coloration, phase alignment, vocal tuning, and adaptive reverb/delay. Built with JUCE and C++17, with VST3 and Standalone
targets on Windows, macOS, and Linux, plus Audio Units on macOS.

**[Download J-Sonic Suite 0.8.5](https://github.com/javelinmaxx/J-SONIC-Processor-Suite/releases/tag/0.8.5)** · macOS Universal (AU + VST3) · Windows x64 (VST3)

Choose an individual plugin and platform in the [release download table](https://github.com/javelinmaxx/J-SONIC-Processor-Suite/releases/tag/0.8.5#downloads). Each Mac download includes AU and VST3 for Apple silicon and Intel. The release includes SHA-256 checksums for all 26 downloads.

The [release manifest](https://raw.githubusercontent.com/javelinmaxx/J-SONIC-Processor-Suite/release-manifests/manifest.json)
lists each platform download, its SHA-256 checksum and the plugin and suite source commits.

Hover over any plugin's title to see its developer
(**J-Sonic Team**), release year (**2026**), and version. Each plugin has its own version in [`projects/PluginVersion.cmake`](projects/PluginVersion.cmake).

Most editors use dark satin panels, illuminated knob rings and subtle glows on
selected curves. A **NEW** badge beside the title indicates a newer published
version of that plugin. Click it to copy the GitHub release link and see a confirmation.
While an editor is visible, a background check reads the public GitHub releases
API. The suite caches a successful result for 24 hours and includes numeric
and plugin-specific tags marked as prereleases. Set `J_SONIC_DISABLE_UPDATES=1` in the host
environment to disable checks. Linux builds require libcurl development headers.

The editors support 50%–120% resizing, one-sentence hover hints, host automation,
and session recall. Each plugin is pinned as a Git submodule under `projects/`.
The suite includes the JUCE modules and build tools. Shared UI and
DSP code lives in [projects/Shared](projects/Shared).

All thirteen editors use JUCE with experimental OpenGL rendering and a software
fallback. See [GPU rendering and validation](projects/GPU_RENDERING.md).

[Install with AOSP](#install-and-update-with-aosp) · [Plugin collection](#plugin-collection) · [Measured examples](#measured-examples) ·
[Build and install](#build-and-install) · [Detailed build guide](docs/BUILDING.md)

## Install and update with AOSP

[AOSP (Alliance of Opensource Sound Plugins)](https://github.com/Reguluz/AOSP)
includes all 13 J-SONIC plugins as separate subscriptions by default. You can
install and update just the plugins you use. AOSP downloads each package
directly from the project's GitHub releases.

1. [Download AOSP](https://github.com/Reguluz/AOSP/releases/latest) for your computer.
2. In **Settings**, choose your plugin folders and formats. J-SONIC provides
   VST3 for Windows x64 and universal AU and VST3 for macOS. For Logic Pro, select AU.
3. Close your DAW, search for the plugin in AOSP, and click **Install** or **Update**.
4. Reopen your DAW and rescan plugins if needed.

To restore a removed subscription, click **Subscribe** and paste the repository
URL from the **Project / build target** column in the [plugin collection](#plugin-collection).
See the [AOSP setup guide](https://github.com/Reguluz/AOSP/blob/main/README.en.md)
for first-launch instructions on macOS.

## Compact layouts

Click **−** to collapse a section and **+** on its title bar to reopen it.
The editor keeps its width and shrinks when a whole row is closed. A panel
beside an open section keeps its place. In Kuo Stereo, Ren Transformer, Ren
Tape and Tan, a small gain slider stays available when you fold the output row.
Folding changes the view only. Each instance saves its layout with the project.

## Presets and A/B comparison

Click **Init** in an effect header to choose a sound. Each effect has 12 factory
presets. **Showcase** contains four unusual combinations and **Utility** contains
two starting points. Use the arrows to step through the library. **Save as** writes a new sound inside one named folder.
**Show preset folder** opens the collection in your file manager. Qin uses its
[searchable sound library](https://github.com/javelinmaxx/J-SONIC-QinSynth/blob/main/README.md#preset-library) and
[a separate tuning library](https://github.com/javelinmaxx/J-SONIC-QinSynth/blob/main/TUNING.md).

| Plugin | Try this in Showcase | Utility patches |
| --- | --- | --- |
| Tan Transient Shaper | Tonal Swell softens attacks on tonal peaks while retaining noise. | Flat, Find Attacks |
| Ren Tape | Bent Capstan combines slow drift and rapid flutter. | Clean Transport, Drive Only |
| ANG Vocal Tuner | Round the Edges brightens low notes and darkens high notes while retaining the target pitch. | Chromatic Start, Morph Only |
| Yinyang Compressor | Inside Out Snare blends negative-ratio compression with the dry hit. | Level Starter, Peak Catcher |
| Shun De-Esser | Pick Tamer detects pick noise at 2.6 kHz and reduces the bite at 4.2 kHz. | Vocal Starter, Gentle Wideband |
| Kuo Stereo | Floating Center searches either side of zero delay while keeping attacks centered. | Haas Only, Velvet Only |
| Kuo Velvet | Velvet Telephone adds width only in the 200 Hz to 1 kHz band. | Mono Check, Half Side |
| Ren Transformer | Bare Copper isolates the asymmetric drive with Response at zero. | Iron Starter, Trim Down 6 dB |
| Nian Saturator | Cello Bloom sustains narrow peak emphasis below 480 Hz. | Low Band Starter, High Band Starter |
| Xuan Phase | Opposite Shores separates stereo attacks and rotates lows and highs in opposite directions. | Linked Starter, Quarter Turn |
| Zao Drive | Folded Brass blends three folds with transformer coloration. | Drive Starter, Single Fold |
| Lan Reverb | Frosted Repeats adds octave shimmer to tempo-synced repeats with darkening feedback. | Room Send, Dry Slap Starter |

Select **B** to start with a copy of **A**, then adjust the controls and click
**A** or **B** to compare. **A > B** replaces B with the current A settings.
When B is active, the button reads **B > A** and copies in the opposite
direction. Both slots and the active selection travel with the DAW project.

Use **Copy** and **Paste** to transfer the active sound between instances of
the same plugin using the system clipboard. Paste changes only the selected
slot. Bypass stays local to the instance.

[Control guide and validation](docs/processing-controls.md) · [Updated editor previews](docs/ui-refresh/) · [Suite title comparison](docs/ui-refresh/suite-titles.png)

## Plugin collection

The DAW and plugin editor show the same product name. The project column lists
the stable folder, CMake target and release key. For example, building
`Tan_VST3` produces `Tan Transient Shaper.vst3`. If you installed an earlier
source build, remove the old `Tan` and `ANG` bundles before rescanning to avoid
duplicate plugin IDs.

| Plugin | Project / build target | Release | Purpose | Main features |
| --- | --- | --- | --- | --- |
| [Tan Transient Shaper](https://github.com/javelinmaxx/J-SONIC-TanTransient/blob/main/README.md) | [`Tan`](https://github.com/javelinmaxx/J-SONIC-TanTransient) | [Download](https://github.com/javelinmaxx/J-SONIC-TanTransient/releases/latest) | Spectral transient design | Three-band weighting, tonal/noise focus, external key and transient audition |
| [Ren Tape](https://github.com/javelinmaxx/J-SONIC-RenTape/blob/main/README.md) | [`RenTape`](https://github.com/javelinmaxx/J-SONIC-RenTape) | [Download](https://github.com/javelinmaxx/J-SONIC-RenTape/releases/latest) | Tape coloration | 4× magnetic saturation, speed, head bump, wow, flutter, wear, variable hiss and three tape types |
| [ANG Vocal Tuner](https://github.com/javelinmaxx/J-SONIC-AngTuner/blob/main/README.md) | [`ANG`](https://github.com/javelinmaxx/J-SONIC-AngTuner) | [Download](https://github.com/javelinmaxx/J-SONIC-AngTuner/releases/latest) | Vocal tuning | 4× tuning, harmonic and noise separation, four key banks, formant preservation, register morph |
| [Yinyang Compressor](https://github.com/javelinmaxx/J-SONIC-YinyangCompressor/blob/main/README.md) | [`YinyangCompressor`](https://github.com/javelinmaxx/J-SONIC-YinyangCompressor) | [Download](https://github.com/javelinmaxx/J-SONIC-YinyangCompressor/releases/latest) | Dynamics | Four compressor models, Yin/Yang operation, external sidechain, waveform history, transformer color |
| [Shun De-Esser](https://github.com/javelinmaxx/J-SONIC-ShunDeEsser/blob/main/README.md) | [`ShunDeEsser`](https://github.com/javelinmaxx/J-SONIC-ShunDeEsser) | [Download](https://github.com/javelinmaxx/J-SONIC-ShunDeEsser/releases/latest) | Sibilance control | Four attenuation modes, relative detection, separate detector and attenuator tuning, delta audition |
| [Kuo Stereo](https://github.com/javelinmaxx/J-SONIC-KuoStereo/blob/main/README.md) | [`KuoStereo`](https://github.com/javelinmaxx/J-SONIC-KuoStereo) | [Download](https://github.com/javelinmaxx/J-SONIC-KuoStereo/releases/latest) | Stereo widening | Adaptive Haas delay, Velvet convolution, spectral transient protection, three-band sound-field meters |
| [Zao Drive](https://github.com/javelinmaxx/J-SONIC-ZaoDrive/blob/main/README.md) | [`ZaoDrive`](https://github.com/javelinmaxx/J-SONIC-ZaoDrive) | [Download](https://github.com/javelinmaxx/J-SONIC-ZaoDrive/releases/latest) | Overdrive | Four circuit models plus Wavefolder, Smart harmonic shaping, Clear contour, RMS Auto compensation |
| [Ren Transformer](https://github.com/javelinmaxx/J-SONIC-RenTransformer/blob/main/README.md) | [`RenTransformer`](https://github.com/javelinmaxx/J-SONIC-RenTransformer) | [Download](https://github.com/javelinmaxx/J-SONIC-RenTransformer/releases/latest) | Transformer coloration | Yinyang's transformer stage with adjustable Response in a compact five-knob interface |
| [Kuo Velvet](https://github.com/javelinmaxx/J-SONIC-KuoVelvet/blob/main/README.md) | [`KuoVelvet`](https://github.com/javelinmaxx/J-SONIC-KuoVelvet) | [Download](https://github.com/javelinmaxx/J-SONIC-KuoVelvet/releases/latest) | Convolution widening | Transient-aware convolution, three band width amounts, final Side control |
| [Xuan Phase](https://github.com/javelinmaxx/J-SONIC-XuanPhase/blob/main/README.md) | [`XuanPhase`](https://github.com/javelinmaxx/J-SONIC-XuanPhase) | [Download](https://github.com/javelinmaxx/J-SONIC-XuanPhase/releases/latest) | Phase rotation | Independent low/high rotation, 25 ms lookahead, spectral transient alignment, and click-to-audition delta |
| [Lan Reverb](https://github.com/javelinmaxx/J-SONIC-LanReverb/blob/main/README.md) | [`LanReverb`](https://github.com/javelinmaxx/J-SONIC-LanReverb) | [Download](https://github.com/javelinmaxx/J-SONIC-LanReverb/releases/latest) | Reverb / delay | Delay to reverb, feedback and wet EQ, slow-decay display, tap history and octave shimmer |
| [Nian Saturator](https://github.com/javelinmaxx/J-SONIC-NianSaturator/blob/main/README.md) | [`NianSaturator`](https://github.com/javelinmaxx/J-SONIC-NianSaturator) | [Download](https://github.com/javelinmaxx/J-SONIC-NianSaturator/releases/latest) | Two-band saturation | 4× processing, twelve-band transient enhancement or tube-style drive, adjustable decay, spectrum and delta audition |
| [Qin Synth](https://github.com/javelinmaxx/J-SONIC-QinSynth/blob/main/README.md) | [`QinSynth`](https://github.com/javelinmaxx/J-SONIC-QinSynth) | [Download](https://github.com/javelinmaxx/J-SONIC-QinSynth/releases/latest) | MIDI instrument | 1–16 voices, three oscillators with eight-copy unison, stackable FM, poly legato, presets and built-in effects |

[0.8.5 release notes](release-notes/0.8.5.md) · [0.8.1 release notes](release-notes/0.8.1.md) · [Bypass and delta views](docs/dimming-ui-preview.png)

### New processing controls

- **Tan** shapes attacks and sustain from the main signal or an external key. **Ren Tape** adds tape transport and playback coloration to magnetic drive.
- **Nian** uses signed levels to cut or boost F peaks or invert T drive independently in each band. **Ren Transformer** offers three core profiles. **Zao** adds paired drive and recovery tilt filters.
- **Yinyang** lets you hear the filtered sidechain in the center of the Routing switch. **Shun** adds a second detection band and adjustable breath detection and reduction. **ANG** can retain vibrato during correction.
- **Kuo Stereo** provides one M/S balance control below each frequency meter.

### Yinyang Compressor

![Yinyang Compressor in FET mode, showing dynamics controls, gain-reduction history, sidechain, and transformer sections](https://raw.githubusercontent.com/javelinmaxx/J-SONIC-YinyangCompressor/ae5c57ee77a9a374ddc022bb155e68b3685fb13d/Previews/fet.png)

Choose **FET**, **VCA**, **Variable-mu**, or **Optical** behavior to shape attacks,
sustain, and recovery. **Yang** reduces levels above threshold; **Yin** raises
quieter material toward it. In Yang, Ratio can pass through infinity into
negative ratios for stronger attenuation as input rises.

- Tune Threshold, Ratio, Knee, Attack, and Release, with **VariTransient** to
  adapt timing as the detector rises 3–6 dB above Threshold.
- Feed the detector from the main input or an **external sidechain**. Shape it
  with the high-pass filter and **SC High Tilt**, then adjust stereo linking
  or Mid/Side processing.
- Add optional oversampled transformer coloration with Core Drive and DC Bias,
  while monitoring the gain meter and scrolling history. Click the history to
  overlay the input and compressed waveforms.
- Match the expected level at a −12 dBFS input with model-aware **Auto Gain**.
- Process the complete signal path at 4× with one shared converter and a fixed
  64-sample host latency.

[Controls and signal path](https://github.com/javelinmaxx/J-SONIC-YinyangCompressor/blob/main/README.md) ·
[Measurements](https://github.com/javelinmaxx/J-SONIC-YinyangCompressor/blob/main/Measurements/README.md)

### Shun De-Esser

![Shun De-Esser in Brilliant mode with live input spectrum, gold detail bands, and gain-reduction meter](https://raw.githubusercontent.com/javelinmaxx/J-SONIC-ShunDeEsser/fe641be625e12b8b1b07de675cdfa0a72c2ed293/Previews/ResponseExamples/brilliant-spectrum.png)

Control sibilance with separate tuning for what the plugin detects and what it
attenuates. The response plot shows both curves over a live input spectrum beside the gain-reduction display.

- **Wideband** reduces the full signal; **Split-band** concentrates attenuation
  around the selected band.
- Gold bands show the smart attenuator’s active detail processing in Brilliant and Smooth.
- **Brilliant** restores detected spectral detail after smart attenuation;
  **Smooth** reverses that restoration to suppress peaks further.
- Select **Absolute** detection for a fixed threshold, **Listen** to audition
  the detector band, or **Relative** to compare its energy with the full signal.
  Click the attenuation history to audition the removed signal.

[Controls and modes](https://github.com/javelinmaxx/J-SONIC-ShunDeEsser/blob/main/README.md) ·
[Detector and attenuator measurements](https://github.com/javelinmaxx/J-SONIC-ShunDeEsser/blob/main/Tests/Reports/detector-attenuator-mock-report.md)

### Kuo Stereo

![Kuo Stereo showing Smart Haas controls, Velvet Width controls, and low, mid, and high sound-field meters with band sliders](https://raw.githubusercontent.com/javelinmaxx/J-SONIC-KuoStereo/6cef3b2514650aa3df20f6919cedb699d939a69c/Previews/kuo-stereo.png)

Combine content-adaptive timing with convolution texture, then inspect the
resulting stereo field across three frequency bands.

- **Smart Haas** chooses signed delay times in 0.2 ms steps within Center Delay
  ± Variability, scoring the mid spectrum and useful side energy. Max Rate
  limits delay movement. Set Variability to zero to stop the search. Offline
  bounces apply search results at fixed sample positions.
- **Dynamic** shortens Haas delay around detected transients. **Velvet Width**
  adds sparse convolution texture, with spectral **Transient** protection and
  adjustable **Attack** to keep onsets focused.
- Three goniometers show low, mid, and high stereo activity. Their adjacent
  0%–200% sliders set how much of each band feeds Velvet.

[Controls and processing](https://github.com/javelinmaxx/J-SONIC-KuoStereo/blob/main/README.md) ·
[Audio examples and measurements](https://github.com/javelinmaxx/J-SONIC-KuoStereo/blob/main/Measurements/Report/REPORT.md)

### Zao Drive

![Zao Drive in Wavefolder mode with the Stage knob and folded triangle-wave output preview](https://raw.githubusercontent.com/javelinmaxx/J-SONIC-ZaoDrive/14ebb7b0b6b4dd68fc24bae39e15ce071bf2879c/Previews/zao-wavefolder.png)

Explore **BJT common-emitter**, **op-amp feedback**, **Schottky diode shunt**,
**series-diode crossover**, and **Wavefolder**. The context knob sets Bias for
BJT, Input for op-amp, Knee for the diode modes, or one to four folds in
Wavefolder. Drive sets how hard the signal hits the prerendered fold curve.

- **Smart** analyzes generated harmonics against the input using a 12-TET
  dissonance model, then filters selected wet components. It updates at up to
  **20 Hz**, with **50 ms sigmoid crossfades** between filter banks.
- **Clear** applies a linear-phase 80-phon equal-loudness contour shifted down
  an octave and lowered so it adds no positive gain. Tone and Mix shape the
  separate driver-minus-reference wet residual.
- **Expected Output** renders a 1 kHz triangle through the current processing.
  **Auto** derives fixed RMS compensation from that reference; Output adds or
  subtracts gain from the matched level. An optional Yinyang transformer adds
  another stage of coloration.

[Circuit models](https://github.com/javelinmaxx/J-SONIC-ZaoDrive/blob/main/CIRCUITS.md) ·
[Smart signal path](https://github.com/javelinmaxx/J-SONIC-ZaoDrive/blob/main/SMART.md) ·
[Auto measurements](https://github.com/javelinmaxx/J-SONIC-ZaoDrive/blob/main/Tests/Reports/auto-report.md)

### Ren Transformer

![Ren Transformer with Core Drive, DC Bias, Response, Mix, and Output knobs](https://raw.githubusercontent.com/javelinmaxx/J-SONIC-RenTransformer/07497fe99d20b94b7f51daf843a314f497b1098c/Previews/ren-transformer.png)

Use Yinyang's transformer independently: **Core Drive** sets saturation,
**DC Bias** introduces asymmetry, **Response** moves from drive-only saturation
to the full modeled filter and hysteresis, **Mix** blends coloration, and **Output**
sets the level entering the transformer. The shared stage uses 4× oversampling,
magnetic hysteresis, and a frequency-dependent transformer response.

[Controls and signal path](https://github.com/javelinmaxx/J-SONIC-RenTransformer/blob/main/README.md) ·
[Processor checks](https://github.com/javelinmaxx/J-SONIC-RenTransformer/blob/main/Tests/REPORT.md)

### Kuo Velvet

![Kuo Velvet with Width, Transient, Attack, Side, and Output knobs and three frequency sliders](https://raw.githubusercontent.com/javelinmaxx/J-SONIC-KuoVelvet/8266b9272c76bb4002da44d9ac81c148ee4d1cf5/Previews/kuo-velvet.png)

**Width** adds convolution side energy. **Transient** and **Attack** shape
how the widener stays out of the way of onsets. The Lo, Mid, and Hi sliders
set the Velvet contribution in each band from 0% to 200%. **Side** scales
the original and generated side energy together. At 0%, the output is mono.

[Controls and processing](https://github.com/javelinmaxx/J-SONIC-KuoVelvet/blob/main/README.md) ·
[Processor checks](https://github.com/javelinmaxx/J-SONIC-KuoVelvet/blob/main/Tests/REPORT.md)

### Xuan Phase

![Xuan Phase with independent Low Phase and High Phase knobs, Crossover, Auto Depth, Transient, and Stereo Link](https://raw.githubusercontent.com/javelinmaxx/J-SONIC-XuanPhase/4b8e04feb889a2e92d9a6330c3c2cf2af4842534/Previews/xuan-phase.png)

Rotate the low and high frequencies independently with a combined ±150° cap and a smooth
adjustable crossover, **25 ms correction lookahead**, and **50 ms** total latency. **Auto** detects
clear transients and uses their spectrogram phase and phase slopes to align
narrow frequency bands, with less correction for weaker spectral peaks. Signed **Auto Depth** scales or reverses that correction
independently of the manual settings, and **Transient** sets its release time.
**Stereo Link** blends from shared correction through independent channel
processing to opposing transient shifts.
The side spectrogram moves left to right, colouring early bands green and late
bands red, with white left-channel and gold right-channel traces for applied phase.
Click the phase field to audition only the difference between processed and delayed dry audio. [Delta audition preview](https://raw.githubusercontent.com/javelinmaxx/J-SONIC-XuanPhase/4b8e04feb889a2e92d9a6330c3c2cf2af4842534/Previews/xuan-delta.png)

[Controls and signal path](https://github.com/javelinmaxx/J-SONIC-XuanPhase/blob/main/README.md) ·
[Phase and transient measurements](https://github.com/javelinmaxx/J-SONIC-XuanPhase/blob/main/Tests/Reports/REPORT.md) ·
[Auto alignment performance](https://github.com/javelinmaxx/J-SONIC-XuanPhase/blob/main/Tests/Reports/AUTO_ALIGNMENT.md)

### Lan Reverb

![Lan Reverb with feedback and wet EQ, delay and reverb controls, and a three-second tap distribution display](https://raw.githubusercontent.com/javelinmaxx/J-SONIC-LanReverb/1d36f62eac214ab6c2ea36d7c420594cd24a3ad8/Previews/lan-reverb.png)

Create long, wide tails at high wet settings with an eight-line stereo feedback
network. **Scatter** moves from regular delay repeats at zero to dense stereo reverb at full;
**Time**, **Decay**, and **Diffusion** shape the result; **Tap Shift** crossfades feedback read positions while audio is ringing.
**Auto** protects input-note peaks while tracking persistent ringing, applies EQ
and phase correction to feedback taps. The spectrum marks slow-decaying
frequencies and reports their decay in dB/s. The tap display shows the timing
and nominal level of repeats across the first three seconds. **Tame** and
**Phase** set the correction strengths.
Drag the spectrum's gold **L/H** shelf handles to color the feedback, or its cyan handles to shape the wet output. **Wet Tame** compares the wet spectrum with a level-matched pink target shaped by that EQ and cuts excess peaks by up to 3 dB per band. Add a
**Shimmer** octave layer through a 2× oversampled pitch shifter. The tamer uses
narrow cuts within a shared 6 dB budget. The dry path has zero added latency,
and Mix reaches 100% wet for sends.

Feedback shelf boost is capped by nominal loop gain headroom; Diffusion can briefly push gain above unity. A
linked feedback soft limiter controls runaway growth while leaving low-level
feedback unchanged; Auto reduces detected ringing.

[Controls and signal path](https://github.com/javelinmaxx/J-SONIC-LanReverb/blob/main/README.md) ·
[Measurements](https://github.com/javelinmaxx/J-SONIC-LanReverb/blob/main/Tests/Reports/README.md)

### Nian Saturator

![Nian Saturator with its Transient knob, crossover, T mode selector, and input and delta spectra](https://raw.githubusercontent.com/javelinmaxx/J-SONIC-NianSaturator/bf7f14fcb27a731e5cd2c46901786a5a0445836b/Previews/nian-saturator.png)

Split the signal at a shared crossover. **F** enhances detected peaks with
twelve narrow Q=24 filters and 5 ms of lookahead. **T** adds gentle tube-style
drive with compression on the generated harmonics. Both modes run at 4×.

- Turn up **Transient** to extend F-mode peak decay from 6 to 120 ms, or slow
  the T-mode compressor attack from 2 to 20 ms and release from 75 to 300 ms.
- Drag the crossover marker in the spectrum or click the display to audition
  the generated delta on its own.

[Controls and processing](https://github.com/javelinmaxx/J-SONIC-NianSaturator/blob/main/README.md)

### ANG Vocal Tuner

![ANG vocal tuner with four key banks and correction history](docs/ui-refresh/ANG.png)

ANG follows narrow, persistent spectrogram trails to tune the harmonics of a single vocal line.
Breath and consonant noise stays on a time-aligned dry path. Automate **Key bank** to change
scales between song sections. The low and high morph controls shift the vocal envelope
over independent 1–24 semitone fades at either edge of the singer's range. **Global Shift** moves formants
across the whole range without changing the target pitch.

[Setup, latency and controls](https://github.com/javelinmaxx/J-SONIC-AngTuner/blob/main/README.md) · [Test results](https://github.com/javelinmaxx/J-SONIC-AngTuner/blob/main/Tests/REPORT.md)

### Tan Transient Shaper

![Tan Transient Shaper](docs/ui-refresh/Tan.png)

Adjust Attack and Sustain independently. Use Audition to hear detected onsets,
then set the shaping strength for each frequency band. The external sidechain
can trigger the envelope from another track.

### Ren Tape

![Ren Tape](docs/ui-refresh/RenTape.png)

Shape saturation with Core Drive and DC Bias. Choose Normal, Chrome or Metal,
then use Speed and Head Bump to shape playback. Wow, Flutter, Wear and Hiss
add pitch movement and noise.

### Qin Synth

![Qin Synth with oscillator waveform and blend pad, filter and envelopes, Play controls, and Drive effects](https://raw.githubusercontent.com/javelinmaxx/J-SONIC-QinSynth/6cbe72686a0860a4b373125f537daa7097228f06/Previews/qin-synth.png)

Play with 1–16 voices and three virtual analog oscillators, each with up to
eight unison copies. Blend saw, pulse, triangle, and sine on each square pad,
shape the waves with Duty, or drag the start phase used by Retrig. The **N**
oscillator offers tuned white, pink, or velvet noise. Oscillators and noise
can feed FM chains, including feedback routing.

- **Pitch** and **Mod** follow pitch bend and MIDI CC1. Enable **MPE** for
  per-note bends, pressure and filter slides. Click the minus buttons to
  [fold sections](https://raw.githubusercontent.com/javelinmaxx/J-SONIC-QinSynth/6cbe72686a0860a4b373125f537daa7097228f06/Previews/qin-folded.png).
- **Play** offers mono legato with held-note recall and four polyphonic legato
  matching rules. Set the slide time and curve or pan notes by pitch.
- **AMP**, **FLT**, and **MOD** have independent ADSRC envelopes, time scaling,
  and Merge controls. MOD can target continuous controls. The filter offers
  ladder, Sallen-Key, and digital modes with a response display that follows
  modulation.
- **Drive** offers four Zao circuits with independent filters before and after
  the drive. **Delay-Verb** can sync to tempo, respond to note onsets and
  tilt the wet return from warm to bright with **Tone**. The
  output section has a switchable Ren transformer.
- Click the preset name to [browse 28 factory sounds](https://raw.githubusercontent.com/javelinmaxx/J-SONIC-QinSynth/6cbe72686a0860a4b373125f537daa7097228f06/Previews/qin-presets.png) and saved presets by category, series and bank. Open **TUNE** to change
  the reference pitch and set per-note tuning offsets.

[Controls and signal path](https://github.com/javelinmaxx/J-SONIC-QinSynth/blob/main/README.md) · [Tuning preview](https://raw.githubusercontent.com/javelinmaxx/J-SONIC-QinSynth/6cbe72686a0860a4b373125f537daa7097228f06/Previews/qin-synth-tune.png)

## Measured examples

### Four approaches to compression

![Measured Yinyang compression curves comparing FET, VCA, Variable-mu, and Optical models at the same settings](https://raw.githubusercontent.com/javelinmaxx/J-SONIC-YinyangCompressor/ae5c57ee77a9a374ddc022bb155e68b3685fb13d/Measurements/plots/01_compression_curves.png)

At the same threshold, ratio, knee, and timing settings, the four models produce
different transfer and gain-reduction curves. These measurements use 48 kHz,
a −18 dBFS threshold, 4:1 ratio, and 6 dB knee, with the detector HPF and
transformer off. The [measurement report](https://github.com/javelinmaxx/J-SONIC-YinyangCompressor/blob/main/Measurements/README.md)
also covers attack, recovery, upward compression, and transformer harmonics.

### Velvet widening a mono signal

![Left-right scatter plots showing a dry mono signal as a diagonal line and a wider stereo field with Velvet at 100 percent and Haas removed](https://raw.githubusercontent.com/javelinmaxx/J-SONIC-KuoStereo/6cef3b2514650aa3df20f6919cedb699d939a69c/Measurements/Report/mono-velvet-only.png)

The dry mono signal has identical left and right channels, forming a diagonal
line. With Velvet at 100%, its added side signal spreads the stereo field.
Haas is removed in this test, isolating the convolution's contribution. The
[feature report](https://github.com/javelinmaxx/J-SONIC-KuoStereo/blob/main/Measurements/Report/REPORT.md) includes
transient tests, adaptive Haas measurements, and reproducible audio examples.

The models are developed for creative audio processing. Individual project
documents describe their equations, assumptions, and measurement conditions.

## Build and install

Use **CMake 3.22+**, a **C++17 compiler**, and the platform's JUCE dependencies.
The source includes JUCE; no separate framework checkout is needed. Start from
the repository root:

```bash
git clone --depth 1 --recurse-submodules --shallow-submodules --jobs 4 --branch master https://github.com/javelinmaxx/J-SONIC-Processor-Suite.git
cd J-SONIC-Processor-Suite
```

**Build one plugin from its own repository.** Run `python3 bootstrap.py` on
macOS or Linux, or `py -3 bootstrap.py` on Windows. The [standalone build guide](docs/BUILDING.md#building-from-a-plugin-repository)
explains how to choose the suite revision and build your local edits.

For an existing checkout, commit or stash local edits before pulling, then run
`git submodule update --init --recursive --jobs 4`. GitHub’s automatic suite
source ZIP omits the plugin repositories. Use the Git clone above for builds.

**macOS — build all thirteen plugins as VST3 and AU:** install full Xcode and CMake,
then run:

```bash
./build-macos-all.sh
```

The Mac script syncs the required submodules to the revisions pinned by your
suite checkout. Omit the selection to build everything. Use `--no-sync` to keep
local plugin revisions while developing.

```bash
./build-macos-all.sh --list
./build-macos-all.sh --plugin QinSynth
./build-macos-all.sh --plugins Tan,ANG --no-install
```

The suite builds in one CMake tree and shares one parallel job budget. Both
macOS scripts use Ninja when available and use `ccache` automatically with
Ninja if it is installed. Both scripts move complete bundles from the build tree into
`dist/macos/<version>/<architecture>/VST3/` and `dist/macos/<version>/<architecture>/AU/`.
By default, they also install copies from `dist` into your user plugin folders.
Add `--zip` to create `J-Sonic-Suite-<version>-macOS-<architecture>-AU-VST3.zip`
beside the format folders with the actual bundles and `VERSION.md`. Suite ZIP creation is off by default.
Use `--no-install` to export without installing, `--parallel NUMBER` to override
the job count, `--generator xcode` to select Xcode, or `--arch universal` for
Apple Silicon and Intel.
See `./build-macos-all.sh --help` for all options.

**Automatic releases for Windows and macOS**

Push a plugin's updated submodule pin and its `J_SONIC_VERSION_<project>` bump
in [PluginVersion.cmake](projects/PluginVersion.cmake) to `master`. The
[Windows and macOS workflow](https://github.com/javelinmaxx/J-SONIC-Processor-Suite/actions/workflows/all-plugins-windows.yml)
builds Windows x64 VST3 and Universal macOS AU + VST3 in parallel. It publishes
both downloads to the same plugin release and updates the
[central download index](https://github.com/javelinmaxx/J-SONIC-Processor-Suite/releases/latest).
Both platforms cache compiled objects. A package version edit alone skips compilation.

For a [local Mac release](docs/BUILDING.md#independent-macos-releases), run
`./build-macos-all.sh --publish --plugin QinSynth`. Add `--draft` to stage a
new release for review. The publisher skips existing downloads.

Dependabot checks plugin repositories each weekday and proposes updates to
their pinned commits. Merging a pin update or changing shared code also builds Windows artifacts for
[affected plugins](docs/BUILDING.md#build-with-github-actions) for testing.
Only plugins with new versions are selected for automatic publishing.
The run’s **Artifacts** section contains individual Windows builds and the selected Mac bundles in `exports-macos`. Published binaries
are available on [GitHub Releases](https://github.com/javelinmaxx/J-SONIC-Processor-Suite/releases).
Local build exports in `dist/` are ignored by Git. You can also
start the workflow manually. On Windows, run
[`build-windows-all.ps1`](build-windows-all.ps1) to build the suite with Visual
Studio 2022's C++ tools. Use `-List` for names or `-Plugin QinSynth -Publish` to
build and publish one plugin. It moves finished bundles into `dist/windows/<version>/VST3/`
and installs independent copies in your user VST3 folder. Add `-Zip` for a local suite ZIP or `-NoInstall` for standalone bundles. The [build guide](docs/BUILDING.md#windows-vst3) covers local commands,
workflow artifacts, and installation.

**One project — CMake:** for example, build Zao Drive's native VST3:

```bash
cmake -S projects/ZaoDrive -B build/zao -DCMAKE_BUILD_TYPE=Release -DZAO_DRIVE_BUILD_TESTS=OFF
cmake --build build/zao --config Release --target ZaoDrive_VST3 --parallel 4
```

The complete bundle is under `build/zao/ZaoDrive_artefacts/Release/VST3/`.
Use each project's own target name when building another plugin. Linux builds
require the [JUCE system dependencies](docs/Linux%20Dependencies.md).

| Platform | Plugin installation folder |
| --- | --- |
| Windows VST3 | `C:\Program Files\Common Files\VST3\` |
| macOS VST3 | `~/Library/Audio/Plug-Ins/VST3/` |
| macOS AU | `~/Library/Audio/Plug-Ins/Components/` |
| Linux VST3 | `~/.vst3/` |

Copy the entire `.vst3` or `.component` bundle, then rescan plugins in your DAW.
Build a binary for the host's operating system and architecture.

[Full build and installation instructions](docs/BUILDING.md) include architecture
options, individual project targets, manual CMake commands, and AU validation.
Each project's README lists its processor tests, measurement tools, and editor
preview commands.

## License

Built with [JUCE](https://juce.com/). JUCE modules are available under AGPLv3 or
commercial terms; see [LICENSE.md](LICENSE.md) for the framework license and
dependency details.
