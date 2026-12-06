# Neutral plugin resource validation

The observations below record the pre-retirement resource fixtures.

The CLI and Qt host use a parsed map of dotted contribution keys to relative resource paths. The CLI validates each path against archive entries, discovery validates each installed file, and resource enumeration resolves the requested path again before calling the provider. The Scala manifest shape and ABI remain unchanged.

The [CLI log](cli.txt) shows the regression before and after the fix. The old packer accepted a non-Scala contribution with a missing resource. The repaired CLI accepts a nested `editor.render.palette` file and a top-level `readme` file. It refuses missing resources in source, archives and existing installations. It also rejects numeric leaves, dots inside JSON key components and escaping paths. A separate archive-tree test fills the cumulative path budget with individually valid entries and verifies that the next entry is refused.

The [Qt log](host.txt) covers actual host enumeration of `editor.palette` by a direct dependency. A second contributor with a readable palette and a missing sibling resource is rejected at discovery. The provider receives only the valid palette. Existing Scala-shaped fixtures still pass.
