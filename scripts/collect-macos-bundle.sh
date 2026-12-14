# Read the version CMake configured for the bundles in this build tree.
read_macos_bundle_version() {
    local build_dir=$1
    bundle_version=$(sed -nE 's/^CMAKE_PROJECT_VERSION:STATIC=([0-9]+\.[0-9]+\.[0-9]+)$/\1/p' \
        "$build_dir/CMakeCache.txt")
    if [[ ! $bundle_version =~ ^[0-9]+\.[0-9]+\.[0-9]+$ ]]; then
        printf 'Could not read the configured plugin version from %s/CMakeCache.txt.\n' "$build_dir" >&2
        return 1
    fi
}

# Used by both macOS build scripts after a successful build.
collect_macos_bundle() {
    local bundle=$1 name format install_format output destination
    name=$(basename "$bundle")
    case "$name" in
        *.vst3) format=VST3; install_format=VST3 ;;
        *.component) format=AU; install_format=Components ;;
    esac

    output="$repo_root/dist/macos/$bundle_version/$architecture/$format"
    mkdir -p "$output"
    ditto "$bundle" "$output/$name"
    printf 'Product: %s/%s\n' "$output" "$name"

    if [[ $install_requested == true ]]; then
        destination="$HOME/Library/Audio/Plug-Ins/$install_format"
        mkdir -p "$destination"
        ditto "$output/$name" "$destination/$name"
        printf 'Installed: %s/%s\n' "$destination" "$name"
    fi
}

export_macos_version_note() {
    cmake "-DRELEASE_VERSION=$bundle_version" \
        "-DNOTE_PATH=$repo_root/dist/macos/$bundle_version/VERSION.md" \
        -P "$repo_root/scripts/export-version-note.cmake"
}
