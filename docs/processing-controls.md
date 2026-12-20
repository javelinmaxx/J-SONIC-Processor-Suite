# Processing controls and editor review

The suite now has thirteen projects. The links open native JUCE editor captures. The new layout keeps the primary signal path on the first row and puts modifiers near the stage they affect.

| Plugin | Control grouping and starting point |
| --- | --- |
| [Tan](ui-refresh/Tan.png) | Use Audition to set Sensitivity and Length, then balance Attack and Sustain. The lower row sets spectral weights, Mix and Output. |
| [Ren Tape](ui-refresh/RenTape.png) | Record drive, bias, response, speed and head bump share the upper row. Transport movement and playback level share the lower row. |
| [Nian Saturator](ui-refresh/NianSaturator.png) | Select F and Cut low for bass resonance reduction with high-frequency peak enhancement. The polarity menu is inactive in T mode. |
| [Ren Transformer](ui-refresh/RenTransformer.png) | Compare Steel, Nickel and Ferrite at fixed Core Drive and Response. Steel retains the original sound. |
| [Yinyang Compressor](ui-refresh/YinyangCompressor.png) | Monitor sits between the detector filters and M/S switch. Compare Raw with Listen, then return to Normal. |
| [ANG](ui-refresh/ANG.png) | Vibrato sits beside Inertia in Pitch. Increase it on held notes to preserve repeated movement while correcting the centre. |
| [Zao Drive](ui-refresh/ZaoDrive.png) | Tilt sits with Smart and Clear. Listen for a change in how strongly upper partials drive the circuit. |
| [Kuo Stereo](ui-refresh/KuoStereo.png) | Set the Velvet input with the vertical faders. Use the horizontal M and S pairs for the final balance in each band. |
| [Shun De-Esser](ui-refresh/ShunDeEsser.png) | Detectors A and B share the detector panel. Breath is a separate broadband reduction stage next to the final controls. |
| [Kuo Velvet](ui-refresh/KuoVelvet.png) | Retained the compact width controls and separate band trims. |
| [Xuan Phase](ui-refresh/XuanPhase.png) | Retained the distinction between manual rotation and transient alignment alongside the phase display. |
| [Lan Reverb](ui-refresh/LanReverb.png) | Retained the timing, space, feedback and output panels with the collapsible tap history. |
| [Qin Synth](ui-refresh/QinSynth.png) | Retained oscillator and play controls on the left, filter and envelopes in the centre, and effects and output on the right. |

## Validation

The nine changed processors were tested on Linux through their JUCE processor and editor test executables. Tan and Ren Tape were also built as Linux VST3 bundles. Each new plugin has twelve factory presets, host automation, A/B comparison, instance transfer, bypass and UI scaling.

| Check | Result |
| --- | --- |
| Tan | Neutral impulse reconstruction, positive and negative attack, opposite polarity stereo and a silent external key passed. |
| Ren Tape | Dry alignment, speed-dependent treble loss and drive-dependent peak reduction passed. |
| Nian and Ren Transformer | A held F band produced a cut at negative polarity. The three magnetic profiles produced distinct saturation levels. |
| Yinyang and Shun | Filtered and raw key monitoring, second-band triggering and quiet broadband noise attenuation passed. |
| ANG | A 5 Hz pitch oscillation with a 12-cent offset retained its periodic component with less than 1.5 cents of controller error after settling. A steady offset and a slide were rejected as vibrato. This test supplies pitch data directly. |
| Kuo Stereo and Zao | Muting Side in all bands retained mono audio. Tilt changed the driven signal and left the dry branch unchanged. |
| Streaming | All nine passed real-time and offline probes for state handling, finite output and recovery from invalid samples at 44.1, 48 and 96 kHz. |

The DSP checks use synthetic inputs. A Logic Pro AU validation and a listening pass on sung vibrato and real breaths are still needed before release.
