#!/usr/bin/env bash
set -euo pipefail

here=$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")" && pwd -P)
source "$here/versions.env"
payload= out= cache= packer=
while [ "$#" -gt 0 ]; do
  case "$1" in
    --payload) payload=$(realpath -e -- "${2:?}") ;;
    --out) out=$(realpath -m -- "${2:?}") ;;
    --cache) cache=$(realpath -m -- "${2:?}") ;;
    --vepk) packer=$(realpath -e -- "${2:?}") ;;
    *) echo "Unknown Scala build option: $1" >&2; exit 2 ;;
  esac
  shift 2
done
if [[ -z "$out" || "$out" == / ]]; then
  echo "Usage: $0 --out <directory> [--cache <downloads>] [--payload <existing seed>] [--vepk <installer>]" >&2
  exit 2
fi
mkdir -p -- "$out"
if [[ -e "$out/scala" || -L "$out/scala" ]]; then
  echo "Scala output already exists: $out/scala" >&2
  exit 1
fi
scratch=$(mktemp -d -- "$out/.scala.XXXXXX")
trap 'rm -rf -- "${scratch:?}"' EXIT
plugin="$scratch/scala"
mkdir -p -- "$plugin"
bash "$here/build-peer.sh" "$plugin" "$scratch/peer"
if [ -z "$payload" ]; then
  payload="$scratch/payload"
  bash "$here/build-payload.sh" "$payload" "${cache:-"$out/.scala-downloads"}"
fi
for pin in SCALA_JDK_SHA256 SCALA_CLI_SHA256 SBT_SHA256 CS_SHA256 METALS_COORD BLOOP_COORD MTAGS_MAIN_COORD MTAGS_LEGACY_COORD; do
  grep -Fxq "$pin=${!pin}" "$payload/PAYLOAD.env" || {
    echo "Scala seed does not match pinned $pin" >&2; exit 1;
  }
done
for file in jdk/bin/java jdk/lib/server/libjvm.so scala-cli/scala-cli sbt/bin/sbt cs/cs sbt-home/boot scala-cli-cache/.scala3-prewarmed coursier-cache; do
  test -e "$payload/$file" || { echo "Scala seed lacks $file" >&2; exit 1; }
done
lib="$plugin/usr/lib/scala"
mkdir -p -- "$plugin/licenses"
install -m 0644 "$here/plugin.json" "$here/LICENSE" "$here/NOTICE.txt" "$plugin/"
install -m 0644 "$payload/licenses/"*.txt "$here/licenses/Apache-2.0.txt" "$plugin/licenses/"
install -m 0644 "$payload/"{PAYLOAD.env,METALS-PAYLOAD.txt,SOURCES.txt} "$lib/"
printf '%s\n' "$METALS_COORD" > "$lib/metals-coordinate"
repository=$(sed -n 's/^MAVEN_REPOSITORY=//p' "$payload/PAYLOAD.env")
# Seeds predating repository metadata used repo1 in their URL-keyed caches.
printf '%s\n' "${repository:-https://repo1.maven.org/maven2}" > "$lib/maven-repository"
cp -a --reflink=auto -- "$payload/"{jdk,scala-cli,sbt,cs,sbt-home,scala-cli-cache,coursier-cache} "$lib/"
find "$lib" -type f \( -name '*.log' -o -name '*.lock' -o -name 'sbt.boot.lock' \) -delete
contamination=$(find "$lib" -type f \( -iname '*spinalhdl*' -o -iname 'chisel*.jar' -o -iname '*firtool*' \) -print -quit)
if [ -n "$contamination" ]; then
  echo "Scala base seed contains an HDL artifact: $contamination" >&2
  exit 1
fi
mv -- "$lib/jdk/bin/java" "$lib/jdk/bin/java.bin"
install -m 0755 "$here/java.sh" "$lib/jdk/bin/java"
for tool in java scala-cli sbt metals scala-example; do
  install -m 0755 "$here/run-tool.sh" "$plugin/bin/$tool"
done
install -m 0755 "$here/build-sbt-extension.sh" "$lib/build-sbt-extension.sh"
install -m 0644 "$here/prewarm.sh" "$lib/prewarm.sh"
install -m 0644 "$here/third_party/picojson/LICENSE" "$plugin/licenses/PicoJSON-BSD-2-Clause.txt"
cp -a -- "$here/example" "$plugin/example"
printf '1.0.0-%s\n' "$(sha256sum "$lib/PAYLOAD.env" "$here/run-tool.sh" | awk '{print $1}' | sha256sum | cut -c1-16)" > "$lib/cache-key"
chmod -R a+rX -- "$plugin"
if [ -n "$packer" ]; then
  "$packer" pack "$plugin" "$out/scala.vepk"
fi
mv -T -- "$plugin" "$out/scala"
printf 'STAGED id=scala root=%s bytes=%s\n' "$out/scala" "$(du -sb "$out/scala" | cut -f1)"
