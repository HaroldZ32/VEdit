use super::HierarchyReport;
use crate::{
    hierarchy::{file_count_warning, Endpoint, HierarchyOptions, FILE_COUNT_WARNING_PREFIX},
    tool_paths::check_cancelled,
    LintFailure,
};
use serde::{Deserialize, Serialize};
use serde_json::{json, Value};
use std::path::{Path, PathBuf};
use std::sync::atomic::AtomicBool;
use std::time::Duration;

mod columns;
mod facts;
pub(in crate::hierarchy) mod spool;
#[cfg(test)]
mod tests;
mod walk;

pub(in crate::hierarchy) use facts::TraceBuilder;
use spool::Spool;

type Site = (PathBuf, u32, u32);

fn instance_count_warning(count: usize, limit: usize) -> Option<String> {
    (count > limit).then(|| {
        format!("the design has {count} instances (limit {limit}): signal trace indexing may take longer than usual")
    })
}

/// Read-only disk index of one elaboration, owned by the trace job.
pub struct TraceIndex {
    store: Result<Spool, LintFailure>,
    elapsed_ms: u64,
    peak_rss_kb: u64,
    instance_count: Option<usize>,
    warning: Option<String>,
    partial_diagnostic: Option<String>,
}

#[derive(Deserialize, Serialize)]
struct SavedTrace {
    elapsed_ms: u64,
    peak_rss_kb: u64,
    #[serde(default)]
    instance_count: Option<usize>,
    warning: Option<String>,
    metadata: Value,
}

impl TraceIndex {
    /// Open a persisted index and return its caller-owned snapshot metadata.
    ///
    /// # Errors
    /// Returns a failure for a missing, corrupt, unsupported, or canceled read.
    pub fn open_saved(path: &Path, cancel: &AtomicBool) -> Result<(Self, Value), LintFailure> {
        let (store, json) = Spool::open_saved(path, cancel)?;
        let saved: SavedTrace =
            serde_json::from_slice(&json).map_err(|error| spool::io_failure(error.into()))?;
        Ok((
            Self {
                store: Ok(store),
                elapsed_ms: saved.elapsed_ms,
                peak_rss_kb: saved.peak_rss_kb,
                instance_count: saved.instance_count,
                warning: saved.warning,
                partial_diagnostic: None,
            },
            saved.metadata,
        ))
    }

    /// Atomically replace the persisted index after checking the source snapshot.
    ///
    /// # Errors
    /// Returns a failure for cancellation, I/O, or a failed input check.
    pub fn save(
        &mut self,
        path: &Path,
        metadata: Value,
        cancel: &AtomicBool,
        validate: impl FnOnce() -> Result<(), LintFailure>,
    ) -> Result<(), LintFailure> {
        if let Some(diagnostic) = &self.partial_diagnostic {
            return Err(LintFailure::Io {
                message: diagnostic.clone(),
            });
        }
        let json = serde_json::to_vec(&SavedTrace {
            elapsed_ms: self.elapsed_ms,
            peak_rss_kb: self.peak_rss_kb,
            instance_count: self.instance_count,
            warning: self.warning.clone(),
            metadata,
        })
        .map_err(|error| spool::io_failure(error.into()))?;
        let store = self.store.as_ref().map_err(Clone::clone)?;
        self.store = Ok(store.save(path, &json, cancel, validate)?);
        Ok(())
    }

    /// Reapply the current advisories when reopening a saved index.
    pub fn refresh_advisories(&mut self, files: usize, options: &HierarchyOptions) {
        if let Some(file_warning) = file_count_warning(files, options.max_files) {
            self.warning = Some(file_warning);
        } else if let Some(instances) = self.instance_count {
            self.warning = instance_count_warning(instances, options.max_instances);
        } else if self
            .warning()
            .is_some_and(|warning| warning.starts_with(FILE_COUNT_WARNING_PREFIX))
        {
            self.warning = Some(
                "Refresh the project to check the instance count for this saved signal trace."
                    .to_owned(),
            );
        }
    }

    /// The elaboration's advisory warning, recorded with the snapshot.
    #[must_use]
    pub fn warning(&self) -> Option<&str> {
        self.warning.as_deref()
    }

