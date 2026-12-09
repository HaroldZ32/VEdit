//! Project-wide instance hierarchy and signal driver/load (T7).
//!
//! The spike (`evidence/w2-spike/`) proved the path: `slang --top <top>
//! --ast-json <file> --ast-json-source-info` elaborates the project file set and
//! serialises the *elaborated* design. This module runs that command and turns
//! the JSON into the two answers the UI needs:
//!
//! * [`InstanceNode`] — every elaborated instance with its hierarchical path
//!   (`top.u0`, `top.u1`), its module definition and the **instantiation site**
//!   (`file:line:column`), which is what a double-click jumps to (AC-3.1);
//! * [`SignalInfo`] — for every net of every instance, the drivers and loads with
//!   their exact positions, plus the driver chain that continues inside a child
//!   instance (`top.link ← top.u0.q ← top.u0.state ← always_ff`, AC-3.2).
//!
//! # Shape notes that cost the spike time (they are load-bearing here)
//!
//! * **Only the cwd decides whether paths resolve**: the child runs with
//!   `current_dir = project_root` (the first file's root); with any other cwd the
//!   `source_file` values degrade to a sibling of the project root.
//! * **Instance bodies are deduplicated**: the second instance of one module
//!   serialises `"body": "<addr> <name>"` instead of a body copy, so the walker
//!   resolves bodies by address ([`Bodies`]).
//! * Positions come 1-based from slang; this module exposes **0-based** lines and
//!   columns, matching `VdDiagnostic` and the editor's model.
//!
//! # Bounds (AC-3.5)
//!
//! [`HierarchyOptions::timeout`] bounds the compiler run. The legacy hierarchy
//! limits the raw JSON size. Editor navigation streams its input and bounds the
//! retained AST and the expanded graph separately.

use std::collections::{HashMap, HashSet};
use std::path::{Path, PathBuf};
use std::process::{Command, Stdio};
use std::sync::atomic::{AtomicBool, Ordering};
use std::time::{Duration, Instant, SystemTime};

use serde_json::Value;

use crate::binary::{
    resolve_binary_for_current_process, sanitize_tool_child_env, BinaryResolution,
};
use crate::engine::{
    push_slang_preprocessor_args, slang_project_uses_single_unit, SLANG_SINGLE_UNIT,
};
use crate::process::{
    receive_capped, spawn_reader, spawn_reader_with_limit, terminate, termination_signal,
};
use crate::LintFailure;

pub(crate) mod catalog_diagnostics;
mod navigation;

use catalog_diagnostics::CatalogDiagnostics;
pub use navigation::TraceIndex;

/// Default budget for one elaboration run.
pub const DEFAULT_TIMEOUT: Duration = Duration::from_secs(30);
/// Default cap for the `--ast-json` file.
pub const DEFAULT_MAX_JSON_BYTES: usize = 256 * 1024 * 1024;
/// Projects larger than this many files get a file-count advisory (AC-3.5).
pub const DEFAULT_MAX_FILES: usize = 10_000;
const FILE_COUNT_WARNING_PREFIX: &str = "the project has ";

fn file_count_warning(count: usize, limit: usize) -> Option<String> {
    (count > limit).then(|| {
        format!(
            "{FILE_COUNT_WARNING_PREFIX}{count} files (limit {limit}): elaboration may take longer than usual"
        )
    })
}
/// Designs with more instances than this are reported as oversized (AC-3.5).
pub const DEFAULT_MAX_INSTANCES: usize = 10_000;
/// How often the child is checked for exit / timeout. Elaboration runs are short
/// (milliseconds on the spike fixture), so the peak-RSS sample must be taken
/// often enough to catch the child while it is alive.
const POLL_INTERVAL: Duration = Duration::from_millis(1);

/// Options for one elaboration run.
#[derive(Debug, Clone)]
pub struct HierarchyOptions {
    /// Explicit slang binary (tests, packaging).
    pub slang_binary: Option<PathBuf>,
    /// Top module; `None` lets slang pick the roots.
    pub top: Option<String>,
    /// Project include dirs (`-I`).
    pub include_dirs: Vec<PathBuf>,
    /// Project defines (`-D`).
    pub defines: Vec<String>,
    /// Project library files (`-v`).
    pub lib_files: Vec<PathBuf>,
    /// Project library search directories (`-y`).
    pub lib_dirs: Vec<PathBuf>,
    /// Wall-clock budget for the run. `Duration::MAX` disables the deadline.
    pub timeout: Duration,
    /// Raw AST JSON limit for the legacy hierarchy report. Editor navigation
    /// uses independent retention limits.
    pub max_json_bytes: usize,
    /// Oversize threshold for the file set (AC-3.5).
    pub max_files: usize,
    /// Oversize threshold for the instance count (AC-3.5).
    pub max_instances: usize,
}

impl Default for HierarchyOptions {
    fn default() -> Self {
        Self {
            slang_binary: None,
            top: None,
            include_dirs: Vec::new(),
            defines: Vec::new(),
            lib_files: Vec::new(),
            lib_dirs: Vec::new(),
            timeout: DEFAULT_TIMEOUT,
            max_json_bytes: DEFAULT_MAX_JSON_BYTES,
            max_files: DEFAULT_MAX_FILES,
            max_instances: DEFAULT_MAX_INSTANCES,
        }
    }
}

/// One elaborated instance.
#[derive(Debug, Clone, PartialEq, Eq)]
pub struct InstanceNode {
    /// Hierarchical path (`top`, `top.u0`, …).
    pub path: String,
    /// Module name of the instance body.
    pub module: String,
    /// File of the instantiation site.
    pub file: PathBuf,
    /// 0-based line of the instantiation site.
    pub line: u32,
    /// 0-based column of the instantiation site.
    pub column: u32,
}

/// Why an endpoint drives or loads a signal.
#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub enum EndpointKind {
    /// An instance output port bound to the net.
    InstanceOutputPort,
    /// An instance input port reading the net.
    InstanceInputPort,
    /// A continuous assignment (`assign lhs = rhs`).
    ContinuousAssign,
    /// A procedural assignment inside an `always_*` / `initial` block.
    Procedural,
}

impl EndpointKind {
    /// Stable label for the UI and the C ABI.
    #[must_use]
    pub const fn as_str(self) -> &'static str {
        match self {
            Self::InstanceOutputPort => "instance-output-port",
            Self::InstanceInputPort => "instance-input-port",
            Self::ContinuousAssign => "continuous-assign",
            Self::Procedural => "procedural",
        }
    }

    /// Stable numeric code for the C ABI.
    #[must_use]
    pub const fn code(self) -> i32 {
        match self {
            Self::InstanceOutputPort => 0,
            Self::InstanceInputPort => 1,
            Self::ContinuousAssign => 2,
            Self::Procedural => 3,
        }
    }
}

/// One driver or load: where and by what.
#[derive(Debug, Clone, PartialEq, Eq)]
pub struct Endpoint {
    /// Hierarchical path of the driving/loading symbol (`top.u0.q`).
    pub path: String,
    /// File of the position.
    pub file: PathBuf,
    /// 0-based line.
    pub line: u32,
    /// 0-based column.
    pub column: u32,
    /// What kind of construct this is.
    pub kind: EndpointKind,
    /// Extra label (`AlwaysFF`, `assign`, port name …).
    pub detail: String,
    /// For [`EndpointKind::ContinuousAssign`] drivers: the net the assignment
    /// reads (the next hop of the driver chain).
    pub source: Option<String>,
}

/// Everything the service knows about one net.
#[derive(Debug, Clone, PartialEq, Eq)]
pub struct SignalInfo {
    /// Hierarchical path of the net (`top.link`).
    pub path: String,
    /// `Net`, `Variable` or `Port` as slang serialises it.
    pub kind: String,
    /// Declaration position, when slang serialises one.
    pub declaration: Option<(PathBuf, u32, u32)>,
    /// Constructs that drive the net.
    pub drivers: Vec<Endpoint>,
    /// Constructs that read the net.
    pub loads: Vec<Endpoint>,
    /// Driver chain that continues inside a child instance (AC-3.2).
    pub chain: Vec<Endpoint>,
    occurrences: Vec<(PathBuf, u32, u32)>,
}

