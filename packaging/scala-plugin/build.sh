#!/usr/bin/env bash
set -euo pipefail

if [ "$#" -ne 4 ]; then
  echo "Usage: $0 <Scala module directory> <prewarmed payload> <output directory> <release version>" >&2
  exit 2
fi
HERE=$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)
ROOT=$(cd "$HERE/../.." && pwd)
MODULE=$(realpath -e -- "$1")
PAYLOAD=$(realpath -e -- "$2")
OUT=$(realpath -e -- "$3")
VERSION=$4
if [[ ! "$VERSION" =~ ^[0-9]+\.[0-9]+\.[0-9]+(-[0-9A-Za-z]+([.-][0-9A-Za-z]+)*)?$ ]]; then
  echo "ERROR: invalid release version: $VERSION" >&2
  exit 2
fi
ARCHIVE="vedit-scala-plugin-$VERSION-linux-x86_64.tar.gz"
SOURCE_DATE_EPOCH=${SOURCE_DATE_EPOCH:-$(git -C "$ROOT" show -s --format=%ct HEAD)}
exec {release_lock}<"$OUT"
flock -n "$release_lock" || { echo "ERROR: Scala package output is busy: $OUT" >&2; exit 1; }

. "$ROOT/scripts/versions-scala.env"
for required in jdk/bin/java jdk/lib/server/libjvm.so scala-cli/scala-cli sbt/bin/sbt cs/cs \
                sbt-home/boot scala-cli-cache/.scala3-prewarmed coursier-cache \
                examples/{spinalhdl,chisel}/build.sbt prewarm-homes/{spinalhdl,chisel}/boot \
                prewarm-homes/chisel/firtool-cache PAYLOAD.env METALS-PAYLOAD.txt PREWARM-SCALA.txt \
                licenses/{temurin-GPL-2.0,temurin-Classpath-Exception,scala-cli-Apache-2.0,sbt-Apache-2.0,coursier-Apache-2.0,metals-Apache-2.0,bloop-Apache-2.0,scala-Apache-2.0}.txt; do
  test -e "$PAYLOAD/$required" || { echo "ERROR: Scala payload missing $required" >&2; exit 1; }
done
for pin in SCALA_JDK_SHA256 SCALA_CLI_SHA256 SBT_SHA256 CS_SHA256 METALS_COORD BLOOP_COORD MTAGS_MAIN_COORD MTAGS_LEGACY_COORD; do
  grep -Fxq "$pin=${!pin}" "$PAYLOAD/PAYLOAD.env" || {
    echo "ERROR: Scala payload does not match pinned $pin" >&2; exit 1; }
