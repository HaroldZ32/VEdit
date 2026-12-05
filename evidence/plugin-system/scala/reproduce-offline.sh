#!/usr/bin/env bash
set -euo pipefail

if [ "$#" -ne 2 ]; then
  printf 'Usage: bash %s <prewarmed Scala payload> <cached Docker image>\n' "$0" >&2
  exit 2
fi

here=$(cd "$(dirname -- "${BASH_SOURCE[0]}")" && pwd -P)
root=$(cd "$here/../../.." && pwd -P)
payload=$(realpath -e -- "$1")
image=$2
mkdir -p "$root/target"
work=$(mktemp -d "$root/target/scala-offline.XXXXXX")
plugin="$work/scala"

cmake -S "$root/plugins/scala" -B "$work/build" -DCMAKE_BUILD_TYPE=Release
cmake --build "$work/build" --target vedit_scala
c++ -std=c++20 -Wall -Wextra -Wpedantic -Werror -I "$root/include" \
  "$here/offline-probe.cpp" -ldl -o "$work/probe"

mkdir -p "$plugin/bin" "$plugin/usr/lib/scala" "$work/missing" \
  "$work/cli project/src" "$work/sbt project/project" "$work/sbt project/src/main/scala" \
  "$work/empty/.git"
install -m 0644 "$work/build/"{plugin.json,libvedit_scala.so} "$plugin/"
install -m 0644 "$work/build/libvedit_scala.so" "$work/missing/"
for tool in scala-cli sbt; do
  install -m 0755 "$root/packaging/scala-plugin/run-tool.sh" "$plugin/bin/$tool"
done
printf '%s\n' t4-smoke > "$plugin/usr/lib/scala/cache-key"
printf '%s\n' '//> using scala 2.13.18' \
  'object Hello { def main(args: Array[String]): Unit = println("VEDIT_CLI_OFFLINE_OK") }' \
  > "$work/cli project/src/Hello.scala"
printf '%s\n' 'scalaVersion := "2.13.18"' > "$work/sbt project/build.sbt"
printf '%s\n' 'sbt.version=1.13.1' > "$work/sbt project/project/build.properties"
printf '%s\n' '//> using scala 2.13.18' > "$work/sbt project/project.scala"
printf '%s\n' 'object Hello { def main(args: Array[String]): Unit = println("VEDIT_SBT_OFFLINE_OK") }' \
  > "$work/sbt project/src/main/scala/Hello.scala"
printf '%s\n' 'object Hidden' > "$work/empty/.git/Hidden.scala"

mounts=()
for component in jdk scala-cli scala-cli-cache sbt sbt-home; do
  test -d "$payload/$component"
  mkdir -p "$plugin/usr/lib/scala/$component"
  mounts+=(-v "$payload/$component:/probe/scala/usr/lib/scala/$component:ro")
done
user_args=()
if ! docker info --format '{{json .SecurityOptions}}' | grep -q 'name=rootless'; then
  user_args=(--user "$(id -u):$(id -g)")
fi

docker run --pull never --rm --network none "${user_args[@]}" \
  --tmpfs /runtime:rw,exec,size=1g,mode=1777 -v "$work:/probe:ro" "${mounts[@]}" "$image" bash -euc '
    ulimit -c 0
    export HOME=/runtime/home XDG_CACHE_HOME=/runtime/cache LANG=C.UTF-8 APPDIR=/does-not-exist
    mkdir -p "$HOME"
    cp -r "/probe/cli project" "/probe/sbt project" /runtime/
    getconf GNU_LIBC_VERSION
    uname -m
    /probe/probe /probe/scala "/runtime/cli project" scala-cli run
    /probe/probe /probe/scala "/runtime/sbt project" sbt run
    /probe/probe /probe/scala "/runtime/cli project" scala-cli cancel
    /probe/probe /probe/scala /probe/empty unknown run
    /probe/probe /probe/missing "/runtime/cli project" missing run
    test -d "$XDG_CACHE_HOME/vedit/scala/t4-smoke/scala-cli"
    test -d "$XDG_CACHE_HOME/vedit/scala/t4-smoke/sbt/default"
    echo PASS writable-caches-outside-read-only-plugin
  ' |& tee "$work/run.log"
grep -Fx VEDIT_CLI_OFFLINE_OK "$work/run.log"
grep -Fx VEDIT_SBT_OFFLINE_OK "$work/run.log"
sha256sum "$plugin/libvedit_scala.so"
printf 'Probe log %s\n' "$work/run.log"
