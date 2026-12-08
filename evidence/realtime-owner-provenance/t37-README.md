# T37 shared-header probe budget and cancellation

The optional ownership probe receives the smaller of five seconds and the remaining catalog budget. The clock starts before resolving candidates. Preparation checks the budget between file writes, and Slang receives the time left at launch. The probe checks cancellation and elapsed time when the child returns, after decoding JSON, while extracting module names and while selecting owners. The catalog checks cancellation again before publishing. A timeout or inconclusive probe preserves the original owner. Cancellation returns `LintFailure::Cancelled` without publishing a catalog.

The checks are cooperative. A synchronous filesystem call, JSON decode or child cleanup can finish after its check, and the next checkpoint rejects the late result. The rendered catalog and ownership results are covered by the existing real-Slang fixture.

## Results

- The existing shared-header regression passed before the timing change. [Baseline](t37-baseline.log)
- 144 Rust unit tests and 54 catalog integration tests passed. Three existing integration cases were ignored because they need generated scale or depth fixtures. [Test log](t37-tests.log)
- Five new tests use deterministic time and a stub Slang reply. They exercise preparation expiry, the remaining child budget, cancellation after the child returned, cancellation and expiry after the reply is parsed, and malformed-reply fallback. The catalog suite also passed the real Slang regression for clean and partial catalogs. [Test log](t37-tests.log)
- Strict Clippy completed with zero warnings. [Clippy log](t37-clippy.log)

## Archive

From the `large-filelist-catalog` worktree, with Rust and Cargo 1.99.0 and the existing T29 dependency cache, use these commands:

```bash
export CARGO_HOME="$PWD/target/t29-realtime-diff/cargo-home"
export CARGO_TARGET_DIR="$PWD/target/t37-probe-budget/debug-cache"
cargo +stable test --offline --locked -p vd-deeplint --lib --test catalog
cargo +stable clippy --offline --locked -p vd-deeplint --lib --tests -- -D warnings

export CARGO_TARGET_DIR="$PWD/target/t37-probe-budget/release-cache"
cargo +stable build --offline --locked --release -p vd-ffi
install -m 644 "$CARGO_TARGET_DIR/release/libvd_ffi.a" target/t37-probe-budget/libvd_ffi.a
sha256sum -c evidence/realtime-owner-provenance/t37-checksums.txt
```

The archive at `target/t37-probe-budget/libvd_ffi.a` has SHA-256 `d4bb89e4b57aa8a17d83f835837fc2433385e59049809e918efd9b59dd147994`. The Qt integrator can relink its private build against that archive. [Release build log](t37-release.log) · [Archive and source hashes](t37-checksums.txt)
