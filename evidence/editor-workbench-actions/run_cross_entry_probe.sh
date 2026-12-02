#!/usr/bin/env bash
set -euo pipefail

worktree=/vedit-build
evidence=/review-evidence
captures=/review-captures
probe_dir="$worktree/target/reviewer-probe"
app_target=src/app/vedit-app
app_dir=src/app/CMakeFiles/vedit-app.dir
app_object="$app_dir/main.cpp.o"
app_source="$worktree/src/app/main.cpp"
mkdir -p "$probe_dir" "$captures"
cd "$worktree/target/qt6-build"
commands=$(ninja -t commands "$app_target")
compile=$(awk -v object="$app_object" 'index($0, " -o " object " -c ")' <<< "$commands")
link=$(awk -v target="$app_target" 'index($0, " -o " target " ")' <<< "$commands")
if [[ ! "$compile" == *"$app_source"* || ! "$link" == *"$app_object"* ]]; then
    printf '%s\n' 'Could not locate the product compiler/linker recipes.' >&2
    exit 2
fi
compile=${compile//"$app_object"/"$probe_dir/cross_entry_probe.o"}
compile=${compile//"$app_source"/"$evidence/cross_entry_probe.cpp"}
link=${link//"$app_object"/"$probe_dir/cross_entry_probe.o"}
link=${link//"$app_dir/link.d"/"$probe_dir/cross-link.d"}
link=${link//"$app_target"/"$probe_dir/cross-entry-probe"}
bash -c "$compile"
bash -c "$link"

export HOME=$(mktemp -d /tmp/vedit-cross-home.XXXXXXXX)
export XDG_RUNTIME_DIR=$(mktemp -d /tmp/vedit-cross-runtime.XXXXXXXX)
export VEDIT_NO_ENV_AUTOCAPTURE=1
export VEDIT_SLANG_SERVER="$worktree/packaging/runtime/out/AppDir/bin/slang-server"
export VEDIT_VERIBLE_LS="$worktree/target/verible-pin/extract/verible-cached/bin/verible-verilog-ls"
export QT_QPA_PLATFORM=xcb
export LANG=C.UTF-8
export DISPLAY=:91
Xvfb "$DISPLAY" -screen 0 1600x1000x24 -nolisten tcp -ac &
xvfb_pid=$!
trap 'kill "$xvfb_pid" 2>/dev/null || true' EXIT
for _ in {1..50}; do
    [[ -S /tmp/.X11-unix/X91 ]] && break
    sleep 0.1
done
test -S /tmp/.X11-unix/X91
directions=(tree-to-tab tab-to-tree)
if [[ -n "${VEDIT_QA_JUMP:-}" ]]; then
    directions=(empty-jump final-empty-jump)
fi
if [[ -n "${VEDIT_QA_DUPLICATE:-}" ]]; then
    directions=(duplicate-module)
fi
result=0
for direction in "${directions[@]}"; do
    timeout 40s "$probe_dir/cross-entry-probe" "$direction" "$captures/$direction.png" || result=1
done
exit "$result"
