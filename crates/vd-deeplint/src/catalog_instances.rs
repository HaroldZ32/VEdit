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
    };
    let mut roots = roots.to_vec();
    roots.sort_by_key(|root| field(root, "name"));
    for root in roots {
        state.instance(root, 0, 1, field(root, "name")?)?;
        if state.tree.truncated {
            break;
        }
    }
    Some(state.tree)
}

struct Walk<'input, 'ast, F> {
    tree: ElaboratedModuleTree,
    bodies: &'input Bodies<'ast>,
    columns: &'input mut Columns,
    presentation: F,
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
        match presentation {
            BodyPresentation::Expand => {
                self.scope(members(body), self.tree.rows.len(), depth + 1, "")
            }
            BodyPresentation::Ignore | BodyPresentation::Site => Some(()),
        }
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
