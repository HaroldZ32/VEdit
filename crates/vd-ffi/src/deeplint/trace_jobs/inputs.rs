use std::collections::BTreeMap;
use std::fs;
use std::path::{Path, PathBuf};
use std::sync::atomic::{AtomicBool, Ordering};
use std::time::{SystemTime, UNIX_EPOCH};

use serde_json::Value;
use vd_deeplint::LintFailure;

use super::Request;

type FilelistFingerprints = Vec<(PathBuf, Option<u64>)>;

pub(super) struct InputSnapshot {
    stamps: BTreeMap<PathBuf, Option<Stamp>>,
    filelists: FilelistFingerprints,
}

#[cfg(unix)]
type FileIdentity = (u64, u64, i64, i64);
#[cfg(not(unix))]
type FileIdentity = ();
type Stamp = (u64, Option<SystemTime>, FileIdentity);

fn read_stamp(path: &Path) -> Option<Stamp> {
    let metadata = fs::metadata(path).ok()?;
    #[cfg(unix)]
    let identity = {
        use std::os::unix::fs::MetadataExt as _;
        (
            metadata.dev(),
            metadata.ino(),
            metadata.ctime(),
            metadata.ctime_nsec(),
        )
    };
    #[cfg(not(unix))]
    let identity = ();
    Some((metadata.len(), metadata.modified().ok(), identity))
}

fn changed_during(stamp: &Stamp, started: SystemTime) -> bool {
    #[cfg(unix)]
    if let Ok(age) = started.duration_since(UNIX_EPOCH) {
        let (_, _, seconds, nanos) = stamp.2;
        if (i128::from(seconds), i128::from(nanos))
            > (i128::from(age.as_secs()), i128::from(age.subsec_nanos()))
        {
            return true;
        }
    }
    stamp
        .1
        .is_some_and(|time| time > started && time <= SystemTime::now())
}

fn check_cancelled(cancel: &AtomicBool) -> Result<(), LintFailure> {
    if cancel.load(Ordering::Relaxed) {
        return Err(LintFailure::Cancelled);
    }
    Ok(())
}

impl InputSnapshot {
    pub(super) fn capture(request: &Request, cancel: &AtomicBool) -> Result<Self, LintFailure> {
        let filelists: FilelistFingerprints = match request
            .preparation
            .as_ref()
            .and_then(|prep| prep.filelists.as_deref())
        {
            Some(json) => serde_json::from_str(json).map_err(|error| LintFailure::Io {
                message: format!("invalid signal trace filelist snapshot: {error}"),
            })?,
            None => Vec::new(),
        };
        if filelists.iter().any(|(path, _)| !path.is_absolute()) {
            return Err(LintFailure::Io {
                message: "signal trace filelists must use absolute paths".to_owned(),
            });
        }
        let paths = request
            .files
            .iter()
            .chain(&request.options.lib_files)
            .chain(&request.options.lib_dirs)
            .chain(&request.options.include_dirs);
        let mut entries = BTreeMap::new();
        for path in paths {
            check_cancelled(cancel)?;
            let path = request.root.join(path);
            let stamp = read_stamp(&path);
            entries.insert(path, stamp);
        }
        let snapshot = Self {
            stamps: entries,
            filelists,
        };
        snapshot.finish(cancel)?;
        Ok(snapshot)
    }

    pub(super) fn add_dependencies(
        &mut self,
        dependencies: Vec<PathBuf>,
        started: SystemTime,
        cancel: &AtomicBool,
    ) -> Result<(), LintFailure> {
        if dependencies.is_empty() {
            return Err(LintFailure::Io {
                message: "slang did not provide a complete signal trace dependency manifest"
                    .to_owned(),
            });
        }
        for path in dependencies {
            check_cancelled(cancel)?;
            let Some(stamp) = read_stamp(&path) else {
                return Err(LintFailure::TraceInputsChanged);
            };
            if changed_during(&stamp, started) {
                return Err(LintFailure::TraceInputsChanged);
            }
            self.stamps.entry(path).or_insert(Some(stamp));
        }
        Ok(())
    }

    pub(super) fn finish(&self, cancel: &AtomicBool) -> Result<(), LintFailure> {
        if self.is_stale(cancel)? {
            return Err(LintFailure::TraceInputsChanged);
        }
        Ok(())
    }

    pub(super) fn is_stale(&self, cancel: &AtomicBool) -> Result<bool, LintFailure> {
        for (path, before) in &self.stamps {
            check_cancelled(cancel)?;
            if read_stamp(path) != *before {
                return Ok(true);
            }
        }
        for (path, before) in &self.filelists {
            check_cancelled(cancel)?;
            let now = path
                .is_file()
                .then(|| fs::read_to_string(path).ok())
                .flatten()
                .map(|text| vd_config::project::filelist_fingerprint(&text));
            if now != *before {
                return Ok(true);
            }
        }
        Ok(false)
    }

    pub(super) fn paths(&self) -> impl Iterator<Item = &Path> {
        self.stamps.keys().map(PathBuf::as_path)
    }

    pub(super) fn filelists(&self) -> impl Iterator<Item = &Path> {
        self.filelists.iter().map(|(path, _)| path.as_path())
    }

    pub(super) fn to_json(&self) -> Result<Value, LintFailure> {
        serde_json::to_value((&self.stamps, &self.filelists)).map_err(|error| LintFailure::Io {
            message: format!("cannot encode signal trace inputs: {error}"),
        })
    }

    pub(super) fn from_json(value: Value) -> Result<Self, serde_json::Error> {
        serde_json::from_value(value).map(|(stamps, filelists)| Self { stamps, filelists })
    }
}
