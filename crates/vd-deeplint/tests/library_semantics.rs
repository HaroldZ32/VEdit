//! Real-`slang` integration tests for Verilog/SystemVerilog `-v` (library file)
//! and `-y` (library search directory) semantics across catalog elaboration and
//! whole-project lint.

use std::fs;
use std::path::{Path, PathBuf};
use std::time::{Duration, Instant};

use vd_deeplint::{
    build_catalog, BatchHandle, BatchPhase, CatalogOptions, EngineOptions, LintEngine,
};

static SERIAL: std::sync::Mutex<()> = std::sync::Mutex::new(());

fn serial() -> std::sync::MutexGuard<'static, ()> {
    match SERIAL.lock() {
        Ok(guard) => guard,
        Err(poisoned) => poisoned.into_inner(),
    }
}

fn slang_binary() -> PathBuf {
    if let Some(value) = std::env::var_os("VEDIT_SLANG") {
        return PathBuf::from(value);
    }
    let candidate = PathBuf::from(env!("CARGO_MANIFEST_DIR")).join("../../build/slang/out/slang");
    assert!(
        candidate.exists(),
        "slang binary not found at {}; set VEDIT_SLANG",
        candidate.display()
    );
    candidate
}

fn write_file(path: &Path, body: &str) {
    if let Some(parent) = path.parent() {
        fs::create_dir_all(parent)
            .unwrap_or_else(|error| panic!("mkdir {}: {error}", parent.display()));
    }
    fs::write(path, body).unwrap_or_else(|error| panic!("write {}: {error}", path.display()));
}

fn run_batch(files: Vec<PathBuf>, options: EngineOptions) -> vd_deeplint::BatchReport {
    let handle = BatchHandle::start(files, options)
        .unwrap_or_else(|error| panic!("batch start failed: {error:?}"));
    let deadline = Instant::now() + Duration::from_secs(30);
    while !handle.progress().phase.is_terminal() {
        assert!(Instant::now() < deadline, "batch lint timed out");
        std::thread::sleep(Duration::from_millis(20));
    }
    assert_eq!(handle.progress().phase, BatchPhase::Finished);
    handle
        .take_report()
        .unwrap_or_else(|| panic!("finished batch must yield a report"))
}

