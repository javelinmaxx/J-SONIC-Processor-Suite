#!/usr/bin/env bash
# Build every JUCE plugin project as VST3 and AU with macOS's Bash 3.2.
set -euo pipefail

usage() {
    cat <<'HELP'
Usage: ./build-macos-all.sh [options]

Build Release VST3 and AU plugins. By default sync and build the entire suite.

  --list                        Print the available project names and exit
  --plugin NAME                 Build one project (repeat for multiple projects)
  --plugins NAME,NAME           Build a comma-separated selection
  --no-sync                     Use current local submodule checkouts

  --arch arm64|x86_64|universal   Default: current shell architecture
  --deployment-target VERSION   Default: 11.0 (arm64), 10.15 (Intel/universal)
  --parallel NUMBER             Total concurrent build jobs (default: detected CPU count)
  --build-root PATH             Default: <repo>/build/macos-all/<architecture>
  --generator ninja|xcode       Default: Ninja if available, otherwise Xcode
  --install                     Copy from dist to your user plug-in folders (default)
  --no-install                  Collect bundles in the repo without installing
  --publish                     Publish new universal Mac versions per plugin (requires gh and Python 3)
  --draft                       With --publish, stage private drafts without updating the index
  --zip                         Create a portable suite ZIP (default: off)
  --help                        Show this help

Finished bundles move to <repo>/dist/macos/<version>/<architecture>/{VST3,AU}/.

Requires macOS, full Xcode, and CMake 3.22 or newer. Tests are not built or run.
All projects share one build tree and one parallel job budget.

Examples:
  ./build-macos-all.sh
  ./build-macos-all.sh --arch universal --parallel 4
  ./build-macos-all.sh --plugin QinSynth
  ./build-macos-all.sh --plugins Tan,ANG --no-install
  ./build-macos-all.sh --publish --plugin QinSynth --draft --no-install
HELP
}

repo_root=$(cd -- "$(dirname "${BASH_SOURCE[0]}")" && pwd)
source "$repo_root/scripts/macos-plugins.sh"
inventory=$(macos_plugin_names)
[[ -n $inventory ]] || { printf 'No registered plugins found.\n' >&2; exit 1; }
sync_requested=true
selection=""
architecture=""
deployment=""
build_root=""
parallel=""
generator=auto
install_requested=true
zip_requested=false
publish=false
draft=false
while [[ $# -gt 0 ]]; do
    case "$1" in
        --list) printf '%s\n' "$inventory"; exit 0 ;;
        --no-sync) sync_requested=false; shift ;;
        --plugin|--plugins|--arch|--deployment-target|--parallel|--generator|--build-root)
            if [[ $# -lt 2 || -z $2 || $2 == --* ]]; then
                printf 'Missing value for %s\n' "$1" >&2
                exit 2
            fi
            case "$1" in
                --plugin|--plugins)
                    if [[ ! $2 =~ ^[A-Za-z0-9_]+(,[A-Za-z0-9_]+)*$ ]]; then
                        printf 'Expected project names. See --list.\n' >&2; exit 2
                    fi
                    IFS=, read -r -a names <<< "$2"
                    for name in "${names[@]}"; do
                        if ! grep -Fxq "$name" <<< "$inventory"; then
                            printf 'Unknown plugin: %s. See --list.\n' "$name" >&2; exit 2
                        fi
                        if [[ ";$selection;" != *";$name;"* ]]; then
                            selection="${selection:+$selection;}$name"
                        fi
                    done ;;
                --arch) architecture=$2 ;;
                --deployment-target) deployment=$2 ;;
                --parallel) parallel=$2 ;;
                --generator) generator=$2 ;;
                --build-root) build_root=$2 ;;
            esac
            shift 2 ;;
        --publish) publish=true; shift ;;
        --draft) draft=true; shift ;;
        --zip) zip_requested=true; shift ;;
        --install) install_requested=true; shift ;;
        --no-install) install_requested=false; shift ;;
        -h|--help) usage; exit 0 ;;
        *) printf 'Unknown option: %s\n' "$1" >&2; usage >&2; exit 2 ;;
    esac
done

if [[ $draft == true && $publish != true ]]; then
    printf '%s\n' '--draft requires --publish.' >&2; exit 2
