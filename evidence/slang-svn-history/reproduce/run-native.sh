#!/usr/bin/env bash
set -euo pipefail

if [[ $# != 7 ]]; then
    printf 'usage: run-native.sh APP SLANG_SERVER SLANG FIXTURE MODE HOLD_MS OUTPUT_PARENT\n' >&2
    exit 2
fi

app=$(realpath -e -- "$1")
export VEDIT_REPRO_REAL_SERVER
VEDIT_REPRO_REAL_SERVER=$(realpath -e -- "$2")
export VEDIT_SLANG
VEDIT_SLANG=$(realpath -e -- "$3")
fixture=$(realpath -e -- "$4")
mode=$5
hold=$6
margin=${VEDIT_REPRO_MARGIN_S:-8}
qa=$(dirname -- "$(realpath -e -- "$0")")
if [[ ! -x $app || ! -x $VEDIT_REPRO_REAL_SERVER || ! -x $VEDIT_SLANG ]]; then
    printf 'APP, SLANG_SERVER and SLANG must be executable\n' >&2
    exit 2
fi
if [[ ! $hold =~ ^[1-9][0-9]{0,5}$ || ! $margin =~ ^[1-9][0-9]{0,2}$ ]]; then
    printf 'HOLD_MS must be 1..999999 and VEDIT_REPRO_MARGIN_S must be 1..999\n' >&2
    exit 2
fi
case "$mode" in
    standalone) root=$fixture/standalone; cli=("$root/active.sv") ;;
    project) root=$fixture/project; cli=(--project "$root" "$root/rtl/top.sv") ;;
    *) printf 'MODE must be standalone or project\n' >&2; exit 2 ;;
esac

mkdir -p -- "$7"
output=$(realpath -e -- "$7")
run=$(mktemp -d "$output/$mode.XXXXXX")
state=$run/state
export HOME=$run/home XDG_RUNTIME_DIR=$run/runtime XDG_CONFIG_HOME=$run/config
export XDG_CACHE_HOME=$run/cache XDG_DATA_HOME=$run/data
mkdir -m 700 -- "$state" "$HOME" "$XDG_RUNTIME_DIR"
export QT_QPA_PLATFORM=${QT_QPA_PLATFORM:-offscreen}
export VEDIT_NO_STARTUP_WELCOME=1 VEDIT_NO_ENV_AUTOCAPTURE=1
export VEDIT_REPRO_WIRE=$qa/wire.py VEDIT_REPRO_EVENTS=$run/wire.jsonl
if [[ ${VEDIT_REPRO_DIRECT:-0} == 1 ]]; then
    export VEDIT_SLANG_SERVER=$VEDIT_REPRO_REAL_SERVER
else
    export VEDIT_SLANG_SERVER=$run/slang-server
    printf '%s\n' '#!/bin/sh' 'exec python3 -B "$VEDIT_REPRO_WIRE" tap "$@"' > "$VEDIT_SLANG_SERVER"
    chmod 700 -- "$VEDIT_SLANG_SERVER"
fi
VEDIT_REPRO_SETTINGS=$state/settings.toml python3 -B -c '
import json, os
from pathlib import Path
path = Path(os.environ["VEDIT_REPRO_SETTINGS"])
server = json.dumps(os.environ["VEDIT_SLANG_SERVER"], ensure_ascii=False)
path.write_text(f"[tools]\nlsp_backend = \"slang\"\nslang_server = {server}\n", encoding="utf-8")
'
if [[ $mode == project ]]; then
    cp -- "$fixture/project-state/project-model.json" "$state/project-model.json"
fi

read -r app_hash _ < <(sha256sum -- "$app")
read -r server_hash _ < <(sha256sum -- "$VEDIT_REPRO_REAL_SERVER")
printf 'mode=%s app_sha256=%s server_sha256=%s\n' "$mode" "$app_hash" "$server_hash"
start=$SECONDS
status=0
(cd -- "$root" && timeout --kill-after=2s "$(((hold + 999) / 1000 + margin))s" \
    "$app" --state-dir "$state" --no-session-restore --hold "$hold" "${cli[@]}") >/dev/null 2>&1 || status=$?
printf 'run=%s app_exit=%d elapsed_s=%d\n' "${run##*/}" "$status" "$((SECONDS - start))"
wire_status=0
if [[ ${VEDIT_REPRO_DIRECT:-0} != 1 ]]; then
    python3 -B "$VEDIT_REPRO_WIRE" summary "$VEDIT_REPRO_EVENTS" || wire_status=$?
fi
if (( status != 0 )); then
    exit "$status"
fi
exit "$wire_status"
