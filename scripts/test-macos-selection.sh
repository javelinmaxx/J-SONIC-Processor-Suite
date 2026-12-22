#!/usr/bin/env bash
# Run the Mac entry point with real Git/CMake/Ninja and tiny fixture bundles.
set -euo pipefail
root=$(cd "$(dirname "$0")/.." && pwd)
tmp=$(mktemp -d "${TMPDIR:-/tmp}/mac-selection.XXXXXXXX")
trap 'rm -rf -- "$tmp"' EXIT
tmp=$(cd "$tmp" && pwd)
export HOME="$tmp/home" GIT_ALLOW_PROTOCOL=file
mkdir -p "$tmp/bin" "$HOME" "$tmp/suite/projects"
export GIT_AUTHOR_NAME=Test GIT_COMMITTER_NAME=Test
export GIT_AUTHOR_EMAIL=test@example.invalid GIT_COMMITTER_EMAIL=test@example.invalid
printf '#!/bin/sh\nif [ "$1" = -s ]; then echo Darwin; else exec /usr/bin/uname "$@"; fi\n' > "$tmp/bin/uname"
printf '#!/bin/sh\nexit 0\n' > "$tmp/bin/xcodebuild"
if ! command -v ditto >/dev/null; then
    cat > "$tmp/bin/ditto" <<'DITTO'
#!/bin/sh
if [ "$1" = -c ]; then (cd "$4" && zip -qr "$5" .); else cp -R "$1" "$2"; fi
DITTO
fi
chmod +x "$tmp/bin/"*
export PATH="$tmp/bin:$PATH"
cd "$tmp/suite"
git init -q
cp "$root/build-macos-all.sh" .
cp -R "$root/scripts" .
cp "$root/projects/CMakeLists.txt" projects/
printf 'cmake_minimum_required(VERSION 3.22)\n' > CMakeLists.txt
printf 'set(J_SONIC_PACKAGE_VERSION "1.0.0")\n' > projects/PluginVersion.cmake
touch projects/SharedModules.cmake
for plugin in One Two Three; do
    echo "set(J_SONIC_VERSION_$plugin \"1.0.0\")" >> projects/PluginVersion.cmake
    git init -q "$tmp/$plugin"
    cat > "$tmp/$plugin/CMakeLists.txt" <<'CMAKE'
get_filename_component(key "${CMAKE_CURRENT_SOURCE_DIR}" NAME)
foreach(format IN ITEMS AU VST3)
    set(ext vst3)
    if(format STREQUAL "AU")
        set(ext component)
    endif()
    set(bundle "${CMAKE_CURRENT_BINARY_DIR}/Test ${key}.${ext}")
    add_custom_target(${key}_${format}
        COMMAND ${CMAKE_COMMAND} -E make_directory "${bundle}/Contents"
        COMMAND ${CMAKE_COMMAND} -E touch "${bundle}/Contents/Info.plist" VERBATIM)
    set_property(TARGET ${key}_${format} PROPERTY JUCE_PLUGIN_ARTEFACT_FILE "${bundle}")
endforeach()
CMAKE
    git -C "$tmp/$plugin" add .
    git -C "$tmp/$plugin" commit -qm initial
    git submodule add -q "file://$tmp/$plugin" "projects/$plugin"
done
git add .
git commit -qm suite
git -C "$tmp/One" commit --allow-empty -qm newer
git clone -q . "$tmp/test repo"
cd "$tmp/test repo"
build() { ./build-macos-all.sh --arch arm64 --generator ninja --parallel 2 "$@"; }
[[ $(build --list) == $'One\nTwo\nThree' ]]
if build --plugin Unknown; then exit 1; fi
build --plugin One --no-install
[[ ! -d "$HOME/Library" && ! -e projects/Two/.git && ! -e projects/Three/.git ]]
[[ $(git -C projects/One rev-parse HEAD) == "$(git rev-parse HEAD:projects/One)" ]]
build --plugins Two,One --plugin One --zip
out=dist/macos/1.0.0
[[ -d "$HOME/Library/Audio/Plug-Ins/Components/Test Two.component" ]]
[[ ! -e projects/Three/.git && ! -e "$out/VERSION.md" ]]
[[ $(grep -c '1.0.0 |' "$out/J-Sonic-Two-One-VERSION.md") == 2 ]]
[[ $(unzip -Z1 "$out"/arm64/*.zip | grep -c 'Contents/Info.plist$') == 4 ]]
git -C projects/One commit --allow-empty -qm local
build --plugin One --no-sync
[[ $(git -C projects/One log -1 --format=%s) == local ]]
build
[[ $(git -C projects/One rev-parse HEAD) == "$(git rev-parse HEAD:projects/One)" ]]
[[ $(wc -l < build/macos-all/arm64/suite-ninja/bundles-Release.txt) -eq 6 ]]
[[ -d "$out/arm64/VST3/Test Three.vst3" && -f "$out/VERSION.md" ]]
echo "macOS selection and pinned submodule checks passed"
