use super::*;
use crate::hierarchy::{EndpointKind, SignalInfo};

const FILE: &str = "trace-walk-test.sv";

fn signal(name: &str, line: u32) -> SignalInfo {
    SignalInfo {
        path: name.to_owned(),
        kind: "Net".to_owned(),
        declaration: Some((FILE.into(), line, 0)),
        drivers: Vec::new(),
        loads: Vec::new(),
        chain: Vec::new(),
        occurrences: Vec::new(),
    }
}

fn wire(from: &mut SignalInfo, to: &mut SignalInfo, site: u32) {
    let endpoint = |peer: &str| Endpoint {
        path: peer.to_owned(),
        file: FILE.into(),
        line: site,
        column: 0,
        kind: EndpointKind::ContinuousAssign,
        detail: "assign".to_owned(),
        source: Some(peer.to_owned()),
    };
    from.loads.push(endpoint(&to.path));
    to.drivers.push(endpoint(&from.path));
}

fn index(signals: Vec<SignalInfo>) -> TraceIndex {
    TraceIndex::from_report(HierarchyReport {
        tool: String::new(),
        top: None,
        instances: Vec::new(),
        signals,
        elapsed: Duration::ZERO,
        peak_rss_kb: 0,
        warning: None,
        failure: None,
    })
}

fn layer_counts(answer: &Value) -> Vec<usize> {
    let Some(roots) = answer["roots"].as_array() else {
        panic!("missing roots in trace response: {answer}");
    };
    let mut parents = roots.iter().collect::<Vec<_>>();
    let mut counts = Vec::new();
    while !parents.is_empty() {
        parents = parents
            .into_iter()
            .flat_map(|parent| {
                let Some(children) = parent["children"].as_array() else {
                    panic!("missing trace children for {parent}");
                };
                children
            })
            .collect();
        if !parents.is_empty() {
            counts.push(parents.len());
        }
    }
    counts
}

#[test]
fn a_shared_anchor_with_thousands_of_empty_instance_roots_is_bounded() {
    let index = index(
        (0..20_000)
            .map(|id| signal(&format!("top.g[{id}].u.x"), 0))
            .collect(),
    );
    let result = index.query(Path::new(FILE), 0, 0, false, false);
    assert_eq!(
        result["matched"], 257,
        "the match count is bounded by one sentinel"
    );
    assert_eq!(result["roots"].as_array().map(Vec::len), Some(256));
    assert_eq!(result["moreMatches"], true);
}

#[test]
fn duplicate_edge_rows_are_bounded_before_deserializing_the_rest() -> Result<(), LintFailure> {
    let cancel = AtomicBool::new(false);
    let mut spool = spool::SpoolBuilder::new().map_err(spool::io_failure)?;
    let mut anchor = facts::anchor_key(Path::new(FILE), 0, 0);
    anchor.extend_from_slice(b"top.x");
    spool.push(&anchor, &[], &cancel)?;
    let key = facts::edge_key("top.x", false, false);
    let edge = serde_json::to_vec(&facts::Edge {
        path: "top.y".into(),
        source: None,
        location: (FILE.into(), 0, 0),
        detail: "assign".into(),
        location_kind: facts::LocationKind::Edge,
    })
    .map_err(facts::data_failure)?;
    for _ in 0..20_000 {
        spool.push(&key, &edge, &cancel)?;
    }
    spool.push(&key, b"outside the raw row scan limit", &cancel)?;
    let store = spool.finish(&cancel)?;
    let result = walk::Walk::new(&store, false, &cancel).run(
        &facts::anchor_key(Path::new(FILE), 0, 0),
        None,
        false,
    )?;
    assert_eq!(result["layerWidth"], 1);
    assert_eq!(result["truncated"], true);
    assert_eq!(result["stopReason"], "scan");
    Ok(())
}

#[test]
fn ports_keep_their_positions_and_a_continued_cycle_uses_the_selected_instance(
) -> Result<(), String> {
    let cancel = AtomicBool::new(false);
    let mut builder = TraceBuilder::new(&cancel).map_err(|error| error.user_message())?;
    let outer = signal("top.rtl", 1);
    let inner = signal("top.u0.i", 3);
    let sibling = signal("top.u1.i", 3);
    let missing_site = signal("top.u2.i", 9);
    for declared in [&outer, &inner, &sibling] {
        builder
            .declare(declared)
            .map_err(|error| error.user_message())?;
    }
    let mut from = outer.clone();
    let mut to = inner.clone();
    wire(&mut from, &mut to, 10);
    let mut forward = from.loads.remove(0);
    forward.kind = EndpointKind::InstanceInputPort;
    forward.detail = "Port i (In)".to_owned();
    let mut reverse = to.drivers.remove(0);
    reverse.kind = forward.kind;
    reverse.detail.clone_from(&forward.detail);
    builder
        .forward_port(&outer.path, false, &forward)
        .map_err(|error| error.user_message())?;
    builder
        .reverse_port(&inner.path, true, &reverse)
        .map_err(|error| error.user_message())?;
    builder
        .reverse_port(&missing_site.path, true, &reverse)
        .map_err(|error| error.user_message())?;
    wire(&mut to, &mut from, 11);
    builder
        .edge(&inner.path, false, &to.loads[0])
        .map_err(|error| error.user_message())?;
    builder
        .edge(&outer.path, true, &from.drivers[0])
        .map_err(|error| error.user_message())?;
    let trace = builder
        .finish(Duration::ZERO, 0, None)
        .map_err(|error| error.user_message())?;
    let reply = trace.query(Path::new(FILE), 1, 0, false, true);
    let port = &reply["roots"][0]["children"][0];
    assert_eq!(port["location"]["line"], 3);
    assert_eq!(port["peerLocation"]["line"], 3);
    assert_eq!(port["signalPath"], "top.u0.i");
    assert_eq!(port["instancePath"], "top.u0");
    assert_eq!(port["children"][0]["cycle"], true);
    assert_eq!(layer_counts(&reply), [1, 1]);
    let all = trace.query(Path::new(FILE), 3, 0, true, false);
    assert_eq!(all["matched"], 2);
    let exact = trace
        .query_at_signal(
            Path::new(FILE),
            3,
            0,
            true,
            false,
            Some("top.u0.i"),
            &cancel,
        )
        .map_err(|error| error.user_message())?;
    assert_eq!(exact["matched"], 1);
    assert_eq!(exact["roots"][0]["children"][0]["location"]["line"], 10);
    let stale = trace
        .query_at_signal(Path::new(FILE), 3, 0, true, false, Some("top.rtl"), &cancel)
        .map_err(|error| error.user_message())?;
    assert_eq!(stale["matched"], 2);
    let cancelled = AtomicBool::new(true);
    assert!(matches!(
        trace.query_cancellable(Path::new(FILE), 3, 0, true, false, &cancelled),
        Err(LintFailure::Cancelled)
    ));
    Ok(())
}

