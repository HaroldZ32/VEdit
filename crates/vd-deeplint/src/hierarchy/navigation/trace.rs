use super::HierarchyReport;
use crate::{hierarchy::Endpoint, tool_paths::check_cancelled, LintFailure};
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

/// Read-only disk index of one elaboration, owned by the trace job.
pub struct TraceIndex {
    store: Result<Spool, LintFailure>,
    elapsed_ms: u64,
    peak_rss_kb: u64,
    warning: Option<String>,
}

impl TraceIndex {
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
                warning,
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
        warning: Option<String>,
    ) {
        self.elapsed_ms = facts::elapsed_ms(elapsed);
        self.peak_rss_kb = peak_rss_kb;
        self.warning = warning;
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
        Ok(answer)
    }
}
