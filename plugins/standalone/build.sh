#!/usr/bin/env bash
set -euo pipefail

project=$(realpath -- "$(dirname -- "${BASH_SOURCE[0]}")")
if [[ $(uname -s)-$(uname -m) != Linux-x86_64 ]]; then
    echo "VEdit plugin development requires Linux x86_64" >&2
    exit 2
fi

case ${1-}:$# in
    check:1)
        checker=$project/check.py
        catalog=$project/protocol/v1.json
        if [[ ! -f $checker ]]; then
            checker=$project/../../tests/plugin-protocol/check.py
            catalog=$project/../../protocol/v1.json
        fi
        exec env -u VEDIT_PLUGIN_EXEC VEDIT_TEMPLATE_DEV_CHECK=1 \
            python3 "$checker" --catalog "$catalog" --peer "$project/plugin/bin/plugin"
        ;;
    pack:2)
        editor=$(realpath -e -- "$2")
        if [[ -d $editor && -x $editor/AppRun ]]; then
            launch=("$editor/AppRun")
        elif [[ -f $editor && -x $editor ]]; then
            launch=("$editor" --appimage-extract-and-run)
        else
            echo "Expected an executable AppImage or an AppDir: $editor" >&2
            exit 2
        fi
        id=$(python3 - "$project/plugin/plugin.json" <<'PY'
import json
import re
import sys

with open(sys.argv[1], encoding="utf-8") as manifest:
    plugin_id = json.load(manifest).get("id")
if not isinstance(plugin_id, str) or re.fullmatch(r"[a-z0-9][a-z0-9_-]{0,127}", plugin_id) is None:
    sys.exit("Invalid ID in plugin/plugin.json")
print(plugin_id)
PY
        )
        mkdir -p "$project/dist/packages"
        package=$project/dist/packages/$id.vepk
        "${launch[@]}" --vepk pack "$project/plugin" "$package"
        "${launch[@]}" --vepk validate "$package"
        printf 'Package: %s\n' "$package"
        ;;
    *)
        echo "Usage: $0 {check|pack EDITOR}" >&2
        exit 2
        ;;
esac
