use std::collections::{BTreeMap, BTreeSet, HashMap, HashSet};
use std::ffi::OsString;
use std::path::{Path, PathBuf};
use std::sync::atomic::{AtomicBool, Ordering};
use std::time::{Duration, Instant};

use serde::Deserialize;

use super::{real_path, CatalogModule};
use crate::engine::push_slang_preprocessor_args;
use crate::hierarchy::{run_tool_at, write_tool_command_file, ToolRun};
use crate::{HierarchyOptions, LintFailure};

#[derive(Deserialize)]
struct SyntaxTrees {
    #[serde(rename = "syntaxTrees")]
    trees: Vec<SyntaxTree>,
}

#[derive(Deserialize)]
struct SyntaxTree {
    root: CompilationUnit,
}

#[derive(Deserialize)]
struct CompilationUnit {
    #[serde(default)]
    members: Vec<Member>,
}

#[derive(Deserialize)]
#[serde(tag = "kind")]
enum Member {
    ModuleDeclaration {
        header: ModuleHeader,
    },
    #[serde(other)]
    Other,
}

#[derive(Deserialize)]
struct ModuleHeader {
    name: Option<String>,
}

impl Member {
    fn name(&self) -> Option<&str> {
        match self {
            Self::ModuleDeclaration { header } => header.name.as_deref(),
            Self::Other => None,
        }
    }
}

/// The include trace identifies files that opened a header, including those in
/// which a declaration was excluded by preprocessing. Ask Slang which of the
/// traced candidates actually exposes each disputed name. A single parse-only
/// invocation batches the candidates in separate, marked compilation units.
pub(super) fn refine(
    root: &Path,
    modules: &mut [CatalogModule],
    candidates: &BTreeMap<PathBuf, BTreeSet<PathBuf>>,
    options: &HierarchyOptions,
    started: Instant,
    timeout: Duration,
    cancel: Option<&AtomicBool>,
) -> Result<Option<u64>, LintFailure> {
    let remaining = || remaining_probe_time(timeout, started.elapsed(), cancel);
    remaining()?;
    let mut disputed = Vec::new();
    let mut paths = BTreeSet::new();
    for module in modules {
        remaining()?;
        if let Some(owners) = candidates.get(&real_path(&module.file)) {
            for owner in owners {
                remaining()?;
                paths.insert(owner);
            }
            disputed.push((module, owners));
        }
    }
    remaining()?;
    if disputed.is_empty() {
        return Ok(None);
    }
    let probe = run_probe(paths, options, &remaining, |args, time, directory| {
        run_tool_at(
            root,
            options.slang_binary.as_deref(),
            args,
            Some(time),
            cancel,
            true,
            Some(directory),
        )
    })?;
    remaining()?;
    let Some((declarations, peak)) = probe else {
        return Ok(None);
    };
    let mut updates = Vec::new();
    for (module, owners) in disputed {
        remaining()?;
        let mut owner = None;
        for path in owners {
            remaining()?;
            if !declarations
                .get(path)
                .is_some_and(|names| names.contains(&module.name))
            {
                continue;
            }
            if owner.replace(path).is_some() {
                owner = None;
                break;
            }
        }
        if let Some(path) = owner {
            updates.push((module, Some(path.clone())));
        }
    }
    remaining()?;
    for (module, owner) in &mut updates {
        std::mem::swap(&mut module.compilation_unit, owner);
    }
    if let Err(failure) = remaining() {
        for (module, owner) in updates {
            module.compilation_unit = owner;
        }
        return Err(failure);
    }
    Ok(Some(peak))
}

fn remaining_probe_time(
    timeout: Duration,
    elapsed: Duration,
    cancel: Option<&AtomicBool>,
) -> Result<Duration, LintFailure> {
    if cancel.is_some_and(|flag| flag.load(Ordering::SeqCst)) {
        return Err(LintFailure::Cancelled);
    }
    timeout
        .checked_sub(elapsed)
        .filter(|left| !left.is_zero())
        .ok_or(LintFailure::Timeout { after: timeout })
}

