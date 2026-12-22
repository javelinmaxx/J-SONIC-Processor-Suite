#!/usr/bin/env bash
# Build Yinyang Compressor on macOS. No tests are run.
set -euo pipefail

usage() {
    cat <<'EOF'
Usage: ./build-macos.sh [vst3|au|all] [options]

  --arch arm64|x86_64|universal   Default: current shell architecture
  --deployment-target VERSION   Default: 11.0 (arm64/universal), 10.15 (Intel)
  --parallel NUMBER             Build jobs (default: detected CPU count)
  --generator ninja|xcode       Default: Ninja if available, otherwise Xcode
  --install                     Copy from dist to your user plug-in folders (default)
  --no-sync                     Use the local Yinyang checkout
  --no-install                  Collect bundles in the repo without installing
  --help                        Show this help

Finished bundles move to <repo>/dist/macos/<version>/<architecture>/{VST3,AU}/.
A release ZIP is written beside the format folders.

Examples:
  ./build-macos.sh vst3 --arch arm64 --install
  ./build-macos.sh au --arch arm64 --install
  ./build-macos.sh all --arch universal
EOF
}

format=${1:-all}
case "$format" in
    -h|--help) usage; exit 0 ;;
    vst3|au|all) ;;
    --*) format=all ;;
    *) usage >&2; exit 2 ;;
esac
if [[ $# -gt 0 && $1 != --* ]]; then shift; fi
architecture=""
deployment=""
parallel=""
generator=auto
install_requested=true
sync_requested=true
while [[ $# -gt 0 ]]; do
    case "$1" in
        --arch|--deployment-target|--parallel|--generator)
            if [[ $# -lt 2 || -z $2 || $2 == --* ]]; then
                printf 'Missing value for %s\n' "$1" >&2
                exit 2
            fi
            case "$1" in
                --arch) architecture=$2 ;;
                --deployment-target) deployment=$2 ;;
                --parallel) parallel=$2 ;;
                --generator) generator=$2 ;;
            esac
            shift 2 ;;
        --no-sync) sync_requested=false; shift ;;
        --install) install_requested=true; shift ;;
        --no-install) install_requested=false; shift ;;
        -h|--help) usage; exit 0 ;;
        *) printf 'Unknown option: %s\n' "$1" >&2; usage >&2; exit 2 ;;
    esac
done

if [[ $(uname -s) != Darwin ]]; then
    printf 'Run this script on macOS with Xcode and CMake 3.22 or newer.\n' >&2
    exit 1
fi
architecture=${architecture:-$(uname -m)}
case "$architecture" in
    arm64) cmake_arch=arm64; deployment=${deployment:-11.0} ;;
    x86_64) cmake_arch=x86_64; deployment=${deployment:-10.15} ;;
    universal) cmake_arch='arm64;x86_64'; deployment=${deployment:-11.0} ;;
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
for tool in cmake xcodebuild ditto; do
    if ! command -v "$tool" >/dev/null 2>&1; then
        printf 'Required tool missing: %s. See README.md for setup.\n' "$tool" >&2
        exit 1
    fi
done
xcodebuild -version
printf 'Build jobs: %s\n' "$parallel"

repo_root=$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")" && pwd)
source "$repo_root/scripts/collect-macos-bundle.sh"
source "$repo_root/scripts/macos-build-generator.sh"
configure_macos_generator "$generator"
source "$repo_root/scripts/macos-plugins.sh"
sync_macos_plugins YinyangCompressor
build_dir="$repo_root/build-yinyang-mac-$architecture"
if [[ $generator_id == ninja ]]; then build_dir="$build_dir-ninja"; fi
targets=()
if [[ $format == vst3 || $format == all ]]; then targets+=(YinyangCompressor_VST3); fi
if [[ $format == au || $format == all ]]; then targets+=(YinyangCompressor_AU); fi

cmake -S "$repo_root/projects/YinyangCompressor" -B "$build_dir" "${generator_options[@]}" \
    "-DCMAKE_OSX_ARCHITECTURES=$cmake_arch" \
    "-DCMAKE_OSX_DEPLOYMENT_TARGET=$deployment" \
    -DYINYANG_COMPRESSOR_BUILD_TESTS=OFF
read_macos_bundle_version "$build_dir"
cmake --build "$build_dir" --config Release --target "${targets[@]}" --parallel "$parallel"

artifacts="$build_dir/YinyangCompressor_artefacts/Release"
if [[ $format == vst3 || $format == all ]]; then
    bundle="$artifacts/VST3/Yinyang Compressor.vst3"
    [[ -d "$bundle" ]] || { printf 'Missing VST3 bundle: %s\n' "$bundle" >&2; exit 1; }
    collect_macos_bundle "$bundle"
fi
if [[ $format == au || $format == all ]]; then
    bundle="$artifacts/AU/Yinyang Compressor.component"
    [[ -d "$bundle" ]] || { printf 'Missing AU bundle: %s\n' "$bundle" >&2; exit 1; }
    collect_macos_bundle "$bundle"
fi

export_macos_version_note YinyangCompressor
case "$format" in
    vst3) archive_macos_bundles Yinyang-Compressor VST3 ;;
    au) archive_macos_bundles Yinyang-Compressor AU ;;
    all) archive_macos_bundles Yinyang-Compressor AU-VST3 ;;
esac
