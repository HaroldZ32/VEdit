//! Instance hierarchy + signal driver/load (T7).
//!
//! Two layers of evidence:
//! * the parser, against a captured `--ast-json` document (deterministic, no tool);
//! * the runner, against the real `slang` binary on the AC-3.0 fixture.

use std::fs;
use std::path::{Path, PathBuf};
use std::time::Duration;

use vd_deeplint::{
    elaborate, elaborate_navigation, elaborate_trace, parse_ast_json, EndpointKind,
    HierarchyOptions, InstanceNode, LintFailure, TraceIndex,
};

// The process-spawning tests write an executable fake binary (the hang test) and
// run the real tool; running those bodies in parallel is the class of race the
// crate's `fake_binary.rs` documents (a child exec'ing a file another thread still
// has open for writing => ETXTBSY => `LintFailure::Spawn`, which is not a timeout).
// The bodies are serialised for the same reason. This does NOT retry or weaken an
// assertion: a run that does not time out still fails.
static SERIAL: std::sync::Mutex<()> = std::sync::Mutex::new(());

fn serial() -> std::sync::MutexGuard<'static, ()> {
    match SERIAL.lock() {
        Ok(guard) => guard,
        Err(poisoned) => poisoned.into_inner(),
    }
}

fn fixture_dir() -> PathBuf {
    PathBuf::from(env!("CARGO_MANIFEST_DIR")).join("tests/fixtures/hierarchy")
}

fn ast_json() -> String {
    fs::read_to_string(fixture_dir().join("ast.json"))
        .unwrap_or_else(|error| panic!("reading the AST fixture: {error}"))
}

fn spike_fixture() -> PathBuf {
    PathBuf::from(env!("CARGO_MANIFEST_DIR")).join("../../probes/slang-spike/fixture")
}

fn spike_files() -> Vec<PathBuf> {
    let mut files: Vec<PathBuf> = fs::read_dir(spike_fixture())
        .unwrap_or_else(|error| panic!("reading the spike fixture: {error}"))
        .filter_map(|entry| entry.ok().map(|entry| entry.path()))
        .filter(|path| path.extension().is_some_and(|extension| extension == "sv"))
        .collect();
    files.sort();
    files
}

fn slang_binary() -> PathBuf {
    if let Some(value) = std::env::var_os("VEDIT_SLANG") {
        return PathBuf::from(value);
    }
    let candidate = PathBuf::from(env!("CARGO_MANIFEST_DIR")).join("../../build/slang/out/slang");
    assert!(
        candidate.exists(),
        "slang artifact not found: set VEDIT_SLANG or run `bash build/slang/build.sh` (looked at {})",
        candidate.display()
    );
    candidate
}

fn paths(instances: &[InstanceNode]) -> Vec<&str> {
    instances.iter().map(|node| node.path.as_str()).collect()
}

#[test]
fn the_captured_ast_json_yields_the_elaborated_hierarchy() {
    let report = parse_ast_json(&ast_json()).unwrap_or_else(|error| panic!("parse: {error}"));
    assert_eq!(paths(&report.instances), vec!["top", "top.u0", "top.u1"]);
    let u0 = report
        .instance("top.u0")
        .unwrap_or_else(|| panic!("top.u0"));
    assert_eq!(u0.module, "mid");
    assert!(u0.file.ends_with("top.sv"), "{:?}", u0.file);
    assert_eq!(u0.line, 10, "0-based line of `mid u0 (...)`");
    let u1 = report
        .instance("top.u1")
        .unwrap_or_else(|| panic!("top.u1"));
    assert_eq!(u1.module, "mid");
    assert_eq!(u1.line, 11);
    // Both instances resolve to a real body despite slang deduplicating them.
    assert_eq!(
        report.instance("top.u0").map(|node| node.module.as_str()),
        Some("mid")
    );
    assert_eq!(
        report.instance("top.u1").map(|node| node.module.as_str()),
        Some("mid")
    );
}

