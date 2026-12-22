#!/usr/bin/env bash
# Package the complete local macOS and Windows exports on a Linux runner.
set -euo pipefail
version=${1:?Expected a suite version}
out=${2:?Expected a new output directory}
[[ $version =~ ^[0-9]+\.[0-9]+\.[0-9]+$ ]]
mkdir "$out"
out=$(cd "$out" && pwd)
mac="dist/macos/$version/universal"
win="dist/windows/$version/VST3"
plugins=$(python3 scripts/windows-plugin-matrix.py)
while IFS=$'\t' read -r key product; do
    prefix="$out/J-Sonic-$key-$version"
    (
        cd "$mac"
        test -x "AU/$product.component/Contents/MacOS/$product"
        test -x "VST3/$product.vst3/Contents/MacOS/$product"
        zip -qr "$prefix-macOS-universal-AU-VST3.zip" "AU/$product.component" "VST3/$product.vst3"
    )
    (
        cd "$win"
        test -s "$product.vst3/Contents/x86_64-win/$product.vst3"
        zip -qr "$prefix-Windows-x64-VST3.zip" "$product.vst3"
    )
done < <(jq -r '.[] | [.project,.product] | @tsv' <<<"$plugins")
cd "$out"
files=(*.zip)
[[ ${#files[@]} -eq $((2 * $(jq length <<<"$plugins"))) ]]
for archive in *.zip; do unzip -tq "$archive"; done
sha256sum *.zip > SHA256SUMS.txt
