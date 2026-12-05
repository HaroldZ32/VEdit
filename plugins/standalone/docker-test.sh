#!/usr/bin/env bash
set -euo pipefail

if [[ $# != 2 ]]; then
    echo "Usage: $0 SDK_ARCHIVE {VEDIT_APPIMAGE_OR_APPDIR|--build-only}" >&2
    exit 2
fi
project=$(realpath -- "$(dirname -- "${BASH_SOURCE[0]}")")
sdk=$(realpath -- "$1")
if [[ ! -f $sdk ]]; then
    echo "Expected a VEdit SDK archive: $sdk" >&2
    exit 2
fi
mode=$2
if [[ $mode != --build-only ]]; then
    app=$(realpath -- "$mode")
    if [[ -d $app && -x $app/AppRun ]]; then
        mode=appdir
    elif [[ -f $app && -x $app ]]; then
        mode=appimage
    else
        echo "Expected an extracted VEdit AppDir or an executable AppImage: $app" >&2
        exit 2
    fi
fi

if [[ -n ${VEDIT_PLUGIN_DEV_IMAGE:-} ]]; then
    image=$VEDIT_PLUGIN_DEV_IMAGE
else
    image=vedit-plugin-dev:standalone
    docker build --platform linux/amd64 --tag "$image" - < "$project/Dockerfile"
fi
printf 'Plugin developer image %s\n' "$(docker image inspect --format '{{.Id}}' "$image")"

mounts=(--mount "type=bind,src=$project,dst=/template,readonly"
        --mount "type=bind,src=$sdk,dst=/sdk.tar.gz,readonly")
if [[ $mode != --build-only ]]; then
    mounts+=(--mount "type=bind,src=$app,dst=/release,readonly")
fi

docker run --rm --pull=never --platform linux/amd64 --network none --read-only \
    --cap-drop ALL --security-opt no-new-privileges --user "$(id -u):$(id -g)" \
    --tmpfs /tmp:rw,exec,mode=1777,size=1536m \
    "${mounts[@]}" --entrypoint /bin/bash "$image" -ceu '
        umask 077
        cd /tmp
        export HOME=/tmp/home CARGO_HOME=/tmp/cargo
        export CMAKE_BUILD_PARALLEL_LEVEL=1 CARGO_BUILD_JOBS=1
        export XDG_CONFIG_HOME=/tmp/home/config XDG_DATA_HOME=/tmp/home/data
        export VEDIT_HOST_XDG_DATA_HOME=$XDG_DATA_HOME
        export XDG_CACHE_HOME=/tmp/home/cache XDG_RUNTIME_DIR=/tmp/home/runtime
        export VEDIT_NO_ENV_AUTOCAPTURE=1 LC_ALL=C.UTF-8
        mkdir -p "$XDG_RUNTIME_DIR" /tmp/project
        cp -R /template/{CMakeLists.txt,Cargo.toml,Cargo.lock,build.sh,gui-test.sh,cpp-panel,rust-panel} /tmp/project/
        tar -xzf /sdk.tar.gz -C /tmp/project
        printf "Standalone project %s\n" /tmp/project
        if [[ $1 == --build-only ]]; then
            exec bash /tmp/project/build.sh check
        fi
        app=/release
        if [[ $1 == appimage ]]; then
            sha256sum /release
            /release --appimage-extract > /tmp/extract.log
            app=/tmp/squashfs-root
        fi
        bash /tmp/project/build.sh pack "$app"
        for id in cpp-panel rust-panel; do
            "$app/AppRun" --vepk install "/tmp/project/dist/packages/$id.vepk"
            test -f "$XDG_DATA_HOME/vedit/plugins/$id/plugin.json"
            printf "Installed %s\n" "$id"
        done
        sha256sum "$app/bin/vd-app"
        exec timeout --kill-after=5s 125s xvfb-run -a -s "-screen 0 1280x900x24 -nolisten tcp" \
            bash /tmp/project/gui-test.sh "$app"
    ' standalone "$mode"