#[test]
fn the_driven_and_loaded_signal_carries_exact_positions() {
    let report = parse_ast_json(&ast_json()).unwrap_or_else(|error| panic!("parse: {error}"));
    let link = report
        .signal("top.link")
        .unwrap_or_else(|| panic!("top.link"));
    assert_eq!(link.kind, "Variable");
    assert_eq!(link.drivers.len(), 1, "{:?}", link.drivers);
    assert_eq!(link.drivers[0].path, "top.u0.q");
    assert_eq!(link.drivers[0].kind, EndpointKind::InstanceOutputPort);
    assert!(link.drivers[0].file.ends_with("top.sv"));
    assert_eq!(
        link.drivers[0].line, 10,
        "0-based line of the u0 instantiation"
    );

    let load_paths: Vec<&str> = link.loads.iter().map(|load| load.path.as_str()).collect();
    assert!(load_paths.contains(&"top.u1.d"), "{load_paths:?}");
    assert!(link
        .loads
        .iter()
        .any(|load| load.kind == EndpointKind::ContinuousAssign));

    // The chain continues inside the child that drives the net.
    let chain: Vec<&str> = link.chain.iter().map(|step| step.path.as_str()).collect();
    assert_eq!(chain.first().copied(), Some("top.u0.q"), "{chain:?}");
    assert!(
        link.chain
            .iter()
            .any(|step| step.kind == EndpointKind::Procedural),
        "the chain ends at the always_ff: {chain:?}"
    );
    let always = link
        .chain
        .iter()
        .find(|step| step.kind == EndpointKind::Procedural)
        .unwrap_or_else(|| panic!("procedural driver"));
    assert!(always.file.ends_with("mid.sv"), "{:?}", always.file);
    // mid.sv: the `always_ff` is line 9 (1-based), its assignment line 10; the
    // endpoint carries the ASSIGNMENT (0-based line 9), which is what the editor
    // highlights.
    assert_eq!(always.line, 9, "0-based line of the procedural assignment");
    assert_eq!(always.detail, "AlwaysFF");
}

#[test]
fn the_real_tool_produces_the_same_hierarchy_within_the_bounds() {
    let _serial = serial();
    let files = spike_files();
    assert!(!files.is_empty(), "the spike fixture must exist");
    let options = HierarchyOptions {
        slang_binary: Some(slang_binary()),
        top: Some("top".to_string()),
        max_files: 1_000,
        max_instances: 10_000,
        ..HierarchyOptions::default()
    };
    let report = elaborate(&files, &options);
    assert!(report.failure.is_none(), "{:?}", report.failure);
    assert_eq!(paths(&report.instances), vec!["top", "top.u0", "top.u1"]);
    let link = report
        .signal("top.link")
        .unwrap_or_else(|| panic!("top.link"));
    assert_eq!(link.drivers[0].path, "top.u0.q");
    assert!(link.loads.iter().any(|load| load.path == "top.u1.d"));
    // AC-3.5 kill bounds, measured per run.
    assert!(
        report.elapsed <= Duration::from_secs(30),
        "elaboration took {:?}",
        report.elapsed
    );
    assert!(report.peak_rss_kb > 0, "the child's peak RSS is sampled");
    assert!(
        report.peak_rss_kb <= 1024 * 1024,
        "peak RSS {} KiB exceeds 1 GiB",
        report.peak_rss_kb
    );
    assert!(report.warning.is_none(), "{:?}", report.warning);
    assert!(
        report.summary().contains("instance(s)"),
        "{}",
        report.summary()
    );
    println!(
        "VD_HIER_REPORT_JSON={}",
        serde_json::json!({
            "tool": report.tool,
            "top": report.top,
            "elapsed_ms": report.elapsed.as_millis(),
            "peak_rss_kb": report.peak_rss_kb,
            "warning": report.warning,
            "instances": report.instances.iter().map(|node| serde_json::json!({
                "path": node.path,
                "module": node.module,
                "file": node.file.to_string_lossy(),
                "line": node.line,
                "column": node.column,
            })).collect::<Vec<_>>(),
            "signals": report.signals.iter().map(|signal| serde_json::json!({
                "path": signal.path,
                "kind": signal.kind,
                "drivers": signal.drivers.iter().map(|endpoint| serde_json::json!({
                    "path": endpoint.path,
                    "file": endpoint.file.to_string_lossy(),
                    "line": endpoint.line,
                    "column": endpoint.column,
                    "kind": endpoint.kind.as_str(),
                    "detail": endpoint.detail,
                })).collect::<Vec<_>>(),
                "loads": signal.loads.iter().map(|endpoint| serde_json::json!({
                    "path": endpoint.path,
                    "file": endpoint.file.to_string_lossy(),
                    "line": endpoint.line,
                    "column": endpoint.column,
                    "kind": endpoint.kind.as_str(),
                })).collect::<Vec<_>>(),
                "chain": signal.chain.iter().map(|endpoint| serde_json::json!({
                    "path": endpoint.path,
                    "line": endpoint.line,
                    "kind": endpoint.kind.as_str(),
                    "detail": endpoint.detail,
                })).collect::<Vec<_>>(),
            })).collect::<Vec<_>>(),
        })
    );
}

#[test]
fn an_oversized_project_sets_the_warning_instead_of_failing_silently() {
    let _serial = serial();
    let files = spike_files();
    let options = HierarchyOptions {
        slang_binary: Some(slang_binary()),
        top: Some("top".to_string()),
        max_files: 1,
        ..HierarchyOptions::default()
    };
    let report = elaborate(&files, &options);
    assert!(report.failure.is_none(), "{:?}", report.failure);
    let warning = report
        .warning
        .unwrap_or_else(|| panic!("a warning is expected"));
    assert!(warning.contains("limit"), "{warning}");
    assert!(!report.instances.is_empty(), "the run still produced data");
}

