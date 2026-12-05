#!/usr/bin/env bash
set -euo pipefail

if [[ $# != 2 || ! $1 =~ ^[0-9A-Za-z][0-9A-Za-z.+_-]*$ ]]; then
    echo "Usage: $0 VERSION OUTPUT_DIRECTORY" >&2
    exit 2
fi
version=$1
mkdir -p "$2"
output=$(realpath -- "$2")
repo=$(realpath -- "$(dirname -- "${BASH_SOURCE[0]}")/..")
work=$(mktemp -d)
cleanup() { rm -rf -- "${work:?}"; }
trap cleanup EXIT
sdk=$work/vedit-plugin-sdk
template=$work/vedit-plugin-template
mkdir -p "$sdk/include/vedit" "$sdk/rust" "$sdk/tests" "$sdk/docs" \
    "$template/cpp-panel" "$template/rust-panel/src"

cp "$repo/include/vedit/plugin_v1.h" "$sdk/include/vedit/"
# Materialize the SDK crate's lint settings so consumers can use any workspace.
sed '/^\[lints\]$/,$d' "$repo/plugins/sdk/rust/Cargo.toml" > "$sdk/rust/Cargo.toml"
sed -n '/^\[workspace\.lints\./,$ { s/^\[workspace\./[/; p; }' \
    "$repo/plugins/Cargo.toml" >> "$sdk/rust/Cargo.toml"
cp -R "$repo/plugins/sdk/rust/src" "$sdk/rust/"
cp "$repo/plugins/sdk/tests/abi_smoke.cpp" "$sdk/tests/"
cp "$repo/docs/"{PLUGIN_API,PLUGIN_DEVELOPMENT,PLUGIN_PACKAGE}.md "$sdk/docs/"
cp "$repo/LICENSE" "$sdk/"

cp "$repo/plugins/standalone/"{CMakeLists.txt,Cargo.toml,Dockerfile,README.md,build.sh,docker-test.sh,gui-test.sh,gitignore} "$template/"
mv -- "$template/gitignore" "$template/.gitignore"
cp "$repo/plugins/Cargo.lock" "$template/"
cp "$repo/LICENSE" "$template/"
cp "$repo/plugins/examples/cpp-panel/plugin.cpp" "$template/cpp-panel/"
cp "$repo/plugins/examples/rust-panel/src/lib.rs" "$template/rust-panel/src/"
cp "$repo/plugins/standalone/cpp-panel.json" "$template/cpp-panel/plugin.json"
cp "$repo/plugins/standalone/rust-panel.json" "$template/rust-panel/plugin.json"
chmod 0755 "$template/"{build,docker-test,gui-test}.sh

for name in vedit-plugin-sdk vedit-plugin-template; do
    archive=$name-$version-linux-x86_64.tar.gz
    tar --sort=name --mtime='@0' --owner=0 --group=0 --numeric-owner \
        --mode='u+rwX,go+rX,go-w' -C "$work" -cf - "$name" | gzip -n > "$work/$archive"
    mv -- "$work/$archive" "$output/$archive"
    printf '%s\n' "$output/$archive"
done
