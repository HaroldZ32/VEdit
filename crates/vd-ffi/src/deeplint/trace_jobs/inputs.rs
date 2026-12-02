use std::fs;
use std::path::{Path, PathBuf};
use std::sync::atomic::{AtomicBool, Ordering};
use std::time::SystemTime;

use vd_deeplint::LintFailure;

use super::Request;

pub(super) struct InputSnapshot(Vec<(PathBuf, Option<Stamp>)>);

#[derive(PartialEq, Eq)]
struct Stamp {
    size: u64,
    modified: Option<SystemTime>,
    #[cfg(unix)]
    identity: (u64, u64, i64, i64),
}

impl Stamp {
    fn read(path: &Path) -> Option<Self> {
        #[cfg(unix)]
        use std::os::unix::fs::MetadataExt as _;

        let metadata = fs::metadata(path).ok()?;
        Some(Self {
            size: metadata.len(),
            modified: metadata.modified().ok(),
            #[cfg(unix)]
            identity: (
                metadata.dev(),
                metadata.ino(),
                metadata.ctime(),
                metadata.ctime_nsec(),
            ),
        })
    }
}

impl InputSnapshot {
    pub(super) fn capture(request: &Request, cancel: &AtomicBool) -> Result<Self, LintFailure> {
        let paths = request
            .files
            .iter()
            .chain(&request.options.lib_files)
            .chain(&request.options.lib_dirs)
            .chain(&request.options.include_dirs);
        let mut entries = Vec::new();
        for path in paths {
            if cancel.load(Ordering::Relaxed) {
                return Err(LintFailure::Cancelled);
            }
            let path = request.root.join(path);
            let stamp = Stamp::read(&path);
            entries.push((path, stamp));
        }
        Ok(Self(entries))
    }

    pub(super) fn finish(self, cancel: &AtomicBool) -> Result<(), LintFailure> {
        for (path, before) in self.0 {
            if cancel.load(Ordering::Relaxed) {
                return Err(LintFailure::Cancelled);
            }
            if Stamp::read(&path) != before {
                return Err(LintFailure::TraceInputsChanged);
            }
        }
        Ok(())
    }
}
