//! Streaming projection of slang's AST onto the fields the trace graph reads.

use std::cell::{Cell, RefCell};
use std::collections::HashSet;
use std::fmt;
use std::fs::File;
use std::io::{self, BufReader, Read, Seek};
use std::path::Path;
use std::sync::atomic::{AtomicBool, Ordering};

use serde::de::{DeserializeSeed, IgnoredAny, MapAccess, SeqAccess, Visitor};
use serde::Deserializer;
use serde_json::{Map, Value};

use super::sites::{is_declaration, reference_id, symbol_address, DeclarationKind, Sites};
use crate::LintFailure;

mod declarations;
pub(super) mod stream;
use declarations::Scan;
use stream::{Group, Part, Writer};

// Charge the retained structural projection and its compact reference table.
// Raw bytes such as whitespace, definitions, types and literals do not count.
const PROJECTION_BUDGET: usize = 256 * 1024 * 1024;
const PROJECTION_LIMIT: &str = "signal tracing exceeded its retained AST budget";
const RECORD_LIMIT: &str = "one signal trace AST record exceeded its projection budget";
// Slang's default 128-instance limit costs about 400 JSON levels. Leave room
// for deeper expressions while bounding the recursive projection and graph walk.
const MAX_TRACE_NESTING: u64 = 1024;

pub(in crate::hierarchy) struct Projected {
    document: Value,
    sites: Sites,
    #[cfg(test)]
    charged_bytes: usize,
}

impl Projected {
    pub(in crate::hierarchy) fn build(
        &self,
        cancel: &AtomicBool,
    ) -> Result<super::Design, LintFailure> {
        let budget = super::GraphBudget::new(cancel).with_sites(&self.sites);
        super::build_design(&self.document, Some(&budget))
    }
}

pub(in crate::hierarchy) fn read_ast(
    path: &Path,
    root: &Path,
    cancel: &AtomicBool,
) -> Result<Projected, LintFailure> {
    project(open(path)?, root, cancel, false)
}

pub(super) fn read_deep_ast(
    path: &Path,
    root: &Path,
    cancel: &AtomicBool,
) -> Result<Projected, LintFailure> {
    let mut file = open(path)?;
    check_nesting(&mut file, path, cancel)?;
    project(file, root, cancel, true)
}

fn check_nesting(file: &mut File, path: &Path, cancel: &AtomicBool) -> Result<(), LintFailure> {
    let reader = Cancellable {
        input: &mut *file,
        cancel,
    };
    let nesting = crate::ast_prune::measure_nesting(reader, MAX_TRACE_NESTING);
    if cancel.load(Ordering::Relaxed) {
        return Err(LintFailure::Cancelled);
    }
    let read_error = |error| LintFailure::Io {
        message: format!("reading {} failed: {error}", path.display()),
    };
    if nesting.map_err(read_error)?.is_none() {
        return Err(LintFailure::InvalidAstJson {
            message: format!(
                "signal tracing supports up to {MAX_TRACE_NESTING} AST nesting levels"
            ),
        });
    }
    file.rewind().map_err(read_error)
}

fn open(path: &Path) -> Result<File, LintFailure> {
    File::open(path).map_err(|error| LintFailure::Io {
        message: format!("opening {} failed: {error}", path.display()),
    })
}

fn project(
    mut file: File,
    root: &Path,
    cancel: &AtomicBool,
    checked_depth: bool,
) -> Result<Projected, LintFailure> {
    let remaining = Cell::new(PROJECTION_BUDGET);
    let addresses = RefCell::new(HashSet::new());
    // Procedural locals can look exactly like traceable names in expressions.
    // Scan declarations first so even forward references can be filtered while
    // streaming, before any site or wrapper is retained.
    decode(
        &mut file,
        cancel,
        checked_depth,
        Scan::new(&addresses, &remaining),
    )?;
    file.rewind().map_err(|error| LintFailure::Io {
        message: error.to_string(),
    })?;

    let addresses = addresses.into_inner();
    let sites = RefCell::new(Sites::default());
    let document = decode(
        &mut file,
        cancel,
        checked_depth,
        Project {
            shape: Shape::Document,
            root,
            remaining: &remaining,
            sites: &sites,
            addresses: &addresses,
            stream: None,
            sequence: None,
            procedure: None,
        },
    )?;
    Ok(Projected {
        document: document.unwrap_or(Value::Null),
        sites: sites.into_inner(),
        #[cfg(test)]
        charged_bytes: PROJECTION_BUDGET - remaining.get(),
    })
}

