#!/usr/bin/env bash
# Build every JUCE plugin project as VST3 and AU with macOS's Bash 3.2.
set -euo pipefail

usage() {
    cat <<'HELP'
Usage: ./build-macos-all.sh [options]

Build all plugin projects under projects/ in Release as both VST3 and AU.

  --arch arm64|x86_64|universal   Default: current shell architecture
  --deployment-target VERSION   Default: 11.0 (arm64), 10.15 (Intel/universal)
  --parallel NUMBER             Total concurrent build jobs (default: detected CPU count)
  --build-root PATH             Default: <repo>/build/macos-all/<architecture>
  --generator ninja|xcode       Default: Ninja if available, otherwise Xcode
  --install                     Install into your user plug-in folders (default)
  --no-install                  Collect bundles in the repo without installing
  --zip                         Create a portable suite ZIP (default: off)
  --help                        Show this help

Installed bundles are linked from <repo>/dist/macos/<version>/<architecture>/{VST3,AU}/.
With --no-install, these folders contain standalone bundles.

Requires macOS, full Xcode, and CMake 3.22 or newer. Tests are not built or run.
All projects share one build tree and one parallel job budget.

Examples:
  ./build-macos-all.sh
  ./build-macos-all.sh --arch universal --parallel 4
  ./build-macos-all.sh --arch arm64 --install
HELP
}

architecture=""
deployment=""
build_root=""
parallel=""
generator=auto
install_requested=true
zip_requested=false
while [[ $# -gt 0 ]]; do
    case "$1" in
        --arch|--deployment-target|--parallel|--generator|--build-root)
            if [[ $# -lt 2 || -z $2 || $2 == --* ]]; then
                printf 'Missing value for %s\n' "$1" >&2
                exit 2
            fi
            case "$1" in
                --arch) architecture=$2 ;;
                --deployment-target) deployment=$2 ;;
                --parallel) parallel=$2 ;;
                --generator) generator=$2 ;;
                --build-root) build_root=$2 ;;
            esac
            shift 2 ;;
        --zip) zip_requested=true; shift ;;
        --install) install_requested=true; shift ;;
        --no-install) install_requested=false; shift ;;
        -h|--help) usage; exit 0 ;;
        *) printf 'Unknown option: %s\n' "$1" >&2; usage >&2; exit 2 ;;
    esac
done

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

repo_root=$(cd -- "$(dirname "${BASH_SOURCE[0]}")" && pwd)
source "$repo_root/scripts/collect-macos-bundle.sh"
source "$repo_root/scripts/macos-build-generator.sh"
configure_macos_generator "$generator"
build_root=${build_root:-"$repo_root/build/macos-all/$architecture"}
build_dir="$build_root/suite-$generator_id"

cmake -S "$repo_root/projects" -B "$build_dir" "${generator_options[@]}" \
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

export_macos_version_note
if [[ $zip_requested == true ]]; then
    archive_macos_bundles J-Sonic-Suite AU-VST3
fi