/// One elaboration result.
#[derive(Debug, Clone)]
pub struct HierarchyReport {
    /// The tool that ran (resolved binary's name).
    pub tool: String,
    /// The top that was requested (`None` = slang picked the roots).
    pub top: Option<String>,
    /// Instances, parents first.
    pub instances: Vec<InstanceNode>,
    /// Nets, in instance order.
    pub signals: Vec<SignalInfo>,
    /// Wall-clock time of the run.
    pub elapsed: Duration,
    /// Peak RSS of the child in KiB (sampled from `/proc/<pid>/status`).
    pub peak_rss_kb: u64,
    /// Set when the project exceeded the declared size limits (AC-3.5).
    pub warning: Option<String>,
    /// `None` on success; a typed failure otherwise.
    pub failure: Option<LintFailure>,
}

impl HierarchyReport {
    /// One-line summary for the status bar.
    #[must_use]
    pub fn summary(&self) -> String {
        match &self.failure {
            Some(failure) => failure.user_message(),
            None => format!(
                "{} instance(s), {} net(s), {} ms, {:.1} MB",
                self.instances.len(),
                self.signals.len(),
                self.elapsed.as_millis(),
                self.peak_rss_kb as f64 / 1024.0
            ),
        }
    }

    /// The instance under `path`, if any.
    #[must_use]
    pub fn instance(&self, path: &str) -> Option<&InstanceNode> {
        self.instances.iter().find(|node| node.path == path)
    }

    /// The net under `path`, if any.
    #[must_use]
    pub fn signal(&self, path: &str) -> Option<&SignalInfo> {
        self.signals.iter().find(|signal| signal.path == path)
    }
}

fn empty_report(top: Option<String>) -> HierarchyReport {
    HierarchyReport {
        tool: "slang".to_string(),
        top,
        instances: Vec::new(),
        signals: Vec::new(),
        elapsed: Duration::ZERO,
        peak_rss_kb: 0,
        warning: None,
        failure: None,
    }
}

#[derive(Clone, Copy)]
pub(crate) enum AstCompilationUnits {
    Project,
    IndependentWithOrderedFallback,
    Independent,
}

/// Elaborate `files` and return the hierarchy + driver/load report.
#[must_use]
pub fn elaborate(files: &[PathBuf], options: &HierarchyOptions) -> HierarchyReport {
    elaborate_impl(
        files,
        options,
        AstCompilationUnits::Project,
        None,
        None,
        None,
        false,
    )
}

/// Elaborate the explicit filelist from its project root for editor navigation.
#[must_use]
pub fn elaborate_navigation(
    files: &[PathBuf],
    options: &HierarchyOptions,
    root: &Path,
    cancel: &AtomicBool,
) -> (HierarchyReport, Vec<PathBuf>) {
    let mut dependencies = Vec::new();
    let report = elaborate_impl(
        files,
        options,
        AstCompilationUnits::Independent,
        None,
        Some(cancel),
        Some((root, &mut dependencies)),
        false,
    );
    (report, dependencies)
}

/// Build the editor's disk-backed trace snapshot using one slang elaboration.
///
/// # Errors
/// Returns a typed compiler, snapshot, cancellation or index failure.
pub fn elaborate_trace(
    files: &[PathBuf],
    options: &HierarchyOptions,
    root: &Path,
    cancel: &AtomicBool,
) -> Result<(TraceIndex, Vec<PathBuf>), LintFailure> {
    let mut dependencies = Vec::new();
    let mut index = None;
    let mut sink = |path: &Path, exit: Option<i32>, stderr: &str, _: &str, _: bool| {
        let (index_result, instances) = navigation::build_trace(path, root, cancel)?;
        let partial = match exit {
            Some(0) => None,
            Some(code) => {
                let line = stderr.lines().map(str::trim).find(|line| !line.is_empty());
                let detail: String = line.into_iter().flat_map(str::chars).take(200).collect();
                let message =
                    format!("Slang exited with code {code}. Signal connections may be incomplete.");
                Some(if detail.is_empty() {
                    message
                } else {
                    format!("{message} {detail}")
                })
            }
            None => return Err(missing_output(exit, stderr)),
        };
        index = Some((index_result, instances, partial));
        Ok(())
    };
    let report = elaborate_impl(
        files,
        options,
        AstCompilationUnits::Independent,
        Some(&mut sink),
        Some(cancel),
        Some((root, &mut dependencies)),
        false,
    );
    if let Some(failure) = report.failure {
        return Err(failure);
    }
    let Some((mut index, instances, partial)) = index else {
        return Err(LintFailure::InvalidAstJson {
            message: "the elaboration did not produce a signal trace snapshot".to_owned(),
        });
    };
    index.set_run_info(
        report.elapsed,
        report.peak_rss_kb,
        instances,
        report.warning,
        options.max_instances,
        partial,
    );
    Ok((index, dependencies))
}

/// Elaborate `files` and let `parse` interpret the raw `--ast-json` document
/// instead of parsing it into the hierarchy's instance/net lists.
///
/// The module catalog needs the same `slang` invocation, binary resolution, cwd
/// rule, timeout and size handling as [`elaborate`] but a different
/// interpretation of the document, and it must not pay for the hierarchy parse
/// first. One runner keeps the two products from drifting on how the tool is
/// invoked; the returned report still carries the tool name, the elapsed time,
/// the peak RSS and the typed failure, only with empty `instances`/`signals`.
///
/// The closure receives the PATH, not the text: the catalog streams the
/// document, so the runner must not read it into memory first.
pub(crate) fn run_ast_json<T>(
    files: &[PathBuf],
    options: &HierarchyOptions,
    units: AstCompilationUnits,
    mut parse: impl FnMut(&Path, Option<i32>, &str) -> Result<T, LintFailure>,
) -> (HierarchyReport, Option<T>) {
    run_ast_json_cancellable(
        files,
        options,
        units,
        |path, code, stderr, _, _| parse(path, code, stderr),
        None,
        false,
    )
}

/// [`run_ast_json`] with a cancellation flag the caller can raise from another
/// thread; raising it kills the `slang` child and reports
/// [`LintFailure::Cancelled`].
///
/// Separate from [`run_ast_json`] so the callers that have no job to cancel (the
/// rename index) keep their signature: a cancellation seam that every caller must
/// spell is a seam nobody uses.
pub(crate) fn run_ast_json_cancellable<T>(
    files: &[PathBuf],
    options: &HierarchyOptions,
    units: AstCompilationUnits,
    mut parse: impl FnMut(&Path, Option<i32>, &str, &str, bool) -> Result<T, LintFailure>,
    cancel: Option<&AtomicBool>,
    trace_includes: bool,
) -> (HierarchyReport, Option<T>) {
    let mut captured: Option<T> = None;
    let report = {
        let mut sink = |path: &Path,
                        exit_code: Option<i32>,
                        stderr: &str,
                        stdout: &str,
                        single_unit: bool|
         -> Result<(), LintFailure> {
            captured = Some(parse(path, exit_code, stderr, stdout, single_unit)?);
            Ok(())
        };
        elaborate_impl(
            files,
            options,
            units,
            Some(&mut sink),
            cancel,
            None,
            trace_includes,
        )
    };
    (report, captured)
}

/// What the caller does with the `--ast-json` file while its tempdir is alive.
type JsonSink<'a> =
    Option<&'a mut dyn FnMut(&Path, Option<i32>, &str, &str, bool) -> Result<(), LintFailure>>;

