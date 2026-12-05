#!/usr/bin/env bash
set -euo pipefail

if [[ $# != 1 ]]; then
    echo "Usage: $0 {VEDIT_APPIMAGE_OR_APPDIR|--build-only}" >&2
    exit 2
fi
project=$(realpath -- "$(dirname -- "${BASH_SOURCE[0]}")")
mode=$1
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

image=${VEDIT_PLUGIN_DEV_IMAGE:-vedit-plugin-dev:standalone}
if ! image_id=$(docker image inspect --format '{{.Id}}' "$image" 2>/dev/null); then
    printf 'Local image %s is required. See README.md to prepare or load it.\n' "$image" >&2
    exit 2
fi
printf 'Plugin developer image %s\n' "$image_id"

mounts=(--mount "type=bind,src=$project,dst=/template,readonly")
if [[ $mode != --build-only ]]; then
    mounts+=(--mount "type=bind,src=$app,dst=/release,readonly")
fi

docker run --rm --pull=never --platform linux/amd64 --network none --read-only \
    --cap-drop ALL --security-opt no-new-privileges --user "$(id -u):$(id -g)" \
    --tmpfs /tmp:rw,exec,mode=1777,size=1536m \
    "${mounts[@]}" --entrypoint /bin/bash "$image_id" -ceu '
        umask 077
        cd /tmp
        export HOME=/tmp/home
        export XDG_CONFIG_HOME=$HOME/config XDG_DATA_HOME=$HOME/data
        export VEDIT_HOST_XDG_DATA_HOME=$XDG_DATA_HOME
        export XDG_CACHE_HOME=$HOME/cache XDG_RUNTIME_DIR=$HOME/runtime
        export VEDIT_NO_ENV_AUTOCAPTURE=1 LC_ALL=C.UTF-8
        mkdir -p "$XDG_RUNTIME_DIR" /tmp/project
        cp -a /template/{build.sh,check.py,gui-test.sh,plugin,protocol} /tmp/project/
        printf "Standalone project %s\n" /tmp/project
        bash /tmp/project/build.sh check
        if [[ $1 == --build-only ]]; then
            exit 0
        fi
        app=/release
        if [[ $1 == appimage ]]; then
            sha256sum /release
            /release --appimage-extract > /tmp/extract.log
            app=/tmp/squashfs-root
        fi
        bash /tmp/project/build.sh pack "$app"
        "$app/AppRun" --vepk install /tmp/project/dist/packages/hello-panel.vepk
        test -x "$XDG_DATA_HOME/vedit/plugins/hello-panel/bin/plugin"
        exec timeout --kill-after=5s 125s xvfb-run -a -s "-screen 0 1280x900x24 -nolisten tcp" \
            bash /tmp/project/gui-test.sh "$app"
    ' standalone "$mode"
