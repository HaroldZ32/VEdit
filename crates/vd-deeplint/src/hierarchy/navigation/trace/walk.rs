use super::{facts, LintFailure, Site, Spool};
use crate::tool_paths::check_cancelled;
use serde_json::{json, Value};
use std::collections::HashSet;
use std::ops::ControlFlow;
use std::sync::atomic::AtomicBool;

const DISPLAY_LIMIT: usize = 256;
const WIDTH_LIMIT: usize = 10;
const DEPTH_LIMIT: usize = 10;
const ANCHOR_ROWS_LIMIT: usize = 1024;
const EDGE_ROWS_LIMIT: usize = 2048;

struct Node {
    value: Value,
    parent: Option<usize>,
    children: Vec<usize>,
    signal: Option<String>,
}

#[derive(Eq, Hash, PartialEq)]
struct Identity {
    path: String,
    at: Site,
    detail: String,
}

#[derive(Default)]
struct Layer {
    emitted: HashSet<Identity>,
    frontier: Vec<usize>,
    more: bool,
    scan_limited: bool,
}

impl Layer {
    fn stop_reason(&self, full: bool) -> Option<&'static str> {
        if self.scan_limited {
            return Some("scan");
        }
        self.more.then_some(if full { "width" } else { "rows" })
    }

    fn offer(&mut self, identity: Identity) -> ControlFlow<(), bool> {
        if self.emitted.contains(&identity) {
            return ControlFlow::Continue(false);
        }
        if self.emitted.len() == DISPLAY_LIMIT {
            self.more = true;
            return ControlFlow::Break(());
        }
        self.emitted.insert(identity);
        ControlFlow::Continue(true)
    }
}

pub(super) struct Walk<'a> {
    store: &'a Spool,
    drivers: bool,
    cancel: &'a AtomicBool,
    nodes: Vec<Node>,
    roots: Vec<usize>,
    matched: usize,
    edge_rows: usize,
}

impl<'a> Walk<'a> {
    pub(super) fn new(store: &'a Spool, drivers: bool, cancel: &'a AtomicBool) -> Self {
        Self {
            store,
            drivers,
            cancel,
            nodes: Vec::new(),
            roots: Vec::new(),
            matched: 0,
            edge_rows: 0,
        }
    }

    pub(super) fn run(
        mut self,
        anchor: &[u8],
        hint: Option<&str>,
        full: bool,
    ) -> Result<Value, LintFailure> {
        // Direct mode and chains populate the same first layer, including identical row order.
        let mut layer = Layer::default();
        self.roots(anchor, hint, &mut layer)?;
        let mut stop = layer.stop_reason(full).map(|reason| (reason, 1));
        for depth in 1..=DEPTH_LIMIT {
            if !full || stop.is_some() {
                break;
            }
            if layer.emitted.len() > WIDTH_LIMIT {
                stop = Some(("width", depth));
                break;
            }
            if layer.frontier.is_empty() {
                break;
            }
            if depth == DEPTH_LIMIT {
                for parent in layer.frontier.iter().copied() {
                    if self.has_edges(parent)? {
                        stop = Some(("depth", depth));
                        break;
                    }
                }
                break;
            }
            let mut next = Layer::default();
            for parent in layer.frontier {
                self.collect(parent, &mut next)?;
                if let Some(reason) = next.stop_reason(full) {
                    stop = Some((reason, depth + 1));
                    break;
                }
            }
            layer = next;
        }
        let roots = self
            .roots
            .iter()
            .map(|&id| render(&mut self.nodes, id))
            .collect::<Vec<_>>();
        Ok(json!({
            "roots": roots, "matched": self.matched, "moreMatches": self.matched > roots.len(),
            "truncated": stop.is_some(), "stopReason": stop.map(|(reason, _)| reason),
            "stopDepth": stop.map(|(_, depth)| depth), "moreEndpoints": layer.more,
            "layerWidth": layer.emitted.len(),
        }))
    }

    fn roots(
        &mut self,
        anchor: &[u8],
        hint: Option<&str>,
        layer: &mut Layer,
    ) -> Result<(), LintFailure> {
        if let Some(path) = hint {
            let mut key = anchor.to_vec();
            key.extend_from_slice(path.as_bytes());
            if self.store.contains(&key)? {
                return self.add_root(path, layer);
            }
        }
        let mut last = Vec::new();
        let mut anchor_rows = 0;
        self.store.visit_prefix(anchor, |suffix, _| {
            check_cancelled(self.cancel)?;
            if anchor_rows == ANCHOR_ROWS_LIMIT {
                layer.scan_limited = true;
                return Ok(ControlFlow::Break(()));
            }
            anchor_rows += 1;
            if suffix != last {
                if self.matched == DISPLAY_LIMIT {
                    // Count one sentinel without looking up its declaration or edges.
                    self.matched += 1;
                    return Ok(ControlFlow::Break(()));
                }
                let path = std::str::from_utf8(suffix).map_err(facts::data_failure)?;
                self.add_root(path, layer)?;
                last.clear();
                last.extend_from_slice(suffix);
            }
            Ok(ControlFlow::Continue(()))
        })
    }

