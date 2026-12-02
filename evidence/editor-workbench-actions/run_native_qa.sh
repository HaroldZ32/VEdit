#!/usr/bin/env bash
set -euo pipefail

cd /vedit-build
captures=${VEDIT_QA_CAPTURES:-/review-captures}
build=/vedit-build/target/qt6-build
mkdir -p "$captures"
export HOME=$(mktemp -d /tmp/vedit-native-home.XXXXXXXX)
export XDG_RUNTIME_DIR=$(mktemp -d /tmp/vedit-native-runtime.XXXXXXXX)
export QT_QPA_PLATFORM=xcb
export QT_OPENGL=software
export LIBGL_ALWAYS_SOFTWARE=1
export VEDIT_NO_ENV_AUTOCAPTURE=1
export VEDIT_SLANG=/vedit-build/build/slang/out/slang
export VEDIT_SLANG_SERVER=/vedit-build/packaging/runtime/out/AppDir/bin/slang-server
export VEDIT_VERIBLE_LS=/vedit-build/target/verible-pin/extract/verible-cached/bin/verible-verilog-ls
export LANG=C.UTF-8
export DISPLAY=:91
export FONTCONFIG_FILE="$HOME/review-fonts.conf"
printf '%s\n' '<?xml version="1.0"?>' '<!DOCTYPE fontconfig SYSTEM "urn:fontconfig:fonts.dtd">' \
    '<fontconfig><include>/etc/fonts/fonts.conf</include><dir>/vedit-build/packaging/runtime/assets/fonts</dir></fontconfig>' \
    > "$FONTCONFIG_FILE"
fc-match 'Noto Sans Mono CJK SC' family
if [[ -x /review-tools/usr/bin/svnadmin ]]; then
    export VEDIT_SVN_BIN=/review-tools/usr/bin/svn
    export VEDIT_SVNADMIN=/review-tools/usr/bin/svnadmin
    export PATH="/review-tools/usr/bin:$PATH"
    printf '%s\n' /review-tools/usr/lib/x86_64-linux-gnu > /etc/ld.so.conf.d/vedit-review-svn.conf
    ldconfig -X
fi
Xvfb "$DISPLAY" -screen 0 1600x1000x24 -nolisten tcp -ac &
server_pid=$!
trap 'kill "$server_pid" 2>/dev/null || true' EXIT
for _ in {1..50}; do
    [[ -S /tmp/.X11-unix/X91 ]] && break
    sleep 0.1
done
test -S /tmp/.X11-unix/X91

run_case() {
    local name=$1
    shift
    local status=0
    timeout 120s "$@" > "$captures/$name.log" 2>&1 || status=$?
    printf 'NATIVE %s exit=%s\n' "$name" "$status"
    return "$status"
}

result=0
VEDIT_COMPARE_ALIGNMENT_SCREENSHOT="$captures/compare-alignment.png" \
VEDIT_COMPARE_SCREENSHOT="$captures/compare.png" \
VEDIT_COMPARE_SVN_SCREENSHOT="$captures/compare-svn.png" \
    run_case compare "$build/src/app/vedit-file-compare-selftest" || result=1
run_case editor-area "$build/src/app/vedit-editor-area-selftest" || result=1
run_case dock-sizing "$build/src/app/vedit-dock-sizing-selftest" || result=1
if [[ -x "$build/src/app/workspace-lane-module_tree/vedit-module-tree-catalog-test" ]]; then
    run_case module-catalog "$build/src/app/workspace-lane-module_tree/vedit-module-tree-catalog-test" \
        /vedit-build/src/workspace/module_tree/fixtures/ux-batch-2 "$VEDIT_SLANG" "$captures/module-catalog.png" || result=1
fi
if [[ -x "$build/src/app/workspace-lane-settings/vedit-workspace-settings-selftest" ]]; then
    run_case settings "$build/src/app/workspace-lane-settings/vedit-workspace-settings-selftest" \
        --selfcheck --screenshot "$captures/settings" || result=1
fi
if [[ -x "$build/src/app/vedit-app" ]]; then
    QT_QPA_PLATFORM=offscreen run_case application-offscreen "$build/src/app/vedit-app" \
        --selfcheck --state-dir "$HOME/application-state" || result=1
fi
run_case xcb-smoke "$build/cmake/smoke/vedit-m0-smoke" || result=1
exit "$result"
