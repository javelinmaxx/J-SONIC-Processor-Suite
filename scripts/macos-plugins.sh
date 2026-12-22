# Read the suite inventory before any plugin submodules have been cloned.
macos_plugin_names() {
    sed -nE 's/^set\(J_SONIC_VERSION_([A-Za-z][A-Za-z0-9_]*) .*/\1/p' \
        "$repo_root/projects/PluginVersion.cmake"
}

sync_macos_plugins() {
    if [[ $sync_requested != true ]]; then return; fi
    if [[ ! -e "$repo_root/.git" ]]; then
        printf 'No Git checkout. Using local plugin sources.\n'
        return
    fi
    local plugin
    local paths=()
    for plugin in "$@"; do paths+=("projects/$plugin"); done
    printf 'Synchronizing pinned submodules: %s\n' "$*"
    git -C "$repo_root" submodule sync --recursive -- "${paths[@]}"
    # Never force a checkout or follow a remote branch tip.
    git -C "$repo_root" submodule update --init --recursive --checkout --jobs 4 --depth 1 -- "${paths[@]}"
}