    fn add_root(&mut self, path: &str, layer: &mut Layer) -> Result<(), LintFailure> {
        self.matched += 1;
        let id = self.nodes.len();
        let location = facts::declaration(self.store, path)?.and_then(|entry| entry.location);
        self.nodes.push(Node {
            value: json!({"path": path, "signalPath": path, "location": location.as_ref().map(site_json)}),
            parent: None,
            children: Vec::new(),
            signal: Some(path.to_owned()),
        });
        self.collect(id, layer)?;
        self.roots.push(id);
        Ok(())
    }

    fn collect(&mut self, parent: usize, layer: &mut Layer) -> Result<(), LintFailure> {
        if layer.more || layer.scan_limited {
            return Ok(());
        }
        let Some(path) = self.nodes[parent].signal.clone() else {
            return Ok(());
        };
        let store = self.store;
        for reverse in [false, true] {
            let mut previous = Vec::new();
            store.visit(&facts::edge_key(&path, self.drivers, reverse), |record| {
                check_cancelled(self.cancel)?;
                if self.edge_rows == EDGE_ROWS_LIMIT {
                    layer.scan_limited = true;
                    return Ok(ControlFlow::Break(()));
                }
                self.edge_rows += 1;
                if !previous.is_empty() && record == previous {
                    return Ok(ControlFlow::Continue(()));
                }
                let edge = serde_json::from_slice(record).map_err(facts::data_failure)?;
                previous.clear();
                previous.extend_from_slice(record);
                self.edge(parent, &path, edge, layer)
            })?;
            if layer.more || layer.scan_limited {
                break;
            }
        }
        Ok(())
    }

    fn edge(
        &mut self,
        parent: usize,
        signal: &str,
        edge: facts::Edge,
        layer: &mut Layer,
    ) -> Result<ControlFlow<()>, LintFailure> {
        let peer = edge.source.as_deref();
        let declaration = match peer {
            Some(path) => facts::declaration(self.store, path)?,
            None => None,
        };
        let peer_site = declaration
            .as_ref()
            .and_then(|entry| entry.location.as_ref());
        let site = match edge.location_kind {
            facts::LocationKind::Edge => &edge.location,
            facts::LocationKind::PortPeer => peer_site.unwrap_or(&edge.location),
        };
        match layer.offer(Identity {
            path: edge.path.clone(),
            at: site.clone(),
            detail: edge.detail.clone(),
        }) {
            ControlFlow::Break(()) => return Ok(ControlFlow::Break(())),
            ControlFlow::Continue(false) => return Ok(ControlFlow::Continue(())),
            ControlFlow::Continue(true) => {}
        }
        let cycle = declaration.is_some() && peer.is_some_and(|path| self.ancestor(parent, path));
        let (from, to) = if self.drivers {
            (peer, Some(signal))
        } else {
            (Some(signal), peer)
        };
        let jump_signal = peer.filter(|_| peer_site.is_some()).unwrap_or(signal);
        let id = self.nodes.len();
        self.nodes.push(Node {
            value: json!({
                "path": edge.path, "from": from, "to": to, "detail": edge.detail, "cycle": cycle,
                "location": site_json(site), "peerLocation": peer_site.map(site_json),
                "signalPath": jump_signal, "instancePath": jump_signal.rsplit_once('.').map(|(instance, _)| instance),
            }),
            parent: Some(parent),
            children: Vec::new(),
            signal: edge.source.filter(|_| declaration.is_some()),
        });
        self.nodes[parent].children.push(id);
        if declaration.is_some() && !cycle {
            layer.frontier.push(id);
        }
        Ok(ControlFlow::Continue(()))
    }

    fn ancestor(&self, mut id: usize, path: &str) -> bool {
        loop {
            let node = &self.nodes[id];
            if node.signal.as_deref() == Some(path) {
                return true;
            }
            match node.parent {
                Some(parent) => id = parent,
                None => return false,
            }
        }
    }

    fn has_edges(&self, id: usize) -> Result<bool, LintFailure> {
        check_cancelled(self.cancel)?;
        let Some(path) = self.nodes[id].signal.as_deref() else {
            return Ok(false);
        };
        for reverse in [false, true] {
            if self
                .store
                .contains(&facts::edge_key(path, self.drivers, reverse))?
            {
                return Ok(true);
            }
        }
        Ok(false)
    }
}

fn site_json((file, line, column): &Site) -> Value {
    json!({"file": file, "line": line, "column": column})
}

fn render(nodes: &mut [Node], id: usize) -> Value {
    let node = &mut nodes[id];
    let mut value = std::mem::take(&mut node.value);
    let children = std::mem::take(&mut node.children);
    value["children"] = Value::Array(
        children
            .into_iter()
            .map(|child| render(nodes, child))
            .collect(),
    );
    value
}
