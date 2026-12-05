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

manifest base-src scala 1.0.0 '[]' ',"entrypoint":"entry.sh","contributions":{"optional":{}}'
printf '#!/bin/sh\nexit 0\n' > base-src/entry.sh
chmod 0755 base-src/entry.sh
mkdir -p base-src/legal/java.base base-src/legal/java.compiler base-src/bin
printf 'jdk-license\n' > base-src/legal/java.base/LICENSE
ln -s ../java.base/LICENSE base-src/legal/java.compiler/LICENSE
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

manifest extension-src chisel 1.0.0 '[{"id":"scala","version":"1.0.0"}]' \
    ',"contributions":{"scala":{"profile":"profile.json"}}'
printf '{}\n' > extension-src/profile.json
"$cli" pack extension-src extension.vepk
"$cli" --root "$tmp/store" install base.vepk
reject 'already exists' "$cli" --root "$tmp/store" install base.vepk
reject 'requires scala 1.0.0' "$cli" --root "$tmp/orphan" install extension.vepk
[[ ! -e orphan/chisel ]]
"$cli" --root "$tmp/store" install extension.vepk
[[ -L store/scala/legal/java.compiler/LICENSE ]]
cmp store/scala/legal/java.compiler/LICENSE base-src/legal/java.base/LICENSE
[[ -x store/scala/bin/tool && ! -u store/scala/bin/tool && ! -g store/scala/bin/tool ]]
cmp "store/scala/$long_name" "base-src/$long_name"
reject 'requires scala 1.0.0' "$cli" --root "$tmp/store" remove scala

manifest new-src scala 2.0.0 '[]' ',"entrypoint":"entry.sh"'
printf '#!/bin/sh\nexit 1\n' > new-src/entry.sh
chmod 0755 new-src/entry.sh
"$cli" pack new-src update.vepk
reject 'requires scala 1.0.0 (found 2.0.0)' "$cli" --root "$tmp/store" replace update.vepk
cmp base-src/entry.sh store/scala/entry.sh
"$cli" --root "$tmp/store" remove chisel
"$cli" --root "$tmp/store" replace update.vepk
cmp new-src/entry.sh store/scala/entry.sh
"$cli" --root "$tmp/store" remove scala
[[ ! -e store/scala && ! -e store/chisel ]]
mkdir -p unmanaged/scala
printf 'unmanaged data\n' > unmanaged/scala/untouched
reject 'matching manifest' "$cli" --root "$tmp/unmanaged" remove scala
reject 'matching manifest' "$cli" --root "$tmp/unmanaged" replace update.vepk
[[ $(cat unmanaged/scala/untouched) == 'unmanaged data' ]]

export VEDIT_HOST_XDG_DATA_HOME="$tmp/xdg"
mkdir -p xdg/vedit/plugins/scala
printf '{"id":"scala","name":"Scala","abi":1,"library":"old.so"}\n' > xdg/vedit/plugins/scala/plugin.json
printf 'legacy library\n' > xdg/vedit/plugins/scala/old.so
reject 'requires scala 1.0.0 (found absent)' "$cli" install extension.vepk
"$cli" replace base.vepk
"$cli" install extension.vepk
[[ ! -e xdg/vedit/plugins/scala/old.so && -f xdg/vedit/plugins/chisel/profile.json ]]

manifest malformed/scala scala 1.0.0 '[]' ',"contributions":{"metadata":"plugin.json"}'
ln -s ../../sentinel malformed/scala/jump
printf 'outside package\n' > sentinel
reject 'escaping, dangling, or cyclic symbolic link' "$cli" pack malformed/scala rejected.vepk
tar -cf - -C malformed scala | xz > escape.vepk
reject 'escaping, dangling, or cyclic symbolic link' "$cli" --root "$tmp/store" install escape.vepk
[[ ! -e store/scala && $(cat sentinel) == 'outside package' ]]

tar --transform='s#^base-src/plugin.json$#scala/../plugin.json#' -cf - base-src | xz > traversal.vepk
reject 'invalid archive path' "$cli" validate traversal.vepk
manifest hardlink/scala scala 1.0.0 '[]' ',"contributions":{"metadata":"plugin.json"}'
ln hardlink/scala/plugin.json hardlink/scala/alias
# Order the hardlink after its data to force a tar hardlink entry.
tar --no-recursion -cf - -C hardlink scala scala/plugin.json scala/alias | xz > hardlink.vepk
reject 'unsupported or malformed tar entry' "$cli" validate hardlink.vepk
cp base.vepk truncated.vepk
truncate -s -6 truncated.vepk
reject 'XZ stream' "$cli" validate truncated.vepk
reject 'XZ stream' "$cli" replace truncated.vepk
cmp base-src/entry.sh xdg/vedit/plugins/scala/entry.sh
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
[[ -f cycle/scala/entry.sh ]]
"$cli" pack cycle/first first.vepk
reject 'dependency cycle' "$cli" --root "$tmp/cycle" replace first.vepk
export VEDIT_HOST_XDG_DATA_HOME="$tmp/two-roots/xdg"
export VEDIT_PLUGIN_PATH="$tmp/two-roots/external"
managed="$VEDIT_HOST_XDG_DATA_HOME/vedit/plugins"
mkdir -p "$VEDIT_PLUGIN_PATH/chisel"
cp extension-src/plugin.json extension-src/profile.json "$VEDIT_PLUGIN_PATH/chisel/"
manifest "$VEDIT_PLUGIN_PATH/preexisting" preexisting 1.0.0 '[{"id":"absent","version":"1.0.0"}]' ',"contributions":{"metadata":"plugin.json"}'
"$cli" install base.vepk
reject 'chisel: requires scala 1.0.0 (found absent)' "$cli" remove scala
reject 'chisel: requires scala 1.0.0 (found 2.0.0)' "$cli" replace update.vepk
cmp base-src/entry.sh "$managed/scala/entry.sh"

# Explicit roots ignore external catalogs even when they name the default path.
"$cli" --root "$managed" replace update.vepk
cmp new-src/entry.sh "$managed/scala/entry.sh"
"$cli" replace base.vepk

# A higher-precedence provider supplies Scala even after a managed mutation.
"$cli" --root "$VEDIT_PLUGIN_PATH" install base.vepk
"$cli" replace update.vepk
"$cli" remove scala
[[ ! -e "$managed/scala" && -f "$VEDIT_PLUGIN_PATH/scala/entry.sh" ]]

"$cli" install base.vepk
"$cli" --root "$VEDIT_PLUGIN_PATH" remove chisel
"$cli" --root "$VEDIT_PLUGIN_PATH" replace update.vepk
mkdir -p "$VEDIT_PLUGIN_PATH/chisel"
cp extension-src/plugin.json extension-src/profile.json "$VEDIT_PLUGIN_PATH/chisel/"
ln -s "$managed" "$tmp/two-roots/managed-alias"
export VEDIT_PLUGIN_PATH="$tmp/two-roots/managed-alias:$VEDIT_PLUGIN_PATH"
reject 'chisel: requires scala 1.0.0 (found 2.0.0)' "$cli" remove scala
cmp base-src/entry.sh "$managed/scala/entry.sh"

printf 'PASS .vepk reproducibility, executable manifests, paths, links, dependency checks, and install lifecycle\n'
