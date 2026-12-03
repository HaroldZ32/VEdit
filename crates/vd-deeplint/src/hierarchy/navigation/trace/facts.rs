use super::{columns::TraceColumns, spool, Endpoint, LintFailure, Site, Spool, TraceIndex};
use crate::{hierarchy::SignalInfo, tool_paths::check_cancelled};
use serde::{Deserialize, Serialize};
use std::path::Path;
use std::sync::atomic::AtomicBool;
use std::time::Duration;

pub(in crate::hierarchy) struct TraceBuilder<'a> {
    spool: spool::SpoolBuilder,
    columns: TraceColumns,
    cancel: &'a AtomicBool,
}

#[derive(Debug, Deserialize, Serialize)]
pub(super) struct Declaration {
    pub(super) location: Option<Site>,
}

#[derive(Clone, Copy, Deserialize, Serialize)]
pub(super) enum LocationKind {
    Edge,
    PortPeer,
}

#[derive(Deserialize, Serialize)]
pub(super) struct Edge {
    pub(super) path: String,
    pub(super) source: Option<String>,
    pub(super) location: Site,
    pub(super) detail: String,
    pub(super) location_kind: LocationKind,
}

impl<'a> TraceBuilder<'a> {
    pub(in crate::hierarchy) fn new(cancel: &'a AtomicBool) -> Result<Self, LintFailure> {
        check_cancelled(cancel)?;
        Ok(Self {
            spool: spool::SpoolBuilder::new().map_err(spool::io_failure)?,
            columns: TraceColumns::new()?,
            cancel,
        })
    }

    pub(in crate::hierarchy) fn declare(&mut self, net: &SignalInfo) -> Result<(), LintFailure> {
        let location = net
            .declaration
            .as_ref()
            .map(|site| self.location(site))
            .transpose()?;
        if let Some(site) = &location {
            self.anchor(&net.path, site)?;
        }
        self.record(&path_key(b'd', &net.path), &Declaration { location })
    }

    pub(in crate::hierarchy) fn occurrence(
        &mut self,
        path: &str,
        raw: &Site,
    ) -> Result<(), LintFailure> {
        let site = self.location(raw)?;
        self.anchor(path, &site)
    }

    fn anchor(&mut self, path: &str, (file, line, column): &Site) -> Result<(), LintFailure> {
        let mut key = anchor_key(file, *line, *column);
        key.extend_from_slice(path.as_bytes());
        self.spool.push(&key, &[], self.cancel)
    }

    fn location(&mut self, (file, line, byte): &Site) -> Result<Site, LintFailure> {
        Ok((
            file.clone(),
            *line,
            self.columns.char_column(file, *line, *byte, self.cancel)?,
        ))
    }

    pub(in crate::hierarchy) fn edge(
        &mut self,
        path: &str,
        driver: bool,
        edge: &Endpoint,
    ) -> Result<(), LintFailure> {
        self.write_edge(path, driver, edge, false, LocationKind::Edge)
    }

    pub(in crate::hierarchy) fn forward_port(
        &mut self,
        path: &str,
        driver: bool,
        edge: &Endpoint,
    ) -> Result<(), LintFailure> {
        self.write_edge(path, driver, edge, false, LocationKind::PortPeer)
    }

    pub(in crate::hierarchy) fn reverse_port(
        &mut self,
        path: &str,
        driver: bool,
        edge: &Endpoint,
    ) -> Result<(), LintFailure> {
        self.write_edge(path, driver, edge, true, LocationKind::Edge)
    }

    fn write_edge(
        &mut self,
        path: &str,
        driver: bool,
        edge: &Endpoint,
        reverse: bool,
        location_kind: LocationKind,
    ) -> Result<(), LintFailure> {
        let column = self
            .columns
            .char_column(&edge.file, edge.line, edge.column, self.cancel)?;
        self.record(
            &edge_key(path, driver, reverse),
            &Edge {
                path: edge.path.clone(),
                source: edge.source.clone(),
                location: (edge.file.clone(), edge.line, column),
                detail: edge.detail.clone(),
                location_kind,
            },
        )
    }

    fn record(&mut self, key: &[u8], record: &impl Serialize) -> Result<(), LintFailure> {
        let value = serde_json::to_vec(record).map_err(data_failure)?;
        self.spool.push(key, &value, self.cancel)
    }

    pub(in crate::hierarchy) fn finish(
        self,
        elapsed: Duration,
        peak_rss_kb: u64,
        warning: Option<String>,
    ) -> Result<TraceIndex, LintFailure> {
        let store = self.spool.finish(self.cancel)?;
        Ok(TraceIndex {
            store: Ok(store),
            elapsed_ms: elapsed_ms(elapsed),
            peak_rss_kb,
            warning,
        })
    }
}

pub(super) fn elapsed_ms(elapsed: Duration) -> u64 {
    elapsed.as_millis().try_into().unwrap_or(u64::MAX)
}

pub(super) fn data_failure(error: impl std::fmt::Display) -> LintFailure {
    LintFailure::Io {
        message: format!("invalid signal trace index record: {error}"),
    }
}

pub(super) fn anchor_key(file: &Path, line: u32, column: u32) -> Vec<u8> {
    let mut key = Vec::with_capacity(10 + file.as_os_str().len());
    key.push(b'a');
    key.extend_from_slice(&line.to_be_bytes());
    key.extend_from_slice(&column.to_be_bytes());
    key.extend_from_slice(file.as_os_str().as_encoded_bytes());
    key.push(0);
    key
}

pub(super) fn path_key(tag: u8, path: &str) -> Vec<u8> {
    let mut key = Vec::with_capacity(1 + path.len());
    key.push(tag);
    key.extend_from_slice(path.as_bytes());
    key
}

pub(super) fn edge_key(path: &str, driver: bool, reverse: bool) -> Vec<u8> {
    path_key(b'0' + u8::from(driver) + 2 * u8::from(reverse), path)
}

pub(super) fn declaration(spool: &Spool, path: &str) -> Result<Option<Declaration>, LintFailure> {
    let mut result = None;
    spool.visit(&path_key(b'd', path), |record| {
        result = Some(serde_json::from_slice(record).map_err(data_failure)?);
        Ok(std::ops::ControlFlow::Continue(()))
    })?;
    Ok(result)
}
