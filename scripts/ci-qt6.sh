#!/usr/bin/env bash
# Entry points for the fresh hosted jobs in .github/workflows/image.yml.
set -euo pipefail

ROOT=$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)
cd "$ROOT"

version() {
  local workspace_version
  workspace_version=$(python3 -c 'import tomllib; print(tomllib.load(open("Cargo.toml", "rb"))["workspace"]["package"]["version"])')
  if [[ ! "$workspace_version" =~ ^(0|[1-9][0-9]*)\.(0|[1-9][0-9]*)\.(0|[1-9][0-9]*)(-[0-9A-Za-z]+([.-][0-9A-Za-z]+)*)?$ ]]; then
    echo "Invalid release version in Cargo.toml: $workspace_version" >&2
    return 1
  fi
  printf '%s\n' "$workspace_version"
}

rust_gates() {
  # shellcheck source=lib.sh
  source scripts/lib.sh
  load_versions
  run_in_build_container cargo fmt --all -- --check
  run_in_build_container cargo clippy --locked --all-targets \
    -p vd-ffi -p vd-search -p vd-settings -p vd-vcs -- -D warnings
}

qt_image() {
  # shellcheck source=lib-qt.sh
  source scripts/lib-qt.sh
  load_qt_versions
  mkdir -p "$QT_EVIDENCE_DIR"
  build_qt6_image "$QT_EVIDENCE_DIR/image-build.log"
}

prepare_qt_build() {
  local image_console="$ROOT/${VEDIT_CI_LOG_DIR:?}/qt/image-console.log"
  mkdir -p "$(dirname "$image_console")"
  echo "[ci] Qt6 image preparation starts in parallel with Rust $(date -u +%FT%TZ)"
  qt_image > "$image_console" 2>&1 &
  local image_pid=$!
  (
    bash scripts/fetch-verible.sh
    bash scripts/build-qt.sh --rust-only
    rust_gates
    sha256sum target/release/libvd_ffi.a crates/vd-ffi/include/vd_ffi.h
    echo "[ci] Rust services and C ABI finished $(date -u +%FT%TZ)"
  ) &
  local rust_pid=$!

  local image_status=0 rust_status=0
  wait "$image_pid" || image_status=$?
  cat "$image_console"
  echo "[ci] Qt6 image preparation exited $image_status $(date -u +%FT%TZ)"
  wait "$rust_pid" || rust_status=$?
  printf '[ci] Rust services and C ABI exited %s\n' "$rust_status"
  (( image_status == 0 && rust_status == 0 ))
}

qt_test_gates() {
  # shellcheck source=ci/qt-ctest.sh
  source scripts/ci/qt-ctest.sh
  local isolated_log="$QT_EVIDENCE_DIR/33-qt6-ctest-isolated.log"
  mkdir -p "$QT_EVIDENCE_DIR"
  run_qt_ctest_isolated > "$isolated_log" 2>&1 &
  local isolated_pid=$!
  run_in_qt6_container bash scripts/build-qt-in-container.sh --tests-only "$qt_ctest_isolated_pattern" &
  local regular_pid=$!

  local regular_status=0 isolated_status=0
  wait "$regular_pid" || regular_status=$?
  wait "$isolated_pid" || isolated_status=$?
  cat "$isolated_log"
  printf '[ci] Qt6 test process statuses: regular=%s isolated=%s\n' "$regular_status" "$isolated_status"
  (( regular_status == 0 && isolated_status == 0 ))
}

qt_build() {
  qt_image
  run_in_qt6_container bash scripts/build-qt-in-container.sh --no-tests
}

qt_gates() {
  # shellcheck source=lib-qt.sh
  source scripts/lib-qt.sh
  qt_test_gates
  run_in_qt6_container bash build/gates/lrelease.sh
  bash build/gates/docs.sh
  local expected actual
  expected="vedit-app $(version)"
  actual=$(run_in_qt6_container env QT_QPA_PLATFORM=offscreen target/qt6-build/src/app/vedit-app --version)
  if [[ "$actual" != "$expected" ]]; then
    printf 'Expected CLI version %s, got %s\n' "$expected" "$actual" >&2
    return 1
  fi
  printf 'Compiled CLI version %s\n' "$actual"
}

