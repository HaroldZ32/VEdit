#!/usr/bin/env bash
set -euo pipefail
export LANG=C.UTF-8
unset VEDIT_VEPK_XZ_PRESET VEDIT_HOST_XDG_DATA_HOME VEDIT_PLUGIN_PATH
cli=${1:?usage: vepk_test.sh /absolute/path/to/vedit-vepk}
tmp=$(mktemp -d /tmp/vedit-vepk-test.XXXXXX)
trap 'rm -rf -- "$tmp"' EXIT
cd "$tmp"

reject() {
    local expected=$1
    shift
    if "$@" >actual.log 2>&1; then
        printf 'Command unexpectedly succeeded: %s\n' "$*" >&2
        exit 1
    fi
    if ! grep -Fq -- "$expected" actual.log; then
        printf 'Expected diagnostic %s from %s\n' "$expected" "$*" >&2
        cat actual.log >&2
        exit 1
    fi
}

manifest() {
    local directory=$1 id=$2 version=$3 dependencies=$4 extra=$5
    mkdir -p "$directory"
    printf '{"schema":2,"name":"%s","id":"%s","version":"%s","target":"linux-x86_64","runtime":"vedit-linux-x86_64-v1","dependencies":%s%s}\n' \
        "$id" "$id" "$version" "$dependencies" "$extra" > "$directory/plugin.json"
}

for entry in omitted empty nested; do
    case "$entry" in
        omitted) extra='' ;;
        empty) extra=',"contributions":{}' ;;
        nested) extra=',"contributions":{"one":{},"two":{"three":{}}}' ;;
    esac
    manifest "empty-src/$entry" "$entry" 1.0.0 '[]' "$extra"
    printf 'unreferenced file\n' > "empty-src/$entry/asset"
    reject 'requires entrypoint or at least one resource contribution' "$cli" pack "empty-src/$entry" rejected.vepk
    tar -cf - -C empty-src "$entry" | xz > "$entry.vepk"
    reject 'requires entrypoint or at least one resource contribution' "$cli" validate "$entry.vepk"
    reject 'requires entrypoint or at least one resource contribution' "$cli" --root "$tmp/empty-install" install "$entry.vepk"
    [[ ! -e "empty-install/$entry" ]]
done

manifest base-src demo-base 1.0.0 '[]' ',"entrypoint":"entry.sh","contributions":{"optional":{}}'
printf '#!/bin/sh\nexit 0\n' > base-src/entry.sh
chmod 0755 base-src/entry.sh
mkdir -p base-src/legal/module.core base-src/legal/module.tools base-src/bin
printf 'fixture-license\n' > base-src/legal/module.core/LICENSE
ln -s ../module.core/LICENSE base-src/legal/module.tools/LICENSE
printf '#!/bin/sh\nexit 0\n' > base-src/bin/tool
chmod 6755 base-src/bin/tool
long_name=$(printf '%0140d' 0)
printf 'long path\n' > "base-src/$long_name"
"$cli" pack base-src base.vepk
touch -t 200101010101 base-src/bin/tool base-src/plugin.json
"$cli" pack base-src base-again.vepk
cmp base.vepk base-again.vepk
"$cli" inspect base.vepk > manifest.json
cmp base-src/plugin.json manifest.json
PATH= "$cli" validate base.vepk

manifest entry-modes executable 1.0.0 '[]' ',"entrypoint":"link"'
mkdir entry-modes/bin
printf '#!/bin/sh\nexit 0\n' > entry-modes/bin/run
ln -s bin/run entry-modes/link
reject 'contained executable regular file' "$cli" pack entry-modes refused.vepk
chmod 0755 entry-modes/bin/run
"$cli" pack entry-modes executable.vepk
"$cli" --root "$tmp/entry-store" install executable.vepk
[[ -x entry-store/executable/link ]]
chmod 0644 entry-store/executable/bin/run
tar -cf - -C entry-store executable | xz > nonexecutable.vepk
reject 'contained executable regular file' "$cli" validate nonexecutable.vepk
manifest absolute-entry executable 1.0.0 '[]' ',"entrypoint":"/bin/sh"'
reject 'package-relative path' "$cli" pack absolute-entry refused.vepk
manifest native-fields native 1.0.0 '[]' ',"library":"plugin.so","abi":1'
reject 'native plugin manifest fields' "$cli" pack native-fields refused.vepk

manifest extension-src demo-extension 1.0.0 '[{"id":"demo-base","version":"1.0.0"}]' \
    ',"contributions":{"demo-base":{"profile":"profile.json"}}'
