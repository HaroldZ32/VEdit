#!/usr/bin/env bash
set -euo pipefail

cd /vedit-build
export HOME=$(mktemp -d /tmp/vedit-review-home.XXXXXXXX)
export XDG_RUNTIME_DIR=$(mktemp -d /tmp/vedit-review-runtime.XXXXXXXX)
export VEDIT_NO_ENV_AUTOCAPTURE=1
export LANG=C.UTF-8
export VEDIT_SLANG=/vedit-build/build/slang/out/slang
export VEDIT_SLANG_SERVER=/vedit-build/packaging/runtime/out/AppDir/bin/slang-server
export VEDIT_VERIBLE_LS=/vedit-build/target/verible-pin/extract/verible-cached/bin/verible-verilog-ls
export VEDIT_SVN_BIN=/review-tools/usr/bin/svn
export VEDIT_SVNADMIN=/review-tools/usr/bin/svnadmin
export PATH="/review-tools/usr/bin:$PATH"
export FONTCONFIG_FILE="$HOME/review-fonts.conf"
printf '%s\n' '<?xml version="1.0"?>' '<!DOCTYPE fontconfig SYSTEM "urn:fontconfig:fonts.dtd">' \
    '<fontconfig><include>/etc/fonts/fonts.conf</include><dir>/vedit-build/packaging/runtime/assets/fonts</dir></fontconfig>' \
    > "$FONTCONFIG_FILE"
fc-match 'Noto Sans Mono CJK SC' family
# Loader registration is container-local. Product children filter LD_LIBRARY_PATH.
printf '%s\n' /review-tools/usr/lib/x86_64-linux-gnu > /etc/ld.so.conf.d/vedit-review-svn.conf
ldconfig -X
for tool in "$VEDIT_SLANG" "$VEDIT_SLANG_SERVER" "$VEDIT_VERIBLE_LS"; do
    "$tool" --version
done
"$VEDIT_SVN_BIN" --version --quiet
"$VEDIT_SVNADMIN" --version --quiet

case "${1:-}" in
    import)
        pattern='^vedit-(filelist-open-e2e|filelist-authority(-[a-z]+)?-e2e|module-tree-(selftest|catalog-test|lane-b-test)|module-closure-e2e|realtime-context-e2e|realtime-depth-switch-e2e|app-ffi-abi-selftest)$'
        exec ctest --test-dir target/qt6-build -j 2 -V -R "$pattern"
        ;;
    full)
        ctest --test-dir target/qt6-build -N
        exec ctest --test-dir target/qt6-build -j 2 --output-on-failure
        ;;
    workbench)
        pattern='(file-compare|editor-area|edit-core-column|workspace-settings|editor-tab-drag|editor-pane-activation|filetree|workspace-project|dock-sizing|module-tree|module-closure|workspace-search)'
        exec ctest --test-dir target/qt6-build -j 2 -V -R "^vedit-$pattern"
        ;;
    *)
        printf '%s\n' 'Usage: run_qt_regressions.sh import|workbench|full' >&2
        exit 2
        ;;
esac