f2_inputs() {
  # shellcheck source=lib-qt.sh
  source scripts/lib-qt.sh
  run_in_qt6_container bash scripts/build-ksh-selfbuild-in-container.sh F2
  tar --zstd -cf "${RUNNER_TEMP:?}/qt6.tar.zst" \
    target/qt6-build/src/app/vedit-app \
    target/qt6-build/src/plugins/vedit-vepk \
    target/qt6-build/src/app/vedit-plugin-exec.bin \
    target/qt6-build/cmake/smoke/vedit-ksh-env-probe \
    target/qt6-build/src/app/translations/vedit_zh_CN.qm \
    target/qt6-build/src/app/translations/qtbase_zh_CN.qm \
    target/ksh-selfbuild/F2/install/lib
}

release_assets() (
  local release_version name path bytes checksums checksum
  release_version=$(version)
  cd -P -- "${1:?release directory required}"
  local packages=(
    "VEdit-$release_version-x86_64.AppImage"
    "VEdit-$release_version-x86_64.run"
    "vedit-$release_version-linux-x86_64.tar.gz"
  )
  case "${2:-base}" in
    base) ;;
    with-plugins)
      local optional_names optional_packages
      optional_names=$(bash "$ROOT/packaging/plugins/release-assets.sh" "$release_version")
      mapfile -t optional_packages <<< "$optional_names"
      packages+=("${optional_packages[@]}")
      ;;
    *) echo "Unknown release asset set: $2" >&2; return 2 ;;
  esac
  shopt -s dotglob nullglob
  local files=(*)
  if (( ${#files[@]} != ${#packages[@]} + 1 )); then
    printf 'Expected exactly %s packages and SHA256SUMS in %s\n' "${#packages[@]}" "$PWD" >&2
    return 1
  fi
  local sizes=()
  for name in "${packages[@]}" SHA256SUMS; do
    path="$PWD/$name"
    if [[ ! -f "$path" || -L "$path" || ! -s "$path" ]]; then
      printf 'Missing, empty or non-regular release asset: %s\n' "$path" >&2
      return 1
    fi
    bytes=$(stat -c '%s' -- "$path")
    if (( bytes >= 2 * 1024 * 1024 * 1024 )); then
      printf 'GitHub release asset is at or above 2 GiB: %s (%s bytes)\n' "$name" "$bytes" >&2
      return 1
    fi
    sizes+=("$bytes")
  done

  checksums=$(sha256sum -- "${packages[@]}")
  diff -u --label expected --label SHA256SUMS <(printf '%s\n' "$checksums") SHA256SUMS >&2
  checksums+=$'\n'$(sha256sum -- SHA256SUMS)
  local i=0
  while read -r checksum name; do
    printf '%s\t%s\tsha256:%s\n' "$name" "${sizes[i]}" "$checksum"
    i=$((i + 1))
  done <<< "$checksums"
)

package() {
  qt_image
  bash scripts/fetch-verible.sh
  run_in_qt6_container bash packaging/runtime/build-vhdl-payload.sh
  # shellcheck source=versions.env
  source scripts/versions.env
  export VEDIT_QT6_BUILD_IMAGE="$QT_BUILD_IMAGE_TAG"
  export VEDIT_CENTOS_PROBE_IMAGE="docker.io/library/centos@$VEDIT_BASE_IMAGE_DIGEST"
  export VEDIT_PACK_EVIDENCE="$ROOT/${VEDIT_CI_LOG_DIR:?}/package"
  export VEDIT_F2_EVIDENCE="$VEDIT_PACK_EVIDENCE"
  export SOURCE_DATE_EPOCH
  SOURCE_DATE_EPOCH=$(git show -s --format=%ct HEAD)
  docker pull "$VEDIT_CENTOS_PROBE_IMAGE"
  df -h "$ROOT" "${RUNNER_TEMP:?}"
  bash packaging/runtime/build.sh
  df -h "$ROOT" "$RUNNER_TEMP"
  # shellcheck source=../build/slang/versions.env
  source build/slang/versions.env
  # shellcheck source=versions-vhdl.env
  source scripts/versions-vhdl.env

  local release_version out appimage extracted manifest_sha256
  release_version=$(version)
  out="$ROOT/packaging/runtime/out"
  appimage="VEdit-$release_version-x86_64.AppImage"
  extracted="$out/centos7-appdir"

  # The production packer extracted these bytes directly from the AppImage.
  # Compare the packaged binaries to their verified build inputs.
  local slang_server slang_server_version
  slang_server=$(bash build/slang-server/build.sh --check)
  cmp "$slang_server" "$extracted/usr/lib/lsp/slang-server"
  slang_server_version=$("$extracted/bin/slang-server" --version)
  [[ "$slang_server_version" == "slang-server version ${SLANG_SERVER_VERSION}+"*-vedit.* ]]
  cmp target/qt6-build/src/app/vedit-app "$extracted/bin/vd-app"
  cmp target/qt6-build/src/plugins/vedit-vepk "$extracted/bin/vedit-vepk"
  cmp target/qt6-build/src/app/vedit-plugin-exec.bin "$extracted/bin/vedit-plugin-exec.bin"
  cmp target/qt6-build/cmake/smoke/vedit-ksh-env-probe "$extracted/bin/vedit-ksh-env-probe"
  cmp target/ksh-selfbuild/F2/install/lib/x86_64-linux-gnu/libKF6SyntaxHighlighting.so.6 \
    "$extracted/lib/libKF6SyntaxHighlighting.so.6"
  cmp target/qt6-build/src/app/translations/vedit_zh_CN.qm "$extracted/bin/translations/vedit_zh_CN.qm"
  cmp target/qt6-build/src/app/translations/qtbase_zh_CN.qm "$extracted/bin/translations/qtbase_zh_CN.qm"

  # Exercise the outer AppImage runtime and the extracted payload on the glibc
  # 2.17 userspace, with the original source fixtures on a read-only mount.
  docker run --rm --network none -v "$out/release/$appimage:/payload:ro" \
    "$VEDIT_CENTOS_PROBE_IMAGE" /payload --appimage-version
  local user_args=()
  if ! docker info --format '{{json .SecurityOptions}}' | grep '"name=rootless"' >/dev/null; then
    user_args=(--user "$(id -u):$(id -g)")
  fi
  docker run --rm --network none "${user_args[@]}" \
    -e HOME=/tmp -e LANG=C.UTF-8 -e QT_QPA_PLATFORM=offscreen \
    -v "$extracted:/app:ro" -v "$ROOT:/source:ro" \
    "$VEDIT_CENTOS_PROBE_IMAGE" bash -euc '
      run_version() {
        local want=$1 output
        shift
        output=$("$@" 2>&1)
        printf "%s\n" "$output"
        [[ "$output" == *"$want"* ]]
      }
      test "$(getconf GNU_LIBC_VERSION)" = "glibc 2.17"
      test "$(/app/AppRun --version)" = "vedit-app $1"
      /app/bin/vedit-plugin-exec -- /app/bin/vedit-vepk --help
      /app/AppRun --vepk --help
      /app/AppRun --selfcheck-ffi /source/crates/vd-ffi/tests/fixtures/project
      run_version "slang version $2" /app/bin/slang --version
      test "$(/app/bin/slang-server --version)" = "$3"
      printf "%s\n" "$3"
      run_version "built at $4" /app/bin/verible-verilog-ls --version
      run_version "diff (GNU diffutils) $5" /app/usr/lib/vedit/file-compare/diff --version
      run_version "vhdl_ls $6" /app/bin/vhdl_ls --version
      run_version "GHDL $7" /app/bin/ghdl --version
      run_version "$8" /app/bin/vsg --version
    ' _ "$release_version" "$SLANG_VERSION" "$slang_server_version" "$VERIBLE_VERSION" \
      "$DIFFUTILS_VERSION" "$VHDL_LS_VERSION" "$GHDL_VERSION" "$VSG_VERSION" \
      2>&1 | tee "$VEDIT_PACK_EVIDENCE/80-delivered-tools.log"

  release_assets "$out/release" | tee "$VEDIT_PACK_EVIDENCE/81-release-assets.tsv"
  manifest_sha256=$(sha256sum "$out/release/SHA256SUMS" | cut -d' ' -f1)
  printf 'version=%s\nmanifest-sha256=%s\n' "$release_version" "$manifest_sha256" >> "${GITHUB_OUTPUT:?}"
}

case "${1:-}" in
  version) version ;;
  rust-gates) rust_gates ;;
  prepare-qt) prepare_qt_build ;;
  qt-build) qt_build ;;
  qt-tests) qt_gates ;;
  qt) qt_build; qt_gates ;;
  f2) f2_inputs ;;
  package) package ;;
  release-assets) release_assets "${2:-}" "${3:-}" ;;
  *) echo 'Usage: bash scripts/ci-qt6.sh {version|rust-gates|prepare-qt|qt|qt-build|qt-tests|f2|package|release-assets DIR [with-plugins]}' >&2; exit 2 ;;
esac