#[test]
fn lib_files_and_lib_dirs_load_on_demand_and_respect_primary_precedence() {
    let _guard = serial();
    let temp = tempfile::Builder::new()
        .prefix("vd-deeplint-vy-")
        .tempdir()
        .unwrap_or_else(|error| panic!("tempdir: {error}"));
    let root = temp.path();

    let top = root.join("rtl/top.sv");
    let prim_override = root.join("rtl/shared_cell.sv");
    let lib_file = root.join("libs/stdcells.v");
    let lib_dir = root.join("lib_dir");
    let y_used_v = lib_dir.join("y_used_v.v");
    let y_used_sv = lib_dir.join("y_used_sv.sv");
    let y_unused = lib_dir.join("y_unused.v");

    write_file(
        &top,
        "\
module top(input logic a, output logic z);
  logic w1, w2, w3;
  v_used u_v(.in(a), .out(w1));
  y_used_v u_yv(.in(w1), .out(w2));
  y_used_sv u_ysv(.in(w2), .out(w3));
  shared_cell u_shared(.in(w3), .out(z));
endmodule
",
    );
    write_file(
        &prim_override,
        "\
module shared_cell(input logic in, output logic out);
  assign out = in;
endmodule
",
    );
    // `-v` library file contains:
    // - `v_used`: instantiated by `top` -> must appear in catalog
    // - `v_unused`: uninstantiated -> must NOT become a top or outside module
    // - `shared_cell`: also defined in primary `rtl/shared_cell.sv` -> primary must win
    write_file(
        &lib_file,
        "\
module v_used(input logic in, output logic out);
  assign out = ~in;
endmodule

module v_unused(input logic in, output logic out);
  assign out = in;
endmodule

module shared_cell(input logic in, output logic out);
  assign out = ~in;
endmodule
",
    );
    // `-y` search directory contains:
    // - `y_used_v.v` and `y_used_sv.sv`: instantiated -> loaded on demand
    // - `y_unused.v`: unreferenced -> must NOT be loaded or treated as a top
    write_file(
        &y_used_v,
        "\
module y_used_v(input logic in, output logic out);
  assign out = in;
endmodule
",
    );
    write_file(
        &y_used_sv,
        "\
module y_used_sv(input logic in, output logic out);
  assign out = in;
endmodule
",
    );
    write_file(
        &y_unused,
        "\
module y_unused(input logic in, output logic out);
  // Intentional syntax trap if slang ever eagerly compiled unreferenced -y files.
  this is not valid verilog !!!
endmodule
",
    );

    let catalog = build_catalog(
        &[top.clone(), prim_override.clone()],
        &CatalogOptions {
            slang_binary: Some(slang_binary()),
            lib_files: vec![lib_file.clone()],
            lib_dirs: vec![lib_dir.clone()],
            ..CatalogOptions::default()
        },
    );
    assert!(
        catalog.failure.is_none(),
        "catalog with -v/-y must succeed: {:?}",
        catalog.failure
    );
    let names: Vec<&str> = catalog.modules.iter().map(|m| m.name.as_str()).collect();
    assert!(names.contains(&"top"), "top missing: {names:?}");
    assert!(
        names.contains(&"v_used"),
        "-v used module missing: {names:?}"
    );
    assert!(
        names.contains(&"y_used_v"),
        "-y .v module missing: {names:?}"
    );
    assert!(
        names.contains(&"y_used_sv"),
        "-y .sv module missing: {names:?}"
    );
    assert!(
        names.contains(&"shared_cell"),
        "primary override missing: {names:?}"
    );
    assert!(
        !names.contains(&"v_unused"),
        "uninstantiated -v module must not be auto-instantiated: {names:?}"
    );
    assert!(
        !names.contains(&"y_unused"),
        "unreferenced -y module must not be loaded: {names:?}"
    );

    // Primary definition wins over the same-named module in `-v`.
    let shared = catalog
        .modules
        .iter()
        .find(|m| m.name == "shared_cell")
        .unwrap_or_else(|| panic!("shared_cell must be present"));
    assert_eq!(
        fs::canonicalize(&shared.file).ok(),
        fs::canonicalize(&prim_override).ok(),
        "primary source file must take precedence over -v library file"
    );

    // With explicit `--top top`, `outside_modules` must not count uninstantiated `-v` cells.
    let topped = build_catalog(
        &[top.clone(), prim_override.clone()],
        &CatalogOptions {
            slang_binary: Some(slang_binary()),
            top: Some("top".to_string()),
            lib_files: vec![lib_file.clone()],
            lib_dirs: vec![lib_dir.clone()],
            ..CatalogOptions::default()
        },
    );
    assert!(topped.failure.is_none(), "{:?}", topped.failure);
    assert!(
        topped.outside_modules.is_empty(),
        "uninstantiated -v library modules must not count as outside_modules: {:?}",
        topped.outside_modules
    );

    // Whole-project lint resolves `-v` and `-y` cleanly with primary precedence.
    let report = run_batch(
        vec![top, prim_override],
        EngineOptions {
            engine: LintEngine::Slang,
            slang_binary: Some(slang_binary()),
            lib_files: vec![lib_file],
            lib_dirs: vec![lib_dir],
            ..EngineOptions::default()
        },
    );
    assert!(
        report.fallback.is_none(),
        "whole-project lint with -v/-y should not fall back: {:?}",
        report.fallback
    );
    assert!(
        report.failures.is_empty(),
        "unexpected batch failures: {:?}",
        report.failures
    );
    let errors: Vec<_> = report
        .diagnostics
        .iter()
        .filter(|d| d.diagnostic.severity == vd_deeplint::Severity::Error)
        .collect();
    assert!(
        errors.is_empty(),
        "primary files should have zero lint errors when -v/-y satisfy instances: {errors:?}"
    );
}
