# VEdit SpinalHDL provider

Copy this directory to a standalone repository. The build requires Bash and standard Linux build utilities, plus the unpacked Scala 1.0.0 plugin built for VEdit. It uses the versioned build recipe carried by that declared dependency. The `.vepk` makes its `scala.profile` contribution available to Scala through the VEdit plugin protocol. This provider supplies SpinalHDL 1.15.1 with Scala 2.13.12 and an sbt counter example.

```bash
bash build.sh --scala /path/to/stage/scala --out /path/to/stage \
  --vepk /path/to/vedit-vepk
```

The build prewarms its own dependency cache. Pass `--seed /path/to/spinalhdl-prewarm` to build offline from an existing compatible cache. Omit `--vepk` to stage an unpacked root and pack it with `AppRun --vepk pack /path/to/stage/spinalhdl /path/to/spinalhdl.vepk`. Install the Scala package, then install the SpinalHDL package and restart VEdit.

Open a writable copy of `example/` in VEdit and run the Scala project. The build writes `rtl/Counter.v`. From a shell, use the resolved paths of the installed package directories.

```bash
VEDIT_SCALA_SBT_PROFILE=spinalhdl \
VEDIT_SCALA_PROFILE_ROOT=/absolute/plugin/root/spinalhdl \
  /absolute/plugin/root/scala/bin/scala-example spinalhdl
```

The launcher prints the writable project copy it created. Its sbt cache is stored in the SpinalHDL profile under the Scala cache root.
