#!/usr/bin/env bash
# Sourced by the hosted Qt job after building its CTest inventory.

qt_ctest_isolated_pattern='^(vedit-project-lint-e2e|vedit-workspace-vcs-selftest)$'

run_qt_ctest_isolated() {
  local build=/vedit-build/target/qt6-build uid=0 gid=0
  local user_args=()
  if ! docker info --format '{{json .SecurityOptions}}' | grep '"name=rootless"' >/dev/null; then
    uid=$(id -u)
    gid=$(id -g)
    user_args=(--user "$uid:$gid")
  fi

  # CTest writes its own state and the tests set their XDG runtime paths in
  # CMake. Give this container private mounts at those exact paths and keep
  # the checkout, fixtures and executables read-only. Its HOME and /tmp are
  # private to the container, as is the loopback used by the VCS test.
  mkdir -p "$QT_BUILD_DIR"/{Testing,xdg-runtime-diagnostics,xdg-runtime-vcs}
  docker run --rm "${user_args[@]}" \
    --mount "type=bind,src=$ROOT,dst=/vedit-build,readonly" \
    --tmpfs "$build/Testing:mode=1777" \
    --tmpfs "$build/xdg-runtime-diagnostics:uid=$uid,gid=$gid,mode=0700" \
    --tmpfs "$build/xdg-runtime-vcs:uid=$uid,gid=$gid,mode=0700" \
    -e HOME=/tmp -e LANG=C.UTF-8 -w /vedit-build \
    "$QT_BUILD_IMAGE_TAG" ctest --test-dir "$build" --parallel 1 \
      --no-tests=error --output-on-failure --tests-regex "$qt_ctest_isolated_pattern"
}
