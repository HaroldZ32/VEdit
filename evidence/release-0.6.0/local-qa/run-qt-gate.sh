#!/usr/bin/env bash
set -euo pipefail

candidate=${1:?expected candidate commit}
test "$(git rev-parse HEAD)" = "$candidate"
export SOURCE_DATE_EPOCH=$(git show -s --format=%ct HEAD)
export VEDIT_CI_LOG_DIR=${VEDIT_CI_LOG_DIR:-target/ci-logs}
export VEDIT_QT6_BUILD_JOBS=${VEDIT_QT6_BUILD_JOBS:-2}
qt=sha256:21b17947963ee00e16e71fcdd20b4bbb051ab9ad28b988035b12262d8263790b

docker run --pull=never --rm --network none -v "$PWD:/vedit-build" -w /vedit-build \
  -v /usr/share/fonts/opentype/noto:/usr/local/share/fonts/qa-noto:ro \
  -e HOME=/tmp -e LANG=C.UTF-8 -e XDG_RUNTIME_DIR=/tmp/xdg-vedit-qa \
  -e GIT_OPTIONAL_LOCKS=0 -e VEDIT_NO_ENV_AUTOCAPTURE=1 \
  -e SOURCE_DATE_EPOCH -e VEDIT_CI_LOG_DIR -e VEDIT_QT6_BUILD_JOBS \
  "$qt" bash -euc '
    test "$(git rev-parse HEAD)" = "$1"
    printf "candidate=%s\n" "$1"
    tools=/vedit-build/target/qa-svn/stage/usr
    printf "%s\n" "$tools/lib/x86_64-linux-gnu" >/etc/ld.so.conf.d/vedit-test-svn.conf
    ldconfig -X
    export VEDIT_SVN_BIN="$tools/bin/svn" VEDIT_SVNADMIN="$tools/bin/svnadmin"
    export VEDIT_SLANG=/vedit-build/build/slang/out/slang
    export VEDIT_SLANG_SERVER=/vedit-build/build/slang/out/slang-server
    export PATH="$tools/bin:/vedit-build/build/slang/out:/vedit-build/.mpd/recon/verible/bin:$PATH"
    test "$(svn --version --quiet)" = 1.14.5
    test "$(svnadmin --version --quiet)" = 1.14.5
    svn --version --quiet
    svnadmin --version --quiet
    "$VEDIT_SLANG_SERVER" --version
    bash scripts/build-qt-in-container.sh --tests
    bash build/gates/lrelease.sh
    app=target/qt6-build/src/app/vedit-app
    expected="vedit-app $(bash scripts/ci-qt6.sh version)"
    actual=$(QT_QPA_PLATFORM=offscreen "$app" --version)
    test "$actual" = "$expected"
    printf "CLI version=%s\n" "$actual"
    python3 -c "from pathlib import Path; import sys; data = Path(sys.argv[2]).read_bytes(); assert any(sys.argv[1].encode(enc) in data for enc in (\"ascii\", \"utf-16le\"))" "$1" "$app"
    printf "Embedded candidate=%s\n" "$1"
    sha256sum "$app" target/release/libvd_ffi.a
    QT_QPA_PLATFORM=offscreen "$app" --selfcheck-ffi crates/vd-ffi/tests/fixtures/project
  ' _ "$candidate"
