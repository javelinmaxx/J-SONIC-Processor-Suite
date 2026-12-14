# Select the generator and optional compiler cache for a macOS Release build.
configure_macos_generator() {
    case "$1" in
        auto)
            if command -v ninja >/dev/null 2>&1; then
                generator_id=ninja
            else
                generator_id=xcode
            fi ;;
        ninja|xcode) generator_id=$1 ;;
        *) printf 'Use --generator ninja or --generator xcode.\n' >&2; return 2 ;;
    esac

    if [[ $generator_id == ninja ]]; then
        if ! command -v ninja >/dev/null 2>&1; then
            printf 'Ninja is required for --generator ninja.\n' >&2
            return 1
        fi
        generator_options=(-G Ninja -DCMAKE_BUILD_TYPE=Release)
        local launcher
        launcher=$(command -v ccache || true)
        # Clear a cached launcher if ccache was removed since the last build.
        generator_options+=("-DCMAKE_C_COMPILER_LAUNCHER=$launcher"
                            "-DCMAKE_CXX_COMPILER_LAUNCHER=$launcher"
                            "-DCMAKE_OBJC_COMPILER_LAUNCHER=$launcher"
                            "-DCMAKE_OBJCXX_COMPILER_LAUNCHER=$launcher")
        printf 'Generator: Ninja\n'
        if [[ -n $launcher ]]; then printf 'Compiler cache: %s\n' "$launcher"; fi
    else
        generator_options=(-G Xcode)
        printf 'Generator: Xcode\n'
    fi
}
