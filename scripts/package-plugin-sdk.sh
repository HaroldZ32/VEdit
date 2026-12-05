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
work=$(mktemp -d "$output/.vedit-author.XXXXXXXX")
cleanup() {
    if [[ $work == "$output/".vedit-author.* && $(realpath -e -- "$work") == "$work" ]]; then
        rm -rf -- "${work:?}"
    fi
}
trap cleanup EXIT
sdk=$work/vedit-plugin-sdk
template=$work/vedit-plugin-template
template_source=$repo/plugins/standalone
for bundle in "$sdk" "$template"; do
    install -Dm644 "$repo/protocol/v1.json" "$bundle/protocol/v1.json"
    install -Dm644 "$repo/tests/plugin-protocol/check.py" "$bundle/check.py"
    install -Dm644 "$repo/LICENSE" "$bundle/LICENSE"
    mkdir -p "$bundle/docs"
    cp "$repo/docs/"{PLUGIN_PROTOCOL,PLUGIN_DEVELOPMENT,PLUGIN_PACKAGE}.md "$bundle/docs/"
done

install -Dm644 "$template_source/plugin/bin/vedit.py" "$sdk/python/vedit.py"
install -Dm644 "$template_source/plugin/bin/vedit.py" "$template/plugin/bin/vedit.py"
install -Dm644 "$template_source/plugin/plugin.json" "$template/plugin/plugin.json"
install -Dm755 "$template_source/plugin/bin/plugin" "$template/plugin/bin/plugin"
install -Dm644 "$template_source/plugin/bin/plugin.py" "$template/plugin/bin/plugin.py"
install -Dm644 "$template_source/gitignore" "$template/.gitignore"
cp "$template_source/"{Dockerfile,README.md,build.sh,docker-test.sh,gui-test.sh} "$template/"

archives=()
for name in vedit-plugin-sdk vedit-plugin-template; do
    archive=$name-$version-linux-x86_64.tar.gz
    tar --sort=name --mtime='@0' --owner=0 --group=0 --numeric-owner \
        --mode='u+rwX,go+rX,go-w' -C "$work" -cf - "$name" | gzip -n > "$work/$archive"
    archives+=("$archive")
done
for archive in "${archives[@]}"; do
    target=$output/$archive
    [[ $(realpath -m -- "$target") == "$target" ]]
    mv -T -- "$work/$archive" "$target"
    printf '%s\n' "$target"
done