fn decode<T>(
    file: &mut File,
    cancel: &AtomicBool,
    checked_depth: bool,
    seed: impl for<'de> DeserializeSeed<'de, Value = T>,
) -> Result<T, LintFailure> {
    let reader = BufReader::with_capacity(
        64 * 1024,
        Cancellable {
            input: file,
            cancel,
        },
    );
    let mut deserializer = serde_json::Deserializer::from_reader(reader);
    if checked_depth {
        deserializer.disable_recursion_limit();
    }
    let parsed = seed.deserialize(&mut deserializer).and_then(|value| {
        deserializer.end()?;
        Ok(value)
    });
    if cancel.load(Ordering::Relaxed) {
        return Err(LintFailure::Cancelled);
    }
    parsed.map_err(|error| {
        let message = error.to_string();
        if let Some(limit) = [PROJECTION_LIMIT, RECORD_LIMIT]
            .into_iter()
            .find(|limit| message.starts_with(limit))
        {
            LintFailure::InvalidAstJson {
                message: limit.to_owned(),
            }
        } else if error.is_io() {
            LintFailure::Io { message }
        } else if message.contains("recursion limit exceeded") {
            LintFailure::AstJsonNestedTooDeep { measured: None }
        } else {
            LintFailure::InvalidAstJson { message }
        }
    })
}

struct Cancellable<'a, R> {
    input: R,
    cancel: &'a AtomicBool,
}

impl<R: Read> Read for Cancellable<'_, R> {
    fn read(&mut self, buffer: &mut [u8]) -> io::Result<usize> {
        if self.cancel.load(Ordering::Relaxed) {
            return Err(io::Error::other("signal trace cancelled"));
        }
        self.input.read(buffer)
    }
}

#[derive(Clone, Copy, PartialEq, Eq)]
enum Shape {
    Document,
    Member,
    Body,
    Expression,
    Connection,
}

#[derive(Clone, Copy)]
struct Project<'a> {
    shape: Shape,
    root: &'a Path,
    remaining: &'a Cell<usize>,
    sites: &'a RefCell<Sites>,
    addresses: &'a HashSet<u64>,
    stream: Option<&'a Writer<'a>>,
    sequence: Option<(Group, bool)>,
    procedure: Option<Group>,
}

fn charge<E: serde::de::Error>(remaining: &Cell<usize>, bytes: usize) -> Result<(), E> {
    remaining.set(
        remaining
            .get()
            .checked_sub(bytes)
            .ok_or_else(|| E::custom(PROJECTION_LIMIT))?,
    );
    Ok(())
}

impl Project<'_> {
    fn charge<E: serde::de::Error>(&self, bytes: usize) -> Result<(), E> {
        if self.stream.is_none() {
            return charge(self.remaining, bytes);
        }
        let available = self
            .remaining
            .get()
            .checked_sub(bytes)
            .ok_or_else(|| E::custom(RECORD_LIMIT))?;
        self.remaining.set(available);
        Ok(())
    }

    fn as_shape(self, shape: Shape) -> Self {
        Self { shape, ..self }
    }

    fn group<E: serde::de::Error>(&self, fields: Map<String, Value>) -> Result<Option<Value>, E> {
        let mut children = fields
            .into_iter()
            .map(|(_, value)| value)
            .filter(is_projected_node);
        let Some(first) = children.next() else {
            return Ok(None);
        };
        let Some(second) = children.next() else {
            if first.is_array() {
                return Ok(Some(first));
            }
            self.charge(64)?;
            return Ok(Some(Value::Array(vec![first])));
        };
        let items: Vec<_> = std::iter::once(first)
            .chain(std::iter::once(second))
            .chain(children)
            .collect();
        self.charge(64 * items.len())?;
        Ok(Some(Value::Array(items)))
    }
}

fn is_projected_node(value: &Value) -> bool {
    value.is_object() || value.is_array() || reference_id(value).is_some() || is_declaration(value)
}

fn is_member(kind: &str) -> bool {
    matches!(
        kind,
        "Root"
            | "Instance"
            | "InstanceBody"
            | "InstanceArray"
            | "GenerateBlock"
            | "GenerateBlockArray"
            | "Net"
            | "Variable"
            | "Port"
            | "ContinuousAssign"
            | "ProceduralBlock"
    )
}

fn has_position(kind: &str) -> bool {
    matches!(
        kind,
        "Instance" | "Net" | "Variable" | "Port" | "NamedValue"
    )
}

