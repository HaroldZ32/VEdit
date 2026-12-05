#!/usr/bin/env bash
set -euo pipefail

appdir=$1
data_home=$2
jdk_version=$3
scala_cli_version=$4
test "$(getconf GNU_LIBC_VERSION)" = "glibc 2.17"

HOME=$(mktemp -d)
trap 'rm -rf -- "$HOME"' EXIT
export HOME
export XDG_CACHE_HOME="$HOME/cache"
export QT_QPA_PLATFORM=offscreen VEDIT_NO_ENV_AUTOCAPTURE=1 VEDIT_STARTUP_TRACE=1
unset VEDIT_PLUGIN_PATH VEDIT_HOST_XDG_DATA_HOME
mkdir "$HOME/empty"

start() {
  local label=$1 data=$2
  XDG_DATA_HOME="$data" "$appdir/AppRun" --state-dir "$HOME/$label-state" \
    --no-session-restore --hold 500 > "$HOME/$label-start.log" 2>&1 || {
    cat "$HOME/$label-start.log"; return 1; }
  grep -F 'launch-ready' "$HOME/$label-start.log"
}

start base "$HOME/empty"
if grep -F 'PLUGIN loaded id=' "$HOME/base-start.log"; then exit 1; fi
start scala "$data_home"
grep -F 'PLUGIN loaded id=scala' "$HOME/scala-start.log" || { cat "$HOME/scala-start.log"; exit 1; }

bin="$data_home/vedit/plugins/scala/bin"
"$bin/java" -version > "$HOME/java.log" 2>&1
grep -F "$jdk_version" "$HOME/java.log"
"$bin/scala-cli" version --offline > "$HOME/scala-cli.log" 2>&1
grep -F "$scala_cli_version" "$HOME/scala-cli.log"
mkdir "$HOME/scala-cli-demo"
printf '%s\n' '@main def hello() = println("SCALA_PLUGIN_OFFLINE_OK")' > "$HOME/scala-cli-demo/Hello.scala"
cd "$HOME/scala-cli-demo"
timeout 300 "$bin/scala-cli" run --offline --server=false --jvm system . | tee "$HOME/scala-run.log"
grep -Fx SCALA_PLUGIN_OFFLINE_OK "$HOME/scala-run.log"
export VEDIT_SCALA_WORKDIR="$HOME/examples"
timeout 300 "$bin/scala-example" spinalhdl
timeout 300 "$bin/scala-example" chisel
test -n "$(find "$VEDIT_SCALA_WORKDIR" -name Counter.v -print -quit)"
test -n "$(find "$VEDIT_SCALA_WORKDIR" -name Counter.sv -print -quit)"
echo 'CHECK PASS  standalone Scala toolchain and examples on read-only installs without network'