fn elaborate_impl(
    files: &[PathBuf],
    options: &HierarchyOptions,
    units: AstCompilationUnits,
    mut on_json: JsonSink<'_>,
    cancel: Option<&AtomicBool>,
    navigation: Option<(&Path, &mut Vec<PathBuf>)>,
    trace_includes: bool,
) -> HierarchyReport {
    let started = Instant::now();
    let trace_started = navigation.as_ref().map(|_| SystemTime::now());
    let mut report = empty_report(options.top.clone());
    if files.is_empty() {
        report.failure = Some(LintFailure::Io {
            message: "the project file set is empty: nothing to elaborate".to_string(),
        });
        return report;
    }
    let temp = match tempfile::Builder::new().prefix("vd-hier-").tempdir() {
        Ok(temp) => temp,
        Err(error) => {
            report.failure = Some(LintFailure::Io {
                message: format!("creating a temporary directory failed: {error}"),
            });
            return report;
        }
    };
    let json_path = temp.path().join("ast.json");
    let dep_path = temp.path().join("deps.txt");

    let mut argv: Vec<std::ffi::OsString> = Vec::new();
    if let Some(top) = &options.top {
        argv.push(std::ffi::OsString::from("--top"));
        argv.push(std::ffi::OsString::from(top));
    }
    argv.push(std::ffi::OsString::from("--ast-json"));
    let ast_output_arg = argv.len();
    argv.push(json_path.as_os_str().to_os_string());
    argv.push(std::ffi::OsString::from("--ast-json-source-info"));
    if trace_includes {
        argv.push(std::ffi::OsString::from("--show-parsed-files"));
    }
    let ast_flags = ast_output_arg - 1..argv.len();
    if navigation.is_some() {
        argv.push(std::ffi::OsString::from("--Mall"));
        argv.push(dep_path.as_os_str().to_os_string());
    }
    let multiple_units = slang_project_uses_single_unit(files);
    let single_unit = multiple_units && matches!(units, AstCompilationUnits::Project);
    let single_unit_arg = argv.len();
    if single_unit {
        argv.push(std::ffi::OsString::from(SLANG_SINGLE_UNIT));
    }
    push_slang_preprocessor_args(&mut argv, &options.include_dirs, &options.defines);
    if !options.lib_files.is_empty() {
        argv.push(std::ffi::OsString::from("--allow-lib-module-redef"));
    }
    for file in files {
        argv.push(file.as_os_str().to_os_string());
    }
    for lib_file in &options.lib_files {
        argv.push(std::ffi::OsString::from("-v"));
        argv.push(lib_file.as_os_str().to_os_string());
    }
    for lib_dir in &options.lib_dirs {
        argv.push(std::ffi::OsString::from("-y"));
        argv.push(lib_dir.as_os_str().to_os_string());
    }

    // Each invocation gets the whole file set and the same process controls.
    let root = navigation
        .as_ref()
        .map_or_else(|| project_root(files), |(root, _)| root.to_path_buf());
    let timeout = (options.timeout != Duration::MAX).then_some(options.timeout);
    let structural_catalog = matches!(units, AstCompilationUnits::IndependentWithOrderedFallback);
    let run_tool = |args: &[std::ffi::OsString], timeout| {
        let catalog_args = structural_catalog.then(|| {
            let ast = Path::new(&args[ast_output_arg]);
            let mut args = args.to_vec();
            args.extend([
                "--diag-json".into(),
                ast.with_extension("diagnostics.json").into_os_string(),
            ]);
            args
        });
        run_tool_at(
            &root,
            options.slang_binary.as_deref(),
            catalog_args.as_deref().unwrap_or(args),
            timeout,
            cancel,
            trace_includes,
            navigation.as_ref().map(|_| temp.path()),
        )
    };
    let run_mode = |args: &[std::ffi::OsString], path: PathBuf, mode_timeout| {
        let run = run_tool(args, mode_timeout);
        if !structural_catalog {
            return (run, path, None);
        }
        let remaining = || timeout.map(|budget| budget.saturating_sub(started.elapsed()));
        let (mut run, path, parallel_stderr) = recover_catalog_null_tree(
            run,
            args,
            ast_output_arg,
            path,
            remaining(),
            cancel,
            &run_tool,
        );
        // The diagnostic limit can put every visible error on an untimed
        // declaration. Establish whether any design error follows before
        // preferring this AST or describing the cause of a partial result.
        let capped_by_timescale = run.failure.is_none()
            && run.exit_code == Some(1)
            && CatalogDiagnostics::for_ast(&path)
                .is_some_and(|diagnostics| diagnostics.timescale_reached_limit());
        let retry_budget = remaining();
        if capped_by_timescale
            && retry_budget != Some(Duration::ZERO)
            && !cancel.is_some_and(|flag| flag.load(Ordering::SeqCst))
        {
            let diagnostics = path.with_extension("complete-diagnostics.json");
            let mut retry_args = args.to_vec();
            retry_args.drain(ast_flags.clone());
            if parallel_stderr.is_some() {
                retry_args.extend(["--threads".into(), "1".into()]);
            }
            retry_args.extend([
                "--error-limit".into(),
                "0".into(),
                "--diag-json".into(),
                diagnostics.as_os_str().to_os_string(),
            ]);
            let retry = run_tool_at(
                &root,
                options.slang_binary.as_deref(),
                &retry_args,
                retry_budget,
                cancel,
                false,
                navigation.as_ref().map(|_| temp.path()),
            );
            run.peak_rss_kb = run.peak_rss_kb.max(retry.peak_rss_kb);
            if matches!(retry.failure, Some(LintFailure::Cancelled)) {
                run.failure = retry.failure;
            } else if retry.failure.is_none()
                && retry.exit_code == Some(1)
                && CatalogDiagnostics::read(&diagnostics)
                    .is_some_and(|items| items.timescale.is_some() && !items.limit_reached)
            {
                // Keep the original AST, parsed-file trace and exit status. A
                // failed metadata update leaves the original capped diagnostics.
                if let Err(error) =
                    std::fs::rename(&diagnostics, path.with_extension("diagnostics.json"))
                {
                    eprintln!(
                        "vd-deeplint: could not keep additional catalog diagnostics: {error}"
                    );
                }
            }
        }
        (run, path, parallel_stderr)
    };
    let (mut run, json_path, parallel_stderr) = run_mode(&argv, json_path, timeout);
    let mut ordered_serial_failure = None;
    report.peak_rss_kb = run.peak_rss_kb;
    // The catalog preserves the independent-unit coverage of v0.6.1. An
    // ordered run can still recover sources that depend on shared macro state.
    let ordered_fallback = multiple_units
        && matches!(units, AstCompilationUnits::IndependentWithOrderedFallback)
        && run.failure.is_none();
    if let Some(sink) = on_json.as_mut().filter(|_| ordered_fallback) {
        let finish = |mut report: HierarchyReport, run: ToolRun| {
            report.tool = run.tool;
            report.elapsed = started.elapsed();
            if cancel.is_some_and(|flag| flag.load(Ordering::SeqCst)) {
                report.failure = Some(LintFailure::Cancelled);
            }
            report
        };
        let mut parse = |path: &Path, run: &ToolRun, single_unit| {
            ast_output_size(path, run.exit_code, &run.stderr)?;
            sink(path, run.exit_code, &run.stderr, &run.stdout, single_unit)
        };
        let only_missing_timescales = run.exit_code == Some(1)
            && CatalogDiagnostics::for_ast(&json_path)
                .is_some_and(|diagnostics| diagnostics.only_timescale_errors());
        if run.exit_code == Some(0) || only_missing_timescales {
            match parse(&json_path, &run, single_unit) {
                Ok(()) => return finish(report, run),
                Err(failure) => run.failure = Some(failure),
            }
        }
        let remaining = timeout.map(|budget| budget.saturating_sub(started.elapsed()));
        let retry_ordered = run.exit_code == Some(1)
            || matches!(run.failure, Some(LintFailure::InvalidAstJson { .. }));
        if retry_ordered
            && remaining != Some(Duration::ZERO)
            && !cancel.is_some_and(|flag| flag.load(Ordering::SeqCst))
        {
            let ordered_json = temp.path().join("ordered.json");
            argv[ast_output_arg] = ordered_json.as_os_str().to_os_string();
            argv.insert(single_unit_arg, std::ffi::OsString::from(SLANG_SINGLE_UNIT));
            let (retry, ordered_json, ordered_parallel_stderr) =
                run_mode(&argv, ordered_json, remaining);
            report.peak_rss_kb = report.peak_rss_kb.max(retry.peak_rss_kb);
            if matches!(retry.failure, Some(LintFailure::Cancelled)) {
                run.failure = retry.failure;
            } else if retry.failure.is_none() && matches!(retry.exit_code, Some(0 | 1)) {
                // A second diagnostic exit cannot displace a readable independent
                // partial tree. Walk that AST first and use the retry only if needed.
                if retry.exit_code == Some(1) && run.failure.is_none() {
                    match parse(&json_path, &run, single_unit) {
                        Ok(()) => return finish(report, run),
                        Err(failure) => run.failure = Some(failure),
                    }
                }
                if !matches!(run.failure, Some(LintFailure::Cancelled)) {
                    match parse(&ordered_json, &retry, true) {
                        Ok(()) => return finish(report, retry),
                        Err(LintFailure::Cancelled) => run.failure = Some(LintFailure::Cancelled),
                        Err(failure) => {
                            // An independent partial catalog still wins if its
                            // own AST is readable. Otherwise keep this retry's
                            // validation context when there is no earlier retry.
                            if let Some(stderr) = ordered_parallel_stderr.as_deref() {
                                ordered_serial_failure =
                                    Some(serial_ast_rejected(&failure, stderr, &retry.stderr));
                            }
                        }
                    }
                }
            }
        }
        if cancel.is_some_and(|flag| flag.load(Ordering::SeqCst)) {
            run.failure = Some(LintFailure::Cancelled);
        }
    }
    // Decorate only the final rejection. The existing selection logic above
    // still uses the parser's typed error, and accepted ASTs keep their own stderr.
    let mut final_failure = |failure| {
        if matches!(failure, LintFailure::Cancelled) {
            return failure;
        }
        if let Some(stderr) = parallel_stderr.as_deref() {
            return serial_ast_rejected(&failure, stderr, &run.stderr);
        }
        if matches!(failure, LintFailure::UnknownTop { .. }) {
            return failure;
        }
        ordered_serial_failure.take().unwrap_or(failure)
    };
    report.tool = run.tool;
    report.elapsed = started.elapsed();
    if let Some(failure) = run.failure {
        report.failure = Some(final_failure(failure));
        return report;
    }
    let exit_code = run.exit_code;
    let stderr = &run.stderr;
    let size = match ast_output_size(&json_path, exit_code, stderr) {
        Ok(size) => size,
        Err(failure) => {
            report.failure = Some(final_failure(failure));
            report.elapsed = started.elapsed();
            return report;
        }
    };
    if let Some(sink) = on_json.as_mut() {
        // The catalog streams the document itself (so retained memory is bounded
        // by the catalog, not by the raw JSON); it owns the size policy and the
        // parse, and reports its own typed failure.
        if let Err(failure) = sink(&json_path, exit_code, stderr, &run.stdout, single_unit) {
            report.failure = Some(final_failure(failure));
            report.elapsed = started.elapsed();
            return report;
        }
        if let (Some((_, dependencies)), Some(trace_started), Some(cancel)) =
            (navigation, trace_started, cancel)
        {
            match navigation::read_dependencies(&dep_path, &root, trace_started, true, cancel) {
                Ok(paths) => *dependencies = paths,
                Err(failure) => report.failure = Some(failure),
            }
            report.warning = file_count_warning(files.len(), options.max_files);
        }
        report.elapsed = started.elapsed();
        return report;
    }
    let parsed = if let (Some(_), Some(cancel)) = (&navigation, cancel) {
        navigation::read_design(&json_path, &root, cancel)
    } else {
        read_hierarchy(&json_path, size, options, &root, exit_code, stderr)
    };
    match parsed {
        Ok(design) => {
            if let (Some((_, dependencies)), Some(trace_started), Some(cancel)) =
                (navigation, trace_started, cancel)
            {
                match navigation::read_dependencies(&dep_path, &root, trace_started, false, cancel)
                {
                    Ok(paths) => *dependencies = paths,
                    Err(failure) => {
                        report.failure = Some(failure);
                        report.elapsed = started.elapsed();
                        return report;
                    }
                }
            }
            report.instances = design.instances;
            report.signals = design.signals;
            report.warning = file_count_warning(files.len(), options.max_files).or_else(|| {
                let instances = report.instances.len();
                (instances > options.max_instances).then(|| {
                    format!(
                        "the design has {instances} instances (limit {}): the module tree may be slow",
                        options.max_instances
                    )
                })
            });
        }
        Err(failure) => report.failure = Some(failure),
    }
    report.elapsed = started.elapsed();
    report
}

