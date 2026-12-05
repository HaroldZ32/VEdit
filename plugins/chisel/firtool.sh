#!/bin/sh
set -eu
here=$(CDPATH= cd -- "$(dirname -- "$0")" && pwd -P)
if [ -n "${VEDIT_PLUGIN_EXEC:-}" ]; then
  exec "$VEDIT_PLUGIN_EXEC" -- "$here/firtool.bin" "$@"
fi
exec "$here/firtool.bin" "$@"