/// The contract's input half: the project file set plus `-I`/`-D` must reach the
/// tool as argv (a fake `slang` records its own arguments and exits).
#[cfg(unix)]
#[test]
fn the_elaboration_command_passes_the_files_include_dirs_and_defines() {
    let _serial = serial();
    let dir = tempfile::Builder::new()
        .prefix("vd-hier-argv-")
        .tempdir()
        .unwrap_or_else(|error| panic!("tempdir: {error}"));
    let script = dir.path().join("slang");
    fs::write(
        &script,
        "#!/bin/sh\nprintf '%s\\n' \"$@\" > args.txt\nexit 1\n",
    )
    .unwrap_or_else(|error| panic!("write: {error}"));
    {
        use std::os::unix::fs::PermissionsExt;
        let mut permissions = fs::metadata(&script)
            .unwrap_or_else(|error| panic!("stat: {error}"))
            .permissions();
        permissions.set_mode(0o755);
        fs::set_permissions(&script, permissions).unwrap_or_else(|error| panic!("chmod: {error}"));
    }
    let file = dir.path().join("top.sv");
    fs::write(&file, "module top;\nendmodule\n").unwrap_or_else(|error| panic!("write: {error}"));
    let include = dir.path().join("include");
    let options = HierarchyOptions {
        slang_binary: Some(script),
        top: Some("top".to_string()),
        include_dirs: vec![include.clone()],
        defines: vec!["WIDTH=8".to_string(), "SIM".to_string()],
        timeout: Duration::from_secs(5),
        ..HierarchyOptions::default()
    };
    let report = elaborate(&[file], &options);
    assert!(
        report.failure.is_some(),
        "a tool that exits 1 must be reported as a failure"
    );
    let argv = fs::read_to_string(dir.path().join("args.txt"))
        .unwrap_or_else(|error| panic!("the fake slang did not record its argv: {error}"));
    let lines: Vec<&str> = argv.lines().collect();
    assert!(
        lines
            .iter()
            .any(|line| *line == format!("-I{}", include.display())),
        "-I<dir> must be one argv token; argv:\n{argv}"
    );
    assert!(
        lines.contains(&"-DWIDTH=8"),
        "-D<define> must be one argv token; argv:\n{argv}"
    );
    assert!(
        lines.contains(&"-DSIM"),
        "every define is passed; argv:\n{argv}"
    );
    assert!(
        lines.contains(&"--ast-json-source-info"),
        "source positions are requested; argv:\n{argv}"
    );
    assert!(
        lines.iter().any(|line| line.ends_with("top.sv")),
        "the project file set is passed; argv:\n{argv}"
    );
    assert!(lines.contains(&"top"), "--top is passed; argv:\n{argv}");
    assert!(
        !lines.contains(&"--single-unit"),
        "one-file elaboration uses the one-file lint policy; argv:\n{argv}"
    );
}

#[cfg(unix)]
#[test]
fn a_hanging_elaboration_times_out_and_is_reaped() {
    let _serial = serial();
    let dir = tempfile::Builder::new()
        .prefix("vd-hier-timeout-")
        .tempdir()
        .unwrap_or_else(|error| panic!("tempdir: {error}"));
    let script = dir.path().join("slang");
    fs::write(&script, "#!/bin/sh\nexec sleep 30\n")
        .unwrap_or_else(|error| panic!("write: {error}"));
    #[cfg(unix)]
    {
        use std::os::unix::fs::PermissionsExt;
        let mut permissions = fs::metadata(&script)
            .unwrap_or_else(|error| panic!("stat: {error}"))
            .permissions();
        permissions.set_mode(0o755);
        fs::set_permissions(&script, permissions).unwrap_or_else(|error| panic!("chmod: {error}"));
    }
    let file = dir.path().join("top.sv");
    fs::write(&file, "module top;\nendmodule\n").unwrap_or_else(|error| panic!("write: {error}"));
    let options = HierarchyOptions {
        slang_binary: Some(script),
        top: Some("top".to_string()),
        timeout: Duration::from_millis(200),
        ..HierarchyOptions::default()
    };
    let report = elaborate(&[file], &options);
    match report.failure {
        Some(LintFailure::Timeout { .. }) => {}
        // Show enough to diagnose a recurrence (which failure variant, which tool,
        // how long it took) instead of a bare variant name.
        other => panic!(
            "expected a timeout, got {other:?} (tool={}, elapsed={:?}, peak_rss={} KiB)",
            report.tool, report.elapsed, report.peak_rss_kb
        ),
    }
    assert!(!Path::new(&spike_fixture()).exists() || true);
}

