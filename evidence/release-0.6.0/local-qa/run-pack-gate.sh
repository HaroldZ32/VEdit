#!/usr/bin/env bash
set -euo pipefail

candidate=${1:?expected candidate commit}
test "$(git rev-parse HEAD)" = "$candidate"
version=$(bash scripts/ci-qt6.sh version)
export SOURCE_DATE_EPOCH=$(git show -s --format=%ct HEAD)
export VEDIT_CI_LOG_DIR=${VEDIT_CI_LOG_DIR:-target/ci-logs}
export VEDIT_QT6_BUILD_JOBS=${VEDIT_QT6_BUILD_JOBS:-2}
export VEDIT_QT6_BUILD_IMAGE=sha256:21b17947963ee00e16e71fcdd20b4bbb051ab9ad28b988035b12262d8263790b
source scripts/versions.env
export VEDIT_CENTOS_PROBE_IMAGE="$VEDIT_BASE_IMAGE@$VEDIT_BASE_IMAGE_DIGEST"
export VEDIT_PACK_EVIDENCE="$PWD/$VEDIT_CI_LOG_DIR/package"
export VEDIT_F2_EVIDENCE="$VEDIT_PACK_EVIDENCE"
mkdir -p "$VEDIT_PACK_EVIDENCE"
printf 'candidate=%s\nversion=%s\nepoch=%s\n' "$candidate" "$version" "$SOURCE_DATE_EPOCH"

f2_source=11bfd39693e8b56c12d7114ca0bfaa430cbb8fd9
git diff --exit-code "$f2_source" "$candidate" -- scripts/versions-ksh.env scripts/versions-qt.env \
  scripts/docker scripts/build-ksh-selfbuild.sh scripts/build-ksh-selfbuild-in-container.sh cmake/smoke resources/syntax
f2_lib=target/ksh-selfbuild/F2/install/lib/x86_64-linux-gnu/libKF6SyntaxHighlighting.so.6
printf '%s  %s\n' aac288a16e508d529e9ae275daf4e3766fe4309a68c2b93ed16083d252785fa6 "$f2_lib" | sha256sum --check --strict
printf 'Reused verified F2 input built from unchanged pins and source at %s\n' "$f2_source"
for path in packaging/runtime/out packaging/runtime/out/AppDir packaging/runtime/out/centos7-appdir; do
  test "$(realpath -m -- "$path")" = "$PWD/$path"
done
bash packaging/runtime/build.sh
out="$PWD/packaging/runtime/out"
( cd "$out/release" && sha256sum --check --strict SHA256SUMS )
bash scripts/ci-qt6.sh release-assets "$out/release" | tee "$VEDIT_PACK_EVIDENCE/81-release-assets.tsv"
extracted="$out/centos7-appdir"
appimage="$out/release/VEdit-$version-x86_64.AppImage"
cmp target/qt6-build/src/app/vedit-app "$extracted/bin/vd-app"
cmp target/qt6-build/cmake/smoke/vedit-ksh-env-probe "$extracted/bin/vedit-ksh-env-probe"
cmp target/ksh-selfbuild/F2/install/lib/x86_64-linux-gnu/libKF6SyntaxHighlighting.so.6 "$extracted/lib/libKF6SyntaxHighlighting.so.6"
for qm in vedit_zh_CN.qm qtbase_zh_CN.qm; do
  cmp "target/qt6-build/src/app/translations/$qm" "$extracted/bin/translations/$qm"
done
printf 'AppImage app, probe, private library and translations match candidate build\n'

mkdir -p "$VEDIT_PACK_EVIDENCE/extract-home" "$VEDIT_PACK_EVIDENCE/extract-tmp"
timeout 300 env -i PATH=/usr/bin:/bin HOME="$VEDIT_PACK_EVIDENCE/extract-home" \
  TMPDIR="$VEDIT_PACK_EVIDENCE/extract-tmp" LANG=C.UTF-8 QT_QPA_PLATFORM=offscreen \
  VEDIT_NO_ENV_AUTOCAPTURE=1 VEDIT_STARTUP_TRACE=1 \
  "$appimage" --appimage-extract-and-run --no-session-restore --hold 500 \
  > "$VEDIT_PACK_EVIDENCE/82-appimage-extract-and-run.log" 2>&1
