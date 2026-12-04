#!/usr/bin/env bash
set -euo pipefail
app=$(realpath "${1:?app}")
artifact=$(realpath "${2:?scratch}")
review=/vedit-build/target/hierarchy-trace-review
input=$review/x11-input
fixture=$artifact/fixture
state=$artifact/state
export HOME=$artifact/home XDG_RUNTIME_DIR=$artifact/runtime
export XDG_CACHE_HOME=$artifact/cache XDG_CONFIG_HOME=$artifact/config XDG_DATA_HOME=$artifact/data
export VEDIT_NO_ENV_AUTOCAPTURE=1 VEDIT_NO_STARTUP_WELCOME=1 QT_QPA_PLATFORM=xcb
export QT_OPENGL=software LIBGL_ALWAYS_SOFTWARE=1 PATH=/vedit-build/target/hierarchy-trace-tools/bin:$PATH
export VEDIT_SLANG=/vedit-build/build/slang/out/slang
export VEDIT_REPRO_REAL_SERVER=$review/release-slang-server QA_CADENCE_WIRE=$artifact/wire.jsonl
export QA_ACTIVE_SUFFIX=/active.sv
export PYTHONPATH=/vedit-build/evidence/slang-svn-history/reproduce PYTHONDONTWRITEBYTECODE=1
mkdir -m 700 "$HOME" "$XDG_RUNTIME_DIR" "$state"
cat > "$artifact/slang-server" <<'SH'
#!/usr/bin/env bash
exec python3 -B /vedit-build/target/hierarchy-trace-review/cadence-wire.py "$@"
SH
chmod 700 "$artifact/slang-server"
printf '"tools.lsp_backend" = "slang"\n"tools.slang_server" = "%s"\n' "$artifact/slang-server" > "$state/settings.toml"
sha256sum "$app" "$VEDIT_SLANG" "$VEDIT_REPRO_REAL_SERVER"
saved=$(sha256sum "$fixture/rtl/active.sv")
now() {
    local uptime rest
    read -r uptime rest < /proc/uptime
    printf '%s' "$((10 * 10#${uptime/./}))"
}
wait_for_window() {
    local title=$1 deadline=$((SECONDS + 25))
    while ! "$input" "$title"; do
        if (( SECONDS >= deadline )); then "$input"; printf 'window_timeout=%s\n' "$title"; return 1; fi
        sleep 0.03
    done
}
"$app" --state-dir "$state" --no-session-restore --project "$fixture" "$fixture/project.f" "$fixture/rtl/active.sv" > "$artifact/app.log" 2>&1 &
pid=$!
trap 'kill "$pid" 2>/dev/null || true; wait "$pid" 2>/dev/null || true' EXIT
wait_for_window 'Import Filelist?'
import_at=$(now)
"$input" 'Import Filelist?' 52 150
wait_for_window 'active.sv'
if [[ ${QA_IMPORT_PAINT_SERIES:-} ]]; then
    (
        for frame in $(seq 1 30); do
            "$input" VEdit screenshot "$artifact/import-paint-$frame.ppm" || exit
            printf '%s %s\n' "$frame" "$(($(now)-import_at))" >> "$artifact/import-paint-ms.txt"
            sleep 0.1
        done
    ) &
    painter=$!