/// The crate's documented rule (lib.rs): slang exits 1 when it reported errors
/// but still wrote the AST; that is a normal result. Before the fix every
/// nonzero exit returned MissingOutput and threw the valid tree away.
#[cfg(unix)]
#[test]
fn a_nonzero_exit_with_a_parseable_ast_json_is_a_normal_result() {
    let _serial = serial();
    let dir = tempfile::Builder::new()
        .prefix("vd-hier-exit1-")
        .tempdir()
        .unwrap_or_else(|error| panic!("tempdir: {error}"));
    let script = dir.path().join("slang");
    let ast = fixture_dir().join("ast.json");
    fs::write(
        &script,
        format!(
            "#!/bin/sh\nprev=\"\"\nout=\"\"\nfor arg in \"$@\"; do\n  if [ \"$prev\" = \"--ast-json\" ]; then out=\"$arg\"; fi\n  prev=\"$arg\"\ndone\ncat '{}' > \"$out\"\necho 'fake slang: 1 error reported' >&2\nexit 1\n",
            ast.display()
        ),
    )
    .unwrap_or_else(|error| panic!("write: {error}"));
    {
        use std::os::unix::fs::PermissionsExt;
        let mut permissions = fs::metadata(&script)
            .unwrap_or_else(|error| panic!("stat: {error}"))
            .permissions();
        permissions.set_mode(0o755);
        fs::set_permissions(&script, permissions).unwrap_or_else(|error| panic!("chmod: {error}"));
    }
    let file = dir.path().join("top.sv");
    fs::write(&file, "module top;\nendmodule\n").unwrap_or_else(|error| panic!("write: {error}"));
    let options = HierarchyOptions {
        slang_binary: Some(script),
        top: Some("top".to_string()),
        ..HierarchyOptions::default()
    };
    let report = elaborate(&[file], &options);
    assert!(
        report.failure.is_none(),
        "a nonzero exit with valid AST JSON is a normal result: {:?}",
        report.failure
    );
    assert_eq!(paths(&report.instances), vec!["top", "top.u0", "top.u1"]);
}

/// The visible half of the module-tree failure: a child that dies before it can
/// write JSON must surface its own stderr (the loader's `GLIBC_2.35` line)
/// instead of only "produced no diagnostics".
#[cfg(unix)]
#[test]
fn a_child_that_dies_without_output_reports_its_stderr_line() {
    let _serial = serial();
    let dir = tempfile::Builder::new()
        .prefix("vd-hier-stderr-")
        .tempdir()
        .unwrap_or_else(|error| panic!("tempdir: {error}"));
    let script = dir.path().join("slang");
    fs::write(
        &script,
        "#!/bin/sh\necho 'version GLIBC_2.35 not found (required by libc.so.6)' >&2\nexit 1\n",
    )
    .unwrap_or_else(|error| panic!("write: {error}"));
    {
        use std::os::unix::fs::PermissionsExt;
        let mut permissions = fs::metadata(&script)
            .unwrap_or_else(|error| panic!("stat: {error}"))
            .permissions();
        permissions.set_mode(0o755);
        fs::set_permissions(&script, permissions).unwrap_or_else(|error| panic!("chmod: {error}"));
    }
    let file = dir.path().join("top.sv");
    fs::write(&file, "module top;\nendmodule\n").unwrap_or_else(|error| panic!("write: {error}"));
    let options = HierarchyOptions {
        slang_binary: Some(script),
        top: Some("top".to_string()),
        ..HierarchyOptions::default()
    };
    let report = elaborate(&[file], &options);
    match &report.failure {
        Some(LintFailure::MissingOutput { exit_code, .. }) => {
            assert_eq!(*exit_code, Some(1));
            assert!(
                report.summary().contains("GLIBC_2.35"),
                "the child's stderr line must be user-visible: {}",
                report.summary()
            );
        }
        other => panic!("expected MissingOutput, got {other:?}"),
    }
}

// --- T46 regressions: multiple roots, generate constructs, instance arrays ----
//
// The scale measurement found that the service returned 5 instances where the
// elaborated design has 11 000: `parse_design` walked only the first `Instance`
// of `design.members`, and `walk_instance` only descended into direct `Instance`
// members, so every instance inside a generate construct was invisible. These
// two tests pin the ground truth on a small real project
// (`tests/fixtures/hierarchy/project/`) plus its captured AST, and the third
// re-elaborates the same project with the real tool.

fn captured_multi_root_ast() -> String {
    fs::read_to_string(fixture_dir().join("multi-root-generate.json"))
        .unwrap_or_else(|error| panic!("reading multi-root-generate.json: {error}"))
}

fn multi_root_project_files() -> Vec<PathBuf> {
    let project = fixture_dir().join("project");
    let mut files: Vec<PathBuf> = fs::read_dir(&project)
        .unwrap_or_else(|error| panic!("reading {}: {error}", project.display()))
        .filter_map(|entry| entry.ok().map(|entry| entry.path()))
        .filter(|path| path.extension().is_some_and(|extension| extension == "sv"))
        .collect();
    files.sort();
    files
}