// A diagnostic exit can carry a usable partial AST. Preserve the compiler's
// diagnostic when the output is missing or empty.
fn ast_output_size(path: &Path, exit_code: Option<i32>, stderr: &str) -> Result<u64, LintFailure> {
    match std::fs::metadata(path).map(|metadata| metadata.len()) {
        Ok(0) | Err(_) if exit_code != Some(0) => Err(missing_output(exit_code, stderr)),
        Ok(size) => Ok(size),
        Err(error) => Err(LintFailure::Io {
            message: format!("stat {} failed: {error}", path.display()),
        }),
    }
}

const CATALOG_NULL_TREE: &str = "internal compiler error: tree cannot be null";

fn serial_ast_rejected(
    failure: &LintFailure,
    parallel_stderr: &str,
    serial_stderr: &str,
) -> LintFailure {
    LintFailure::InvalidAstJson {
        message: format!(
            "{CATALOG_NULL_TREE}; serial Slang AST was rejected: {failure}\n\
             Parallel Slang stderr:\n{parallel_stderr}\nSerial Slang stderr:\n{serial_stderr}"
        ),
    }
}

fn recover_catalog_null_tree(
    mut first: ToolRun,
    argv: &[std::ffi::OsString],
    ast_output_arg: usize,
    path: PathBuf,
    remaining: Option<Duration>,
    cancel: Option<&AtomicBool>,
    run_tool: &impl Fn(&[std::ffi::OsString], Option<Duration>) -> ToolRun,
) -> (ToolRun, PathBuf, Option<String>) {
    if first.failure.is_some()
        || !first.exit_code.is_some_and(|code| code != 0)
        || !first
            .stderr
            .lines()
            .any(|line| line.trim() == CATALOG_NULL_TREE)
        || !matches!(
            ast_output_size(&path, first.exit_code, &first.stderr),
            Err(LintFailure::MissingOutput { .. })
        )
        || remaining.is_some_and(|budget| budget.is_zero())
    {
        return (first, path, None);
    }
    if cancel.is_some_and(|flag| flag.load(Ordering::SeqCst)) {
        first.failure = Some(LintFailure::Cancelled);
        return (first, path, None);
    }

    // Slang's detached parsing workers can leave a null slot after throwing.
    // A separate output keeps a failed serial retry out of partial-AST selection.
    let serial_path = path.with_extension("serial.json");
    let mut serial_argv = argv.to_vec();
    serial_argv[ast_output_arg] = serial_path.as_os_str().to_os_string();
    serial_argv.extend(["--threads".into(), "1".into()]);
    let mut serial = run_tool(&serial_argv, remaining);
    let peak = first.peak_rss_kb.max(serial.peak_rss_kb);
    first.peak_rss_kb = peak;
    serial.peak_rss_kb = peak;
    if matches!(serial.failure, Some(LintFailure::Cancelled)) {
        return (serial, path, None);
    }
    if serial.failure.is_none()
        && serial.exit_code == Some(0)
        && std::fs::metadata(&serial_path).is_ok_and(|meta| meta.is_file() && meta.len() > 0)
    {
        return (serial, serial_path, Some(first.stderr));
    }

    let lines = || serial.stderr.lines().map(str::trim);
    let serial_message = lines()
        .find(|line| line.contains("error:") && *line != CATALOG_NULL_TREE)
        .or_else(|| lines().find(|line| !line.is_empty()))
        .map(str::to_owned)
        .or_else(|| serial.failure.as_ref().map(LintFailure::user_message))
        .unwrap_or_else(|| "no usable AST JSON".to_string());
    first.stderr = format!(
        "serial Slang retry failed: {serial_message} (parallel attempt: {CATALOG_NULL_TREE})\n\
         Parallel Slang stderr:\n{}\nSerial Slang stderr:\n{}",
        first.stderr, serial.stderr
    );
    (first, path, None)
}

fn read_hierarchy(
    path: &Path,
    len: u64,
    options: &HierarchyOptions,
    root: &Path,
    exit_code: Option<i32>,
    stderr: &str,
) -> Result<Design, LintFailure> {
    if len > options.max_json_bytes as u64 {
        return Err(LintFailure::AstJsonTooLarge {
            limit: options.max_json_bytes,
        });
    }
    let text = std::fs::read_to_string(path).map_err(|error| LintFailure::Io {
        message: format!("reading {} failed: {error}", path.display()),
    })?;
    parse_design_at(&text, Some(root)).map_err(|message| {
        if message.contains("recursion limit exceeded") {
            LintFailure::AstJsonNestedTooDeep { measured: None }
        } else if exit_code != Some(0) && text.trim().is_empty() {
            missing_output(exit_code, stderr)
        } else {
            LintFailure::InvalidJson {
                message,
                stderr: stderr.to_owned(),
            }
        }
    })
}

/// The outcome of one whole-project tool invocation.
///
/// Both the elaboration/catalog/rename runners (`--ast-json`) and the project
/// lint pass (`--diag-json`) need exactly one process over the whole file set;
/// this carries what each of them needs to report honestly: which binary ran,
/// how it ended (exit code AND signal), how long it took, the captured stderr,
/// and the typed failure when it produced nothing.
pub(crate) struct ToolRun {
    /// The binary's file name (`slang`), or `slang` when none was resolved.
    pub tool: String,
    /// Every binary-resolution attempt, in the product order.
    pub resolution: BinaryResolution,
    /// Wall-clock time of the run.
    pub elapsed: Duration,
    /// Peak RSS of the child in KiB (sampled from `/proc/<pid>/status`).
    pub peak_rss_kb: u64,
    /// The child's exit code, when it exited normally.
    pub exit_code: Option<i32>,
    /// The Unix signal that ended the child, when it did not exit normally.
    pub signal: Option<i32>,
    /// The child's captured stderr (capped; a truncation marker is appended).
    pub stderr: String,
    pub(crate) stdout: String,
    /// `None` when the child ran to completion; a typed failure otherwise.
    pub failure: Option<LintFailure>,
}

