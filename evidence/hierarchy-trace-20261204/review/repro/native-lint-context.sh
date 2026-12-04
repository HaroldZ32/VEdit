#!/usr/bin/env bash
set -euo pipefail
app=$(realpath "${1:?app}")
fixture=$(realpath "${2:?fixture}")
artifact=$(realpath "${3:?scratch}")
review=/vedit-build/target/hierarchy-trace-review
input=$review/x11-input
active=$fixture/rtl/chain31.sv
fanout=${QA_FANOUT:-160}
printf -v last_leaf 'leaf%03d.sv' "$((fanout - 1))"
export HOME=$artifact/home XDG_RUNTIME_DIR=$artifact/runtime
export XDG_CACHE_HOME=$artifact/cache XDG_CONFIG_HOME=$artifact/config XDG_DATA_HOME=$artifact/data
export VEDIT_NO_STARTUP_WELCOME=1 VEDIT_NO_ENV_AUTOCAPTURE=1 QT_QPA_PLATFORM=xcb
export QT_OPENGL=software LIBGL_ALWAYS_SOFTWARE=1 PATH=/vedit-build/target/hierarchy-trace-tools/bin:$PATH
export VEDIT_SLANG=/vedit-build/build/slang/out/slang
server=$review/release-slang-server
state=$artifact/state
mkdir -m 700 "$HOME" "$XDG_RUNTIME_DIR" "$state"
printf '"tools.lsp_backend" = "slang"\n"tools.slang_server" = "%s"\n' "$server" > "$state/settings.toml"
sha256sum "$app" "$VEDIT_SLANG" "$server"
# Two real defects. Only the active file's bad port belongs in its diagnostics.
sed -i 's/leaf000 u_leaf000(.incoming(incoming));/leaf000 u_leaf000(.wrong_port(incoming));/' "$active"
sed -i '/endmodule/i\  genuinely_absent unexpected();' "$fixture/rtl/$last_leaf"
printf '%s\n' 'module genuinely_absent; endmodule' > "$fixture/excluded/unimported_decoy.sv"
log=$artifact/app.log
stdbuf -oL -eL "$app" --state-dir "$state" --no-session-restore --project "$fixture" \
    "$fixture/project.f" "$active" > "$log" 2>&1 &
pid=$!
trap 'kill "$pid" 2>/dev/null || true; wait "$pid" 2>/dev/null || true' EXIT
wait_for_window() {
    local title=$1 deadline=$((SECONDS + 20))
    while ! "$input" "$title"; do
        if (( SECONDS >= deadline )); then
            "$input"
            printf 'timed out waiting for %s\n' "$title" >&2
            return 1
        fi
        sleep 0.05
    done
}
now() {
    local uptime rest
    read -r uptime rest < /proc/uptime
    printf '%s' "$((10 * 10#${uptime/./}))"
}
wait_for_window 'Import Filelist?'
import_at=$(now)
"$input" 'Import Filelist?' 52 150
wait_for_window 'chain31.sv'
printf 'import_to_editor_ms=%s\n' "$(($(now)-import_at))"
shopt -s nullglob
if [[ ${QA_REQUIRE_FULL_CONTEXT:-} ]]; then
    deadline=$((SECONDS + 60))
    while (( SECONDS < deadline )); do
        for context in "$XDG_RUNTIME_DIR"/vedit-slang-context-*/context.f; do
            if grep -Fq -- "/$last_leaf\"" "$context"; then break 2; fi
        done
        sleep 0.05
    done
    printf 'import_to_last_leaf_in_context_ms=%s\n' "$(($(now)-import_at))"
fi
sleep "${QA_SETTLE_SEC:-3}"
contexts=("$XDG_RUNTIME_DIR"/vedit-slang-context-*/context.f)
printf 'generated_contexts=%s\n' "${#contexts[@]}"
longest=
best=0
for path in "${contexts[@]}"; do
    count=$(grep -cE '[.]sv[" ]*$' "$path" || true)
    printf 'context_input_count=%s\n' "$count"
    if (( count > best )); then best=$count; longest=$path; fi
done
[[ -n $longest ]]
cp "$longest" "$artifact/compilation-context.f"
{
    printf '%s\n' "$fixture/rtl/top.sv" "$fixture/rtl/types.sv"
    for ((index=0; index<32; index++)); do printf '%s/rtl/chain%02d.sv\n' "$fixture" "$index"; done
    for ((index=0; index<fanout; index++)); do printf '%s/rtl/leaf%03d.sv\n' "$fixture" "$index"; done
} > "$artifact/expected-operands"
sed -n 's/^"\(.*[.]sv\)"$/\1/p' "$longest" > "$artifact/actual-operands"
order=0
if cmp -s "$artifact/expected-operands" "$artifact/actual-operands"; then order=1; fi
flags=0
if grep -Fx -- '-D"QA_CONFIG"' "$longest" && grep -Fx -- '-D"QA_FILELIST"' "$longest" \
    && grep -Fx -- "+incdir+\"$fixture/inc\"" "$longest"; then flags=1; fi
outside=0
if grep -Fq -- '/excluded/' "$longest"; then outside=1; fi
printf 'max_context_files=%s matches_ordered_inputs=%s macros_and_include=%s contains_excluded=%s\n' "$best" "$order" "$flags" "$outside"
if [[ ${QA_REQUIRE_FULL_CONTEXT:-} ]]; then
    [[ $best == "$((fanout + 34))" && $order == 1 && $flags == 1 && $outside == 0 ]]
    printf 'last_input=%s\n' "$(tail -n 1 "$artifact/actual-operands")"
fi
awk '/^VmHWM|^VmRSS/{print}' "/proc/$pid/status"
if [[ -r /sys/fs/cgroup/memory.peak ]]; then printf 'container_peak_bytes=%s\n' "$(cat /sys/fs/cgroup/memory.peak)"; fi
grep -E 'PROJECT-ROOT-FILES|DIAG-ROW .*severity=1' "$log" | tail -n 12 || true
"$input" VEdit screenshot "$artifact/active-diagnostics.ppm"
"$input" VEdit Control_L+q
wait "$pid"
trap - EXIT