#[test]
fn every_design_root_is_elaborated_not_only_the_first() {
    let report =
        parse_ast_json(&captured_multi_root_ast()).unwrap_or_else(|error| panic!("parse: {error}"));
    let roots: Vec<&str> = report
        .instances
        .iter()
        .filter(|node| !node.path.contains('.'))
        .map(|node| node.path.as_str())
        .collect();
    // Three modules are elaborated as design roots (an instance array, and two
    // plain tops); the old walker returned the first one only.
    assert_eq!(roots, vec!["arr", "top1", "top2"]);
    // 19 elaborated instances: arr + its 2 array elements (each a `mid`) with
    // 3 generate instances each, and top1/top2 with u_mid + 3 generate
    // instances each. The captured AST serialises `mid`'s body once (slang
    // deduplicates bodies by address); the walker must expand it per instance.
    assert_eq!(report.instances.len(), 19, "{:?}", paths(&report.instances));
}

#[test]
fn generate_constructs_and_instance_arrays_are_walked() {
    let report =
        parse_ast_json(&captured_multi_root_ast()).unwrap_or_else(|error| panic!("parse: {error}"));

    let generated = report
        .instance("top1.u_mid.g_leaf[1].u")
        .unwrap_or_else(|| panic!("top1.u_mid.g_leaf[1].u was not elaborated"));
    assert_eq!(generated.module, "leaf");
    assert!(generated.file.ends_with("mid.sv"), "{:?}", generated.file);
    assert_eq!(
        generated.line, 5,
        "0-based line of the instantiation in the loop"
    );

    // An `if` generate block keeps its label; a loop iteration uses its index so
    // two iterations never share a path.
    assert!(report.instance("top1.u_mid.g_if.u_if").is_some());
    assert!(report.instance("top1.u_mid.g_leaf[0].u").is_some());
    assert!(report.instance("top1.u_mid.g_leaf[1].u").is_some());

    // The instance array contributes one instance per element.
    assert_eq!(
        report
            .instance("arr.u_arr[0]")
            .map(|node| node.module.as_str()),
        Some("mid")
    );
    assert_eq!(
        report
            .instance("arr.u_arr[1]")
            .map(|node| node.module.as_str()),
        Some("mid")
    );
}

#[test]
fn ports_inside_a_generate_block_reach_the_parent_signal() {
    let report =
        parse_ast_json(&captured_multi_root_ast()).unwrap_or_else(|error| panic!("parse: {error}"));
    // `t[g]` binds through a bit select; the endpoint belongs to the base net
    // `top1.u_mid.t`, so the signal must list both generated leaves as drivers.
    let t = report
        .signal("top1.u_mid.t")
        .unwrap_or_else(|| panic!("top1.u_mid.t"));
    let drivers: Vec<&str> = t
        .drivers
        .iter()
        .map(|driver| driver.path.as_str())
        .collect();
    assert!(drivers.contains(&"top1.u_mid.g_leaf[0].u.b"), "{drivers:?}");
    assert!(drivers.contains(&"top1.u_mid.g_leaf[1].u.b"), "{drivers:?}");

    let a = report
        .signal("top1.u_mid.a")
        .unwrap_or_else(|| panic!("top1.u_mid.a"));
    let loads: Vec<&str> = a.loads.iter().map(|load| load.path.as_str()).collect();
    assert!(loads.contains(&"top1.u_mid.g_leaf[0].u.a"), "{loads:?}");
    assert!(loads.contains(&"top1.u_mid.g_if.u_if.a"), "{loads:?}");
}

#[test]
fn navigation_finds_both_directions_in_a_deep_elaborated_design() -> std::io::Result<()> {
    use std::fmt::Write as _;
    use std::sync::atomic::AtomicBool;

    let _serial = serial();
    let project = tempfile::tempdir()?;
    let file = project.path().join("design.sv");
    let mut design = String::from(
        "module layer_0(input logic d, output logic q);\n  wire signal;\n  assign signal = d;\n  assign q = signal;\nendmodule\n",
    );
    for depth in 1..64 {
        writeln!(
            design,
            "module layer_{depth}(input logic d, output logic q);\n  layer_{} u(d, q);\nendmodule",
            depth - 1
        )
        .map_err(std::io::Error::other)?;
    }
    fs::write(&file, design)?;
    let options = HierarchyOptions {
        slang_binary: Some(slang_binary()),
        top: Some("layer_63".to_string()),
        ..HierarchyOptions::default()
    };
    let (report, _) = elaborate_navigation(
        std::slice::from_ref(&file),
        &options,
        project.path(),
        &AtomicBool::new(false),
    );
    assert!(report.failure.is_none(), "{:?}", report.failure);
    assert_eq!(report.instances.len(), 64);
    let trace = TraceIndex::from_report(report);
    for (driver, line, column) in [(true, 2, 9), (false, 3, 13)] {
        let response = trace.query(&file, 1, 7, driver, false);
        assert_eq!(response["matched"], 1, "{response}");
        assert_eq!(
            response["roots"][0]["children"][0]["location"],
            serde_json::json!({"file": file, "line": line, "column": column}),
            "{response}"
        );
    }
    Ok(())
}