type Declarations = HashMap<PathBuf, HashSet<String>>;
type Markers<'a> = HashMap<String, &'a PathBuf>;

fn run_probe(
    paths: BTreeSet<&PathBuf>,
    options: &HierarchyOptions,
    remaining: &impl Fn() -> Result<Duration, LintFailure>,
    launch: impl FnOnce(&[OsString], Duration, &Path) -> ToolRun,
) -> Result<Option<(Declarations, u64)>, LintFailure> {
    remaining()?;
    let temp = tempfile::Builder::new()
        .prefix("vd-catalog-owners-")
        .tempdir()
        .map_err(probe_io)?;
    let mut args: Vec<OsString> = [
        "--parse-only",
        "--cst-json",
        "-",
        "--cst-json-mode",
        "simple-tokens",
    ]
    .into_iter()
    .map(OsString::from)
    .collect();
    remaining()?;
    push_slang_preprocessor_args(&mut args, &options.include_dirs, &options.defines);
    let mut units = Vec::with_capacity(paths.len());
    let mut markers = HashMap::with_capacity(paths.len());
    for (index, path) in paths.into_iter().enumerate() {
        remaining()?;
        let marker_name = format!("vedit_catalog_owner_{index}");
        let marker_file = temp.path().join(format!("{marker_name}.sv"));
        std::fs::write(&marker_file, format!("module {marker_name}; endmodule\n"))
            .map_err(probe_io)?;
        remaining()?;
        let operands = [
            marker_file.into_os_string(),
            path.as_os_str().to_os_string(),
        ];
        let unit = write_tool_command_file(temp.path(), &operands).map_err(probe_io)?;
        args.extend([OsString::from("-C"), unit.path().as_os_str().to_os_string()]);
        units.push(unit);
        markers.insert(marker_name, path);
    }
    let run = launch(&args, remaining()?, temp.path());
    remaining()?;
    if let Some(failure) = run.failure {
        return Err(failure);
    }
    if run.exit_code != Some(0) {
        return Ok(None);
    }
    let result = parse_declarations(&run.stdout, markers, remaining)?;
    Ok(result.map(|declarations| (declarations, run.peak_rss_kb)))
}

fn parse_declarations(
    stdout: &str,
    mut markers: Markers<'_>,
    remaining: &impl Fn() -> Result<Duration, LintFailure>,
) -> Result<Option<Declarations>, LintFailure> {
    let syntax = serde_json::from_str::<SyntaxTrees>(stdout);
    remaining()?;
    let Ok(syntax) = syntax else {
        return Ok(None);
    };
    let mut result = HashMap::with_capacity(markers.len());
    for tree in syntax.trees {
        remaining()?;
        let mut members = tree.root.members.into_iter();
        let marker = members.next();
        let Some(path) = marker
            .as_ref()
            .and_then(Member::name)
            .and_then(|name| markers.remove(name))
        else {
            return Ok(None);
        };
        let mut names = HashSet::new();
        for member in members {
            remaining()?;
            if let Some(name) = member.name() {
                names.insert(name.trim_start_matches('\\').to_owned());
            }
        }
        result.insert(path.clone(), names);
    }
    remaining()?;
    Ok(markers.is_empty().then_some(result))
}

fn probe_io(error: std::io::Error) -> LintFailure {
    LintFailure::Io {
        message: format!("preparing the Slang compilation owner probe failed: {error}"),
    }
}

#[cfg(test)]
mod tests {
    use std::cell::Cell;

    use super::*;
    use crate::binary::BinaryResolution;

