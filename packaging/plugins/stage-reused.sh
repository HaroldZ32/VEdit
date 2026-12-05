#!/usr/bin/env bash
set -euo pipefail

if (( $# != 2 )); then
  echo "Usage: $0 PREVIOUS_PLUGIN_RELEASE EMPTY_STAGE_DIR" >&2
  exit 2
fi
HERE=$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)
source "$HERE/release-assets.sh"
previous=$(realpath -e -- "$1")
stage=$(realpath -e -- "$2")
if [[ ! -d "$previous" || ! -d "$stage" || -n "$(find "$stage" -mindepth 1 -maxdepth 1 -print -quit)" ]]; then
  echo "Expected a previous release and an empty staging directory" >&2
  exit 2
fi

shopt -s nullglob
input=()
for id in scala spinalhdl chisel; do
  matches=("$previous/vedit-$id-"*-linux-x86_64.vepk)
  if (( ${#matches[@]} != 1 )); then
    echo "Expected one previous $id .vepk in $previous" >&2
    exit 1
  fi
  input+=("${matches[0]##*/}")
done
(
  cd -- "$previous"
  for archive in "${input[@]}"; do
    awk -v archive="$archive" '$2 == archive { print; ++matches } END { exit matches != 1 }' \
      SHA256SUMS.plugins | sha256sum --check --strict
  done
)
for archive in "${input[@]}"; do
  tar --extract --xz --file "$previous/$archive" --directory "$stage" \
    --keep-old-files --no-same-owner --no-same-permissions --exclude=scala/libvedit_scala.so
done

# Reuse compatible seed data from the verified release. Catch recipe drift before repacking.
scala="$stage/scala"
lib="$scala/usr/lib/scala"
for tool in java scala-cli sbt metals scala-example; do
  cmp -- "$ROOT/plugins/scala/run-tool.sh" "$scala/bin/$tool"
done
cmp -- "$ROOT/plugins/scala/java.sh" "$lib/jdk/bin/java"
cmp -- "$ROOT/plugins/chisel/firtool.sh" "$stage/chisel/tools/firtool"
install -m 0755 "$ROOT/plugins/scala/build-sbt-extension.sh" "$lib/build-sbt-extension.sh"
install -m 0644 "$ROOT/plugins/scala/prewarm.sh" "$lib/prewarm.sh"
for id in scala spinalhdl chisel; do
  diff -qr -- "$ROOT/plugins/$id/example" "$stage/$id/example"
  if [[ "$id" != scala ]]; then
    cmp -- "$ROOT/plugins/$id/profile.json" "$stage/$id/profile.json"
  fi
  install -m 0644 "$ROOT/plugins/$id/plugin.json" "$stage/$id/plugin.json"
done
build=$(mktemp -d -- "$stage/.scala-peer.XXXXXX")
trap 'rm -rf -- "${build:?}"' EXIT
bash "$ROOT/plugins/scala/build-peer.sh" "$scala" "$build"
test ! -e "$scala/libvedit_scala.so" && test ! -L "$scala/libvedit_scala.so"
for id in scala spinalhdl chisel; do
  printf 'STAGED id=%s bytes=%s\n' "$id" "$(du -sb -- "$stage/$id" | cut -f1)"
done
