#!/bin/sh
set -eu

# The selected tool and its payload move together with the installed plugin.
unset LD_LIBRARY_PATH LOCPATH CLASSPATH
plugin=$(CDPATH= cd -- "$(dirname -- "$0")/.." && pwd -P)
lib="$plugin/usr/lib/scala"
export JAVA_HOME="$lib/jdk"
export PATH="$JAVA_HOME/bin:${PATH:-/usr/bin:/bin}"
export COURSIER_MODE=offline
cache_dir=${XDG_CACHE_HOME:-"$HOME/.cache"}/vedit/scala/$(cat "$lib/cache-key")

echo_error() {
  printf 'Scala plugin: %s\n' "$*" >&2
  exit 1
}

# Seed only the selected cache. A sibling staging directory keeps an interrupted
# copy invisible and allows concurrent first launches to reuse the winner.
seed_cache() (
  source=$1
  destination=$2
  [ -d "$destination" ] && exit 0
  parent=$(dirname -- "$destination")
  mkdir -p -- "$parent"
  staging=$(mktemp -d -- "$parent/.seed.XXXXXX")
  trap 'rm -rf -- "$staging"' EXIT
  cp -a --reflink=auto -- "$source/." "$staging/"
  chmod -R u+rwX -- "$staging"
  if ! mv -T -- "$staging" "$destination" 2>/dev/null; then
    [ -d "$destination" ] || echo_error "cannot install cache at $destination"
  fi
)

run_sbt() {
  case "${VEDIT_SCALA_SBT_PROFILE:-}" in
    spinalhdl|chisel)
      profile=$VEDIT_SCALA_SBT_PROFILE
      source="$lib/prewarm-homes/$profile"
      ;;
    '') profile=default; source="$lib/sbt-home" ;;
    *) echo_error 'VEDIT_SCALA_SBT_PROFILE must be spinalhdl or chisel' ;;
  esac
  home="$cache_dir/sbt/$profile"
  seed_cache "$source" "$home"
  mkdir -p -- "$home/home"
  export COURSIER_CACHE="$home/coursier"
  if [ "$profile" = chisel ]; then
    export CHISEL_FIRTOOL_CACHE="$home/firtool-cache"
  fi
  exec "$lib/sbt/bin/sbt" -batch --java-home "$JAVA_HOME" \
    -Dsbt.offline=true -Dsbt.boot.lock=false "-Duser.home=$home/home" \
    "-Dsbt.boot.directory=$home/boot" "-Dsbt.ivy.home=$home/ivy" \
    "-Dsbt.coursier.home=$home/coursier" "-Dsbt.global.base=$home/global" \
    -Dsbt.override.build.repos=false "$@"
}

case "${0##*/}" in
  java)
    exec "$JAVA_HOME/bin/java" "$@"
    ;;
  scala-cli)
    seed_cache "$lib/scala-cli-cache" "$cache_dir/scala-cli"
    export COURSIER_CACHE="$cache_dir/scala-cli"
    exec "$lib/scala-cli/scala-cli" --power "$@"
    ;;
  sbt)
    run_sbt "$@"
    ;;
  metals)
    seed_cache "$lib/coursier-cache" "$cache_dir/metals/coursier"
    mkdir -p -- "$cache_dir/metals/home"
    export COURSIER_CACHE="$cache_dir/metals/coursier"
    export PATH="$lib/cs:$lib/scala-cli:$plugin/bin:$PATH"
    exec "$lib/cs/cs" launch --repository central \
      --java-opt "-Duser.home=$cache_dir/metals/home" "$(cat "$lib/metals-coordinate")" -- "$@"
    ;;
  scala-example)
    case "${1:-}" in
      spinalhdl|chisel) example=$1; shift ;;
      --list|'') printf '%s\n' 'SpinalHDL 1.15.1 / Scala 2.13.12 (spinalhdl)' 'Chisel 7.16.0 / Scala 2.13.18 + firtool (chisel)'; exit 0 ;;
      *) echo_error "Usage: $0 <spinalhdl|chisel> [sbt args...]" ;;
    esac
    work_base=${VEDIT_SCALA_WORKDIR:-"$cache_dir/examples"}
    mkdir -p -- "$work_base"
    work=$(mktemp -d -- "$work_base/$example.XXXXXX")
    cp -a -- "$lib/examples/$example/." "$work/"
    chmod -R u+rwX -- "$work"
    printf 'SCALA-EXAMPLE name=%s work=%s\n' "$example" "$work" >&2
    export VEDIT_SCALA_SBT_PROFILE="$example"
    [ "$#" -gt 0 ] || set -- run
    cd -- "$work"
    run_sbt "$@"
    ;;
  *) echo_error "unknown launcher ${0##*/}" ;;
esac
