#!/usr/bin/env bash
set -euo pipefail

# Run in the pinned Qt6 image with the completed Qt build and this evidence
# directory mounted at the same paths for both the baseline and candidate.
worktree=${VEDIT_PROBE_WORKTREE:-/vedit-build}
evidence=${VEDIT_PROBE_EVIDENCE:-/review-evidence}
probe_dir="$worktree/target/reviewer-probe"
existing_source="$worktree/src/workspace/diagnostics/selftests/module_closure_e2e.cpp"

mkdir -p "$probe_dir"
cd "$worktree/target/qt6-build"
existing_target=$(ninja -t targets all | awk '/\/vedit-module-closure-e2e: CXX_EXECUTABLE_LINKER/ { sub(":$", "", $1); print $1 }')
existing_dir="${existing_target%/*}/CMakeFiles/vedit-module-closure-e2e.dir"
existing_object="$existing_dir/selftests/module_closure_e2e.cpp.o"
# Use the established test target's exact compiler flags and library order.
# Only the main source and its object/output paths are replaced.
commands=$(ninja -t commands "$existing_target")
compile=$(awk -v object="$existing_object" 'index($0, " -o " object " -c ")' <<< "$commands")
link=$(awk -v target="$existing_target" 'index($0, " -o " target " ")' <<< "$commands")
if [[ ! "$compile" == *"$existing_source"* || ! "$link" == *"$existing_object"* ]]; then
    printf '%s\n' 'Could not locate the Qt dependency test compiler/linker recipes.' >&2
    exit 2
fi
compile=${compile//"$existing_object"/"$probe_dir/import_probe.o"}
compile=${compile//"$existing_source"/"$evidence/import_probe.cpp"}
link=${link//"$existing_object"/"$probe_dir/import_probe.o"}
link=${link//"$existing_dir/link.d"/"$probe_dir/link.d"}
link=${link//"$existing_target"/"$probe_dir/import-probe"}
bash -c "$compile"
bash -c "$link"

export VEDIT_SLANG="$worktree/build/slang/out/slang"
export VEDIT_SLANG_SERVER="$worktree/packaging/runtime/out/AppDir/bin/slang-server"
export VEDIT_VERIBLE_LS="$worktree/target/verible-pin/extract/verible-cached/bin/verible-verilog-ls"
export VEDIT_NO_ENV_AUTOCAPTURE=1
export XDG_RUNTIME_DIR=$(mktemp -d /tmp/vedit-import-runtime.XXXXXXXX)
export QT_QPA_PLATFORM=xcb
export DISPLAY=:91
Xvfb "$DISPLAY" -screen 0 1440x1000x24 -nolisten tcp -ac &
xvfb_pid=$!
trap 'kill "$xvfb_pid" 2>/dev/null || true' EXIT
for _ in {1..50}; do
    [[ -S /tmp/.X11-unix/X91 ]] && break
    sleep 0.1
done
test -S /tmp/.X11-unix/X91
fixture="$evidence/import-fixture"
if [[ -n "${VEDIT_QA_ELABORATION:-}" ]]; then
    fixture="$evidence/elaboration-fixture"
fi
timeout 55s "$probe_dir/import-probe" "$fixture"
