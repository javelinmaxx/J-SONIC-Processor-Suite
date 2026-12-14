# Used by both macOS build scripts after a successful build.
collect_macos_bundle() {
    local bundle=$1 name format install_format output destination
    name=$(basename "$bundle")
    case "$name" in
        *.vst3) format=VST3; install_format=VST3 ;;
        *.component) format=AU; install_format=Components ;;
    esac

    output="$repo_root/dist/macos/$architecture/$format"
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