#[test]
fn navigation_traces_through_a_large_elaborated_project() -> std::io::Result<()> {
    use std::io::{BufWriter, Write as _};
    use std::sync::atomic::AtomicBool;

    let _serial = serial();
    let project = tempfile::tempdir()?;
    let file = project.path().join("design.sv");
    fs::write(
        &file,
        "module top(input logic d, output logic q);\n  wire signal;\n  assign signal = d;\n  assign q = signal;\nendmodule\n",
    )?;
    let noise = project.path().join("noise.sv");
    let mut source = BufWriter::new(fs::File::create(&noise)?);
    writeln!(source, "module unrelated;")?;
    for block in 0..34 {
        writeln!(
            source,
            "  initial begin : noise_{block}\n    integer local_value;"
        )?;
        for _ in 0..6_000 {
            writeln!(source, "    local_value = 1;")?;
        }
        writeln!(source, "  end")?;
    }
    writeln!(source, "endmodule")?;
    source.flush()?;

    let options = HierarchyOptions {
        slang_binary: Some(slang_binary()),
        ..HierarchyOptions::default()
    };
    let (report, _) = elaborate_navigation(
        &[file.clone(), noise],
        &options,
        project.path(),
        &AtomicBool::new(false),
    );
    assert!(report.failure.is_none(), "{:?}", report.failure);
    assert_eq!(report.instances.len(), 2);
    assert_eq!(report.signals.len(), 3);
    let trace = TraceIndex::from_report(report);
    for (driver, line, column, from, to) in [
        (true, 2, 9, "top.d", "top.signal"),
        (false, 3, 13, "top.signal", "top.q"),
    ] {
        let response = trace.query(&file, 1, 7, driver, false);
        assert_eq!(response["matched"], 1, "{response}");
        let endpoint = &response["roots"][0]["children"][0];
        assert_eq!(endpoint["from"], from, "{response}");
        assert_eq!(endpoint["to"], to, "{response}");
        assert_eq!(
            endpoint["location"],
            serde_json::json!({"file": file, "line": line, "column": column}),
            "{response}"
        );
    }
    Ok(())
}

#[test]
fn navigation_keeps_large_procedural_traces_and_aliased_ports() -> std::io::Result<()> {
    use std::io::{BufWriter, Write as _};
    use std::sync::atomic::AtomicBool;

    const ASSIGNMENTS: usize = 80_000;
    let _serial = serial();
    let project = tempfile::tempdir()?;
    let leaf = project.path().join("leaf.sv");
    let mut source = BufWriter::new(fs::File::create(&leaf)?);
    writeln!(
        source,
        "module leaf(input logic d, output logic q);\n  logic signal;\n  always_comb begin"
    )?;
    for _ in 0..ASSIGNMENTS {
        writeln!(source, "    signal = d;")?;
    }
    writeln!(source, "  end\n  assign q = signal;\nendmodule")?;
    source.flush()?;
    let top = project.path().join("top.sv");
    fs::write(
        &top,
        "module mid(input logic d, output logic q);\n  leaf child(d,q);\nendmodule\nmodule top(input logic d, output logic [1:0] q);\n  mid first(d,q[0]);\n  mid second(d,q[1]);\nendmodule\n",
    )?;
    let options = HierarchyOptions {
        slang_binary: Some(slang_binary()),
        top: Some("top".to_owned()),
        ..HierarchyOptions::default()
    };
    let (report, _) = elaborate_navigation(
        &[top, leaf.clone()],
        &options,
        project.path(),
        &AtomicBool::new(false),
    );
    assert!(report.failure.is_none(), "{:?}", report.failure);
    assert_eq!(
        paths(&report.instances),
        [
            "top",
            "top.first",
            "top.first.child",
            "top.second",
            "top.second.child"
        ]
    );
    let top_output = report
        .signal("top.q")
        .ok_or_else(|| std::io::Error::other("missing top output"))?;
    assert!(top_output
        .drivers
        .iter()
        .map(|driver| driver.path.as_str())
        .eq(["top.first.q", "top.second.q"]));
    for instance in ["top.first", "top.second"] {
        let output = report
            .signal(&format!("{instance}.q"))
            .ok_or_else(|| std::io::Error::other(format!("missing output in {instance}")))?;
        assert_eq!(output.drivers[0].path, format!("{instance}.child.q"));
        assert_eq!(output.drivers[0].kind, EndpointKind::InstanceOutputPort);
        let signal = report
            .signal(&format!("{instance}.child.signal"))
            .ok_or_else(|| std::io::Error::other(format!("missing signal in {instance}")))?;
        assert_eq!(signal.drivers.len(), ASSIGNMENTS);
        let driver = &signal.drivers[0];
        assert_eq!(driver.kind, EndpointKind::Procedural);
        assert_eq!(
            driver.source.as_deref(),
            Some(format!("{instance}.child.d").as_str())
        );
        assert_eq!((&driver.file, driver.line, driver.column), (&leaf, 3, 4));
        assert_eq!(signal.drivers[ASSIGNMENTS - 1].line, 80_002);
    }
    let trace = TraceIndex::from_report(report);
    let loads = trace.query(&leaf, 1, 8, false, false);
    assert_eq!(loads["matched"], 2, "{loads}");
    assert_eq!(loads["roots"][0]["children"][0]["to"], "top.first.child.q");
    assert_eq!(loads["roots"][1]["children"][0]["to"], "top.second.child.q");
    Ok(())
}