done
for compiler in "spinalhdl:$SPINALHDL_SCALA_VERSION" "chisel:$CHISEL_SCALA_VERSION"; do
  profile=${compiler%:*}
  want=${compiler#*:}
  compilers=$(find "$PAYLOAD/prewarm-homes/$profile" -name 'scala-compiler-2.13.*.jar' -printf '%f\n' | LC_ALL=C sort -u)
  test "$compilers" = "scala-compiler-$want.jar" || {
    echo "ERROR: unexpected compilers in $profile cache: $compilers" >&2; exit 1; }
done
for needle in "mtags_$SCALA_LEGACY_VERSION" "mtags_$SCALA_MAIN_VERSION" bloop-frontend; do
  test -n "$(find "$PAYLOAD/coursier-cache" -name "*$needle*.jar" -print -quit)" || {
    echo "ERROR: Scala payload missing $needle from the Metals cache" >&2; exit 1; }
done

python3 - "$MODULE/plugin.json" <<'PY'
import json
import sys
from pathlib import Path

manifest = json.loads(Path(sys.argv[1]).read_text(encoding="utf-8"))
if not isinstance(manifest, dict):
    sys.exit("ERROR: expected a Scala module manifest object")
name = manifest.get("name")
if (
    manifest.get("id") != "scala"
    or manifest.get("library") != "libvedit_scala.so"
    or type(manifest.get("abi")) is not int
    or manifest["abi"] != 1
    or not isinstance(name, str)
    or not name.strip()
):
    sys.exit("ERROR: inconsistent Scala module manifest")
PY
LC_ALL=C readelf -h "$MODULE/libvedit_scala.so" | grep -E 'Machine:[[:space:]]+Advanced Micro Devices X86-64'
readelf --dyn-syms --wide "$MODULE/libvedit_scala.so" | awk '
  $4 == "FUNC" && $5 == "GLOBAL" && $7 != "UND" && $8 == "vedit_plugin_query_v1" { found=1 }
  END { exit !found }
'

WORK=$(mktemp -d "${TMPDIR:-/tmp}/vedit-scala-package.XXXXXX")
STAGE=$(mktemp -d "$OUT/.scala-release.XXXXXX")
trap 'rm -rf -- "$WORK" "$STAGE"' EXIT
PLUGIN="$WORK/scala"
LIB="$PLUGIN/usr/lib/scala"
mkdir -p "$LIB" "$PLUGIN/bin" "$PLUGIN/licenses"
install -m 0644 "$MODULE/plugin.json" "$MODULE/libvedit_scala.so" "$PLUGIN/"
install -m 0644 "$ROOT/LICENSE" "$HERE/NOTICE.txt" "$PLUGIN/"
install -m 0644 "$PAYLOAD/licenses/"*.txt "$PLUGIN/licenses/"
install -m 0644 "$PAYLOAD/"{PAYLOAD.env,METALS-PAYLOAD.txt,PREWARM-SCALA.txt} "$LIB/"
install -m 0644 "$HERE/../runtime/assets/licenses/Apache-2.0.txt" "$PLUGIN/licenses/Apache-2.0.txt"
JDK_TAG="jdk-${SCALA_JDK_VERSION/_/+}"
printf 'Temurin source tag %s\nBinary: %s\nSource: https://github.com/adoptium/jdk21u/tree/%s\n' \
  "$JDK_TAG" "$SCALA_JDK_URL" "$JDK_TAG" > "$PLUGIN/licenses/Temurin-sources.txt"
printf '%s-%s\n' "$VERSION" "$(sha256sum "$LIB/PAYLOAD.env" | cut -c1-16)" > "$LIB/cache-key"
printf '%s\n' "$METALS_COORD" > "$LIB/metals-coordinate"

cp -a -- "$PAYLOAD/"{jdk,scala-cli,sbt,cs,sbt-home,scala-cli-cache,coursier-cache,examples,prewarm-homes} "$LIB/"
# Scratch from prewarming is excluded even when packaging from a reused cache.
for example in "$LIB/examples/"*; do
  rm -rf -- "$example/target" "$example/rtl" "$example/project/target" "$example/project/project"
done
rm -rf -- "$LIB/jdk/jmods" "$LIB/jdk/lib/src.zip" "$LIB/jdk/man"
chmod -R a+rX "$PLUGIN"
for tool in java scala-cli sbt metals scala-example; do
  install -m 0755 "$HERE/run-tool.sh" "$PLUGIN/bin/$tool"
done

LC_ALL=C tar --sort=name --owner=0 --group=0 --numeric-owner --mtime="@$SOURCE_DATE_EPOCH" \
  -C "$WORK" -cf - scala | gzip -n -1 > "$STAGE/$ARCHIVE"
BYTES=$(stat -c%s "$STAGE/$ARCHIVE")
if (( BYTES >= 2 * 1024 * 1024 * 1024 )); then
  echo "ERROR: Scala archive exceeds the GitHub release asset size limit ($BYTES bytes)" >&2
  exit 1
fi
(cd "$STAGE" && sha256sum -- "$ARCHIVE" > SHA256SUMS)
mv -Tf -- "$STAGE/$ARCHIVE" "$OUT/$ARCHIVE"
mv -Tf -- "$STAGE/SHA256SUMS" "$OUT/SHA256SUMS"
printf 'PACKAGE %s %s bytes\n' "$OUT/$ARCHIVE" "$BYTES"