fi
if [[ $publish == true ]]; then
    if [[ -n $architecture && $architecture != universal ]]; then
        printf '%s\n' '--publish requires a universal build.' >&2; exit 2
    fi
    architecture=universal
fi
architecture=${architecture:-$(uname -m)}
case "$architecture" in
    arm64) cmake_arch=arm64; deployment=${deployment:-11.0} ;;
    x86_64) cmake_arch=x86_64; deployment=${deployment:-10.15} ;;
    universal) cmake_arch='arm64;x86_64'; deployment=${deployment:-10.15} ;;
    *) printf 'Unsupported architecture: %s\n' "$architecture" >&2; exit 2 ;;
esac
if [[ -z $parallel ]]; then
    parallel=$(sysctl -n hw.logicalcpu 2>/dev/null) || parallel=1
    [[ $parallel =~ ^[1-9][0-9]*$ ]] || parallel=1
fi
if [[ ! $parallel =~ ^[1-9][0-9]*$ || ! $deployment =~ ^[0-9]+\.[0-9]+(\.[0-9]+)?$ ]]; then
    printf 'Use a positive job count and a macOS version such as 11.0.\n' >&2
    exit 2
fi
if [[ $(uname -s) != Darwin ]]; then
    printf 'Run this script on macOS with Xcode and CMake 3.22 or newer.\n' >&2
    exit 1
fi
for tool in cmake xcodebuild ditto; do
    if ! command -v "$tool" >/dev/null 2>&1; then
        printf 'Required tool missing: %s. See README.md for setup.\n' "$tool" >&2
        exit 1
    fi
done
xcodebuild -version
printf 'Build jobs: %s\n' "$parallel"

source "$repo_root/scripts/collect-macos-bundle.sh"
source "$repo_root/scripts/macos-build-generator.sh"
configure_macos_generator "$generator"
plugins=()
while IFS= read -r name; do
    if [[ -z $selection || ";$selection;" == *";$name;"* ]]; then
        plugins+=("$name")
    fi
done <<< "$inventory"
sync_macos_plugins "${plugins[@]}"
if [[ $publish == true ]]; then
    publisher="$repo_root/scripts/publish-plugins.py"
    staging=$(mktemp -d "${TMPDIR:-/tmp}/js-publish.XXXXXXXX")
    trap 'rm -rf -- "$staging"' EXIT
    python3 "$publisher" prepare "$staging" "$draft" "${plugins[@]}"
    pending=$(cat "$staging/pending")
    if [[ -z $pending ]]; then exit 0; fi
    # Keep the suite manifest when all projects are new.
    if [[ -n $selection || $pending != "${inventory//$'\n'/;}" ]]; then selection=$pending; fi
fi
build_root=${build_root:-"$repo_root/build/macos-all/$architecture"}
build_dir="$build_root/suite-$generator_id"

cmake -S "$repo_root/projects" -B "$build_dir" "${generator_options[@]}" \
    "-DJ_SONIC_PLUGINS:STRING=$selection" \
    "-DCMAKE_OSX_ARCHITECTURES=$cmake_arch" \
    "-DCMAKE_OSX_DEPLOYMENT_TARGET=$deployment"
read_macos_bundle_version "$build_dir"
cmake --build "$build_dir" --config Release --target JSonicPlugins --parallel "$parallel"

manifest="$build_dir/bundles-Release.txt"
if [[ ! -s $manifest ]]; then
    printf 'No plugin bundles listed in %s\n' "$manifest" >&2
    exit 1
fi
while IFS= read -r bundle; do
    if [[ ! -d $bundle ]]; then
        printf 'Missing bundle directory: %s\n' "$bundle" >&2
        exit 1
    fi
done < "$manifest"
while IFS= read -r bundle; do
    collect_macos_bundle "$bundle"
done < "$manifest"

archive_name=J-Sonic-Suite
if [[ -n $selection ]]; then
    archive_name="J-Sonic-${selection//;/-}"
    export_macos_version_note "" "$selection"
else
    export_macos_version_note
fi
if [[ $zip_requested == true ]]; then
    archive_macos_bundles "$archive_name" AU-VST3
fi
if [[ $publish == true ]]; then
    python3 "$publisher" upload "$staging" "$bundle_version" "$manifest"
fi
