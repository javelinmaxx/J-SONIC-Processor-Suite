# Qin Synth tuning

Open **TUNE → Scales** to load a tuning independently of the synth sound.
The root and A4 reference stay in place. Tuning travels with presets, A/B
slots and the DAW project.

![Qin scale browser](Previews/qin-scales.png)

- **12 equal** resets the eleven editable offsets. **5-limit just intonation**,
  **Pythagorean**, **quarter-comma meantone** and **Werckmeister III** load
  editable twelve-key patterns with unequal intervals.
- **19, 24 and 31 EDO** map successive MIDI keys to equal steps. With root C,
  MIDI 60 is the anchor. In 24 EDO, MIDI 61 is a quarter tone higher and
  MIDI 84 is one octave higher. A4 sets the reference used to calculate
  the anchor. The twelve-key offset controls are inactive in these modes.

## Matching Logic Pro

Logic Pro's project tuning controls are documented for its included software instruments. Apple does not document an AU tuning-table feed to third-party instruments, so Qin does not read Logic's project tuning automatically. To match Logic's **User** tuning, open Qin's **TUNE** menu beside the voice count, select the same root, and copy the eleven non-root cent offsets. Set **A4** to match the project reference pitch. The selected root key stays at 0 cents; changing the root transposes the entire deviation pattern by the same number of semitones (for example, C to D moves it up two keys). Drag the piano keys to edit each deviation. Qin saves these controls with the plug-in state and applies them to tonal oscillators, note-tracked noise, and pitch slides.

Each OSC tab has a draggable **Octave** readout for whole-octave transposition and a matching draggable **Fine** readout beside it ranging from −700 to +700 cents. The two controls add together, so a +500-cent Fine offset and a −1 Octave setting produce a net −700-cent shift.

Logic's Hermode and stretch tuning modes are not transferred to Qin. In twelve-key mode Qin interpolates cent offsets during slides.

Apple reference: [Logic Pro tuning project settings](https://support.apple.com/guide/logicpro/tuning-project-settings-lgcp452f2693/mac).