printf '{}\n' > extension-src/profile.json
"$cli" pack extension-src extension.vepk
"$cli" --root "$tmp/store" install base.vepk
reject 'already exists' "$cli" --root "$tmp/store" install base.vepk
reject 'requires demo-base 1.0.0' "$cli" --root "$tmp/orphan" install extension.vepk
[[ ! -e orphan/demo-extension ]]
"$cli" --root "$tmp/store" install extension.vepk
[[ -L store/demo-base/legal/module.tools/LICENSE ]]
cmp store/demo-base/legal/module.tools/LICENSE base-src/legal/module.core/LICENSE
[[ -x store/demo-base/bin/tool && ! -u store/demo-base/bin/tool && ! -g store/demo-base/bin/tool ]]
cmp "store/demo-base/$long_name" "base-src/$long_name"
reject 'requires demo-base 1.0.0' "$cli" --root "$tmp/store" remove demo-base

manifest new-src demo-base 2.0.0 '[]' ',"entrypoint":"entry.sh"'
printf '#!/bin/sh\nexit 1\n' > new-src/entry.sh
chmod 0755 new-src/entry.sh
"$cli" pack new-src update.vepk
reject 'requires demo-base 1.0.0 (found 2.0.0)' "$cli" --root "$tmp/store" replace update.vepk
cmp base-src/entry.sh store/demo-base/entry.sh
"$cli" --root "$tmp/store" remove demo-extension
"$cli" --root "$tmp/store" replace update.vepk
cmp new-src/entry.sh store/demo-base/entry.sh
"$cli" --root "$tmp/store" remove demo-base
[[ ! -e store/demo-base && ! -e store/demo-extension ]]
mkdir -p unmanaged/demo-base
printf 'unmanaged data\n' > unmanaged/demo-base/untouched
reject 'matching manifest' "$cli" --root "$tmp/unmanaged" remove demo-base
reject 'matching manifest' "$cli" --root "$tmp/unmanaged" replace update.vepk
[[ $(cat unmanaged/demo-base/untouched) == 'unmanaged data' ]]

export VEDIT_HOST_XDG_DATA_HOME="$tmp/xdg"
mkdir -p xdg/vedit/plugins/demo-base
printf '{"id":"demo-base","name":"Demo base","abi":1,"library":"old.so"}\n' > xdg/vedit/plugins/demo-base/plugin.json
printf 'legacy library\n' > xdg/vedit/plugins/demo-base/old.so
reject 'requires demo-base 1.0.0 (found absent)' "$cli" install extension.vepk
"$cli" replace base.vepk
"$cli" install extension.vepk
[[ ! -e xdg/vedit/plugins/demo-base/old.so && -f xdg/vedit/plugins/demo-extension/profile.json ]]

manifest malformed/demo-base demo-base 1.0.0 '[]' ',"contributions":{"metadata":"plugin.json"}'
ln -s ../../sentinel malformed/demo-base/jump
printf 'outside package\n' > sentinel
reject 'escaping, dangling, or cyclic symbolic link' "$cli" pack malformed/demo-base rejected.vepk
tar -cf - -C malformed demo-base | xz > escape.vepk
reject 'escaping, dangling, or cyclic symbolic link' "$cli" --root "$tmp/store" install escape.vepk
[[ ! -e store/demo-base && $(cat sentinel) == 'outside package' ]]

tar --transform='s#^base-src/plugin.json$#demo-base/../plugin.json#' -cf - base-src | xz > traversal.vepk
reject 'invalid archive path' "$cli" validate traversal.vepk
manifest hardlink/demo-base demo-base 1.0.0 '[]' ',"contributions":{"metadata":"plugin.json"}'
ln hardlink/demo-base/plugin.json hardlink/demo-base/alias
# Order the hardlink after its data to force a tar hardlink entry.
tar --no-recursion -cf - -C hardlink demo-base demo-base/plugin.json demo-base/alias | xz > hardlink.vepk
reject 'unsupported or malformed tar entry' "$cli" validate hardlink.vepk
cp base.vepk truncated.vepk
truncate -s -6 truncated.vepk
reject 'XZ stream' "$cli" validate truncated.vepk
reject 'XZ stream' "$cli" replace truncated.vepk
cmp base-src/entry.sh xdg/vedit/plugins/demo-base/entry.sh
cat base.vepk base.vepk > concatenated.vepk
reject 'trailing bytes after the XZ stream' "$cli" validate concatenated.vepk
xz -dc base.vepk | xz --check=none > no-check.vepk
reject 'XZ stream' "$cli" validate no-check.vepk

manifest generic-src palette 1.0.0 '[]' \
    ',"contributions":{"editor":{"render":{"palette":"assets/colors.txt"}},"readme":"notes.txt"}'