/// Run ONE tool process over the whole project file set and wait for it.
///
/// `argv` is the complete argument list (the caller owns the product-specific
/// flags); the child always runs with `current_dir = project_root(files)`,
/// because slang reports paths relative to its own cwd. `cancel` kills the child
/// and reports [`LintFailure::Cancelled`]; `timeout` does the same with
/// [`LintFailure::Timeout`]. Every path kills and reaps the child.
pub(crate) fn run_tool_once(
    files: &[PathBuf],
    slang_binary: Option<&Path>,
    argv: &[std::ffi::OsString],
    timeout: Duration,
    cancel: Option<&AtomicBool>,
) -> ToolRun {
    run_tool_at(
        &project_root(files),
        slang_binary,
        argv,
        Some(timeout),
        cancel,
        false,
        None,
    )
}

pub(crate) fn write_tool_command_file(
    directory: &Path,
    argv: &[std::ffi::OsString],
) -> std::io::Result<tempfile::NamedTempFile> {
    use std::io::{BufWriter, Write};

    // Slang parses the -f operand itself as a comma-separated list of globs.
    // Keep AST outputs in the user's temp directory, but use a literal Linux
    // scratch path for the command file if slang would reinterpret its parent.
    let pattern = directory.as_os_str().as_encoded_bytes();
    let directory = if cfg!(target_os = "linux")
        && pattern
            .iter()
            .any(|byte| matches!(byte, b',' | b'*' | b'?' | b'[' | b']'))
    {
        Path::new("/tmp")
    } else {
        directory
    };
    let mut file = tempfile::Builder::new()
        .prefix("vd-trace-")
        .suffix(".f")
        .tempfile_in(directory)?;
    let mut output = BufWriter::new(file.as_file_mut());
    for argument in argv {
        output.write_all(b"'")?;
        // Slang expands variables in double quotes, so use literal single quotes
        // and escape apostrophes between quoted parts.
        for (index, part) in argument
            .as_encoded_bytes()
            .split(|byte| *byte == b'\'')
            .enumerate()
        {
            if index != 0 {
                output.write_all(br"'\''")?;
            }
            output.write_all(part)?;
        }
        output.write_all(b"'\n")?;
    }
    output
        .into_inner()
        .map_err(std::io::IntoInnerError::into_error)?;
    Ok(file)
}

pub(crate) fn run_tool_at(
    root: &Path,
    slang_binary: Option<&Path>,
    argv: &[std::ffi::OsString],
    timeout: Option<Duration>,
    cancel: Option<&AtomicBool>,
    trace_includes: bool,
    command_file_dir: Option<&Path>,
) -> ToolRun {
    let started = Instant::now();
    let resolution = resolve_binary_for_current_process(slang_binary);
    let mut run = ToolRun {
        tool: "slang".to_string(),
        resolution: resolution.clone(),
        elapsed: Duration::ZERO,
        peak_rss_kb: 0,
        exit_code: None,
        signal: None,
        stderr: String::new(),
        stdout: String::new(),
        failure: None,
    };
    let Some(chosen) = resolution.chosen.clone() else {
        run.failure = Some(LintFailure::BinaryNotFound {
            attempts: resolution.attempts.clone(),
        });
        run.elapsed = started.elapsed();
        return run;
    };
    run.tool = chosen
        .file_name()
        .map(|name| name.to_string_lossy().into_owned())
        .unwrap_or_else(|| "slang".to_string());

    let spawn = |arguments: &[std::ffi::OsString]| {
        let mut command = Command::new(&chosen);
        sanitize_tool_child_env(&mut command);
        command
            .args(arguments)
            .current_dir(root)
            .stdin(Stdio::null())
            .stdout(Stdio::piped())
            .stderr(Stdio::piped())
            .spawn()
    };
    let mut command_file = None;
    let child = spawn(argv).or_else(|error| {
        let Some(directory) = command_file_dir else {
            return Err(error);
        };
        if error.kind() != std::io::ErrorKind::ArgumentListTooLong {
            return Err(error);
        }
        let file = command_file.insert(write_tool_command_file(directory, argv)?);
        // `-f` resolves relative operands against the original project cwd.
        spawn(&["-f".into(), file.path().as_os_str().to_os_string()])
    });
    let mut child = match child {
        Ok(child) => child,
        Err(error) => {
            run.failure = Some(LintFailure::Spawn {
                message: format!("{}: {error}", chosen.display()),
            });
            run.elapsed = started.elapsed();
            return run;
        }
    };

    let stdout_reader = child.stdout.take().map(|reader| {
        if trace_includes {
            spawn_reader_with_limit(reader, 16 * 1024 * 1024)
        } else {
            spawn_reader(reader)
        }
    });
    let stderr_reader = child.stderr.take().map(spawn_reader);

    let wait_started = Instant::now();
    let outcome = loop {
        if cancel.is_some_and(|flag| flag.load(Ordering::SeqCst)) {
            break ToolStop::Cancelled(terminate(&mut child).err());
        }
        if let Ok(status) = read_peak_rss(child.id()) {
            run.peak_rss_kb = run.peak_rss_kb.max(status);
        }
        match child.try_wait() {
            Ok(Some(status)) => {
                break ToolStop::Finished {
                    exit_code: status.code(),
                    signal: termination_signal(&status),
                };
            }
            Ok(None) => {}
            Err(error) => {
                break ToolStop::WaitFailed {
                    message: format!("waiting for slang failed: {error}"),
                    cleanup: terminate(&mut child).err(),
                };
            }
        }
        if let Some(after) = timeout.filter(|limit| wait_started.elapsed() >= *limit) {
            break ToolStop::TimedOut {
                after,
                cleanup: terminate(&mut child).err(),
            };
        }
        std::thread::sleep(POLL_INTERVAL);
    };

    if let Some(reader) = stdout_reader.as_ref() {
        let (stdout, truncated) = receive_capped(reader);
        if trace_includes {
            if truncated {
                run.failure = Some(LintFailure::Io {
                    message: "compiler include trace exceeded the capture budget or was unreadable"
                        .to_string(),
                });
            } else {
                run.stdout = stdout;
            }
        }
    }
    if let Some(reader) = stderr_reader.as_ref() {
        let (mut stderr, truncated) = receive_capped(reader);
        if truncated {
            stderr.push_str("\n[output truncated by vd-deeplint]\n");
        }
        run.stderr = stderr;
    }

    match outcome {
        ToolStop::Finished { exit_code, signal } => {
            run.exit_code = exit_code;
            run.signal = signal;
        }
        ToolStop::TimedOut { after, cleanup } => {
            append_cleanup_error(&mut run.stderr, cleanup);
            run.failure = Some(LintFailure::Timeout { after });
        }
        ToolStop::Cancelled(cleanup_error) => {
            append_cleanup_error(&mut run.stderr, cleanup_error);
            run.failure = Some(LintFailure::Cancelled);
        }
        ToolStop::WaitFailed { message, cleanup } => {
            append_cleanup_error(&mut run.stderr, cleanup);
            run.failure = Some(LintFailure::Io { message });
        }
    }
    run.elapsed = started.elapsed();
    run
}

/// How one whole-set child process stopped.
enum ToolStop {
    Finished {
        exit_code: Option<i32>,
        signal: Option<i32>,
    },
    TimedOut {
        after: Duration,
        cleanup: Option<String>,
    },
    Cancelled(Option<String>),
    WaitFailed {
        message: String,
        cleanup: Option<String>,
    },
}

fn append_cleanup_error(stderr: &mut String, cleanup_error: Option<String>) {
    let Some(error) = cleanup_error else {
        return;
    };
    if !stderr.is_empty() {
        stderr.push('\n');
    }
    stderr.push_str(&format!("[vd-deeplint] {error}\n"));
}

/// The failure for a child that exited without a usable AST JSON.
fn missing_output(exit_code: Option<i32>, stderr: &str) -> LintFailure {
    LintFailure::MissingOutput {
        exit_code,
        signal: None,
        stderr: stderr.to_string(),
    }
}

