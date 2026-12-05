#!/usr/bin/env bash
set -euo pipefail

if [ "$#" -ne 2 ]; then
  echo "Usage: $0 <Scala archive> <base AppDir>" >&2
  exit 2
fi
HERE=$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)
ARCHIVE=$(realpath -e -- "$1")
APPDIR=$(realpath -e -- "$2")
IMAGE=${VEDIT_CENTOS_PROBE_IMAGE:-docker.io/library/centos@sha256:be65f488b7764ad3638f236b7b515b3678369a5124c47b8d32916d6487418ea4}
. "$HERE/../../scripts/versions-scala.env"
WORK=$(mktemp -d "${TMPDIR:-/tmp}/vedit-verify-scala.XXXXXX")
trap 'rm -rf -- "$WORK"' EXIT

(
  cd "$(dirname "$ARCHIVE")"
  exec {release_lock}<.
  flock -s "$release_lock"
  test "$(cut -c67- SHA256SUMS)" = "$(basename "$ARCHIVE")"
  sha256sum --check --strict SHA256SUMS
  mkdir -p "$WORK/xdg/vedit/plugins"
  tar --no-same-owner -xzf "$ARCHIVE" -C "$WORK/xdg/vedit/plugins"
)
PLUGIN="$WORK/xdg/vedit/plugins/scala"
for path in plugin.json libvedit_scala.so LICENSE NOTICE.txt licenses/Temurin-sources.txt; do
  test -s "$PLUGIN/$path"
done
for tool in java scala-cli sbt metals scala-example; do
  test -x "$PLUGIN/bin/$tool"
done

# Exercise the actual base launcher and user-data discovery with read-only
# app and plugin mounts. The container supplies only its baseline OS tools.
user_args=()
if ! docker info --format '{{json .SecurityOptions}}' | grep '"name=rootless"' >/dev/null; then
  user_args=(--user "$(id -u):$(id -g)")
fi
docker run --rm -i --network none "${user_args[@]}" -e LANG=C.UTF-8 \
  -v "$APPDIR:/app:ro" -v "$WORK/xdg:/data:ro" \
  "$IMAGE" bash -s -- /app /data "${SCALA_JDK_VERSION%_*}" "$SCALA_CLI_VERSION" < "$HERE/check-installed.sh"
