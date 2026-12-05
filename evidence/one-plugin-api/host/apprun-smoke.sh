#!/usr/bin/env bash
set -euo pipefail

appdir=$(realpath -e -- "${1:?Usage: apprun-smoke.sh APPDIR HOST_FIXTURE}")
fixture=$(realpath -e -- "${2:?Missing host endpoint fixture}")
[[ -x "$appdir/AppRun" && -x "$fixture" ]]
smoke=$(mktemp -d /tmp/vedit-apprun-plugin-smoke.XXXXXX)
cleanup() {
    local resolved
    resolved=$(realpath -- "$smoke")
    if [[ "$resolved" == "$smoke" && "$resolved" == /tmp/vedit-apprun-plugin-smoke.* ]]; then
        rm -rf -- "$resolved"
    fi
}
trap cleanup EXIT
mkdir -p "$smoke/package" "$smoke/runtime" "$smoke/state"
chmod 0700 "$smoke/runtime"
cp "$fixture" "$smoke/package/fixture"
printf '%s\n' '{"schema":2,"id":"group","name":"Group lifecycle fixture","version":"1.0.0","target":"linux-x86_64","runtime":"vedit-linux-x86_64-v1","dependencies":[],"entrypoint":"fixture"}' > "$smoke/package/plugin.json"

export XDG_DATA_HOME="$smoke/data" XDG_CONFIG_HOME="$smoke/config" XDG_RUNTIME_DIR="$smoke/runtime"
export VEDIT_HOST_XDG_DATA_HOME="$XDG_DATA_HOME" VEDIT_NO_ENV_AUTOCAPTURE=1
unset VEDIT_PLUGIN_PATH VEDIT_PLUGIN_EXEC
sha256sum "$appdir/AppRun" "$appdir/bin/vd-app" "$appdir/bin/vedit-plugin-exec.bin" "$fixture"
"$appdir/AppRun" --vepk pack "$smoke/package" "$smoke/group.vepk"
"$appdir/AppRun" --vepk install "$smoke/group.vepk"
QT_QPA_PLATFORM=offscreen timeout 8s "$appdir/AppRun" --state-dir "$smoke/state" --hold 450
plugin="$XDG_DATA_HOME/vedit/plugins/group"
[[ -f "$plugin/registered" && -f "$plugin/shutdown" ]]
pid=$(<"$plugin/child")
[[ "$pid" =~ ^[1-9][0-9]+$ ]]
if [[ -e /proc/$pid/stat ]]; then
    read -r _ _ state _ < "/proc/$pid/stat"
    [[ "$state" == Z ]]
fi
printf 'PASS private runtime launched installed .vepk, sent shutdown, and reclaimed descendant\n'
