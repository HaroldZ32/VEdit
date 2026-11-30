#!/usr/bin/env bash
set -euo pipefail

app=${1:?absolute app path}
case_root=${2:?absolute fixture directory}
label=${3:?unique run label}
limit=${4:-90}
hold=${VEDIT_CLOSE_HOLD_MS:-24000}
qa=$(dirname "$0")
root=$case_root/project
mkdir -p "$qa/runs/$label"
state=$(mktemp -d "$qa/runs/$label/state.XXXXXX")
export HOME=$state/home XDG_RUNTIME_DIR=$state/runtime
mkdir -m 700 "$HOME" "$XDG_RUNTIME_DIR"
cp "$case_root/project-state/project-model.json" "$state/project-model.json"
export QT_QPA_PLATFORM=offscreen VEDIT_NO_STARTUP_WELCOME=1 VEDIT_NO_ENV_AUTOCAPTURE=1 VEDIT_STARTUP_TRACE=1
export VEDIT_SLANG_SERVER=/vedit-build/packaging/runtime/out/slang-server-cache/extract/slang-server
export VEDIT_SLANG=/vedit-build/build/slang/out/slang VEDIT_VERIBLE_LS=/vedit-build/.mpd/recon/verible/bin/verible-verilog-ls

cd "$root"
if [[ ${VEDIT_PROFILE_CLOSE:-0} == 1 ]]; then
  command=(env LD_LIBRARY_PATH=/dbg/lib /gdb-host --data-directory=/gdb-data -nx -batch -x /qa/close-stack.gdb --args "$app")
else
  command=("$app")
fi
"${command[@]}" --state-dir "$state" --no-session-restore --hold "$hold" --project "$root" "$root/rtl/top.sv" > "$state/app.log" 2>&1 &
root_pid=$!
started=$SECONDS
last=-1
printf 'run=%s state=%s root_pid=%s hold_ms=%s bound_s=%s\n' "$label" "$state" "$root_pid" "$hold" "$limit"
trap 'kill "$root_pid" 2>/dev/null || true' EXIT
while kill -0 "$root_pid" 2>/dev/null; do
  elapsed=$((SECONDS - started))
  if ((elapsed >= limit)); then
    printf 'outer_cutoff elapsed_s=%s\n' "$elapsed"
    kill "$root_pid" 2>/dev/null || true
    break
  fi
  if ((elapsed != last)) && ((elapsed == 2 || elapsed == 12 || elapsed == 20 || elapsed == 23 || elapsed == 25 || elapsed == 28 || elapsed == 32 || elapsed == 40 || elapsed == 55 || elapsed == 70 || elapsed == 85)); then
    last=$elapsed
    printf 'sample elapsed_s=%s\n' "$elapsed"
    ps -e -o pid=,ppid=,stat=,time=,rss=,wchan:27=,comm= | awk -v parent="$root_pid" '
      $1 == parent || $2 == parent || $NF == "vedit-app" || $NF == "slang-server" { print }
    '
    app_pids=$(ps -e -o pid=,comm= | awk '$2 == "vedit-app" {print $1}')
    for app_pid in $app_pids; do
      ps -T -p "$app_pid" -o tid=,stat=,time=,wchan:27=,comm= || true
    done
  fi
  sleep 0.5
done
status=0
wait "$root_pid" || status=$?
printf 'process_exit status=%s elapsed_s=%s\n' "$status" "$((SECONDS - started))"
trap - EXIT