impl<'de> DeserializeSeed<'de> for Project<'_> {
    type Value = Option<Value>;

    fn deserialize<D: Deserializer<'de>>(self, deserializer: D) -> Result<Self::Value, D::Error> {
        deserializer.deserialize_any(self)
    }
}

impl<'de> Visitor<'de> for Project<'_> {
    type Value = Option<Value>;

    fn expecting(&self, formatter: &mut fmt::Formatter<'_>) -> fmt::Result {
        formatter.write_str("a slang AST JSON value")
    }

    fn visit_unit<E: serde::de::Error>(self) -> Result<Self::Value, E> {
        Ok(None)
    }

    fn visit_bool<E: serde::de::Error>(self, _: bool) -> Result<Self::Value, E> {
        Ok(None)
    }

    fn visit_i64<E: serde::de::Error>(self, _: i64) -> Result<Self::Value, E> {
        Ok(None)
    }

    fn visit_u64<E: serde::de::Error>(self, _: u64) -> Result<Self::Value, E> {
        Ok(None)
    }

    fn visit_f64<E: serde::de::Error>(self, _: f64) -> Result<Self::Value, E> {
        Ok(None)
    }

    fn visit_str<E: serde::de::Error>(self, value: &str) -> Result<Self::Value, E> {
        // Slang may describe a repeated instance body by address instead.
        if self.shape == Shape::Body {
            self.charge(value.len())?;
            return Ok(Some(Value::String(value.to_owned())));
        }
        Ok(None)
    }

    fn visit_seq<A: SeqAccess<'de>>(self, mut sequence: A) -> Result<Self::Value, A::Error> {
        if let (Some(writer), Some((group, declares_signals))) = (self.stream, self.sequence) {
            let remaining = Cell::new(PROJECTION_BUDGET);
            let item_seed = Project {
                sequence: None,
                remaining: &remaining,
                ..self
            };
            while let Some(item) = sequence.next_element_seed(item_seed)? {
                if let Some(item) = item {
                    writer.member(group, declares_signals, &item)?;
                }
                remaining.set(PROJECTION_BUDGET);
            }
            return Ok(Some(group.value()));
        }
        if self.procedure.is_some() {
            // Assignments and standalone reads are streamed as each child closes.
            // Reset the budget for the next child and avoid retaining the list.
            let remaining = Cell::new(PROJECTION_BUDGET);
            let seed = Project {
                remaining: &remaining,
                ..self
            };
            while sequence.next_element_seed(seed)?.is_some() {
                remaining.set(PROJECTION_BUDGET);
            }
            return Ok(None);
        }
        let mut items = Vec::new();
        while let Some(item) = sequence.next_element_seed(self)? {
            if let Some(item) = item {
                self.charge(64)?;
                items.push(item);
            }
        }
        Ok((!items.is_empty()).then_some(Value::Array(items)))
    }

    fn visit_map<A: MapAccess<'de>>(self, mut input: A) -> Result<Self::Value, A::Error> {
        let mut fields = Map::new();
        while let Some(key) = input.next_key::<String>()? {
            let kind = fields
                .get("kind")
                .and_then(Value::as_str)
                .unwrap_or_default();
            let mut child = self;
            if self.procedure.is_some() && matches!(kind, "Assignment" | "Subroutine") {
                // Keep a single assignment intact for the existing read/write
                // matcher. A subroutine is opaque to standalone reads.
                child.procedure = None;
            }
            let value = match key.as_str() {
                "design" if self.shape == Shape::Document => {
                    input.next_value_seed(self.as_shape(Shape::Member))?
                }
                _ if self.shape == Shape::Document
                    || (self.shape == Shape::Member && !kind.is_empty() && !is_member(kind)) =>
                {
                    input.next_value::<IgnoredAny>()?;
                    None
                }
                "kind" | "name" | "direction" | "procedureKind" | "symbol" => {
                    input.next_value::<Option<String>>()?.map(Value::String)
                }
                "addr" | "constructIndex" => input.next_value::<Option<u64>>()?.map(Value::from),
                "source_file" | "source_file_start" | "source_file_end"
                    if kind.is_empty() || has_position(kind) =>
                {
                    input.next_value::<Option<String>>()?.map(Value::String)
                }
                "source_line"
                | "source_line_start"
                | "source_line_end"
                | "source_column"
                | "source_column_start"
                | "source_column_end"
                    if kind.is_empty() || has_position(kind) =>
                {
                    input.next_value::<Option<u64>>()?.map(Value::from)
                }
                "body" if kind == "ProceduralBlock" && self.stream.is_some() => {
                    let writer = self.stream.ok_or_else(|| {
                        <A::Error as serde::de::Error>::custom("missing trace stream")
                    })?;
                    let group = writer.group()?;
                    input.next_value_seed(Self {
                        procedure: Some(group),
                        ..child.as_shape(Shape::Body)
                    })?;
                    Some(group.value())
                }
                "body" => input.next_value_seed(child.as_shape(Shape::Body))?,
                "members" if !matches!(self.shape, Shape::Expression | Shape::Connection) => {
                    let mut members = child.as_shape(Shape::Member);
                    if let Some(writer) = self.stream {
                        members.sequence = Some((writer.group()?, kind == "InstanceBody"));
                    }
                    input.next_value_seed(members)?
                }
                "connections" => input.next_value_seed(child.as_shape(Shape::Connection))?,
                "assignment" => input.next_value_seed(child.as_shape(Shape::Expression))?,
                _ if self.shape == Shape::Member || kind == "InstanceBody" => {
                    input.next_value::<IgnoredAny>()?;
                    None
                }
                "type"
                | "constant"
                | "definition"
                | "internalSymbol"
                | "source_file"
                | "source_file_start"
                | "source_file_end"
                | "source_line"
                | "source_line_start"
                | "source_line_end"
                | "source_column"
                | "source_column_start"
                | "source_column_end" => {
                    input.next_value::<IgnoredAny>()?;
                    None
                }
                // Operators and statement wrappers vary. Preserve their structure
                // whenever a retained child carries an assignment or named reference.
                _ => input.next_value_seed(child.as_shape(Shape::Expression))?,
            };
            if let Some(value) = value {
                fields.insert(key, value);
            }
        }
        let kind = fields
            .get("kind")
            .and_then(Value::as_str)
            .unwrap_or_default();
        if let Some(writer) = self.stream {
            if self.shape == Shape::Body && kind == "InstanceBody" {
                let group = match fields.get("members").and_then(Group::from_value) {
                    Some(group) => group,
                    None => writer.group()?,
                };
                if let Some(address) = fields.get("addr").and_then(Value::as_u64) {
                    writer.body(address, group)?;
                }
                return Ok(Some(group.value()));
            }
        }
        if self.shape == Shape::Member {
            if let Some(kind) = DeclarationKind::parse(kind).filter(|_| self.stream.is_none()) {
                return self.sites.borrow_mut().insert_declaration(
                    kind,
                    fields,
                    self.root,
                    |bytes| self.charge(bytes),
                );
            }
            if !is_member(kind) {
                return Ok(None);
            }
        }
        if kind == "NamedValue" && self.stream.is_none() {
            let Some(address) = fields
                .get("symbol")
                .and_then(Value::as_str)
                .and_then(symbol_address)
                .filter(|address| self.addresses.contains(address))
            else {
                return Ok(None);
            };
            return self
                .sites
                .borrow_mut()
                .insert(address, &fields, self.root, |bytes| self.charge(bytes));
        }
        let structural = (is_member(kind)
            && !matches!(kind, "ContinuousAssign" | "ProceduralBlock"))
            || (self.stream.is_some() && matches!(kind, "NamedValue" | "ProceduralBlock"));
        if !structural && !fields.values().any(is_projected_node) {
            return Ok(None);
        }
        if !matches!(self.shape, Shape::Document | Shape::Connection)
            && !is_member(kind)
            && !matches!(
                kind,
                "Assignment"
                    | "NamedValue"
                    | "Concatenation"
                    | "ElementSelect"
                    | "RangeSelect"
                    | "MemberAccess"
                    | "Conversion"
                    | "Parenthesized"
                    | "Subroutine"
            )
        {
            // Other wrapper kinds only affect the order of a read walk. Keep
            // their child order without a map or a kind string. A sequence is
            // deliberately opaque to the separate write-target walk.
            return self.group(fields);
        }
        let positioned = has_position(kind);
        fields.retain(|key, _| positioned || !key.starts_with("source_"));
        for key in ["source_file", "source_file_start", "source_file_end"] {
            if let Some(Value::String(file)) = fields.get_mut(key) {
                if !Path::new(file).is_absolute() {
                    *file = crate::tool_paths::absolute_path_str(file, self.root);
                }
            }
        }
        for (key, value) in &fields {
            self.charge(128 + key.len() + value.as_str().map_or(0, str::len))?;
        }
        self.charge(256)?;
        let node = Value::Object(fields);
        if let (Some(writer), Some(group)) = (self.stream, self.procedure) {
            match super::node_kind(&node) {
                "Assignment" | "Subroutine" => writer.node(group, Part::Assignments, &node)?,
                "NamedValue" => writer.node(group, Part::Reads, &node)?,
                _ => {}
            }
            return Ok(None);
        }
        Ok(Some(node))
    }
}

