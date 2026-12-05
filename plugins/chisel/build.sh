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
export VEDIT_SBT_EXCLUDED_FILES='*spinalhdl*'
export VEDIT_SBT_TOOL_NAME=firtool VEDIT_SBT_TOOL_SEED=firtool-cache
export VEDIT_SBT_TOOL_CACHE_ENV=CHISEL_FIRTOOL_CACHE VEDIT_SBT_TOOL_PATH_ENV=CHISEL_FIRTOOL_PATH
export VEDIT_SBT_TOOL_SHA256=614cf6f0ce133b83ed0b62a0aa9e21dc6a09323da6e0fcc416d760a472d146a5
exec bash "$helper" "$here" chisel 2.13.18 chisel_2.13-7.16.0.jar "${args[@]}"
