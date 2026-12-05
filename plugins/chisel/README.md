# VEdit Chisel provider

Copy this directory to a standalone repository. The build requires Bash and standard Linux build utilities, plus the unpacked Scala 1.0.0 plugin built for VEdit. It uses the versioned build recipe carried by that declared dependency. The `.vepk` makes its `scala.profile` contribution available to Scala through the VEdit plugin protocol. This provider supplies Chisel 7.16.0 with Scala 2.13.18, the Chisel compiler plugin, and a pinned native firtool.

```bash
bash build.sh --scala /path/to/stage/scala --out /path/to/stage \
  --vepk /path/to/vedit-vepk
```

The build prewarms its own dependency cache and resolves firtool. Pass `--seed /path/to/chisel-prewarm` to build offline from a compatible cache with the pinned firtool executable. Omit `--vepk` to stage an unpacked root and pack it with `AppRun --vepk pack /path/to/stage/chisel /path/to/chisel.vepk`. Install the Scala package, then install the Chisel package and restart VEdit.

Open a writable copy of `example/` in VEdit and run the Scala project. The build writes `rtl/Counter.sv`. From a shell, use the resolved paths of the installed package directories.

```bash
VEDIT_SCALA_SBT_PROFILE=chisel \
VEDIT_SCALA_PROFILE_ROOT=/absolute/plugin/root/chisel \
  /absolute/plugin/root/scala/bin/scala-example chisel
```

The launcher prints the writable project copy it created. Its sbt cache is stored in the Chisel profile under the Scala cache root. Chisel uses the firtool executable shipped inside its own package through the VEdit runtime launcher when available.
