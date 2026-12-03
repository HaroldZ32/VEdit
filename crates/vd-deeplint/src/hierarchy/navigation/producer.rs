use super::ast::stream::{read_stream, Group, Part, Streamed};
use super::trace::TraceBuilder;
use super::*;
use crate::hierarchy::join_path;
use crate::tool_paths::check_cancelled;
use std::time::Duration;

pub(in crate::hierarchy) fn build_trace(
    path: &Path,
    root: &Path,
    cancel: &AtomicBool,
) -> Result<(TraceIndex, usize), LintFailure> {
    // Serde's AST parser, projection and instance walk all recurse. Keep the
    // bounded traversal and disposal on the existing large-stack worker.
    std::thread::scope(|scope| {
        std::thread::Builder::new()
            .name("vd-trace-stream".to_owned())
            .stack_size(crate::ast_prune::WALK_STACK_BYTES)
            .spawn_scoped(scope, || index(path, root, cancel))
            .map_err(|error| LintFailure::Io {
                message: format!("starting the signal trace walk failed: {error}"),
            })?
            .join()
            .map_err(|_| LintFailure::Io {
                message: "the signal trace walk panicked; its result was discarded".to_owned(),
            })?
    })
}

fn index(
    path: &Path,
    root: &Path,
    cancel: &AtomicBool,
) -> Result<(TraceIndex, usize), LintFailure> {
    let ast = read_stream(path, root, cancel)?;
    let mut builder = TraceBuilder::new(cancel)?;
    let mut found = false;
    let mut count = 0;
    ast.visit(ast.root(), Part::Members, |instance| {
        check_cancelled(cancel)?;
        if node_kind(instance) == "Instance" {
            found = true;
            walk(
                &ast,
                &mut builder,
                instance,
                name(instance),
                0,
                cancel,
                &mut count,
            )?;
        }
        Ok(())
    })?;
    if !found {
        return Err(LintFailure::InvalidAstJson {
            message: "the AST JSON has no elaborated top instance".to_owned(),
        });
    }
    drop(ast);
    Ok((builder.finish(Duration::ZERO, 0, None)?, count))
}

fn name(value: &Value) -> &str {
    value["name"].as_str().unwrap_or_default()
}

fn walk(
    ast: &Streamed,
    builder: &mut TraceBuilder<'_>,
    instance: &Value,
    path: &str,
    depth: usize,
    cancel: &AtomicBool,
    count: &mut usize,
) -> Result<(), LintFailure> {
    check_cancelled(cancel)?;
    let Some(group) = ast.body(&instance["body"])? else {
        return Ok(());
    };
    if depth == 128 {
        return Err(LintFailure::InvalidAstJson {
            message: "the elaborated instance chain is too deep for signal tracing".to_owned(),
        });
    }
    *count += 1;
    let mut flow = StreamedFlow {
        ast,
        builder,
        group,
        path,
        names: HashMap::new(),
        cancel,
    };
    // The cache key is the symbol address in this lexical body, never a name
    // match across bodies. Repeated bodies are replayed per instance path.
    ast.declarations(group, |member| flow.declare(member))?;
    children(ast, group, path, cancel, &mut |child, path| {
        if let Some(connections) = child["connections"].as_array() {
            for connection in connections {
                flow.port(connection, path)?;
            }
        }
        Ok(())
    })?;
    ast.visit(group, Part::Members, |member| flow.statement(member))?;
    children(ast, group, path, cancel, &mut |child, path| {
        walk(ast, builder, child, path, depth + 1, cancel, count)
    })
}

fn children(
    ast: &Streamed,
    group: Group,
    path: &str,
    cancel: &AtomicBool,
    visit: &mut dyn FnMut(&Value, &str) -> Result<(), LintFailure>,
) -> Result<(), LintFailure> {
    ast.visit(group, Part::Members, |member| {
        check_cancelled(cancel)?;
        let members = Group::from_value(&member["members"]);
        match node_kind(member) {
            "Instance" => visit(member, &join_path(path, name(member))),
            "InstanceArray" => {
                let Some(group) = members else {
                    return Ok(());
                };
                let prefix = join_path(path, name(member));
                let mut index = 0;
                ast.visit(group, Part::Members, |child| {
                    check_cancelled(cancel)?;
                    let child_path = join_path(&prefix, &format!("[{index}]"));
                    index += 1;
                    visit(child, &child_path)
                })
            }
            "GenerateBlockArray" => {
                let Some(group) = members else {
                    return Ok(());
                };
                let prefix = if name(member).is_empty() {
                    path.to_owned()
                } else {
                    join_path(path, name(member))
                };
                ast.visit(group, Part::Members, |block| {
                    generate_children(ast, block, &prefix, cancel, visit)
                })
            }
            "GenerateBlock" => generate_children(ast, member, path, cancel, visit),
            _ => Ok(()),
        }
    })
}