mkdir -p generic-src/assets
printf 'colors\n' > generic-src/assets/colors.txt
printf 'notes\n' > generic-src/notes.txt
"$cli" pack generic-src palette.vepk
"$cli" validate palette.vepk
"$cli" --root "$tmp/generic" install palette.vepk
cmp generic-src/assets/colors.txt generic/palette/assets/colors.txt
cmp generic-src/notes.txt generic/palette/notes.txt

manifest resource-bad/palette palette 1.0.0 '[]' \
    ',"contributions":{"editor":{"render":{"palette":"missing.txt"}}}'
reject 'editor.render.palette' "$cli" pack resource-bad/palette invalid.vepk
tar -cf - -C resource-bad palette | xz > missing-resource.vepk
reject 'editor.render.palette' "$cli" validate missing-resource.vepk
manifest resource-consumer fixture 1.0.0 '[{"id":"palette","version":"1.0.0"}]' ',"contributions":{"metadata":"plugin.json"}'
"$cli" pack resource-consumer resource-consumer.vepk
reject 'fixture: requires palette 1.0.0 (found absent)' \
    "$cli" --root "$tmp/resource-bad" install resource-consumer.vepk
[[ ! -e resource-bad/fixture ]]

manifest resource-type palette 1.0.0 '[]' ',"contributions":{"editor":{"palette":42}}'
reject 'editor.palette' "$cli" pack resource-type invalid.vepk
manifest resource-key palette 1.0.0 '[]' ',"contributions":{"editor.palette":"asset.txt"}'
reject 'invalid contribution key' "$cli" pack resource-key invalid.vepk
manifest resource-escape palette 1.0.0 '[]' ',"contributions":{"editor":{"palette":"../sentinel"}}'
reject 'editor.palette' "$cli" pack resource-escape invalid.vepk
manifest cycle/first first 1.0.0 '[{"id":"second","version":"1.0.0"}]' ',"contributions":{"metadata":"plugin.json"}'
manifest cycle/second second 1.0.0 '[{"id":"first","version":"1.0.0"}]' ',"contributions":{"metadata":"plugin.json"}'
"$cli" --root "$tmp/cycle" install base.vepk
[[ -f cycle/demo-base/entry.sh ]]
"$cli" pack cycle/first first.vepk
reject 'dependency cycle' "$cli" --root "$tmp/cycle" replace first.vepk
export VEDIT_HOST_XDG_DATA_HOME="$tmp/two-roots/xdg"
export VEDIT_PLUGIN_PATH="$tmp/two-roots/external"
managed="$VEDIT_HOST_XDG_DATA_HOME/vedit/plugins"
mkdir -p "$VEDIT_PLUGIN_PATH/demo-extension"
cp extension-src/plugin.json extension-src/profile.json "$VEDIT_PLUGIN_PATH/demo-extension/"
manifest "$VEDIT_PLUGIN_PATH/preexisting" preexisting 1.0.0 '[{"id":"absent","version":"1.0.0"}]' ',"contributions":{"metadata":"plugin.json"}'
"$cli" install base.vepk
reject 'demo-extension: requires demo-base 1.0.0 (found absent)' "$cli" remove demo-base
reject 'demo-extension: requires demo-base 1.0.0 (found 2.0.0)' "$cli" replace update.vepk
cmp base-src/entry.sh "$managed/demo-base/entry.sh"

# Explicit roots ignore external catalogs even when they name the default path.
"$cli" --root "$managed" replace update.vepk
cmp new-src/entry.sh "$managed/demo-base/entry.sh"
"$cli" replace base.vepk

# A higher-precedence provider supplies Demo base even after a managed mutation.
"$cli" --root "$VEDIT_PLUGIN_PATH" install base.vepk
"$cli" replace update.vepk
"$cli" remove demo-base
[[ ! -e "$managed/demo-base" && -f "$VEDIT_PLUGIN_PATH/demo-base/entry.sh" ]]

"$cli" install base.vepk
"$cli" --root "$VEDIT_PLUGIN_PATH" remove demo-extension
"$cli" --root "$VEDIT_PLUGIN_PATH" replace update.vepk
mkdir -p "$VEDIT_PLUGIN_PATH/demo-extension"
cp extension-src/plugin.json extension-src/profile.json "$VEDIT_PLUGIN_PATH/demo-extension/"
ln -s "$managed" "$tmp/two-roots/managed-alias"
export VEDIT_PLUGIN_PATH="$tmp/two-roots/managed-alias:$VEDIT_PLUGIN_PATH"
reject 'demo-extension: requires demo-base 1.0.0 (found 2.0.0)' "$cli" remove demo-base
cmp base-src/entry.sh "$managed/demo-base/entry.sh"

printf 'PASS .vepk reproducibility, executable manifests, paths, links, dependency checks, and install lifecycle\n'
