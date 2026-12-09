use std::collections::VecDeque;

use serde_json::Value;

use crate::catalog::{catalog_position, ModuleInstance};
use crate::hierarchy::{join_path, node_kind, Bodies};
use crate::tool_paths::Columns;

const MAX_ROWS: usize = 20_000;
const MAX_DEPTH: usize = 64;

/// Presentation-only occurrences in preorder. The shared catalog's dependency
/// edges remain definition keyed.
#[derive(Debug, Clone, PartialEq, Eq)]
pub struct ElaboratedModuleTree {
    pub rows: Vec<ElaboratedModule>,
    pub truncated: bool,
}

#[derive(Debug, Clone, PartialEq, Eq)]
pub struct ElaboratedModule {
    /// Index of the parent plus one. Zero identifies a top-level definition.
    pub parent: usize,
    /// Local path from the parent module, including generate and array scopes.
    pub name: String,
    pub source: ModuleInstance,
    /// This row has a child at the depth limit.
    pub depth_limited: bool,
}

#[derive(PartialEq, Eq)]
pub(crate) enum BodyPresentation {
    Ignore,
    Site,
    Expand,
}

pub(crate) fn build<'ast>(
    roots: &[&'ast Value],
    bodies: &Bodies<'ast>,
    columns: &mut Columns,
    presentation: impl Fn(&Value, &str) -> BodyPresentation,
) -> Option<ElaboratedModuleTree> {
    let mut state = Walk {
        tree: ElaboratedModuleTree {
            rows: Vec::new(),
            truncated: false,
        },
        bodies,
        columns,
        presentation,
        pending: VecDeque::new(),
    };
    let mut roots = roots.to_vec();
    roots.sort_by_key(|root| field(root, "name"));
    for root in roots {
        state.instance(root, 0, 1, field(root, "name")?)?;
        if state.tree.truncated {
            break;
        }
    }
    // Give all roots and their immediate instances the budget before any
    // descendant body, even when one branch alone exceeds the display limit.
    while !state.tree.truncated {
        let Some(scope) = state.pending.pop_front() else {
            break;
        };
        state.scope(scope.members, scope.parent, scope.depth, "")?;
    }
    state.tree.rows = into_preorder(state.tree.rows)?;
    Some(state.tree)
}

fn into_preorder(rows: Vec<ElaboratedModule>) -> Option<Vec<ElaboratedModule>> {
    // The FFI and consumers use preorder. Keep sibling order and remap each
    // parent index without cloning a row or its paths.
    let mut children = vec![Vec::new(); rows.len() + 1];
    for (index, row) in rows.iter().enumerate() {
        children.get_mut(row.parent)?.push(index);
    }
    let mut pending: Vec<_> = children[0].iter().rev().map(|&index| (index, 0)).collect();
    let mut original: Vec<_> = rows.into_iter().map(Some).collect();
    let mut result = Vec::with_capacity(original.len());
    while let Some((index, parent)) = pending.pop() {
        let mut row = original.get_mut(index)?.take()?;
        row.parent = parent;
        result.push(row);
        let new_parent = result.len();
        pending.extend(
            children[index + 1]
                .iter()
                .rev()
                .map(|&child| (child, new_parent)),
        );
    }
    Some(result)
}

struct PendingScope<'ast> {
    members: &'ast [Value],
    parent: usize,
    depth: usize,
}

struct Walk<'input, 'ast, F> {
    tree: ElaboratedModuleTree,
    bodies: &'input Bodies<'ast>,
    columns: &'input mut Columns,
    presentation: F,
    pending: VecDeque<PendingScope<'ast>>,
}

