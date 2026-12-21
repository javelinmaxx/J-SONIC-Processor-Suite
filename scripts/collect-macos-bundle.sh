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

# Used by both macOS build scripts after a successful build.
collect_macos_bundle() {
    local bundle=$1 name format install_format output destination product
    name=$(basename "$bundle")
    case "$name" in
        *.vst3) format=VST3; install_format=VST3 ;;
        *.component) format=AU; install_format=Components ;;
    esac

    output="$repo_root/dist/macos/$bundle_version/$architecture/$format"
    mkdir -p "$output"
    product="$output/$name"
    if [[ $install_requested == true ]]; then
        destination="$HOME/Library/Audio/Plug-Ins/$install_format"
        mkdir -p "$destination"
        ditto "$bundle" "$destination/$name"
        printf 'Installed: %s/%s\n' "$destination" "$name"
    fi

    # Unlink first, including dangling links. An export-only build must
    # never write through a previous link into the DAW's plug-in folder.
    if [[ -L $product ]]; then
        unlink "$product"
    elif [[ $install_requested == true && -e $product ]]; then
        # Replace only a previous bundle export, never an unrelated folder.
        if [[ ! -f "$product/Contents/Info.plist" ]]; then
            printf 'Unexpected item at %s. Move it before rebuilding.\n' "$product" >&2
            return 1
        fi
        rm -rf -- "$product"
    fi
    if [[ $install_requested == true ]]; then
        ln -s "$destination/$name" "$product"
    else
        ditto "$bundle" "$product"
    fi
    # Always archive the actual build artifacts, never machine-local links.
    macos_bundles+=("$bundle")
    printf 'Product: %s\n' "$product"
}

export_macos_version_note() {
    version_note="$repo_root/dist/macos/$bundle_version/${1:+$1-}VERSION.md"
    cmake "-DRELEASE_VERSION=$bundle_version" "-DPLUGIN_PROJECT=${1:-}" \
        "-DNOTE_PATH=$version_note" \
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
