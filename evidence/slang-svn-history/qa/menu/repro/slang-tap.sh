#!/bin/sh
set -eu
exec python3 "${0%/*}/lsp_tap.py" "$@"