#[test]
fn chain_hop_ten_is_visible_in_both_directions_and_can_continue() {
    let mut current = signal("top.s0", 0);
    let mut signals = Vec::new();
    for i in 1..=12 {
        let mut next = signal(&format!("top.s{i}"), i);
        wire(&mut current, &mut next, 100 + i);
        signals.push(current);
        current = next;
    }
    signals.push(current);
    let trace = index(signals);
    for (drivers, start, restart) in [(false, 0, 10), (true, 12, 2)] {
        let answer = trace.query(Path::new(FILE), start, 0, drivers, true);
        assert_eq!(layer_counts(&answer), [1; 10]);
        assert_eq!(answer["stopReason"], "depth");
        assert_eq!(answer["moreEndpoints"], false);
        assert_eq!(
            layer_counts(&trace.query(Path::new(FILE), restart, 0, drivers, true)),
            [1; 2]
        );
        assert_eq!(
            layer_counts(&trace.query(Path::new(FILE), start, 0, drivers, false)),
            [1]
        );
    }
}

#[test]
fn direct_and_chain_share_first_layer_order_and_the_257th_sentinel() {
    for width in [256, 257] {
        for drivers in [false, true] {
            let mut root = signal("top.s", 1);
            let mut leaves = Vec::new();
            for i in 0..width {
                let mut leaf = signal(&format!("top.p{i:03}.s"), 1000 + i);
                if drivers {
                    wire(&mut leaf, &mut root, 50);
                    wire(&mut leaf, &mut root, 50);
                } else {
                    wire(&mut root, &mut leaf, 50);
                    wire(&mut root, &mut leaf, 50);
                }
                leaves.push(leaf);
            }
            let trace = index(std::iter::once(root).chain(leaves).collect());
            let direct = trace.query(Path::new(FILE), 1, 0, drivers, false);
            let chain = trace.query(Path::new(FILE), 1, 0, drivers, true);
            assert!(
                direct["roots"] == chain["roots"],
                "direct and chain rows differ at width {width}, drivers={drivers}"
            );
            assert_eq!(layer_counts(&direct), [256]);
            assert_eq!(direct["roots"][0]["children"][255]["path"], "top.p255.s");
            assert_eq!(direct["moreEndpoints"], width == 257);
            assert_eq!(chain["moreEndpoints"], direct["moreEndpoints"]);
            assert_eq!(direct["truncated"], width == 257);
            assert_eq!(chain["stopReason"], "width");
        }
    }
}

#[test]
fn width_is_global_and_the_257th_distinct_row_is_the_first_omission() {
    for width in [10_u32, 11, 256, 257, 600] {
        for drivers in [false, true] {
            let mut root = signal("top.root", 0);
            let mut parents = [signal("top.a", 1), signal("top.b", 2)];
            let direction = |parent: &mut SignalInfo, child: &mut SignalInfo, line| {
                if drivers {
                    wire(child, parent, line);
                } else {
                    wire(parent, child, line);
                }
            };
            for (parent, line) in parents.iter_mut().zip(10..12) {
                direction(&mut root, parent, line);
            }
            let mut leaves = Vec::new();
            let mut extra = signal("top.extra", 9);
            for i in 0..width {
                let mut leaf = signal(&format!("top.leaf{i}"), 1000 + i);
                direction(&mut parents[usize::from(i % 2 != 0)], &mut leaf, 20 + i);
                if i == 0 {
                    // A converging endpoint from the other parent shares its path and source site.
                    direction(&mut parents[1], &mut leaf, 20);
                    direction(&mut leaf, &mut extra, 99);
                }
                leaves.push(leaf);
            }
            let trace = index(
                vec![root, extra]
                    .into_iter()
                    .chain(parents)
                    .chain(leaves)
                    .collect(),
            );
            let reply = trace.query(Path::new(FILE), 0, 0, drivers, true);
            if width == 10 {
                assert_eq!(layer_counts(&reply), [2, 10, 1]);
                assert_eq!(reply["truncated"], false);
            } else {
                assert_eq!(layer_counts(&reply), [2, width.min(256) as usize]);
                assert_eq!(reply["stopReason"], "width");
                assert_eq!(reply["stopDepth"], 2);
                assert_eq!(reply["moreEndpoints"], width > 256);
            }
        }
    }
}
