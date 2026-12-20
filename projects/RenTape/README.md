# Ren Tape

Ren Tape combines oversampled magnetic saturation with tape transport and playback coloring. It shares Core Drive, DC Bias, Response, Mix and Output parameter definitions with Ren Transformer. Each instance stores its own settings.

![Ren Tape editor](../../docs/ui-refresh/RenTape.png)

## Record

- **Core Drive** pushes the signal into the magnetic transfer curve. **DC Bias** shifts its operating point to create asymmetric distortion.
- **Response** fades in hysteresis, playback losses and head resonance. At zero the drive remains active. Set Wow and Flutter to zero and set Hiss to zero to isolate the static drive.
- **Speed** moves the playback head resonance and changes treble loss. Try 30 inches per second for brighter playback or 7.5 for a darker sound.
- **Head Bump** sets the strength of the low-frequency playback resonance.

- **Hiss** adds independent noise to each wet channel from silence to the original maximum.

## Playback

**Wow** introduces slow pitch drift. **Flutter** adds faster speed variation. **Wear** increases high-frequency loss and uneven contact. **Tape Type** selects Normal (original), Chrome or Metal. Each step increases headroom and treble extension while reducing magnetic memory. **Mix** uses a dry path aligned with the nominal transport delay. **Output** is final trim.

The 4× record stage uses Ren’s magnetic play operator and a bias-corrected saturation curve. This is a creative tape model with continuous speed control. It does not reproduce a calibrated tape formulation or a specific machine. The host receives the converter latency plus 2 ms of transport delay (160 samples total at 48 kHz).

## Tests

```sh
cmake -S projects/RenTape -B build/RenTape -DCMAKE_BUILD_TYPE=Release
cmake --build build/RenTape --target RenTape_VST3 RenTapeTests
ctest --test-dir build/RenTape -R RenTapeProcessor --output-on-failure
```
