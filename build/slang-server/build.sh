#!/usr/bin/env bash
# Build the patched slang-server with the same pinned image as the Qt product.
set -euo pipefail
ROOT=$(cd "$(dirname "${BASH_SOURCE[0]}")/../.." && pwd -P)
cd "$ROOT"
recipe=build/slang-server
work="$ROOT/target/slang-server"
out="$work/out"

recipe_key() {
    local patches=("$recipe"/patches/*.patch)
    if [[ ! -f "${patches[0]}" ]]; then
        echo 'ERROR: the maintained slang-server patch is missing' >&2
        return 1
    fi
    sha256sum "$recipe/build.sh" "$recipe/build-in-container.sh" "$recipe/sources.lock" \
        "$recipe/boost-license.txt" "${patches[@]}" scripts/versions-qt.env \
        scripts/lib-build-jobs.sh scripts/docker/Dockerfile.build |
        sha256sum | cut -d' ' -f1
}

artifact_matches() (
    cd "$out" && [[ -x slang-server && -f recipe-key && $(<recipe-key) == "$key" ]] &&
        sha256sum --check --strict --status artifact.sha256
)

key=$(recipe_key)
if [[ ${1-} == --check && $# == 1 ]]; then
    if artifact_matches; then
        printf '%s\n' "$out/slang-server"
        exit 0
    fi
    echo 'ERROR: patched slang-server is missing or stale. Run bash build/slang-server/build.sh.' >&2
    exit 1
fi
if [[ $# != 0 && ( $# != 1 || $1 != --rebuild ) ]]; then
    echo 'Usage: bash build/slang-server/build.sh [--check|--rebuild]' >&2
    exit 2
fi

# shellcheck source=../../scripts/lib-qt.sh
source "$ROOT/scripts/lib-qt.sh"
load_qt_versions
mkdir -p "$work/cache" "$out/licenses"
exec 9>"$work/build.lock"
flock 9
if ! docker image inspect "$QT_BUILD_IMAGE_TAG" >/dev/null 2>&1; then
    build_qt6_image "$work/image-build.log"
fi
image_id=$(docker image inspect "$QT_BUILD_IMAGE_TAG" --format '{{.Id}}')
if [[ ${1-} != --rebuild && -f "$out/image-id" && $(<"$out/image-id") == "$image_id" ]] &&
        artifact_matches; then
    printf 'Patched slang-server already built: %s\n' "$out/slang-server"
    exit 0
fi

while read -r name repository commit sha256; do
    case "$name" in ''|'#') continue ;; esac
    archive="$work/cache/$name-$commit.tar.gz"
    if ! printf '%s  %s\n' "$sha256" "$archive" | sha256sum --check --strict --status; then
        curl -fsSL --retry 2 --max-time 180 \
            "https://codeload.github.com/$repository/tar.gz/$commit" -o "$archive"
    fi
    printf '%s  %s\n' "$sha256" "$archive" | sha256sum --check --strict
done < "$recipe/sources.lock"

build_dir=$(mktemp -d "$work/build.XXXXXX")
user_args=()
if ! docker info --format '{{json .SecurityOptions}}' 2>/dev/null | grep -q 'name=rootless'; then
    user_args=(--user "$(id -u):$(id -g)")
fi
docker run --rm --network none "${user_args[@]}" \
    -e HOME=/tmp -e VEDIT_SLANG_SERVER_JOBS \
    -e VEDIT_BUILD_JOBS -e VEDIT_QT6_BUILD_JOBS -e CMAKE_BUILD_PARALLEL_LEVEL \
    -v "$ROOT:/vedit-source:ro" -v "$build_dir:/vedit-output" \
    -v "$work/cache:/vedit-output/cache:ro" "$image_id" \
    bash /vedit-source/build/slang-server/build-in-container.sh 2>&1 | tee "$build_dir/build.log"

[[ "$(recipe_key)" == "$key" ]] || { echo 'ERROR: build inputs changed during compilation' >&2; exit 1; }
install -m 0755 "$build_dir/artifact/slang-server" "$out/slang-server"
install -m 0644 "$build_dir"/artifact/licenses/*.txt "$out/licenses/"
install -m 0644 "$build_dir/artifact/artifact.sha256" "$out/artifact.sha256"
printf '%s\n' "$image_id" > "$out/image-id"
printf '%s\n' "$key" > "$out/recipe-key"
artifact_matches
sha256sum "$out/slang-server"
printf 'Patched slang-server: %s\n' "$out/slang-server"
