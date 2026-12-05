use std::fs;
use std::hash::{DefaultHasher, Hash, Hasher};
use std::path::PathBuf;
use std::sync::atomic::AtomicBool;
use std::sync::Arc;
use std::time::SystemTime;

use serde_json::{json, Value};
use vd_deeplint::{elaborate_trace, LintFailure, TraceIndex};

use super::{InputSnapshot, Outcome, ReadyDetails, Request};

pub(in crate::deeplint) struct Preparation {
    pub(in crate::deeplint) cache: PathBuf,
    pub(in crate::deeplint) force: bool,
    pub(in crate::deeplint) filelists: Option<String>,
}

pub(super) fn prepare(
    request: &Request,
    options: &Preparation,
    cancel: &AtomicBool,
) -> Result<Outcome, LintFailure> {
    let identity = identity(request);
    let previous = if options.force {
        None
    } else {
        match open_previous(request, options, cancel)? {
            Some(previous) if previous.identity == identity => {
                let stale = previous.snapshot.is_stale(cancel)?;
                return Ok(ready(previous.index, &previous.snapshot, true, stale, None));
            }
            previous => previous,
        }
    };
    let attempt = rebuild(request, options, identity, previous.is_some(), cancel);
    match (attempt, previous) {
        (Err(LintFailure::Cancelled), _) => Err(LintFailure::Cancelled),
        (Err(error), Some(previous)) => Ok(ready(
            previous.index,
            &previous.snapshot,
            true,
            true,
            Some(error.user_message()),
        )),
        (result, _) => result,
    }
}

struct Previous {
    index: TraceIndex,
    identity: u64,
    snapshot: InputSnapshot,
}

fn open_previous(
    request: &Request,
    options: &Preparation,
    cancel: &AtomicBool,
) -> Result<Option<Previous>, LintFailure> {
    let (mut index, mut metadata) = match TraceIndex::open_saved(&options.cache, cancel) {
        Ok(opened) => opened,
        Err(LintFailure::Cancelled) => return Err(LintFailure::Cancelled),
        Err(_) => return Ok(None),
    };
    if metadata["root"].as_str().map(std::path::Path::new) != Some(request.root.as_path()) {
        return Ok(None);
    }
    let parsed = (
        metadata["identity"].as_u64(),
        InputSnapshot::from_json(metadata["inputs"].take()),
    );
    Ok(match parsed {
        (Some(identity), Ok(snapshot)) => {
            index.refresh_advisories(request.files.len(), &request.options);
            Some(Previous {
                index,
                identity,
                snapshot,
            })
        }
        _ => None,
    })
}

fn rebuild(
    request: &Request,
    options: &Preparation,
    identity: u64,
    has_previous: bool,
    cancel: &AtomicBool,
) -> Result<Outcome, LintFailure> {
    if let Some(parent) = options.cache.parent() {
        fs::create_dir_all(parent).map_err(|error| LintFailure::Io {
            message: format!("cannot create the signal trace cache directory: {error}"),
        })?;
    }
    let mut snapshot = InputSnapshot::capture(request, cancel)?;
    let started = SystemTime::now();
    let (mut index, dependencies) =
        elaborate_trace(&request.files, &request.options, &request.root, cancel)?;
    snapshot.add_dependencies(dependencies, started, cancel)?;
    if let Some(diagnostic) = index.partial_diagnostic() {
        if has_previous || (options.force && open_previous(request, options, cancel)?.is_some()) {
            return Err(LintFailure::Io {
                message: diagnostic.to_owned(),
            });
        }
        snapshot.finish(cancel)?;
        return Ok(ready(index, &snapshot, false, false, None));
    }
    let metadata = json!({
        "root": request.root,
        "identity": identity,
        "inputs": snapshot.to_json()?,
    });
    index.save(&options.cache, metadata, cancel, || snapshot.finish(cancel))?;
    Ok(ready(index, &snapshot, false, false, None))
}

fn identity(request: &Request) -> u64 {
    let mut hash = DefaultHasher::new();
    // Keep the compilation inputs in order and keep macro values out of the saved file.
    // The cache can still be read after the compiler moves or becomes unavailable.
    let options = &request.options;
    (
        &request.root,
        &request.files,
        &options.top,
        &options.include_dirs,
        &options.defines,
        &options.lib_files,
        &options.lib_dirs,
    )
        .hash(&mut hash);
    hash.finish()
}

fn ready(
    index: TraceIndex,
    snapshot: &InputSnapshot,
    cached: bool,
    stale: bool,
    issue: Option<String>,
) -> Outcome {
    let dependencies: Vec<_> = snapshot.paths().collect();
    let status: Value = json!({
        "cached": cached,
        "stale": stale,
        "dependencies": dependencies,
        "filelists": snapshot.filelists().collect::<Vec<_>>(),
        "warning": index.warning(),
        "partial": index.partial_diagnostic(),
        "replacementError": issue,
    });
    Outcome::Ready(
        Arc::new(index),
        ReadyDetails::Preparation(status.to_string()),
    )
}
