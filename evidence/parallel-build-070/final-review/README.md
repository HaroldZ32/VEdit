# Final scheduler review

**PASS · T14 · `ad71a840055fd25c16840ba4b13500df6e50eca1`** in `.mpd/worktrees/parallel-070`.

- **Swap-disabled tmpfs.** The original live reproducer passed. A 1,536 MiB cgroup v2 with swap disabled selected seven 64 MiB jobs before filling a 416 MiB tmpfs and one after the fill. The production-budget 3 GiB CMake ancestor case passed in the regression gate. [Live result](tmpfs.log)
- **One CPU.** `taskset -c 0 bash scripts/ci/check-build-jobs.sh` saw `nproc=1` and measured one active CMake compiler. The full host regression and Docker context checks passed. [One-CPU result](onecpu.log)
- **Multicore and retry.** The same gate in the pinned Qt image measured four concurrent CMake compilers and eight concurrent Ninja compilers. It verified no replay on success, one serial verbose replay after failure, preservation of original exit 37 even after a successful Ninja diagnostic, and preservation of the permanent failure. [Real compilation and retries](multicore.log)
- **Build entry points and docs.** The cold-image recipe and hosted orchestration are byte-identical to `cd1f9ab`. The final cold image ID matches the T12 build log. The image contains GtkSourceView 4.6.1 and a scheduler helper whose SHA-256 equals this commit's file. The original cold compile and install each selected two jobs. The hosted Rust entry ran locally with that image and picked eight Cargo jobs. Candidate `bash build/gates/docs.sh` and the repair source whitespace check both passed. [Image and candidate docs](cold-and-docs.log), [T12 cold build](../cache-repair/cold-rust-image-console.log), [hosted Rust entry](hosted-rust.log)

The formal MPD `docs` evidence ID `ev-20261206T165619-1c2226` was generated from the parent workspace. The candidate docs result and behavioral verdict use the direct worktree logs above. This review did not rerun the unrelated full Qt build or claim GitHub-hosted CI, packaging, or public release verification on this revision.
