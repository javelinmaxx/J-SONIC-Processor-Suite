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

# Record this invocation's bundles so archives cannot include older exports.
macos_bundles=()

# Swap whole bundles so obsolete files cannot survive a rebuild. Move old
# symlinks themselves (including dangling links), never their installed targets.
replace_macos_bundle() {
    local source=$1 target=$2 action=$3 stage
    if [[ -e $target && ! -L $target && ! -f "$target/Contents/Info.plist" ]]; then
        printf 'Unexpected item at %s. Move it before rebuilding.\n' "$target" >&2
        return 1
    fi
    stage=$(mktemp -d "${target%/*}/.bundle.XXXXXXXX")
    # Stage on the destination volume, including for an external --build-root.
    if ! "$action" "$source" "$stage/new"; then
        rm -rf -- "$stage"
        return 1
    fi
    if [[ -e $target || -L $target ]]; then
        mv "$target" "$stage/previous"
    fi
    if ! mv "$stage/new" "$target"; then
        if [[ -e $stage/previous || -L $stage/previous ]]; then
            mv "$stage/previous" "$target"
        fi
        printf 'Could not publish %s. Staged bundle retained in %s.\n' "$target" "$stage" >&2
        return 1
    fi
    rm -rf -- "$stage"
}

# Used by both macOS build scripts after a successful build.
collect_macos_bundle() {
    local bundle=$1 name format install_format output destination product
    name=$(basename "$bundle")
    case "$name" in
        *.vst3) format=VST3; install_format=VST3 ;;
        *.component) format=AU; install_format=Components ;;
        *) printf 'Unsupported plugin bundle: %s\n' "$bundle" >&2; return 1 ;;
    esac
    if [[ -L $bundle || ! -f "$bundle/Contents/Info.plist" ]]; then
        printf 'Expected a complete plugin bundle at %s\n' "$bundle" >&2
        return 1
    fi

    output="$repo_root/dist/macos/$bundle_version/$architecture/$format"
    mkdir -p "$output"
    product="$output/$name"
    replace_macos_bundle "$bundle" "$product" mv
    macos_bundles+=("$product")
    printf 'Product: %s\n' "$product"

    if [[ $install_requested == true ]]; then
        destination="$HOME/Library/Audio/Plug-Ins/$install_format"
        mkdir -p "$destination"
        replace_macos_bundle "$product" "$destination/$name" ditto
        printf 'Installed: %s/%s\n' "$destination" "$name"
    fi
}

export_macos_version_note() {
    local label=${1:-}
    if [[ -n ${2:-} ]]; then label="J-Sonic-${2//;/-}"; fi
    version_note="$repo_root/dist/macos/$bundle_version/${label:+$label-}VERSION.md"
    cmake "-DRELEASE_VERSION=$bundle_version" "-DPLUGIN_PROJECT=${1:-}" \
        "-DPLUGIN_SELECTION=${2:-}" "-DNOTE_PATH=$version_note" \
        -P "$repo_root/scripts/export-version-note.cmake"
}

# Package a fresh staging directory. Publish the ZIP only after ditto succeeds.
archive_macos_bundles() (
    local product=$1 formats=$2 output scratch bundle format zip_name
    output="$repo_root/dist/macos/$bundle_version/$architecture"
    zip_name="$product-$bundle_version-macOS-$architecture-$formats.zip"
    scratch=$(mktemp -d "$output/.archive.XXXXXXXX")
    trap 'rm -rf -- "$scratch"' EXIT

    mkdir -p "$scratch/payload"
    cp "$version_note" "$scratch/payload/VERSION.md"
    for bundle in "${macos_bundles[@]}"; do
        case "$bundle" in
            *.vst3) format=VST3 ;;
            *.component) format=AU ;;
        esac
        mkdir -p "$scratch/payload/$format"
        ditto "$bundle" "$scratch/payload/$format/$(basename "$bundle")"
    done
    ditto -c -k --sequesterRsrc "$scratch/payload" "$scratch/release.zip"
    mv -f "$scratch/release.zip" "$output/$zip_name"
    printf 'Release ZIP: %s/%s\n' "$output" "$zip_name"
)