#[test]
fn editor_trace_keeps_late_selectable_wire_past_the_old_graph_budget() -> std::io::Result<()> {
    use std::io::{BufWriter, Write as _};
    use std::sync::atomic::AtomicBool;

    const WIRES: u32 = 410_000;
    let _serial = serial();
    // The old graph charged absolute path lengths for every declaration.
    let project = tempfile::Builder::new()
        .prefix("vedit-editor-signal-trace-previous-graph-cap-regression-")
        .tempdir()?;
    let top = project.path().join("design.sv");
    let wires = project.path().join("noise.svh");
    fs::write(
        &top,
        "module top(input logic d, output logic q);\n  wire signal;\n  assign signal = d;\n  assign q = signal;\n  `include \"noise.svh\"\nendmodule\n",
    )?;
    let mut source = BufWriter::new(fs::File::create(&wires)?);
    for wire in 0..WIRES {
        writeln!(source, "  wire unused_{wire};")?;
    }
    source.flush()?;
    let options = HierarchyOptions {
        slang_binary: Some(slang_binary()),
        ..HierarchyOptions::default()
    };
    let cancel = AtomicBool::new(false);
    let (trace, dependencies) = elaborate_trace(
        std::slice::from_ref(&top),
        &options,
        project.path(),
        &cancel,
    )
    .map_err(|failure| std::io::Error::other(failure.user_message()))?;
    assert!(dependencies.contains(&wires), "{dependencies:?}");
    let late = trace.query(&wires, WIRES - 1, 7, true, false);
    assert_eq!(late["matched"], 1, "{late}");
    assert_eq!(
        late["roots"][0]["path"],
        format!("top.unused_{}", WIRES - 1)
    );
    assert_eq!(
        late["roots"][0]["location"],
        serde_json::json!({"file": wires, "line": WIRES - 1, "column": 7})
    );
    assert_eq!(late["roots"][0]["children"], serde_json::json!([]));
    for (drivers, line, column, from, to) in [
        (true, 2, 9, "top.d", "top.signal"),
        (false, 3, 13, "top.signal", "top.q"),
    ] {
        let response = trace.query(&top, 1, 7, drivers, false);
        assert_eq!(response["matched"], 1, "{response}");
        let endpoint = &response["roots"][0]["children"][0];
        assert_eq!(endpoint["from"], from, "{response}");
        assert_eq!(endpoint["to"], to, "{response}");
        assert_eq!(
            endpoint["location"],
            serde_json::json!({"file": top, "line": line, "column": column})
        );
    }
    Ok(())
}