/// The directory the child runs in: the first file's parent (the project root
/// as the caller handed it in). Any other cwd makes slang's `source_file`
/// values relative to the wrong base.
pub(crate) fn project_root(files: &[PathBuf]) -> PathBuf {
    files
        .first()
        .and_then(|file| file.parent().map(Path::to_path_buf))
        .unwrap_or_else(|| PathBuf::from("."))
}

#[cfg(target_os = "linux")]
fn read_peak_rss(pid: u32) -> Result<u64, std::io::Error> {
    let status = std::fs::read_to_string(format!("/proc/{pid}/status"))?;
    for line in status.lines() {
        if let Some(rest) = line.strip_prefix("VmHWM:") {
            let value = rest.split_whitespace().next().unwrap_or("0");
            return Ok(value.parse().unwrap_or(0));
        }
    }
    Ok(0)
}

#[cfg(not(target_os = "linux"))]
fn read_peak_rss(_pid: u32) -> Result<u64, std::io::Error> {
    Ok(0)
}

/// The parsed design (internal: what [`parse_design`] returns).
struct Design {
    instances: Vec<InstanceNode>,
    signals: Vec<SignalInfo>,
}

/// Bodies keyed by slug address, for the deduplicated `"body": "<addr> name"`.
pub(crate) struct Bodies<'a> {
    pub(crate) by_address: HashMap<u64, &'a Value>,
}

impl<'a> Bodies<'a> {
    pub(crate) fn index(root: &'a Value) -> Self {
        let mut by_address = HashMap::new();
        collect_bodies(root, &mut by_address);
        Self { by_address }
    }

    pub(crate) fn of(&self, instance: &'a Value) -> Option<&'a Value> {
        match instance.get("body") {
            Some(Value::Object(_)) => instance.get("body"),
            Some(Value::String(reference)) => {
                let address = reference.split_whitespace().next()?.parse::<u64>().ok()?;
                self.by_address.get(&address).copied()
            }
            _ => None,
        }
    }
}

fn collect_bodies<'a>(value: &'a Value, out: &mut HashMap<u64, &'a Value>) {
    match value {
        Value::Object(map) => {
            if map.get("kind").and_then(Value::as_str) == Some("InstanceBody") {
                if let Some(address) = map.get("addr").and_then(Value::as_u64) {
                    out.insert(address, value);
                }
            }
            for child in map.values() {
                collect_bodies(child, out);
            }
        }
        Value::Array(items) => {
            for item in items {
                collect_bodies(item, out);
            }
        }
        _ => {}
    }
}

pub(crate) fn symbol_name(value: &Value) -> Option<String> {
    let text = match value {
        Value::Object(map) => map.get("symbol").and_then(Value::as_str)?,
        Value::String(text) => text.as_str(),
        _ => return None,
    };
    text.split_once(' ').map_or_else(
        || Some(text.to_string()),
        |(_, name)| Some(name.to_string()),
    )
}

fn text_field<'a>(value: &'a Value, key: &str) -> Option<&'a str> {
    value.get(key).and_then(Value::as_str)
}

fn number_field(value: &Value, key: &str) -> Option<u32> {
    value
        .get(key)
        .and_then(Value::as_u64)
        .and_then(|number| u32::try_from(number).ok())
}

/// A position starting at `prefix` (`source_file`, `source_line`, `source_column`
/// or the `_start` flavour used by expressions).
fn position(value: &Value, prefix: &str) -> Option<(PathBuf, u32, u32)> {
    let file = text_field(value, &format!("{prefix}_file"))?;
    let line = number_field(value, &format!("{prefix}_line"))?;
    let column = number_field(value, &format!("{prefix}_column"))?;
    Some((
        PathBuf::from(file),
        line.saturating_sub(1),
        column.saturating_sub(1),
    ))
}

pub(crate) fn symbol_position(value: &Value) -> Option<(PathBuf, u32, u32)> {
    position(value, "source").filter(|_| value.get("source_line").is_some())
}

/// Expression nodes serialise their span as `source_file_start` /
/// `source_line_start` / `source_column_start` (suffix last), unlike symbols.
fn ranged_position(value: &Value, suffix: &str) -> Option<(PathBuf, u32, u32)> {
    let file = text_field(value, &format!("source_file_{suffix}"))?;
    let line = number_field(value, &format!("source_line_{suffix}"))?;
    let column = number_field(value, &format!("source_column_{suffix}"))?;
    Some((
        PathBuf::from(file),
        line.saturating_sub(1),
        column.saturating_sub(1),
    ))
}

fn expr_position(value: &Value) -> Option<(PathBuf, u32, u32)> {
    symbol_position(value)
        .or_else(|| ranged_position(value, "start"))
        .or_else(|| ranged_position(value, "end"))
}

fn endpoint(
    path: String,
    kind: EndpointKind,
    detail: String,
    at: Option<(PathBuf, u32, u32)>,
) -> Endpoint {
    let (file, line, column) = at.unwrap_or_else(|| (PathBuf::new(), 0, 0));
    Endpoint {
        path,
        file,
        line,
        column,
        kind,
        detail,
        source: None,
    }
}

/// The net an output-port connection writes, or a `NamedValue` expression.
///
/// A port may be bound to a bit/part select (`b[g]`, `b[3:0]`, `s.field`); the
/// endpoint then belongs to the base net, which is what the editor jumps to.
/// Without this, every connection inside a `generate` loop — where binding a
/// bus element is the normal shape — would be silently dropped.
fn expr_net(expr: &Value) -> Option<String> {
    match expr.get("kind").and_then(Value::as_str) {
        Some("NamedValue") => symbol_name(expr),
        Some("Assignment") => expr.get("left").and_then(expr_net),
        Some("ElementSelect" | "RangeSelect" | "MemberAccess" | "Parenthesized" | "Conversion") => {
            expr.get("value").and_then(expr_net)
        }
        _ => None,
    }
}

fn collect_named_values<'a>(value: &'a Value, out: &mut Vec<&'a Value>) {
    match value {
        Value::Object(map) => {
            if map.get("kind").and_then(Value::as_str) == Some("NamedValue") {
                out.push(value);
            }
            for child in map.values() {
                collect_named_values(child, out);
            }
        }
        Value::Array(items) => {
            for item in items {
                collect_named_values(item, out);
            }
        }
        _ => {}
    }
}

fn collect_assignments<'a>(value: &'a Value, out: &mut Vec<&'a Value>) {
    match value {
        Value::Object(map) => {
            if map.get("kind").and_then(Value::as_str) == Some("Assignment") {
                out.push(value);
            }
            for child in map.values() {
                collect_assignments(child, out);
            }
        }
        Value::Array(items) => {
            for item in items {
                collect_assignments(item, out);
            }
        }
        _ => {}
    }
}

/// The `kind` tag every slang AST node carries.
pub(crate) fn node_kind(value: &Value) -> &str {
    value.get("kind").and_then(Value::as_str).unwrap_or("")
}

/// Join a scope path with a child segment.
///
/// `[i]` segments attach without a dot (`top.g_leaf[0]`, `top.u_arr[3]`), which
/// is the hierarchical name slang itself prints for an unnamed loop iteration or
/// an instance-array element; every other segment is a member name.
pub(crate) fn join_path(parent: &str, segment: &str) -> String {
    if segment.starts_with('[') {
        format!("{parent}{segment}")
    } else if parent.is_empty() {
        segment.to_string()
    } else {
        format!("{parent}.{segment}")
    }
}

