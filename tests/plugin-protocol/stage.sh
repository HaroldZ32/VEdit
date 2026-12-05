#!/usr/bin/env bash
set -euo pipefail

if [[ $# != 1 ]]; then
    printf 'Usage: bash %s <new-output-directory>\n' "$0" >&2
    exit 2
fi

fixtures=$(realpath -- "$(dirname -- "$0")")
mkdir -- "$1"
out=$(realpath -- "$1")

CARGO_TARGET_DIR="$out/cargo" cargo +stable build --offline --locked \
    --manifest-path "$fixtures/Cargo.toml"

for language in python rust; do
    case "$language" in
        python) title='Protocol Python'; executable="$fixtures/python_peer.py" ;;
        rust) title='Protocol Rust'; executable="$out/cargo/debug/vedit-protocol-rust-peer" ;;
    esac
    root="$out/protocol-$language"
    install -Dm755 "$executable" "$root/bin/plugin"
    if [[ "$language" == python ]]; then
        install -m644 "$fixtures/controls.json" "$root/bin/controls.json"
    fi
    printf '{"schema":2,"id":"protocol-%s","name":"%s","version":"1.0.0","target":"linux-x86_64","runtime":"vedit-linux-x86_64-v1","dependencies":[],"entrypoint":"bin/plugin"}\n' \
        "$language" "$title" > "$root/plugin.json"
done
