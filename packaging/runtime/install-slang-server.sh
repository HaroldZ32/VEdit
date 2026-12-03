#!/usr/bin/env bash
# Install and verify the pinned build in an AppDir with its private glibc present.
set -euo pipefail
ROOT=$(cd "$(dirname "${BASH_SOURCE[0]}")/../.." && pwd -P)
OUT=${1:?usage: install-slang-server.sh APPDIR}
OUT=$(realpath -e -- "$OUT")
server=$(bash "$ROOT/build/slang-server/build.sh" --check)
artifact=${server%/*}
loader="$OUT/ld-linux-x86-64.so.2"

mkdir -p "$OUT"/{bin,usr/lib/lsp,usr/share/doc/vedit/licenses,usr/share/vedit}
install -m 0755 "$server" "$OUT/usr/lib/lsp/slang-server"
install -m 0644 "$artifact"/licenses/*.txt \
    "$ROOT/packaging/runtime/assets/licenses/slang-server-yyjson-MIT.txt" \
    "$OUT/usr/share/doc/vedit/licenses/"
cat > "$OUT/bin/slang-server" <<'SH'
#!/bin/sh
APPDIR=$(CDPATH= cd -- "$(dirname -- "$0")/.." && pwd -P)
unset LD_LIBRARY_PATH LOCPATH
exec "$APPDIR/ld-linux-x86-64.so.2" --library-path "$APPDIR/lib" "$APPDIR/usr/lib/lsp/slang-server" "$@"
SH
chmod 0755 "$OUT/bin/slang-server"

closure=$(env -u LD_LIBRARY_PATH -u LOCPATH "$loader" --list --library-path "$OUT/lib" \
    "$OUT/usr/lib/lsp/slang-server")
dependencies=()
while IFS= read -r dependency; do
    case "$dependency" in
        "$OUT"/lib/*|"$loader") dependencies+=("${dependency#"$OUT/"}") ;;
        *) printf 'ERROR: slang-server dependency resolves outside the AppDir: %s\n' "$dependency" >&2; exit 1 ;;
    esac
done < <(printf '%s\n' "$closure" | sed -n 's/^.* => \(.*\) (0x[0-9a-fA-F]*)$/\1/p')
[[ ${#dependencies[@]} -gt 0 ]] || { echo 'ERROR: slang-server closure is empty' >&2; exit 1; }
version=$("$OUT/bin/slang-server" --version)
[[ "$version" == *-vedit.* ]] || { echo 'ERROR: expected patched slang-server version' >&2; exit 1; }
{
    printf '%s\n' "$version"
    printf 'recipe=%s\nimage=%s\n' "$(<"$artifact/recipe-key")" "$(<"$artifact/image-id")"
    printf 'binary-sha256=%s\n' "$(sha256sum "$OUT/usr/lib/lsp/slang-server" | cut -d' ' -f1)"
    printf 'runtime=%s\n' "${dependencies[@]}"
} > "$OUT/usr/share/vedit/slang-server-toolchain.txt"
printf '%s\n' "$version"