impl<'ast, F: Fn(&Value, &str) -> BodyPresentation> Walk<'_, 'ast, F> {
    fn instance(
        &mut self,
        instance: &'ast Value,
        parent: usize,
        depth: usize,
        name: &str,
    ) -> Option<()> {
        let body = self.bodies.of(instance)?;
        let module = field(body, "name")?;
        let presentation = (self.presentation)(body, module);
        if presentation == BodyPresentation::Ignore {
            return Some(());
        }
        if depth > MAX_DEPTH {
            self.tree
                .rows
                .get_mut(parent.checked_sub(1)?)?
                .depth_limited = true;
            return Some(());
        }
        if self.tree.rows.len() >= MAX_ROWS {
            self.tree.truncated = true;
            return Some(());
        }
        let path = if parent == 0 {
            name.to_owned()
        } else {
            join_path(&self.tree.rows.get(parent - 1)?.source.path, name)
        };
        let (file, line, column) = catalog_position(instance, self.columns);
        self.tree.rows.push(ElaboratedModule {
            parent,
            name: name.to_owned(),
            source: ModuleInstance {
                module: module.to_owned(),
                path,
                file,
                line,
                column,
            },
            depth_limited: false,
        });
        let members = members(body);
        if presentation == BodyPresentation::Expand && !members.is_empty() {
            self.pending.push_back(PendingScope {
                members,
                parent: self.tree.rows.len(),
                depth: depth + 1,
            });
        }
        Some(())
    }

    fn scope(
        &mut self,
        members: &'ast [Value],
        parent: usize,
        depth: usize,
        prefix: &str,
    ) -> Option<()> {
        for node in members {
            match node_kind(node) {
                "Instance" => self.instance(
                    node,
                    parent,
                    depth,
                    &join_path(prefix, field(node, "name")?),
                )?,
                "InstanceArray" => {
                    self.instance_array(
                        node,
                        parent,
                        depth,
                        &join_path(prefix, field(node, "name")?),
                    )?;
                }
                "GenerateBlockArray" => {
                    self.generate_loop(
                        node,
                        parent,
                        depth,
                        &join_path(prefix, field(node, "name")?),
                    )?;
                }
                "GenerateBlock" if active_block(node) => {
                    let path = join_path(prefix, field(node, "name")?);
                    self.scope(self::members(node), parent, depth, &path)?;
                }
                _ => {}
            }
            if self.tree.truncated {
                break;
            }
        }
        Some(())
    }

    fn instance_array(
        &mut self,
        array: &'ast Value,
        parent: usize,
        depth: usize,
        prefix: &str,
    ) -> Option<()> {
        let (left, right) = field(array, "range")?
            .strip_prefix('[')?
            .strip_suffix(']')?
            .split_once(':')?;
        let left = left.parse::<i64>().ok()?;
        let right = right.parse::<i64>().ok()?;
        // Slang serializes array members in increasing subscript order, even for
        // descending range declarations. A nested array contributes another index.
        let indices = left.min(right)..=left.max(right);
        let elements = members(array);
        if u64::try_from(elements.len()).ok()?.checked_sub(1)? != left.abs_diff(right) {
            return None;
        }
        for (index, element) in indices.zip(elements) {
            let name = format!("{prefix}[{index}]");
            match node_kind(element) {
                "Instance" => self.instance(element, parent, depth, &name)?,
                "InstanceArray" => self.instance_array(element, parent, depth, &name)?,
                _ => return None,
            }
            if self.tree.truncated {
                break;
            }
        }
        Some(())
    }

    fn generate_loop(
        &mut self,
        array: &'ast Value,
        parent: usize,
        depth: usize,
        prefix: &str,
    ) -> Option<()> {
        let blocks = members(array);
        if blocks.is_empty() {
            return Some(());
        }
        let (_, genvar) = field(array, "loopVariable")?.split_once(' ')?;
        for block in blocks.iter().filter(|block| active_block(block)) {
            // constructIndex is the iteration's ordinal. The local implicit
            // parameter records the elaborated (possibly signed) genvar value.
            let index = members(block)
                .iter()
                .find(|parameter| {
                    node_kind(parameter) == "Parameter" && field(parameter, "name") == Some(genvar)
                })
                .and_then(|parameter| field(parameter, "value"))?
                .parse::<i64>()
                .ok()?;
            self.scope(members(block), parent, depth, &format!("{prefix}[{index}]"))?;
            if self.tree.truncated {
                break;
            }
        }
        Some(())
    }
}

fn active_block(node: &Value) -> bool {
    node.get("isUninstantiated").and_then(Value::as_bool) != Some(true)
}

fn field<'a>(node: &'a Value, key: &str) -> Option<&'a str> {
    node.get(key).and_then(Value::as_str)
}

fn members(node: &Value) -> &[Value] {
    node.get("members")
        .and_then(Value::as_array)
        .map_or(&[], Vec::as_slice)
}
