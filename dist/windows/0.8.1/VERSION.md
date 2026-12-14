# J-Sonic Suite 0.8.1

## Audio and controls

- **Zao Drive** adds Wavefolder as its fifth mode. Drive controls how hard the signal hits the prerendered curve, and Stage selects one to four folds. The BJT model also uses a better solver starting estimate.
- **Nian Saturator** adds Transient. It extends peak decay from 6 to 120 ms in F mode and lengthens attack and release in T mode. F mode also tracks nearby peaks across analysis frames and fades out before retuning to a new note.
- **Yinyang Compressor** lets Yang ratios pass through infinity into negative ratios. Auto Gain now accounts for the selected model at its fixed −12 dBFS reference.
- **Kuo Stereo** applies offline Haas search results at fixed sample positions. Kuo Stereo and Kuo Velvet replace NaN and infinity samples with silence before they reach the delay or Velvet filters.
- **Lan Reverb** shows slow-decaying feedback frequencies on its spectrum and reports the detected decay rate in dB/s. Its Audio Unit reports a finite tail length to the host.
- **Xuan Phase** applies less automatic correction to weak spectral peaks, where phase estimates are less reliable.
- **Qin Synth** reads its base settings once per block and updates the selected MOD destination within each modulation segment.
- Panel colors were refined across the suite, and analog switch nuts now follow the color of the surrounding panel.

## Downloads and installation

- **macOS Universal** ships as AU and VST3. Install the complete `.component` or `.vst3` bundle. The Mac build scripts install both formats in your user plug-in folders by default.
- **Windows x64** ships as a suite ZIP containing ten VST3 bundles. Extract the ZIP and install the complete `.vst3` folders. The Windows suite build script installs in your user VST3 folder by default.

The Linux processor audit covered malformed state and offline streams at 44.1, 48, and 96 kHz. The Windows suite ZIP was built on GitHub Actions.
