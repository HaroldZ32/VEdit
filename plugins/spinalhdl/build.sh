#!/usr/bin/env bash
set -euo pipefail
here=$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")" && pwd -P)
args=("$@")
scala=
while [ "$#" -gt 0 ]; do
  case "$1" in
    --scala) scala=$(realpath -e -- "${2:?}") ;;
    --out|--seed|--vepk) : "${2:?}" ;;
    *) echo "Unknown build option: $1" >&2; exit 2 ;;
  esac
  shift 2
done
helper="$scala/usr/lib/scala/build-sbt-extension.sh"
if [[ -z "$scala" || ! -x "$helper" ]]; then
  echo "Pass --scala <unpacked VEdit Scala 1.0.0 plugin root>" >&2
  exit 2
fi
export VEDIT_SBT_EXCLUDED_FILES=$'chisel*.jar\n*firtool*'
unset VEDIT_SBT_TOOL_NAME
exec bash "$helper" "$here" spinalhdl 2.13.12 spinalhdl-core_2.13-1.15.1.jar "${args[@]}"