#[cfg(target_os = "linux")]
#[test]
fn navigation_elaborates_a_command_line_larger_than_exec_allows() -> std::io::Result<()> {
    use std::os::unix::fs::PermissionsExt;
    use std::sync::atomic::AtomicBool;

    let _serial = serial();
    let project = tempfile::tempdir()?;
    let root = project.path();
    let rtl = PathBuf::from("rtl dir's #$HOME \"quoted\"");
    let top = rtl.join("top.sv");
    fs::create_dir(root.join(&rtl))?;
    fs::write(
        root.join(&top),
        "`include \"trace.svh\"\nmodule top(input wire d, output wire q);\n  if (`TRACE_ON && (`TRACE_TEXT == \"literal $HOME # ' text\")) begin : active\n    leaf u(d, q);\n  end else assign q = 1'b0;\nendmodule\n",
    )?;
    let header_dir = PathBuf::from("inc dir's #$HOME");
    fs::create_dir(root.join(&header_dir))?;
    fs::write(
        root.join(&header_dir).join("trace.svh"),
        "`define TRACE_ON 1\n",
    )?;
    fs::create_dir(root.join("later"))?;
    fs::write(root.join("later/trace.svh"), "`define TRACE_ON 0\n")?;
    let leaf = rtl.join("leaf lib.sv");
    fs::write(
        root.join(&leaf),
        "module leaf(input wire d, output wire q);\n  wire signal;\n  assign signal = d;\n  assign q = signal;\n  extra x();\nendmodule\n",
    )?;
    let lib_dir = PathBuf::from("library dir");
    fs::create_dir(root.join(&lib_dir))?;
    fs::write(
        root.join(&lib_dir).join("extra.sv"),
        "module extra; endmodule\n",
    )?;

    fs::write(
        root.join("slang-path"),
        slang_binary()
            .canonicalize()?
            .as_os_str()
            .as_encoded_bytes(),
    )?;
    let wrapper = root.join("slang-wrapper");
    fs::write(
        &wrapper,
        "#!/bin/sh\nprintf '%s\\n' \"$1\" \"$2\" >> launch-log\nslang=$(cat slang-path)\nexec \"$slang\" \"$@\"\n",
    )?;
    fs::set_permissions(&wrapper, fs::Permissions::from_mode(0o700))?;
    let mut options = HierarchyOptions {
        slang_binary: Some(wrapper),
        top: Some("top".to_string()),
        include_dirs: vec![header_dir, PathBuf::from("later")],
        defines: vec![String::from("TRACE_TEXT=\"literal $HOME # ' text\"")],
        lib_files: vec![leaf.clone()],
        lib_dirs: vec![lib_dir],
        ..HierarchyOptions::default()
    };

    let cancel = AtomicBool::new(false);
    let (small, _) = elaborate_navigation(std::slice::from_ref(&top), &options, root, &cancel);
    assert!(small.failure.is_none(), "{:?}", small.failure);
    assert_eq!(
        paths(&small.instances),
        vec!["top", "top.active.u", "top.active.u.x"]
    );
    let long_dir: PathBuf = (0..5).map(|_| "nested".repeat(33)).collect();
    fs::create_dir_all(root.join(&long_dir))?;
    let mut files = vec![top];
    for index in 0..2200 {
        let file = long_dir.join(format!("empty-{index:04}.sv"));
        fs::write(root.join(&file), "// intentionally empty\n")?;
        files.push(file);
    }
    options
        .defines
        .push(format!("UNUSED={}", "x".repeat(140 * 1024)));
    let path_bytes: usize = files.iter().map(|path| path.as_os_str().len() + 1).sum();
    println!(
        "files={} argv_path_bytes={path_bytes} long_define_bytes={}",
        files.len(),
        options.defines[1].len()
    );
    let (large, dependencies) = elaborate_navigation(&files, &options, root, &cancel);
    assert!(large.failure.is_none(), "{:?}", large.failure);
    assert_eq!(paths(&large.instances), paths(&small.instances));
    let leaf = root.join(leaf);
    assert!(
        dependencies.contains(&leaf),
        "relative library dependency is missing"
    );
    let trace = TraceIndex::from_report(large);
    for (driver, line, column) in [(true, 2, 9), (false, 3, 13)] {
        let response = trace.query(&leaf, 1, 7, driver, false);
        assert_eq!(
            response["roots"][0]["children"][0]["location"],
            serde_json::json!({"file": leaf, "line": line, "column": column})
        );
    }
    let launches = fs::read_to_string(root.join("launch-log"))?;
    let launches: Vec<_> = launches.lines().collect();
    assert_eq!(
        launches.len(),
        4,
        "one slang invocation per request: {launches:?}"
    );
    assert_eq!(&launches[..3], &["--top", "top", "-f"]);
    assert!(
        !Path::new(launches[3]).exists(),
        "response file should have been cleaned up"
    );
    Ok(())
}

#[test]
fn the_real_tool_elaborates_every_root_and_generate_instantiation() {
    let _serial = serial();
    let files = multi_root_project_files();
    assert!(
        !files.is_empty(),
        "the regression project must ship sources"
    );
    let options = HierarchyOptions {
        slang_binary: Some(slang_binary()),
        top: None,
        ..HierarchyOptions::default()
    };
    let report = elaborate(&files, &options);
    assert!(report.failure.is_none(), "{:?}", report.failure);
    assert_eq!(
        report.instances.len(),
        19,
        "elaborated instance count (see `path`): {:?}",
        paths(&report.instances)
    );
    let roots: Vec<&str> = report
        .instances
        .iter()
        .filter(|node| !node.path.contains('.'))
        .map(|node| node.path.as_str())
        .collect();
    assert_eq!(roots, vec!["arr", "top1", "top2"]);
    assert!(
        report.instance("top2.u_mid.g_leaf[1].u").is_some(),
        "generate instances are present: {:?}",
        paths(&report.instances)
    );
    assert!(
        report
            .signal("top2.u_mid.t")
            .is_some_and(|signal| !signal.drivers.is_empty()),
        "the generate-block output drives the parent net"
    );
}
