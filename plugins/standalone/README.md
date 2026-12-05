# VEdit plugin template

The template contains one plugin that adds a command and an interactive dock. When installed in the matching Linux x86_64 release, it uses VEdit's bundled Python. The local `check` and `pack` commands use Python 3.10 or later on the development machine. Verify both downloads against the release's `SHA256SUMS`.

## Check, package, and install

Run these commands from the extracted template. The AppImage must have its execute bit set. An AppDir works too. Pass its directory to `pack` and use its `AppRun` for install and launch.

```sh
editor=/absolute/path/to/VEdit.AppImage
chmod +x "$editor"
bash build.sh check
bash build.sh pack "$editor"
"$editor" --appimage-extract-and-run --vepk install dist/packages/hello-panel.vepk
"$editor" --appimage-extract-and-run
```

`check` sends the shared command and dock scenario to `plugin/bin/plugin`. `pack` runs the editor's package writer and validator on the `plugin/` directory. In VEdit, choose **Project → Show Hello Panel** and click **Say Hello**. The status changes to **Hello from VEdit**. Enter text in the input field and press Enter for a personalized greeting. Close VEdit before installing, replacing or removing a package.

## Use a local Docker image

Prepare the test image once with the supplied Dockerfile, which uses a digest-pinned Ubuntu base and signed package repositories. On offline machines, load a copy of the prepared image with `docker load`. Set `VEDIT_PLUGIN_DEV_IMAGE` to use a different prepared image.

```sh
docker build --platform linux/amd64 -t vedit-plugin-dev:standalone .
bash docker-test.sh "$editor"
```

The test uses only the local image, extracted template and local editor artifact. It mounts the inputs read-only, creates fresh install state in tmpfs and disables networking. It checks the protocol, installs the single package and exercises the command and button in VEdit on Xvfb. Use `bash docker-test.sh --build-only` to run the protocol check without the editor artifact.

## Start your plugin

Set the ID, name and version in `plugin/plugin.json`. Edit `plugin/bin/plugin.py` to register your command and handle events with `vedit.call` and `vedit.on`. The `plugin/bin/plugin` launcher uses the Python wrapper beside VEdit's `VEDIT_PLUGIN_EXEC` runtime launcher. `build.sh check` runs the same entrypoint with local Python. For a compiled plugin, replace `plugin/bin/plugin` with your executable, remove `plugin.py` and `vedit.py` from that directory, and keep the same manifest entrypoint and commands. Update the sample check and GUI script when your plugin's behavior changes. The [development guide](docs/PLUGIN_DEVELOPMENT.md) shows the same calls in Python, C++ and Rust. The [protocol reference](docs/PLUGIN_PROTOCOL.md) and [method catalog](protocol/v1.json) describe the editor services.
