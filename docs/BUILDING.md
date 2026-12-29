# Build and install the J-SONIC plugins

[Back to the plugin overview](../README.md). Run all commands from the repository root.

## Get the source and build scripts

This repository includes the JUCE framework and thirteen independent plug-in
projects: [`projects/YinyangCompressor`](https://github.com/javelinmaxx/J-SONIC-YinyangCompressor),
[`projects/ShunDeEsser`](https://github.com/javelinmaxx/J-SONIC-ShunDeEsser),
[`projects/KuoStereo`](https://github.com/javelinmaxx/J-SONIC-KuoStereo),
[`projects/Tan`](https://github.com/javelinmaxx/J-SONIC-TanTransient), [`projects/RenTape`](https://github.com/javelinmaxx/J-SONIC-RenTape),
[`projects/ZaoDrive`](https://github.com/javelinmaxx/J-SONIC-ZaoDrive),
[`projects/RenTransformer`](https://github.com/javelinmaxx/J-SONIC-RenTransformer), [`projects/KuoVelvet`](https://github.com/javelinmaxx/J-SONIC-KuoVelvet), and
[`projects/XuanPhase`](https://github.com/javelinmaxx/J-SONIC-XuanPhase), plus [`projects/LanReverb`](https://github.com/javelinmaxx/J-SONIC-LanReverb),
[`projects/NianSaturator`](https://github.com/javelinmaxx/J-SONIC-NianSaturator), [`projects/ANG`](https://github.com/javelinmaxx/J-SONIC-AngTuner), and [`projects/QinSynth`](https://github.com/javelinmaxx/J-SONIC-QinSynth). Zao Drive models a common-emitter BJT
amplifier with adjustable bias, a Schottky op-amp feedback clipper, a diode shunt
clipper, and series-diode crossover distortion with adjustable driver impedance,
plus an expected-output display
and Yinyang's optional transformer stage.
[`Ren Transformer`](https://github.com/javelinmaxx/J-SONIC-RenTransformer/blob/main/README.md) isolates Yinyang's transformer
and output controls, and [`Kuo Velvet`](https://github.com/javelinmaxx/J-SONIC-KuoVelvet/blob/main/README.md) isolates
Kuo Stereo's Velvet widening with spectral transient protection in a compact UI.
All thirteen projects share an analog visual style while keeping independent processors and
build targets. You do not need another JUCE download. All build commands below
run from the repository root.

Build Shun De-Esser, Kuo Stereo, and Zao Drive with CMake using their
[SHUN](https://github.com/javelinmaxx/J-SONIC-ShunDeEsser/blob/main/README.md), [Kuo](https://github.com/javelinmaxx/J-SONIC-KuoStereo/blob/main/README.md), and
[Zao](https://github.com/javelinmaxx/J-SONIC-ZaoDrive/blob/main/README.md)
instructions. The `build-macos-all.sh` script builds all thirteen projects as
VST3 and AU; the individual platform scripts build Yinyang Compressor. The Windows
workflow publishes one VST3 bundle per selected plugin.

Download the main development branch with Git:

```bash
git clone --depth 1 --recurse-submodules --shallow-submodules --jobs 4 --branch master https://github.com/javelinmaxx/J-SONIC-Processor-Suite.git
cd J-SONIC-Processor-Suite
```

For an existing checkout, commit or stash local edits before pulling, then run
`git submodule update --init --recursive --jobs 4`. GitHub’s automatic suite
source ZIP omits the plugin repositories. Use the Git clone above for builds.

The shallow clone skips historical binaries and the compiler cache branch.
Use `git fetch --unshallow` for full source history. The vendored JUCE tree
contains the framework modules, CMake integration and juceaide. Upstream demo
projects and optional tools are available in [JUCE](https://github.com/juce-framework/JUCE).

### Working with plugin submodules

Each plugin folder pins one commit from its own repository. The suite supplies
`projects/Shared`, JUCE, build helpers and the version table. To edit a plugin,
create a branch inside its checkout, or switch to its `main` branch and pull
with `--ff-only`. If the clone is shallow, fetch the required history first.
Push the plugin changes and merge them into its repository, then stage the
updated path in the suite, for example `git add projects/Tan`. Commit that
reference with any matching shared-code or version changes. Push with
`git push --recurse-submodules=check` to catch unpublished plugin revisions.

[Dependabot](../.github/dependabot.yml) checks the 13 `main` branches on its
daily weekday schedule. It opens a pull request for an updated pin and leaves
review and merging to you. A pin update alone produces a test build on merge.
To release it, change its plugin version in the suite as well. You can still
push a pin and version together without waiting for the next scan.

### Building from a plugin repository

Use Git, Python 3.9+, CMake 3.22+ and the compiler and JUCE dependencies for
your platform. For example, to work on Tan in isolation, run the following
commands (on Windows substitute `py -3` for `python3`).

```sh
git clone https://github.com/javelinmaxx/J-SONIC-TanTransient.git
cd J-SONIC-TanTransient
python3 bootstrap.py --jobs 4
```

The helper fetches the current suite `master` at depth one without fetching
sibling plugins. It copies the working tree's CMake file, Source and any Model
directory into a disposable checkout under `build/bootstrap/`. Rerun after
editing. Inside a suite checkout it uses the enclosing suite by default.
Use `--suite-ref <suite-commit>` for a particular submodule-era revision or
`--configure-only` to check the build setup. The helper prints the VST3 and
macOS AU paths and does not install or publish. For the original 0.8.5 source,
use the suite's 0.8.5 tag, which predates submodules.

### Suite compilation

`cmake -S projects -B build/suite -DCMAKE_BUILD_TYPE=Release` configures all
plugins. Build with `cmake --build build/suite --config Release --target JSonicPlugins`.
Common JUCE translation units compile once. Files that depend on plugin identity,
including the main GUI unit and format wrappers, compile separately. Set
`-DJ_SONIC_SHARE_MODULES=OFF` to compare with independent compilation.
Suite builds omit standalone dependencies by default. Use
`-DJ_SONIC_STANDALONE=ON` to generate individual standalone targets, such as
`Tan_Standalone`. Single-project builds include those targets by default.

Build requirements common to all platforms: **CMake 3.22 or newer**, Git, and
an appropriate C++17 compiler. The commands below build Release plug-ins and
disable the test targets. Each platform needs its own binary; a macOS VST3
cannot load on Windows.

Build scripts are included at the repository root:

| Script | Builds |
| --- | --- |
| [`build-windows-vst3.ps1`](../build-windows-vst3.ps1) | Yinyang Windows x64 VST3 |
| [`build-macos.sh`](../build-macos.sh) | Yinyang macOS VST3, AU, or both; Apple Silicon, Intel, or universal |
| [`build-macos-all.sh`](../build-macos-all.sh) | All plugin projects as macOS VST3 and AU; Apple Silicon, Intel, or universal |

The scripts locate projects relative to their own location, stop if a build
fails, and print the finished bundle paths. They do not run test suites. Build
directories are excluded from Git.

## Windows VST3

### Build on Windows

Install **Visual Studio 2022** with the **Desktop development with C++** workload,
including the MSVC compiler, Windows SDK, and CMake tools. Open **Developer
PowerShell for VS 2022**, navigate to the repository root, and run:

```powershell
.\build-windows-vst3.ps1
```

Use `-Parallel 8` to change the job count. If your PowerShell policy blocks the
script, you can allow it for this invocation only:

```powershell
powershell -NoProfile -ExecutionPolicy Bypass -File .\build-windows-vst3.ps1
```

The equivalent direct CMake commands are:

```powershell
cmake -S projects/YinyangCompressor -B build-yinyang-win -G "Visual Studio 17 2022" -A x64 -DYINYANG_COMPRESSOR_BUILD_TESTS=OFF '-DCMAKE_MSVC_RUNTIME_LIBRARY=MultiThreaded$<$<CONFIG:Debug>:Debug>'

cmake --build build-yinyang-win --config Release --target YinyangCompressor_VST3 --parallel 4
```

The complete Windows x64 plug-in bundle is:

```text
build-yinyang-win\YinyangCompressor_artefacts\Release\VST3\Yinyang Compressor.vst3
```

Copy the entire `.vst3` folder, including its contents, into:

```text
C:\Program Files\Common Files\VST3\
```

Windows may request administrator permission. Restart your Windows DAW and
rescan its plug-ins. The build links the MSVC runtime statically.

### Build the full suite locally

From PowerShell on Windows with Visual Studio 2022 and CMake installed:

```powershell
.\build-windows-all.ps1
```

The script uses one build tree and the machine's logical processor count.
It moves complete VST3 bundles from the build tree to `dist/windows/<version>/VST3/`
and installs independent copies from there into `%LOCALAPPDATA%\Programs\Common\VST3`.
On the next build, real bundles replace any existing export junctions.
The build tree retains its cache and intermediate files for faster rebuilds.
Local suite ZIP creation is off by default. Add `-Zip` to package the actual bundles
and `VERSION.md`. Use `-NoInstall` for standalone exports without installation,
`-Parallel 8` to set a job count, or `-BuildDirectory PATH` to relocate build files.
In an x64 Visual Studio Developer PowerShell, the script prefers Ninja when
available and uses `sccache` if installed. Use `-Generator VisualStudio` to
choose Visual Studio explicitly.

### Versioning

Each project has an independent `J_SONIC_VERSION_<project>` entry in
[`projects/PluginVersion.cmake`](../projects/PluginVersion.cmake), starting at
0.8.5. Change only the entries for plugins you are updating. Use three numeric
components. JUCE uses the project version for the binary and title tooltip.

`J_SONIC_PACKAGE_VERSION` labels the full archive and its distribution folder.
Bump it when publishing a new suite ZIP to keep the previous export. Rebuilding
with the same package number replaces that export. The single-plugin macOS
script uses Yinyang Compressor's version instead.

For a numeric GitHub release, paste the generated `VERSION.md` table into
the release description. Each editor checks its own row. For a standalone
release use a project tag such as `QinSynth-v0.8.6`. A numeric release without
a matching row cannot trigger an update notice for that plugin.

### Build with GitHub Actions

The suite workflow compares the previous and new revisions of
[`projects/PluginVersion.cmake`](../projects/PluginVersion.cmake) on pushes to
`master`. Commit the updated plugin submodule pin and its version together.
The build includes version changes, changed plugin pins and consumers of changed
shared files. For a shared change the selection job fetches all pins to trace
quoted C++ includes and shared sources listed in each plugin's CMake file.
Changes to JUCE, suite CMake files or unrecognized shared files select the full
suite as a precaution. A package version edit alone skips compilation.

The Windows runner fetches only the selected pins. The Mac runner builds only
the version changes on push. Manual runs build the requested plugins on both
platforms. The builds run in parallel. Mac publication waits for the Windows
publish attempt to finish so the two jobs cannot create the same tag at once.
The second publisher verifies the pinned plugin commit before attaching files.
If one platform fails, rerun the workflow with the same pins and versions and
choose `publish`. Existing downloads are skipped.

The Mac job uses Ninja and `ccache` for Universal AU and VST3 builds. GitHub
Actions saves up to 1 GB of compiler objects per cache snapshot. The restore
prefix includes Xcode, macOS SDK and ccache versions and is shared across plugin
selections. A cold or evicted cache triggers recompilation. See **Report macOS
compiler cache hits** in the build log. Bundles are assembled and checked on
every build. The `exports-macos` artifact holds a tar archive that preserves
executable permissions.

The run summary identifies build-only plugins. Only changed plugin versions
go to the automatic publisher.
For example, editing `Shared/DSP/PhaseEngine.cpp` builds ANG and Xuan Phase.
If only ANG gets a version bump, Xuan Phase remains a test artifact. To publish
both, bump both versions.

Configure the suite Actions secret `PLUGIN_RELEASE_TOKEN` with **Contents read and
write** on the suite and the plugin repositories. The default workflow token
cannot publish across repositories. Only the release step receives the secret.
Windows checks installed files, exports and individual artifacts. macOS checks
the exact bundle list, versions, executable permissions and both architectures.
If publishing fails, the build artifacts remain available.

Manual runs accept a comma-separated `plugins` list (empty selects all).
Choose `artifacts` for a test, `draft` for review or `publish` for public releases.
Only master can publish. To run locally with Python 3 and authenticated GitHub CLI:

```powershell
.\build-windows-all.ps1 -List
.\build-windows-all.ps1 -Plugin Tan,ANG -NoInstall
.\build-windows-all.ps1 -Plugin QinSynth -Publish -Draft
.\build-windows-all.ps1 -Plugin QinSynth -Publish
```

Local builds sync selected submodules by default. Use `-NoSync` for local edits.
Publication requires a clean checkout matching the pushed pins. Each release
gets a Windows x64 VST3 ZIP and `SHA256SUMS-Windows.txt`. Either platform can
publish first. The next platform adds its own files to the same numeric tag
after verifying the plugin commit. Existing downloads are preserved. Publish
reviewed drafts manually in GitHub, then rerun publishing to refresh the index.

The Windows runner restores compiled MSVC objects from the repository's
[`windows-build-cache` branch](https://github.com/javelinmaxx/J-SONIC-Processor-Suite/tree/windows-build-cache)
into `build/windows/.sccache` before configuring CMake. GitHub Actions cache
provides a fallback. After a successful build on `master`, the **Save Windows
compiler objects** workflow updates the cache branch when its contents change.
The build log reports cache hits and misses. CMake regenerates the build tree
and Ninja relinks the plugins. Compiler or dependency changes can cause misses.

The shallow recursive clone above skips the compiler cache branch and its history.

To build the current version again, open
[All Plugins - Windows and macOS](https://github.com/javelinmaxx/J-SONIC-Processor-Suite/actions/workflows/all-plugins-windows.yml)
in Actions and select **Run workflow** on `master`. Each plugin builds with
MSVC from Visual Studio 2022 and Ninja for Windows x64 Release, with tests disabled and the MSVC
runtime linked statically.

The workflow checks the exact artifact list against the CMake projects and
verifies each bundle name and x64 binary. Individual downloads remain under
**Artifacts** for 30 days. Install the entire extracted `.vst3` directory.

## Independent macOS releases

Install the GitHub CLI (`brew install gh`) and Python 3.9 or newer, then run
`gh auth login` for github.com. The account needs release access to the selected
plugin repositories and the suite.

1. Commit and push each plugin to its `main` branch. Optionally include
   `release-notes/<plugin-version>.md` inside the plugin for its release notes.
2. In the suite, stage the updated submodule references and bump the corresponding
   `J_SONIC_VERSION_<project>` entries in `projects/PluginVersion.cmake`.
   Leave `J_SONIC_PACKAGE_VERSION` unchanged for an independent release.
   Commit and push to `master`. The publisher checks the source pins and refuses
   local edits. It never increments versions or pushes commits.
3. GitHub Actions publishes both platforms automatically. For a local Mac build or retry, choose a command below from a clean suite checkout.

```bash
./build-macos-all.sh --publish --plugin QinSynth
./build-macos-all.sh --publish --plugins ANG,Tan --no-install
./build-macos-all.sh --publish
./build-macos-all.sh --publish --draft --no-install
```

The script skips existing macOS downloads before building. Each new version
gets a universal AU + VST3 ZIP and SHA-256 checksum file in its own repository.
The numeric tag targets the pinned plugin commit. The notes link the matching
suite commit, which supplies shared dependencies. Local installation is on by
default. Use `--no-install` to avoid replacing installed plugins.

Publication checks both architectures, bundle versions, the build manifest,
ZIP integrity and uploaded digests. It does not sign, notarize or run DAW tests.
Use `--draft` for review before public distribution. New releases are staged as drafts before publication.
Adding a platform to a public release makes that download available immediately. If staging fails, inspect the drafts in
GitHub. Existing drafts can receive missing downloads and stay private.

A public run adds a managed table of macOS and Windows downloads to the
[latest suite release](https://github.com/javelinmaxx/J-SONIC-Processor-Suite/releases/latest).
It preserves the original suite notes, Windows downloads and assets. The table
also supplies the version rows used by the in-editor update checker. Keep
the generated block at the top of the notes. Drafts leave the index unchanged.
After publishing drafts manually, replacing the suite release, or recovering from
an interrupted index update, rerun `--publish` to refresh links to already published
archives. GitHub releases are independent, so a failure can leave some plugins
public and others in draft.

### Machine-readable release manifest

The [central JSON manifest](https://raw.githubusercontent.com/javelinmaxx/J-SONIC-Processor-Suite/release-manifests/manifest.json)
is maintained on the separate `release-manifests` branch. Schema 1 lists
individual downloads starting with 0.8.5. Each entry in `releases` identifies
a unique `plugin`, `version` and `platform` (`macos` or `windows`). Verify the
archive at `url` using `sha256`. The source comes from `repository` at
`source_commit`, with JUCE and shared code from the suite at `suite_commit`.

The publisher adds a matching JSON file beside each new ZIP and checksum.
Drafts stay out of the central manifest. After manually publishing a draft or
recovering from an interrupted update, rerun the corresponding platform's
publish command to recover its record. Conflicting records stop publication
of the index and require inspection of the original release assets.

## Publishing a release

Local builds still export to `dist/`. Git ignores this directory. Keep the authored
version notes in `release-notes/`. For current binaries, use
[GitHub Releases](https://github.com/javelinmaxx/J-SONIC-Processor-Suite/releases).

1. Push the version declarations, source and release notes to `master`.
2. Create a numeric draft pinned to the full commit SHA. For example, run
   `gh release create "$version" --draft --target "$(git rev-parse HEAD)" --notes-file "release-notes/$version.md"`
   with `version` set to the new suite version. Include the plugin version table
   from the exported `VERSION.md` in the release description for the update checker.
3. Run [Attach individual plugins to a draft release](../.github/workflows/upload-release-assets.yml)
   on `master` with that tag. It builds the pinned source on macOS and Windows,
   packages each plugin individually, checks every archive and attaches
   `SHA256SUMS.txt` alongside the downloads. The draft stays unpublished.
4. Review the download list and version table before publishing.

## macOS VST3

Install **Xcode** and open it once to finish setup and accept its licence.
Install **CMake 3.22 or newer** compatible with your macOS version. Ensure
`cmake` is available in Terminal. If needed, select your Xcode installation:

```bash
sudo xcode-select --switch /Applications/Xcode.app/Contents/Developer
```

To build **all thirteen plugins as both VST3 and AU**, run:

```bash
./build-macos-all.sh
```

Both Mac build scripts synchronize submodule URLs and check out the commits
pinned by the current suite before configuring CMake. A regular Git clone is
enough. Run `git pull` in the suite when you want newer pins. The scripts
do not pull the parent or follow plugin branch tips. Use `--no-sync` to build
local plugin branches or unpublished commits. Git can stop if a checkout would
overwrite uncommitted work.

To build a subset, use the exact project names printed by `--list`.

```bash
./build-macos-all.sh --list
./build-macos-all.sh --plugin QinSynth
./build-macos-all.sh --plugins ANG,Tan --zip --no-install
./build-macos-all.sh --plugin ANG --plugin Tan --no-sync
```

Only the requested projects are synchronized, configured, built and exported.
A selection uses its own version note and optional ZIP, for example
`J-Sonic-ANG-Tan-VERSION.md` and
`J-Sonic-ANG-Tan-<version>-macOS-<architecture>-AU-VST3.zip`.
Previous exports remain in place. Running without a selection restores the
full build even if the last invocation selected one plugin.

The script defaults to the current shell architecture. For Apple Silicon and Intel
bundles, use `./build-macos-all.sh --arch universal`. The suite configures JUCE
once, then schedules work across plugins in one build. The Mac's logical CPU
count sets the total job budget. Use `--parallel NUMBER` to override it.

Both scripts prefer Ninja when it is installed, with Xcode as the fallback.
Use `--generator ninja` or `--generator xcode` to choose explicitly. Ninja
builds use `ccache` automatically when it is on PATH, which helps when rebuilding
from a fresh build directory. If you use Homebrew, install both with
`brew install ninja ccache`. The suite keeps separate build trees per
architecture and generator under `build/macos-all/`. Subsequent runs reuse
the selected tree.

Both macOS scripts move the finished AU and VST3 bundles out of the build
tree into `dist/macos/<version>/<architecture>/{VST3,AU}/`. The build tree
retains the CMake cache and intermediate objects for subsequent builds.
Existing export links are replaced with real bundles on the next build.
By default, the scripts copy those bundles into your user VST3 and Components
folders. Use `--no-install` to update only the export. Later installations
will leave previously exported versions and architectures intact.

The suite skips ZIP creation by default. Run `./build-macos-all.sh --zip`
to create `J-Sonic-Suite-<version>-macOS-<architecture>-AU-VST3.zip` beside
the format folders. It contains the actual bundles from that build and
`VERSION.md`. You can combine `--zip` with `--no-install`.

Use `--build-root PATH` to relocate the CMake build
trees or `--help` for all options.

Every suite export writes `VERSION.md` beside the version's builds. The Windows
workflow publishes it alongside the separate bundles. Add release highlights to
`release-notes/<version>.md` alongside a version bump. A version without
authored notes still exports a note with its version and available Git revision.

The following commands build **Yinyang only**.

For an **Apple Silicon Mac**, run from the repository root:

```bash
./build-macos.sh vst3 --arch arm64 --install
```

This moves the VST3 to `dist`, installs a copy and creates a Yinyang ZIP for the requested format.
Use `--no-install` to collect it only. Use `--arch x86_64` for Intel or `--arch universal`
for both architectures. Run `./build-macos.sh --help` for all options.

To build manually instead:

```bash
cmake -S projects/YinyangCompressor -B build-yinyang-mac-arm64 -G Xcode \
  -DCMAKE_OSX_ARCHITECTURES=arm64 \
  -DCMAKE_OSX_DEPLOYMENT_TARGET=11.0 \
  -DYINYANG_COMPRESSOR_BUILD_TESTS=OFF

cmake --build build-yinyang-mac-arm64 --config Release \
  --target YinyangCompressor_VST3 --parallel 4
```

Install the complete bundle into your user plug-in folder:

```bash
mkdir -p "$HOME/Library/Audio/Plug-Ins/VST3"
ditto \
  "build-yinyang-mac-arm64/YinyangCompressor_artefacts/Release/VST3/Yinyang Compressor.vst3" \
  "$HOME/Library/Audio/Plug-Ins/VST3/Yinyang Compressor.vst3"
```

Restart your VST3 host or rescan its plug-ins. For DawDreamer, provide the
absolute path to the `.vst3` bundle and use Python with the same architecture
as the plug-in. Logic Pro uses the AU version described below.

**Intel Mac:** substitute `x86_64` for `arm64`, use a separate directory such as
`build-yinyang-mac-intel`, and update the build/install paths accordingly.
For a Catalina target, set `CMAKE_OSX_DEPLOYMENT_TARGET=10.15`; building directly
on Catalina requires a compatible toolchain (JUCE documents Xcode 12.4 and
macOS 10.15.4 as minimum build requirements). Verify on the target Mac.

**Universal build:** with a compatible Xcode SDK, set
`-DCMAKE_OSX_ARCHITECTURES="arm64;x86_64"`, keep the deployment target at `11.0`,
and use a separate build directory. This produces a bundle for both architectures
on macOS 11 or later. Do not reuse an Intel build directory for an arm64 build.

## macOS AU

Use the same Xcode and CMake requirements as the macOS VST3 build. For an
**Apple Silicon Mac**, run from the repository root:

```bash
./build-macos.sh au --arch arm64 --install
```

To build and install **both AU and VST3** together, use:

```bash
./build-macos.sh all --arch arm64 --install
```

To build the AU manually instead:

```bash
cmake -S projects/YinyangCompressor -B build-yinyang-mac-arm64 -G Xcode \
  -DCMAKE_OSX_ARCHITECTURES=arm64 \
  -DCMAKE_OSX_DEPLOYMENT_TARGET=11.0 \
  -DYINYANG_COMPRESSOR_BUILD_TESTS=OFF

cmake --build build-yinyang-mac-arm64 --config Release \
  --target YinyangCompressor_AU --parallel 4
```

Install the complete `.component` bundle:

```bash
mkdir -p "$HOME/Library/Audio/Plug-Ins/Components"
ditto \
  "build-yinyang-mac-arm64/YinyangCompressor_artefacts/Release/AU/Yinyang Compressor.component" \
  "$HOME/Library/Audio/Plug-Ins/Components/Yinyang Compressor.component"
```

The Intel and universal architecture substitutions from the macOS VST3 section
apply here as well. AU and VST3 can share a build directory when their
architecture and deployment settings match.

Restart Logic Pro and check **Plug-in Manager**. On an audio track, select
**Audio FX → Audio Units → J-SONIC → Yinyang Compressor**.
To run Apple's AU validator separately:

```bash
auval -v aufx Chc1 Chra
```


## Other projects and Linux builds

Every project has its own `CMakeLists.txt`. Substitute its directory, target,
and test option below when following a single-project example:

| Project directory | VST3 target | Test option |
| --- | --- | --- |
| `projects/YinyangCompressor` | `YinyangCompressor_VST3` | `YINYANG_COMPRESSOR_BUILD_TESTS` |
| `projects/ShunDeEsser` | `ShunDeEsser_VST3` | `SHUN_DE_ESSER_BUILD_TESTS` |
| `projects/KuoStereo` | `KuoStereo_VST3` | `KUO_STEREO_BUILD_TESTS` |
| `projects/ZaoDrive` | `ZaoDrive_VST3` | `ZAO_DRIVE_BUILD_TESTS` |
| `projects/RenTransformer` | `RenTransformer_VST3` | `REN_TRANSFORMER_BUILD_TESTS` |
| `projects/KuoVelvet` | `KuoVelvet_VST3` | `KUO_VELVET_BUILD_TESTS` |
| `projects/XuanPhase` | `XuanPhase_VST3` | `XUAN_PHASE_BUILD_TESTS` |
| `projects/LanReverb` | `LanReverb_VST3` | `LAN_REVERB_BUILD_TESTS` |
| `projects/NianSaturator` | `NianSaturator_VST3` | `NIAN_SATURATOR_BUILD_TESTS` |
| `projects/QinSynth` | `QinSynth_VST3` | `QIN_SYNTH_BUILD_TESTS` |

Replace `_VST3` with `_Standalone` for the standalone application, or `_AU`
for an Audio Unit on macOS. AU targets are available only on macOS.

Linux builds need a C++17 compiler, CMake 3.22+, and the system libraries listed
in [JUCE Linux dependencies](Linux%20Dependencies.md). The plugin projects disable
JUCE's web browser and curl features. For example, build a native Linux VST3:

```bash
cmake -S projects/ZaoDrive -B build/zao -DCMAKE_BUILD_TYPE=Release -DZAO_DRIVE_BUILD_TESTS=OFF
cmake --build build/zao --config Release --target ZaoDrive_VST3 --parallel 4
```

Install the complete bundle from `build/zao/ZaoDrive_artefacts/Release/VST3/`
into `~/.vst3/`, then rescan the plugins in a Linux host. A Linux binary needs
a Linux host; use the corresponding platform toolchain for macOS or Windows.

For processor tests, configure the project's test option to `ON`, build its
specified test targets, and run:

```bash
ctest --test-dir <build-directory> -C Release --output-on-failure
```

Each project's README lists its test target names and any display requirements
for editor checks. Build scripts and the Windows packaging workflow deliberately
disable these test targets.

### Panel folding checks

Run the editor checks on a desktop or under Xvfb. They exercise the fold
buttons, process audio, reopen each editor, restore the saved project state
in a fresh processor and expand the panels at half scale.

```bash
cmake -S projects -B build/panels -DCMAKE_BUILD_TYPE=Release -DJ_SONIC_PANEL_TESTS=ON
cmake --build build/panels --config Release --target JSonicPanelTests --parallel 4
ctest --test-dir build/panels -C Release --output-on-failure
```

On headless Linux, prefix the last command with `xvfb-run -a`. To test one
editor, add `-DJ_SONIC_PLUGINS=KuoStereo` to the configure command. Passing
a filename prefix to a test executable saves the initial view and a PNG after
each fold in the working directory.