#[cfg(test)]
mod tests {
    use super::*;

    #[test]
    fn irrelevant_statements_in_the_traced_scope_do_not_use_retained_budget() -> anyhow::Result<()>
    {
        use std::io::{BufWriter, Write as _};

        let artifact = tempfile::NamedTempFile::new()?;
        let root = Path::new(".");
        let cancel = AtomicBool::new(false);
        let mut baseline = None;
        // Include a forward reference plus both directions of a one-sided
        // assignment. StatementBlock declarations are local to the procedure.
        let prefix = r#"{"design":{"kind":"Root","members":[{"kind":"Instance","name":"top","body":{"kind":"InstanceBody","name":"top","members":[{"kind":"ProceduralBlock","body":{"kind":"List","list":["#;
        let local = r#"{"kind":"Assignment","left":{"kind":"NamedValue","symbol":"2 local"},"right":{"kind":"NamedValue","symbol":"2 local"}},"#;
        let suffix = concat!(
            r#"{"kind":"Assignment","left":{"kind":"NamedValue","symbol":"1 signal","source_file":"design.sv","source_line":2,"source_column":3},"right":{"kind":"NamedValue","symbol":"2 local"}},"#,
            r#"{"kind":"Assignment","left":{"kind":"NamedValue","symbol":"2 local"},"right":{"kind":"NamedValue","symbol":"1 signal","source_file":"design.sv","source_line":3,"source_column":4}}]}},"#,
            r#"{"kind":"StatementBlock","members":[{"kind":"Variable","name":"local","addr":2}]},"#,
            r#"{"kind":"Variable","name":"signal","addr":1}]}}]}}"#,
        );
        for count in [1, 10_000, 20_000, 40_000] {
            let mut output = BufWriter::new(File::create(artifact.path())?);
            output.write_all(prefix.as_bytes())?;
            for _ in 0..count {
                output.write_all(local.as_bytes())?;
            }
            output.write_all(suffix.as_bytes())?;
            output.flush()?;
            let projected = read_ast(artifact.path(), root, &cancel)
                .map_err(|failure| anyhow::anyhow!(failure.user_message()))?;
            println!(
                "irrelevant_assignments={count} charged_bytes={}",
                projected.charged_bytes
            );
            let design = projected
                .build(&cancel)
                .map_err(|failure| anyhow::anyhow!(failure.user_message()))?;
            assert_eq!(design.signals.len(), 1);
            let signal = &design.signals[0];
            assert_eq!(signal.drivers.len(), 1);
            assert_eq!(signal.loads.len(), 1);
            assert_eq!(signal.drivers[0].source, None);
            assert_eq!(signal.loads[0].source, None);
            assert_eq!((signal.drivers[0].line, signal.drivers[0].column), (1, 2));
            assert_eq!((signal.loads[0].line, signal.loads[0].column), (2, 3));
            if let Some((bytes, document, signals)) = &baseline {
                assert_eq!(
                    (
                        projected.charged_bytes,
                        &projected.document,
                        &design.signals
                    ),
                    (*bytes, document, signals)
                );
            } else {
                baseline = Some((projected.charged_bytes, projected.document, design.signals));
            }
        }
        Ok(())
    }

    #[test]
    fn deep_projection_stays_bounded_before_recursive_parsing() -> io::Result<()> {
        let artifact = tempfile::NamedTempFile::new()?;
        let root = Path::new(".");
        let cancel = AtomicBool::new(false);
        let max_arrays = usize::try_from(MAX_TRACE_NESTING - 3).map_err(io::Error::other)?;
        for depth in [max_arrays, max_arrays + 1] {
            let contents = format!(
                concat!(
                    r#"{{"design":{{"kind":"Root","members":[{{"kind":"Instance","name":"top","body":{{"kind":"InstanceBody","name":"top"}}}}],"body":"#,
                    r#"{}{{"kind":"NamedValue"}}{}}}}}"#,
                ),
                "[".repeat(depth),
                "]".repeat(depth)
            );
            std::fs::write(artifact.path(), contents)?;
            let result = super::super::read_design(artifact.path(), root, &cancel);
            if depth == max_arrays {
                assert!(result.is_ok(), "{:?}", result.err());
            } else {
                assert!(
                    matches!(result, Err(LintFailure::InvalidAstJson { message })
                    if message.contains("1024 AST nesting levels"))
                );
            }
        }
        Ok(())
    }
}