    const BUDGET: Duration = Duration::from_millis(5);
    const SYNTAX: &str = r#"{"syntaxTrees":[{"root":{"members":[
        {"kind":"ModuleDeclaration","header":{"name":"vedit_catalog_owner_0"}},
        {"kind":"ModuleDeclaration","header":{"name":"child"}}
    ]}}]}"#;

    fn tool_answer(stdout: &str) -> ToolRun {
        ToolRun {
            tool: "slang".to_owned(),
            resolution: BinaryResolution {
                chosen: None,
                attempts: Vec::new(),
            },
            elapsed: Duration::ZERO,
            peak_rss_kb: 17,
            exit_code: Some(0),
            signal: None,
            stderr: String::new(),
            stdout: stdout.to_owned(),
            failure: None,
        }
    }

    #[test]
    fn preparation_expiry_never_launches_probe() {
        let checks = Cell::new(0);
        let owner = PathBuf::from("owner.sv");
        let remaining = || {
            let step = checks.get() + 1;
            checks.set(step);
            // The fourth checkpoint follows writing the first source marker.
            let elapsed = if step >= 4 { BUDGET } else { Duration::ZERO };
            remaining_probe_time(BUDGET, elapsed, None)
        };
        let result = run_probe(
            BTreeSet::from([&owner]),
            &HierarchyOptions::default(),
            &remaining,
            |_, _, _| panic!("probe must not launch after preparation exhausts its budget"),
        );
        assert!(matches!(
            result,
            Err(LintFailure::Timeout { after: BUDGET })
        ));
    }

    #[test]
    fn child_receives_remaining_time_and_keeps_valid_declarations() {
        let owner = PathBuf::from("owner.sv");
        let remaining = || remaining_probe_time(BUDGET, Duration::from_millis(3), None);
        let result = run_probe(
            BTreeSet::from([&owner]),
            &HierarchyOptions::default(),
            &remaining,
            |_, time, _| {
                assert_eq!(time, Duration::from_millis(2));
                tool_answer(SYNTAX)
            },
        );
        assert!(matches!(
            result,
            Ok(Some((declarations, 17)))
                if declarations.get(&owner) == Some(&HashSet::from(["child".to_owned()]))
        ));
    }

    #[test]
    fn cancellation_after_child_beats_expiry_and_discards_success() {
        let owner = PathBuf::from("owner.sv");
        let cancel = AtomicBool::new(false);
        let elapsed = Cell::new(Duration::ZERO);
        let remaining = || remaining_probe_time(BUDGET, elapsed.get(), Some(&cancel));
        let result = run_probe(
            BTreeSet::from([&owner]),
            &HierarchyOptions::default(),
            &remaining,
            |_, _, _| {
                elapsed.set(BUDGET);
                cancel.store(true, Ordering::SeqCst);
                tool_answer(SYNTAX)
            },
        );
        assert!(matches!(result, Err(LintFailure::Cancelled)));
    }

    #[test]
    fn late_cancel_and_timeout_discard_parsed_declarations() {
        let owner = PathBuf::from("owner.sv");
        for cancel in [false, true] {
            let checks = Cell::new(0);
            let cancelled = AtomicBool::new(false);
            let remaining = || {
                let step = checks.get() + 1;
                checks.set(step);
                // Parsing and the last member are complete at this checkpoint.
                if step == 4 {
                    cancelled.store(cancel, Ordering::SeqCst);
                    return remaining_probe_time(BUDGET, BUDGET, Some(&cancelled));
                }
                Ok(BUDGET)
            };
            let result = parse_declarations(
                SYNTAX,
                HashMap::from([("vedit_catalog_owner_0".to_owned(), &owner)]),
                &remaining,
            );
            if cancel {
                assert!(matches!(result, Err(LintFailure::Cancelled)));
            } else {
                assert!(matches!(
                    result,
                    Err(LintFailure::Timeout { after: BUDGET })
                ));
            }
        }
    }

    #[test]
    fn malformed_reply_keeps_the_existing_fallback() {
        let owner = PathBuf::from("owner.sv");
        let result = run_probe(
            BTreeSet::from([&owner]),
            &HierarchyOptions::default(),
            &|| Ok(BUDGET),
            |_, _, _| tool_answer("invalid JSON"),
        );
        assert!(matches!(result, Ok(None)));
    }
}