fn generate_children(
    ast: &Streamed,
    block: &Value,
    path: &str,
    cancel: &AtomicBool,
    visit: &mut dyn FnMut(&Value, &str) -> Result<(), LintFailure>,
) -> Result<(), LintFailure> {
    check_cancelled(cancel)?;
    let Some(group) = Group::from_value(&block["members"]) else {
        return Ok(());
    };
    let segment = if name(block).is_empty() {
        block["constructIndex"]
            .as_u64()
            .map_or_else(|| "[]".to_owned(), |i| format!("[{i}]"))
    } else {
        name(block).to_owned()
    };
    children(ast, group, &join_path(path, &segment), cancel, visit)
}

struct StreamedFlow<'a, 'b> {
    ast: &'a Streamed,
    builder: &'a mut TraceBuilder<'b>,
    group: Group,
    path: &'a str,
    names: HashMap<u64, Option<String>>,
    cancel: &'a AtomicBool,
}

impl StreamedFlow<'_, '_> {
    fn declare(&mut self, member: &Value) -> Result<(), LintFailure> {
        check_cancelled(self.cancel)?;
        if let Some(symbol) = sites::SignalDeclaration::from_json(member) {
            self.builder.declare(&SignalInfo {
                path: format!("{}.{}", self.path, symbol.name),
                kind: symbol.kind.to_owned(),
                declaration: symbol
                    .position
                    .map(|(file, line, column)| (file.to_owned(), line, column)),
                drivers: Vec::new(),
                loads: Vec::new(),
                chain: Vec::new(),
                occurrences: Vec::new(),
            })?;
        }
        Ok(())
    }

    fn statement(&mut self, member: &Value) -> Result<(), LintFailure> {
        check_cancelled(self.cancel)?;
        match node_kind(member) {
            "ContinuousAssign" => {
                let assignment = &member["assignment"];
                self.assignment(
                    &assignment["left"],
                    &assignment["right"],
                    EndpointKind::ContinuousAssign,
                    "assign",
                )
            }
            "ProceduralBlock" => {
                let Some(procedure) = Group::from_value(&member["body"]) else {
                    return Ok(());
                };
                let label = member["procedureKind"].as_str().unwrap_or("procedural");
                self.ast.visit(procedure, Part::Assignments, |statement| {
                    let mut assignments = Vec::new();
                    collect_assignments(statement, &mut assignments);
                    for assignment in assignments {
                        self.assignment(
                            &assignment["left"],
                            &assignment["right"],
                            EndpointKind::Procedural,
                            label,
                        )?;
                    }
                    Ok(())
                })?;
                self.ast.visit(procedure, Part::Reads, |site| {
                    if let Some(net) = self.index(site)? {
                        self.edge(&net, None, site, EndpointKind::Procedural, label, false)?;
                    }
                    Ok(())
                })
            }
            _ => Ok(()),
        }
    }
}

impl Flow for StreamedFlow<'_, '_> {
    type Net = String;

    fn index(&mut self, value: &Value) -> Result<Option<String>, LintFailure> {
        check_cancelled(self.cancel)?;
        let Some(address) = value["symbol"].as_str().and_then(sites::symbol_address) else {
            return Ok(None);
        };
        if let Some(path) = self.names.get(&address) {
            return Ok(path.clone());
        }
        let path = self
            .ast
            .address_name(self.group, address)?
            .map(|name| format!("{}.{}", self.path, name));
        if self.names.len() == 1024 {
            self.names.clear();
        }
        self.names.insert(address, path.clone());
        Ok(path)
    }

    fn path<'a>(&'a self, net: &'a String) -> &'a str {
        net
    }

    fn edge(
        &mut self,
        net: &String,
        peer: Option<String>,
        at: &Value,
        kind: EndpointKind,
        label: &str,
        driver: bool,
    ) -> Result<(), LintFailure> {
        let Some(site) = expr_position(at) else {
            return Ok(());
        };
        self.builder.occurrence(net, &site)?;
        let mut edge = endpoint(
            peer.clone().unwrap_or_else(|| net.clone()),
            kind,
            label.to_owned(),
            Some(site),
        );
        edge.source = peer;
        if matches!(
            kind,
            EndpointKind::InstanceInputPort | EndpointKind::InstanceOutputPort
        ) {
            self.builder.forward_port(net, driver, &edge)?;
            let Some(child) = edge.source.take() else {
                return Ok(());
            };
            edge.path.clone_from(net);
            edge.source = Some(net.clone());
            self.builder.reverse_port(&child, !driver, &edge)
        } else {
            self.builder.edge(net, driver, &edge)
        }
    }
}
