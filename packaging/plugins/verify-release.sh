#!/usr/bin/env bash
set -euo pipefail

if (( $# != 2 )); then
  echo "Usage: $0 APPDIR_OR_APPIMAGE PLUGIN_RELEASE_DIR" >&2
  exit 2
fi
HERE=$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)
source "$HERE/release-assets.sh"
app_input=$(realpath -e -- "$1")
release=$(realpath -e -- "$2")
if [[ -d "$app_input" && -x "$app_input/AppRun" ]]; then
  app_mount="$app_input:/app:ro"
elif [[ -f "$app_input" && -x "$app_input" ]]; then
  app_mount="$app_input:/input.AppImage:ro"
else
  echo "Expected an AppDir or executable AppImage: $app_input" >&2
  exit 2
fi
image=${VEDIT_CENTOS_PROBE_IMAGE:-docker.io/library/centos@sha256:be65f488b7764ad3638f236b7b515b3678369a5124c47b8d32916d6487418ea4}
plugin_names=$(plugin_release_names)
mapfile -t archives <<< "$plugin_names"
(cd "$release" && sha256sum --check --strict SHA256SUMS.plugins)

docker run --rm -i --network none --read-only --cap-drop ALL \
  --tmpfs /tmp:rw,exec,size=8g,mode=1777 \
  -v "$app_mount" -v "$release:/artifacts:ro" \
  "$image" bash -s -- "${archives[@]}" <<'CHECK'
set -euo pipefail
printf 'host %s %s %s\n' "$(getconf GNU_LIBC_VERSION)" "$(uname -m)" "$(uname -r)"
test "$(getconf GNU_LIBC_VERSION)" = 'glibc 2.17'
appdir=/app
if [[ -x /input.AppImage ]]; then
  (cd /tmp && /input.AppImage --appimage-extract >/dev/null)
  appdir=/tmp/squashfs-root
fi
export HOME=/tmp/home XDG_DATA_HOME=/tmp/data XDG_CACHE_HOME=/tmp/cache
export QT_QPA_PLATFORM=offscreen VEDIT_NO_ENV_AUTOCAPTURE=1 VEDIT_STARTUP_TRACE=1
export JDK_JAVA_OPTIONS='-XX:ActiveProcessorCount=2 -XX:+UseSerialGC -Xms32m -Xmx384m'
export VEDIT_PLUGIN_EXEC="$appdir/bin/vedit-plugin-exec"
mkdir -p "$HOME" "$XDG_DATA_HOME" "$XDG_CACHE_HOME"
unset VEDIT_PLUGIN_PATH VEDIT_HOST_XDG_DATA_HOME
root="$XDG_DATA_HOME/vedit/plugins"
scala="$root/scala"
spinal="$root/spinalhdl"
chisel="$root/chisel"

vepk() { "$appdir/AppRun" --vepk "$@"; }
reject() {
  if vepk "$@"; then
    printf 'Unexpected success: %s\n' "$*" >&2
    return 1
  fi
}
startup() {
  local label=$1 id line previous=0
  shift
  local log="/tmp/$label.log"
  "$appdir/AppRun" --state-dir "/tmp/$label-state" --no-session-restore --hold 750 > "$log" 2>&1 || {
    cat "$log" >&2
    return 1
  }
  grep -F 'launch-ready' "$log"
  for id in "$@"; do
    line=$(grep -n -E "PLUGIN loaded id=$id( |$)" "$log")
    printf '%s\n' "$line"
    (( ${line%%:*} > previous ))
    previous=${line%%:*}
  done
  test "$(grep -c 'PLUGIN loaded id=' "$log" || true)" -eq "$#"
}
readonly_plugins() {
  chmod -R u-w -- "$@"
  for dir in "$@"; do test ! -w "$dir"; done
}
rtl() {
  local plugin_id=$1 plugin_root=$2 output=$3 marker=$4
  local workdir
  workdir=$(mktemp -d "/tmp/rtl-$plugin_id.XXXXXXXX")
  XDG_CACHE_HOME="$workdir/cache" VEDIT_SCALA_PROFILE_ROOT="$plugin_root" \
    VEDIT_SCALA_SBT_PROFILE="$plugin_id" VEDIT_SCALA_WORKDIR="$workdir" \
    timeout 300 "$scala/bin/scala-example" "$plugin_id" | tee "$workdir/run.log"
  grep -F "$marker" "$workdir/run.log"
  find "$workdir" -path "*/rtl/$output" -type f -size +0c -print -quit | grep .
  rm -rf -- "$workdir/cache"
}

startup no-plugins
reject install "/artifacts/$2"
reject install "/artifacts/$3"
test ! -e "$spinal" && test ! -e "$chisel"
vepk install "/artifacts/$1"
reject install "/artifacts/$1"
readonly_plugins "$scala"
test -x "$scala/bin/vedit-scala"
startup scala-only scala
"$scala/bin/java" -version
mkdir /tmp/scala-cli
printf '%s\n' '@main def hello() = println("SCALA-CLI-OFFLINE-OK")' > /tmp/scala-cli/Hello.scala
XDG_CACHE_HOME=/tmp/scala-cli-cache timeout 300 "$scala/bin/scala-cli" \
  run --offline --server=false --jvm system /tmp/scala-cli | tee /tmp/scala-cli.log
grep -Fx 'SCALA-CLI-OFFLINE-OK' /tmp/scala-cli.log
rm -rf -- /tmp/scala-cli-cache
cp -R "$scala/example" /tmp/scala-sbt
chmod -R u+w -- /tmp/scala-sbt
(cd /tmp/scala-sbt && XDG_CACHE_HOME=/tmp/scala-sbt-cache timeout 300 "$scala/bin/sbt" run) \
  | tee /tmp/scala-sbt.log
grep -F 'SCALA-SBT-OK' /tmp/scala-sbt.log
rm -rf -- /tmp/scala-sbt-cache

vepk install "/artifacts/$2"
readonly_plugins "$spinal"
startup scala-spinalhdl scala spinalhdl
rtl spinalhdl "$spinal" Counter.v 'SPINALHDL-OK width=8'
reject remove scala

mkdir -p /tmp/update/scala/bin
cat > /tmp/update/scala/plugin.json <<'MANIFEST'
{"schema":2,"id":"scala","name":"Scala","version":"2.0.0","target":"linux-x86_64","runtime":"vedit-linux-x86_64-v1","dependencies":[],"entrypoint":"bin/scala"}
MANIFEST
printf '#!/bin/sh\nexit 0\n' > /tmp/update/scala/bin/scala
chmod 0755 /tmp/update/scala/bin/scala
vepk pack /tmp/update/scala /tmp/scala-update.vepk
before=$(sha256sum -- "$scala/plugin.json" "$scala/bin/vedit-scala")
chmod -R u+w -- "$scala"
reject replace /tmp/scala-update.vepk
test "$before" = "$(sha256sum -- "$scala/plugin.json" "$scala/bin/vedit-scala")"
readonly_plugins "$scala"
chmod -R u+w -- "$spinal"
vepk remove spinalhdl

vepk install "/artifacts/$3"
readonly_plugins "$chisel"
startup scala-chisel scala chisel
rtl chisel "$chisel" Counter.sv 'CHISEL-OK width=8'
vepk install "/artifacts/$2"
readonly_plugins "$spinal"
startup all-plugins scala chisel spinalhdl
rtl spinalhdl "$spinal" Counter.v 'SPINALHDL-OK width=8'
rtl chisel "$chisel" Counter.sv 'CHISEL-OK width=8'
chmod -R u+w -- "$scala" "$spinal" "$chisel"
vepk remove spinalhdl
vepk remove chisel
vepk remove scala
startup clean-removal
CHECK