fi
shopt -s nullglob
snapshot_context() {
    local label=$1 deadline=$((SECONDS + 40)) path context= count=0
    while (( SECONDS < deadline )); do
        for path in "$XDG_RUNTIME_DIR"/vedit-slang-context-*/context.f; do
            if grep -Eq '^-y .*vedit-slang-library-' "$path" && grep -Fq -- '/rtl/active.sv' "$path" &&
                grep -Fq -- '/rtl/chain00.sv' "$path" && grep -Fq -- '/rtl/leaf002.sv' "$path"; then
                if [[ $label == clean ]] || grep -Fq -- 'new_child.sv' "$path"; then context=$path; break 2; fi
            fi
        done
        sleep 0.05
    done
    [[ -n $context ]]
    count=$(grep -cE '[.]sv[" ]*$' "$context" || true)
    printf '%s scope_operands=%s\n' "$label" "$count"
    cp "$context" "$artifact/$label-context.f"
    grep -E '(^-D|^\+incdir\+|/rtl/(active|types|qa_iface|chain0[0-2]|leaf00[23]|new_child)[.]sv|/excluded/)' "$context" || true
    for required in active chain00 leaf002; do grep -Fq -- "/rtl/$required.sv" "$context"; done
    local library
    library=$(sed -n 's/^-y "\(.*\)"$/\1/p' "$context" | grep -F 'vedit-slang-library-' | head -n 1)
    [[ $(realpath "$library/qa_types.sv") == "$fixture/rtl/types.sv" ]]
    [[ $(realpath "$library/qa_bus.sv") == "$fixture/rtl/qa_iface.sv" ]]
    [[ $(realpath "$library/chain01.sv") == "$fixture/rtl/chain01.sv" ]]
    [[ $(realpath "$library/leaf4159.sv") == "$fixture/rtl/leaf4159.sv" ]]
    [[ ! -e "$library/true_missing_active_d394.sv" ]]
    printf '%s lazy_package=qa_types lazy_interface=qa_bus lazy_deepest=leaf4159 decoy_alias_absent=1\n' "$label"
    for excluded in chain01 chain02 leaf003 leaf4159 sibling_only; do
        if grep -Fq -- "/rtl/$excluded.sv" "$context"; then printf 'unexpected_primary=%s.sv\n' "$excluded"; return 1; fi
    done
    if grep -Fq -- '/excluded/' "$context"; then printf 'unexpected_unimported_file=1\n'; return 1; fi
    for flag in '-D"QA_CONFIG"' '-D"QA_FILELIST"' '-D"QA_NESTED=37"' "+incdir+\"$fixture/inc\""; do grep -Fxq -- "$flag" "$context"; done
    if [[ $label == clean ]] && grep -Fq -- '/rtl/new_child.sv' "$context"; then printf 'unexpected_premature_new_child=1\n'; return 1; fi
}
wait_diagnostic() {
    local label=$1 initial=$2 deadline=$((SECONDS + 30))
    while (( SECONDS < deadline )); do
        if awk -v after="$initial" '
          NR > after && /"active":true/ && /"expected_missing":true/ && /"unexpected_boundary_missing":false/ && /"syntax_error":false/ && /"prerequisite_error":false/ { matched=1 }
          END { exit !matched }' "$QA_CADENCE_WIRE"; then
            printf '%s true_missing=1 boundary_false_missing=0 syntax_error=0\n' "$label"
            return 0
        fi
        sleep 0.05
    done
    return 1
}
snapshot_context clean
wait_diagnostic clean 0
printf 'clean_import_to_verified_context_and_wire_ms=%s\n' "$(($(now)-import_at))"
"$input" VEdit screenshot "$artifact/clean-products.ppm"
base=$(wc -l < "$QA_CADENCE_WIRE")
"$input" VEdit 720 114
"$input" VEdit End
started=$(now)
"$input" VEdit Return
new_line=(n e w Shift_L+minus c h i l d space f r e s h Shift_L+9 period i n c o m i n g Shift_L+9 i n c o m i n g Shift_L+0 Shift_L+0 semicolon)
for key in "${new_line[@]}"; do "$input" VEdit "$key"; done
last_key=$(now)
printf 'dirty_key_burst_ms=%s\n' "$((last_key-started))"
snapshot_context dirty
wait_diagnostic dirty "$base"
printf 'dirty_last_key_to_verified_context_and_wire_ms=%s\n' "$(($(now)-last_key))"
"$input" VEdit screenshot "$artifact/dirty-products.ppm"
[[ $(sha256sum "$fixture/rtl/active.sv") == "$saved" ]]
printf 'saved_active_file_unchanged=1\n'
awk -v first="$base" 'NR>first' "$QA_CADENCE_WIRE" > "$artifact/dirty-wire.jsonl"
if [[ ${painter:-} ]]; then wait "$painter"; fi
kill "$pid"
wait "$pid" 2>/dev/null || true
trap - EXIT