grep -F 'launch-ready' "$VEDIT_PACK_EVIDENCE/82-appimage-extract-and-run.log"

docker run --pull=never --rm --network none -v "$PWD:/vedit-build:ro" -w /vedit-build \
  -e HOME=/tmp -e LANG=C.UTF-8 -e QT_QPA_PLATFORM=offscreen \
  -e VEDIT_NO_ENV_AUTOCAPTURE=1 -e VEDIT_STARTUP_TRACE=1 \
  "$VEDIT_QT6_BUILD_IMAGE" bash -euc '
    tools=/vedit-build/target/qa-svn/stage/usr
    printf "%s\n" "$tools/lib/x86_64-linux-gnu" >/etc/ld.so.conf.d/vedit-test-svn.conf
    ldconfig -X
    export PATH="$tools/bin:$PATH"
    export VEDIT_GIT=/usr/bin/git VEDIT_SVN="$tools/bin/svn"
    git --version
    svn --version --quiet
    packaging/runtime/out/centos7-appdir/AppRun --no-session-restore --hold 500
  ' > "$VEDIT_PACK_EVIDENCE/83-host-git-svn.log" 2>&1
grep -F 'launch-ready' "$VEDIT_PACK_EVIDENCE/83-host-git-svn.log"
grep -E 'VCS-TOOLCHAIN git=/usr/bin/git version=.+ svn=.+/svn version=1[.]14[.]5 ' "$VEDIT_PACK_EVIDENCE/83-host-git-svn.log"

docker run --pull=never --rm --network none -v "$appimage:/payload:ro" "$VEDIT_CENTOS_PROBE_IMAGE" /payload --appimage-version
source build/slang/versions.env
source scripts/versions-vhdl.env
source scripts/versions-scala.env
docker run --pull=never --rm --network none \
  -v "$extracted:/app:ro" -v "$PWD:/source:ro" \
  -e HOME=/tmp -e LANG=C.UTF-8 -e QT_QPA_PLATFORM=offscreen -e VEDIT_NO_ENV_AUTOCAPTURE=1 \
  "$VEDIT_CENTOS_PROBE_IMAGE" bash -euc '
    run_version() {
      local expected=$1 actual
      shift
      actual=$("$@" 2>&1)
      printf "%s\n" "$actual"
      [[ "$actual" == *"$expected"* ]]
    }
    test "$(getconf GNU_LIBC_VERSION)" = "glibc 2.17"
    getconf GNU_LIBC_VERSION
    uname -r
    test "$(/app/AppRun --version)" = "vedit-app $1"
    /app/AppRun --version
    /app/AppRun --selfcheck-ffi /source/crates/vd-ffi/tests/fixtures/project
    run_version "slang version $2" /app/bin/slang --version
    run_version "slang-server version $3" /app/bin/slang-server --version
    run_version "built at $4" /app/bin/verible-verilog-ls --version
    run_version "diff (GNU diffutils) $5" /app/usr/lib/vedit/file-compare/diff --version
    run_version "vhdl_ls $6" /app/bin/vhdl_ls --version
    run_version "GHDL $7" /app/bin/ghdl --version
    run_version "$8" /app/bin/vsg --version
    run_version "$9" /app/bin/scala-cli version --offline
    run_version "${10}" /app/bin/java -version
    timeout 300 /app/bin/scala-example spinalhdl
    timeout 300 /app/bin/scala-example chisel
  ' _ "$version" "$SLANG_VERSION" "$SLANG_SERVER_VERSION" "$VERIBLE_VERSION" "$DIFFUTILS_VERSION" \
    "$VHDL_LS_VERSION" "$GHDL_VERSION" "$VSG_VERSION" "$SCALA_CLI_VERSION" "${SCALA_JDK_VERSION%_*}" \
    2>&1 | tee "$VEDIT_PACK_EVIDENCE/80-delivered-tools.log"