/// Every instance inside one lexical scope, with the hierarchical path it must
/// get — including the instances that live inside generate constructs and
/// instance arrays.
///
/// This is the walk that makes a real design visible: `slang` serialises a
/// `generate for` as `GenerateBlockArray` → `GenerateBlock` (`LoopIteration`,
/// empty `name`, a `constructIndex`) → the instantiated `Instance`, so a walker
/// that only looks at direct `Instance` members of a body sees the module tree
/// of a toy design and nothing else. Members of kinds not listed here cannot
/// hold elaborated instances (ports, nets, parameters, procedures, genvars, …),
/// so they are not descended into.
pub(crate) fn scope_instances<'a>(
    members: &[&'a Value],
    scope: &str,
    out: &mut Vec<(&'a Value, String)>,
) {
    for &member in members {
        match node_kind(member) {
            "Instance" => {
                let name = member.get("name").and_then(Value::as_str).unwrap_or("");
                out.push((member, join_path(scope, name)));
            }
            "InstanceArray" => {
                let name = member.get("name").and_then(Value::as_str).unwrap_or("");
                let base = join_path(scope, name);
                if let Some(items) = member.get("members").and_then(Value::as_array) {
                    for (index, item) in items.iter().enumerate() {
                        out.push((item, join_path(&base, &format!("[{index}]"))));
                    }
                }
            }
            "GenerateBlockArray" => {
                let name = member.get("name").and_then(Value::as_str).unwrap_or("");
                let base = if name.is_empty() {
                    scope.to_string()
                } else {
                    join_path(scope, name)
                };
                if let Some(items) = member.get("members").and_then(Value::as_array) {
                    let blocks: Vec<&Value> = items.iter().collect();
                    push_generate_blocks(&blocks, &base, out);
                }
            }
            "GenerateBlock" => {
                let blocks = [member];
                push_generate_blocks(&blocks, scope, out);
            }
            _ => {}
        }
    }
}

/// The instances of one or more `GenerateBlock`s: a labelled block uses its
/// name (`g_if`, `g_case`), an unnamed loop iteration its `constructIndex`
/// (`[0]`, `[1]`, …, so two iterations never share a path).
fn push_generate_blocks<'a>(
    blocks: &[&'a Value],
    prefix: &str,
    out: &mut Vec<(&'a Value, String)>,
) {
    for block in blocks {
        let name = block.get("name").and_then(Value::as_str).unwrap_or("");
        let segment = if name.is_empty() {
            match block.get("constructIndex").and_then(Value::as_u64) {
                Some(index) => format!("[{index}]"),
                None => "[]".to_string(),
            }
        } else {
            name.to_string()
        };
        let path = join_path(prefix, &segment);
        if let Some(members) = block.get("members").and_then(Value::as_array) {
            let members: Vec<&Value> = members.iter().collect();
            scope_instances(&members, &path, out);
        }
    }
}

/// Parse the `--ast-json` document into the report's two lists.
fn parse_design(text: &str) -> Result<Design, String> {
    parse_design_at(text, None)
}

/// Parse with the directory the tool ran in, so every reported path becomes
/// absolute (see [`crate::tool_paths`]).
fn parse_design_at(text: &str, tool_dir: Option<&Path>) -> Result<Design, String> {
    let mut document: Value = serde_json::from_str(text)
        .map_err(|error| format!("the AST JSON is malformed: {error}"))?;
    if let Some(tool_dir) = tool_dir {
        crate::tool_paths::absolutize_ast(&mut document, tool_dir);
    }
    build_design(&document, None).map_err(|failure| match failure {
        LintFailure::InvalidAstJson { message } => message,
        failure => failure.user_message(),
    })
}

fn build_design(
    document: &Value,
    navigation: Option<&navigation::GraphBudget<'_>>,
) -> Result<Design, LintFailure> {
    let design = document
        .get("design")
        .ok_or_else(|| LintFailure::InvalidAstJson {
            message: "the AST JSON has no `design` object".to_string(),
        })?;
    // A whole-project elaboration (no `--top`) serialises EVERY design root as an
    // `Instance` member of `design`; taking only the first one answers for one
    // root out of a thousand and silently truncates the report.
    let roots: Vec<&Value> = design
        .get("members")
        .and_then(Value::as_array)
        .map(|members| {
            members
                .iter()
                .filter(|member| node_kind(member) == "Instance")
                .collect()
        })
        .unwrap_or_default();
    if roots.is_empty() {
        return Err(LintFailure::InvalidAstJson {
            message: "the AST JSON has no elaborated top instance".to_string(),
        });
    }

    let bodies = Bodies::index(document);
    let mut instances = Vec::new();
    let mut signals = Vec::new();
    for root in roots {
        let name = root.get("name").and_then(Value::as_str).unwrap_or("");
        walk_instance(
            root,
            name,
            &bodies,
            &mut instances,
            &mut signals,
            navigation,
            0,
        )?;
    }
    if let Some(budget) = navigation {
        navigation::connect_parent_ports(&mut signals, budget)?;
    } else {
        link_chains(&mut signals);
    }
    Ok(Design { instances, signals })
}

fn walk_instance<'a>(
    instance: &'a Value,
    path: &str,
    bodies: &Bodies<'a>,
    instances: &mut Vec<InstanceNode>,
    signals: &mut Vec<SignalInfo>,
    navigation: Option<&navigation::GraphBudget<'_>>,
    depth: usize,
) -> Result<(), LintFailure> {
    let Some(body) = bodies.of(instance) else {
        return Ok(());
    };
    let module = body.get("name").and_then(Value::as_str).unwrap_or("");
    let (file, line, column) = symbol_position(instance).unwrap_or_default();
    if let Some(budget) = navigation {
        if depth == 128 {
            return Err(LintFailure::InvalidAstJson {
                message: "the elaborated instance chain is too deep for signal tracing".to_string(),
            });
        }
        budget.charge(128 + path.len() + module.len() + file.as_os_str().len())?;
    }
    instances.push(InstanceNode {
        path: path.to_string(),
        module: module.to_string(),
        file,
        line,
        column,
    });

    let members: Vec<&Value> = body
        .get("members")
        .and_then(Value::as_array)
        .map(|members| members.iter().collect())
        .unwrap_or_default();

    // Every instance of this scope, generate constructs and instance arrays
    // included. Used twice: their port connections bind to THIS scope's nets,
    // and each one is walked as a child below.
    let mut scoped: Vec<(&Value, String)> = Vec::new();
    scope_instances(&members, path, &mut scoped);

    let mut local = Vec::new();
    let mut names = HashSet::new();
    for member in &members {
        let Some(symbol) = navigation::signal_declaration(member, navigation) else {
            continue;
        };
        let name = symbol.name;
        if !names.insert(name) {
            continue;
        }
        if let Some(budget) = navigation {
            let file_len = symbol
                .position
                .map_or(0, |(file, _, _)| file.as_os_str().len());
            budget.charge(384 + 3 * (path.len() + name.len() + file_len))?;
        }
        local.push(SignalInfo {
            path: format!("{path}.{name}"),
            kind: symbol.kind.to_string(),
            declaration: symbol
                .position
                .map(|(file, line, column)| (file.to_path_buf(), line, column)),
            drivers: Vec::new(),
            loads: Vec::new(),
            chain: Vec::new(),
            occurrences: Vec::new(),
        });
    }

    if let Some(budget) = navigation {
        navigation::record_scope(&members, &scoped, &mut local, budget)?;
    } else {
        record_legacy_endpoints(path, &members, &scoped, &mut local);
    }
    signals.extend(local);
    for (child, child_path) in &scoped {
        walk_instance(
            child,
            child_path,
            bodies,
            instances,
            signals,
            navigation,
            depth + 1,
        )?;
    }
    Ok(())
}

fn record_legacy_endpoints(
    path: &str,
    members: &[&Value],
    scoped: &[(&Value, String)],
    local: &mut [SignalInfo],
) {
    // Instance port connections (instances inside generate blocks included).
    for (member, child_path) in scoped {
        let member: &Value = member;
        let Some(Value::Array(connections)) = member.get("connections") else {
            continue;
        };
        for connection in connections {
            let port = connection.get("port").cloned().unwrap_or(Value::Null);
            let direction = port
                .get("direction")
                .and_then(Value::as_str)
                .unwrap_or("")
                .to_ascii_lowercase();
            let port_name = port.get("name").and_then(Value::as_str).unwrap_or("");
            let expr = connection.get("expr").cloned().unwrap_or(Value::Null);
            let at = expr_position(&expr).or_else(|| symbol_position(member));
            let target = format!("{child_path}.{port_name}");
            if direction == "out" || direction == "inout" {
                if let Some(net) = expr_net(&expr) {
                    if let Some(signal) = local
                        .iter_mut()
                        .find(|signal| signal.path == format!("{path}.{net}"))
                    {
                        signal.drivers.push(endpoint(
                            target.clone(),
                            EndpointKind::InstanceOutputPort,
                            format!("port {port_name} (out)"),
                            at.clone(),
                        ));
                    }
                }
            }
            if direction == "in" || direction == "inout" {
                let mut names = Vec::new();
                collect_named_values(&expr, &mut names);
                for name_value in names {
                    let Some(net) = symbol_name(name_value) else {
                        continue;
                    };
                    if let Some(signal) = local
                        .iter_mut()
                        .find(|signal| signal.path == format!("{path}.{net}"))
                    {
                        signal.loads.push(endpoint(
                            target.clone(),
                            EndpointKind::InstanceInputPort,
                            format!("port {port_name} (in)"),
                            at.clone(),
                        ));
                    }
                }
            }
        }
    }

    // Continuous assignments: LHS drives, RHS reads.
    for member in members {
        if member.get("kind").and_then(Value::as_str) != Some("ContinuousAssign") {
            continue;
        }
        let Some(assignment) = member.get("assignment") else {
            continue;
        };
        let at = expr_position(assignment).or_else(|| symbol_position(member));
        let source_net = assignment.get("right").and_then(symbol_name);
        if let Some(left) = assignment.get("left").and_then(symbol_name) {
            if let Some(signal) = local
                .iter_mut()
                .find(|signal| signal.path == format!("{path}.{left}"))
            {
                let mut record = endpoint(
                    format!("{path}.{left}"),
                    EndpointKind::ContinuousAssign,
                    "assign".to_string(),
                    at.clone(),
                );
                record.source = source_net.map(|net| format!("{path}.{net}"));
                signal.drivers.push(record);
            }
        }
        let mut names = Vec::new();
        collect_named_values(assignment.get("right").unwrap_or(&Value::Null), &mut names);
        for name_value in names {
            let Some(right) = symbol_name(name_value) else {
                continue;
            };
            if let Some(signal) = local
                .iter_mut()
                .find(|signal| signal.path == format!("{path}.{right}"))
            {
                signal.loads.push(endpoint(
                    format!("{path}.{right}"),
                    EndpointKind::ContinuousAssign,
                    "assign source".to_string(),
                    at.clone(),
                ));
            }
        }
    }

    // Procedural blocks: any LHS inside drives.
    for member in members {
        if member.get("kind").and_then(Value::as_str) != Some("ProceduralBlock") {
            continue;
        }
        let label = member
            .get("procedureKind")
            .and_then(Value::as_str)
            .unwrap_or("procedural");
        let mut found = Vec::new();
        if let Some(body) = member.get("body") {
            collect_assignments(body, &mut found);
        }
        for assignment in found {
            let Some(left) = assignment.get("left").and_then(symbol_name) else {
                continue;
            };
            let at = expr_position(assignment).or_else(|| symbol_position(member));
            if let Some(signal) = local
                .iter_mut()
                .find(|signal| signal.path == format!("{path}.{left}"))
            {
                signal.drivers.push(endpoint(
                    format!("{path}.{left}"),
                    EndpointKind::Procedural,
                    label.to_string(),
                    at,
                ));
            }
        }
    }
}

/// Attach the driver chain that continues inside a child instance.
///
/// Hops: parent net → (instance output port) → child net → (continuous assign,
/// following its `source`) → child net → terminal drivers (an `always_ff`, …).
fn link_chains(signals: &mut [SignalInfo]) {
    let index: HashMap<String, usize> = signals
        .iter()
        .enumerate()
        .map(|(index, signal)| (signal.path.clone(), index))
        .collect();
    let mut computed: Vec<(usize, Vec<Endpoint>)> = Vec::new();
    for (start, signal) in signals.iter().enumerate() {
        if signal.drivers.is_empty() {
            continue;
        }
        let mut chain: Vec<Endpoint> = Vec::new();
        let mut current = start;
        let mut seen = std::collections::HashSet::new();
        for _ in 0..8 {
            if !seen.insert(current) {
                break;
            }
            let Some(node) = signals.get(current) else {
                break;
            };
            // 1) instance output port writing this net
            if let Some(port) = node.drivers.iter().find(|driver| {
                driver.kind == EndpointKind::InstanceOutputPort && index.contains_key(&driver.path)
            }) {
                chain.push(port.clone());
                let Some(&next) = index.get(&port.path) else {
                    break;
                };
                current = next;
                continue;
            }
            // 2) continuous assignment whose source net is known
            if let Some(assign) = node.drivers.iter().find(|driver| {
                driver.kind == EndpointKind::ContinuousAssign
                    && driver
                        .source
                        .as_ref()
                        .is_some_and(|source| index.contains_key(source))
            }) {
                chain.push(assign.clone());
                let Some(source) = assign.source.as_ref() else {
                    break;
                };
                let Some(&next) = index.get(source) else {
                    break;
                };
                current = next;
                continue;
            }
            // 3) terminal: the drivers we have not recorded yet
            for driver in &node.drivers {
                if !chain.iter().any(|seen| seen == driver) {
                    chain.push(driver.clone());
                }
            }
            break;
        }
        if !chain.is_empty() {
            computed.push((start, chain));
        }
    }
    for (index, chain) in computed {
        if let Some(signal) = signals.get_mut(index) {
            signal.chain = chain;
        }
    }
}

/// Parse an `--ast-json` document that the caller already has.
///
/// This is the same parser the runner uses; it is public so a caller that keeps
/// the elaboration output (or a test fixture) can turn it into the report without
/// spawning the tool again.
///
/// # Errors
///
/// The text is not JSON, or it carries no elaborated design.
pub fn parse_ast_json(text: &str) -> Result<HierarchyReport, String> {
    let design = parse_design(text)?;
    let mut report = empty_report(None);
    report.instances = design.instances;
    report.signals = design.signals;
    Ok(report)
}

/// True when the run produced no instances at all.
#[must_use]
pub fn is_empty(report: &HierarchyReport) -> bool {
    report.failure.is_none() && report.instances.is_empty()
}

/// The binary resolution this crate would use (for diagnostics/evidence).
#[must_use]
pub fn resolution(options: &HierarchyOptions) -> BinaryResolution {
    resolve_binary_for_current_process(options.slang_binary.as_deref())
}

#[cfg(test)]
mod tests {
    use super::*;

    #[test]
    fn streamed_navigation_matches_the_small_whole_document_graph() -> anyhow::Result<()> {
        let root = Path::new(env!("CARGO_MANIFEST_DIR")).join("tests/fixtures/hierarchy");
        let path = root.join("ast.json");
        let cancel = AtomicBool::new(false);
        let projected = navigation::read_ast(&path, &root, &cancel)
            .map_err(|failure| anyhow::anyhow!(failure.user_message()))?;
        let mut complete: Value = serde_json::from_reader(std::fs::File::open(&path)?)?;
        crate::tool_paths::absolutize_ast(&mut complete, &root);
        let streamed = projected
            .build(&cancel)
            .map_err(|failure| anyhow::anyhow!(failure.user_message()))?;
        let budget = navigation::GraphBudget::new(&cancel);
        let whole = build_design(&complete, Some(&budget))
            .map_err(|failure| anyhow::anyhow!(failure.user_message()))?;
        assert_eq!(streamed.instances, whole.instances);
        assert_eq!(streamed.signals, whole.signals);

        let (external, count) = navigation::build_trace(&path, &root, &cancel)
            .map_err(|failure| anyhow::anyhow!(failure.user_message()))?;
        assert_eq!(count, whole.instances.len());
        let positions = whole
            .signals
            .iter()
            .flat_map(|net| net.declaration.iter().chain(&net.occurrences))
            .collect::<HashSet<_>>();
        let mut report = empty_report(None);
        report.signals.clone_from(&whole.signals);
        let reference = TraceIndex::from_report(report);
        let mut columns = crate::tool_paths::Columns::new();
        for (file, line, byte) in positions {
            let column = columns.char_column(file, *line, *byte);
            for driver in [false, true] {
                let want = reference.query(file, *line, column, driver, false);
                let got = external.query(file, *line, column, driver, false);
                assert_eq!(got["roots"], want["roots"], "{file:?}:{line}:{column}");
                assert_eq!(got["matched"], want["matched"], "{file:?}:{line}:{column}");
            }
        }
        Ok(())
    }

    #[test]
    fn navigation_discards_cancelled_and_malformed_artifacts() -> std::io::Result<()> {
        let artifact = tempfile::NamedTempFile::new()?;
        std::fs::write(artifact.path(), b"{\"design\":{\"kind\":\"Root\"}} {}")?;
        let cancel = AtomicBool::new(false);
        let root = Path::new(".");
        assert!(matches!(
            navigation::read_ast(artifact.path(), root, &cancel),
            Err(LintFailure::InvalidAstJson { .. })
        ));
        assert!(matches!(
            navigation::build_trace(artifact.path(), root, &cancel),
            Err(LintFailure::InvalidAstJson { .. })
        ));
        cancel.store(true, Ordering::Relaxed);
        assert!(matches!(
            navigation::read_ast(artifact.path(), root, &cancel),
            Err(LintFailure::Cancelled)
        ));
        assert!(matches!(
            navigation::build_trace(artifact.path(), root, &cancel),
            Err(LintFailure::Cancelled)
        ));
        Ok(())
    }
}
