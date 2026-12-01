#!/usr/bin/env bash
set -euo pipefail

app=${1:?absolute app path inside container}
case_root=${2:?absolute case directory inside container}
mode=${3:?standalone or project}
label=${4:?unique run label}
hold=${5:?milliseconds to keep the app open}
qa=$(dirname "$0")
root=$case_root/$mode
run=$qa/runs/$label
mkdir -p "$run"
state=$(mktemp -d "$run/state.XXXXXX")
export HOME=$state/home XDG_RUNTIME_DIR=$state/runtime
mkdir -m 700 "$HOME" "$XDG_RUNTIME_DIR"

export QT_QPA_PLATFORM=${QT_QPA_PLATFORM:-offscreen}
export VEDIT_NO_STARTUP_WELCOME=1 VEDIT_NO_ENV_AUTOCAPTURE=1 VEDIT_STARTUP_TRACE=1
export VEDIT_REAL_SLANG=/vedit-build/packaging/runtime/out/slang-server-cache/extract/slang-server
export VEDIT_SLANG_SERVER=$qa/slang-tap.sh VEDIT_SLANG=/vedit-build/build/slang/out/slang
if [[ ${VEDIT_BYPASS_LSP_TAP:-0} == 1 ]]; then
  export VEDIT_SLANG_SERVER=$VEDIT_REAL_SLANG
fi
export VEDIT_VERIBLE_LS=/vedit-build/.mpd/recon/verible/bin/verible-verilog-ls
export VEDIT_LSP_EVENTS=$state/wire.jsonl

case "$mode" in
  standalone) cli=("$root/active.sv") ;;
  project)
    cp "$case_root/project-state/project-model.json" "$state/project-model.json"
    cli=(--project "$root" "$root/rtl/top.sv")
    ;;
  *) printf 'unknown mode %s\n' "$mode" >&2; exit 2 ;;
esac

status=0
(cd "$root" && timeout --kill-after=2s "$((hold / 1000 + 8))s" "$app" --state-dir "$state" --no-session-restore --hold "$hold" "${cli[@]}") > "$state/app.log" 2>&1 || status=$?
printf 'run=%s exit=%s state=%s\n' "$label" "$status" "$state"
exit "$status"
