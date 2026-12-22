#!/usr/bin/env bash
# Exercise the export and installation paths without touching a real DAW.
set -euo pipefail
source "$(dirname "$0")/collect-macos-bundle.sh"
sandbox=$(mktemp -d "${TMPDIR:-/tmp}/mac-bundles.XXXXXXXX")
trap 'rm -rf -- "$sandbox"' EXIT
repo_root="$sandbox/test repo"
HOME="$sandbox/user"
bundle_version=0.8.5
architecture=arm64
root="$repo_root/dist/macos/$bundle_version/$architecture"

# On Linux use ordinary directory copies in place of macOS ditto.
if ! command -v ditto >/dev/null; then
    ditto() {
        if [[ $1 == -c ]]; then
            (cd "$4" && zip -qr "$5" .)
        else
            cp -R "$1" "$2"
        fi
    }
fi

for type in vst3 component; do
    if [[ $type == vst3 ]]; then
        folder=VST3; installed=VST3
    else
        folder=AU; installed=Components
    fi
    name="Test Plugin.$type"
    source_path="$sandbox/build/$name"
    export_path="$root/$folder/$name"
    install_path="$HOME/Library/Audio/Plug-Ins/$installed/$name"
    mkdir -p "$root/$folder" "$install_path/Contents"
    echo original > "$install_path/Contents/Info.plist"
    ln -s "$install_path" "$export_path"

    install_requested=false
    mkdir -p "$source_path/Contents"
    echo first > "$source_path/Contents/Info.plist"
    collect_macos_bundle "$source_path"
    [[ ! -e $source_path && ! -L $export_path ]]
    [[ $(cat "$install_path/Contents/Info.plist") == original ]]
    [[ $(cat "$export_path/Contents/Info.plist") == first ]]

    # Exercise a broken link and a real previous export on the install path.
    if [[ $type == component ]]; then
        mv "$export_path" "$sandbox/old"
        ln -s "$sandbox/missing" "$export_path"
    fi
    install_requested=true
    for revision in second third; do
        mkdir -p "$source_path/Contents"
        echo "$revision" > "$source_path/Contents/Info.plist"
        collect_macos_bundle "$source_path"
        [[ ! -e $source_path && ! -L $export_path && ! -L $install_path ]]
        [[ ! $export_path -ef $install_path ]]
        [[ $(cat "$export_path/Contents/Info.plist") == "$revision" ]]
        [[ $(cat "$install_path/Contents/Info.plist") == "$revision" ]]
    done
    echo changed > "$install_path/Contents/Info.plist"
    [[ $(cat "$export_path/Contents/Info.plist") == third ]]
    [[ ${macos_bundles[${#macos_bundles[@]}-1]} == "$export_path" ]]
done

version_note="$sandbox/VERSION.md"
echo "$bundle_version" > "$version_note"
macos_bundles=("$root/VST3/Test Plugin.vst3" "$root/AU/Test Plugin.component")
archive_macos_bundles Test AU-VST3
archive="$root/Test-$bundle_version-macOS-$architecture-AU-VST3.zip"
for path in "AU/Test Plugin.component" "VST3/Test Plugin.vst3"; do
    [[ $(unzip -p "$archive" "$path/Contents/Info.plist") == third ]]
done
echo 'macOS bundle export checks passed'