    /// Compiler failure accompanying a usable, incomplete elaboration.
    #[must_use]
    pub fn partial_diagnostic(&self) -> Option<&str> {
        self.partial_diagnostic.as_deref()
    }

    /// Index an existing hierarchy report for compatibility callers.
    #[must_use]
    pub fn from_report(report: HierarchyReport) -> Self {
        let elapsed_ms = facts::elapsed_ms(report.elapsed);
        let peak_rss_kb = report.peak_rss_kb;
        let warning = report.warning.clone();
        Self::from_report_cancellable(report, &AtomicBool::new(false)).unwrap_or_else(|failure| {
            Self {
                store: Err(failure),
                elapsed_ms,
                peak_rss_kb,
                instance_count: None,
                warning,
                partial_diagnostic: None,
            }
        })
    }

    /// Index a hierarchy report, checking cancellation between facts and disk writes.
    ///
    /// # Errors
    /// Returns a failure for cancellation, construction errors, or an unsuccessful report.
    pub fn from_report_cancellable(
        report: HierarchyReport,
        cancel: &AtomicBool,
    ) -> Result<Self, LintFailure> {
        check_cancelled(cancel)?;
        if let Some(failure) = report.failure {
            return Err(failure);
        }
        let mut builder = TraceBuilder::new(cancel)?;
        for net in report.signals {
            builder.declare(&net)?;
            for site in &net.occurrences {
                builder.occurrence(&net.path, site)?;
            }
            for (driver, edges) in [(true, net.drivers), (false, net.loads)] {
                for edge in edges {
                    builder.edge(&net.path, driver, &edge)?;
                }
            }
        }
        builder.finish(report.elapsed, report.peak_rss_kb, report.warning)
    }

    pub(in crate::hierarchy) fn set_run_info(
        &mut self,
        elapsed: Duration,
        peak_rss_kb: u64,
        instances: usize,
        file_warning: Option<String>,
        instance_limit: usize,
        partial_diagnostic: Option<String>,
    ) {
        self.elapsed_ms = facts::elapsed_ms(elapsed);
        self.peak_rss_kb = peak_rss_kb;
        self.instance_count = Some(instances);
        self.warning = file_warning.or_else(|| instance_count_warning(instances, instance_limit));
        self.partial_diagnostic = partial_diagnostic;
    }

    /// Query the directional trace at a UTF-16 token start for compatibility callers.
    #[must_use]
    pub fn query(&self, file: &Path, line: u32, column: u32, drivers: bool, full: bool) -> Value {
        self.query_cancellable(file, line, column, drivers, full, &AtomicBool::new(false))
            .unwrap_or_else(|failure| json!({"error": failure.user_message()}))
    }

    /// Query the directional trace at a UTF-16 token start.
    ///
    /// # Errors
    /// Returns a failure if cancelled or if the index cannot be read.
    pub fn query_cancellable(
        &self,
        file: &Path,
        line: u32,
        column: u32,
        drivers: bool,
        full: bool,
        cancel: &AtomicBool,
    ) -> Result<Value, LintFailure> {
        self.query_at_signal(file, line, column, drivers, full, None, cancel)
    }

    /// Query a UTF-16 token start, narrowing to a selected signal when it matches the position.
    ///
    /// # Errors
    /// Returns a failure if cancelled or if the index cannot be read.
    #[allow(clippy::too_many_arguments)]
    pub fn query_at_signal(
        &self,
        file: &Path,
        line: u32,
        column: u32,
        drivers: bool,
        full: bool,
        signal_path: Option<&str>,
        cancel: &AtomicBool,
    ) -> Result<Value, LintFailure> {
        check_cancelled(cancel)?;
        let store = self.store.as_ref().map_err(Clone::clone)?;
        let anchor = facts::anchor_key(file, line, column);
        let mut answer = walk::Walk::new(store, drivers, cancel).run(&anchor, signal_path, full)?;
        answer["elapsedMs"] = json!(self.elapsed_ms);
        answer["peakRssKb"] = json!(self.peak_rss_kb);
        answer["warning"] = json!(self.warning);
        answer["partial"] = json!(self.partial_diagnostic);
        Ok(answer)
    }
}
