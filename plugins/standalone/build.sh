#!/usr/bin/env bash
set -euo pipefail

project=$(realpath -- "$(dirname -- "${BASH_SOURCE[0]}")")
if [[ $(uname -s)-$(uname -m) != Linux-x86_64 ]]; then
    echo "VEdit plugin development requires Linux x86_64" >&2
    exit 2
fi

case ${1-} in
    build|check|pack) verb=$1; shift ;;
    *) echo "Usage: $0 {build|check|pack EDITOR_APPDIR}" >&2; exit 2 ;;
esac
if { [[ $verb == pack ]] && [[ $# != 1 ]]; } || { [[ $verb != pack ]] && [[ $# != 0 ]]; }; then
    echo "Usage: $0 {build|check|pack EDITOR_APPDIR}" >&2
    exit 2
fi

sdk=$project/vedit-plugin-sdk
if [[ ! -f $sdk/include/vedit/plugin_v1.h || ! -f $sdk/rust/Cargo.toml ]]; then
    echo "Extract the VEdit SDK into $project first" >&2
    exit 2
fi
dist=$project/dist
cpp=$dist/stage/cpp-panel
rust=$dist/stage/rust-panel

build() {
    cmake -S "$project" -B "$dist/cmake" -DCMAKE_BUILD_TYPE=Release -DVEDIT_SDK="$sdk"
    cmake --build "$dist/cmake"
    cargo build --locked --offline --release --manifest-path "$project/Cargo.toml" --target-dir "$dist/cargo"
    install -Dm644 "$project/cpp-panel/plugin.json" "$cpp/plugin.json"
    install -Dm644 "$project/rust-panel/plugin.json" "$rust/plugin.json"
    install -Dm755 "$dist/cmake/libvedit_cpp_panel.so" "$cpp/libvedit_cpp_panel.so"
    install -Dm755 "$dist/cargo/release/libvedit_rust_panel.so" "$rust/libvedit_rust_panel.so"
}

check() {
    "$dist/cmake/abi-smoke" "$cpp/libvedit_cpp_panel.so" "$rust/libvedit_rust_panel.so"
}

case $verb in
    build) build ;;
    check) build; check ;;
    pack)
        app=$(realpath -- "$1")
        if [[ ! -x $app/AppRun ]]; then
            echo "VEdit AppRun is missing from $app" >&2
            exit 2
        fi
        build
        check
        mkdir -p "$dist/packages"
        for id in cpp-panel rust-panel; do
            package=$dist/packages/$id.vepk
            "$app/AppRun" --vepk pack "$dist/stage/$id" "$package"
            "$app/AppRun" --vepk validate "$package"
            "$app/AppRun" --vepk inspect "$package"
        done
        ;;
esac
