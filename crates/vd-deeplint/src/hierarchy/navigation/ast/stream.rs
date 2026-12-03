use super::*;
use crate::hierarchy::navigation::trace::spool::{Spool, SpoolBuilder};
use std::ops::ControlFlow;

#[derive(Clone, Copy)]
pub(in crate::hierarchy) struct Group(u64);

#[derive(Clone, Copy)]
pub(in crate::hierarchy) enum Part {
    Members,
    Assignments,
    Reads,
    Address,
    Name,
    Body,
}

impl Group {
    pub(in crate::hierarchy) fn from_value(value: &Value) -> Option<Self> {
        value.as_u64().map(Self)
    }

    pub(super) fn value(self) -> Value {
        Value::from(self.0)
    }

    fn key(self, part: Part, suffix: &[u8]) -> Vec<u8> {
        let mut key = Vec::with_capacity(9 + suffix.len());
        key.extend(self.0.to_be_bytes());
        key.push(part as u8);
        key.extend(suffix);
        key
    }
}

pub(super) struct Writer<'a> {
    spool: RefCell<SpoolBuilder>,
    cancel: &'a AtomicBool,
    next_group: Cell<u64>,
    failure: RefCell<Option<LintFailure>>,
}

impl Writer<'_> {
    pub(super) fn group<E: serde::de::Error>(&self) -> Result<Group, E> {
        let id = self.next_group.get();
        self.next_group.set(
            id.checked_add(1)
                .ok_or_else(|| E::custom("trace AST group counter overflow"))?,
        );
        Ok(Group(id))
    }

    fn push<E: serde::de::Error>(
        &self,
        group: Group,
        part: Part,
        suffix: &[u8],
        value: &[u8],
    ) -> Result<(), E> {
        self.spool
            .borrow_mut()
            .push(&group.key(part, suffix), value, self.cancel)
            .map_err(|failure| {
                *self.failure.borrow_mut() = Some(failure);
                E::custom("writing the streamed signal trace AST failed")
            })
    }

    pub(super) fn node<E: serde::de::Error>(
        &self,
        group: Group,
        part: Part,
        value: &Value,
    ) -> Result<(), E> {
        let encoded = serde_json::to_vec(value).map_err(E::custom)?;
        self.push(group, part, &[], &encoded)
    }

    pub(super) fn member<E: serde::de::Error>(
        &self,
        group: Group,
        declares_signals: bool,
        value: &Value,
    ) -> Result<(), E> {
        if declares_signals {
            if let Some(declaration) = super::super::sites::SignalDeclaration::from_json(value) {
                let name = declaration.name.as_bytes();
                if let Some(address) = declaration.address {
                    self.push(group, Part::Address, &address.to_be_bytes(), name)?;
                }
                let bytes = serde_json::to_vec(value).map_err(E::custom)?;
                return self.push(group, Part::Name, name, &bytes);
            }
        }
        self.node(group, Part::Members, value)
    }

    pub(super) fn body<E: serde::de::Error>(&self, address: u64, members: Group) -> Result<(), E> {
        self.push(Group(address), Part::Body, &[], &members.0.to_be_bytes())
    }
}

pub(in crate::hierarchy) struct Streamed {
    spool: Spool,
    root: Group,
}

impl Streamed {
    pub(in crate::hierarchy) fn root(&self) -> Group {
        self.root
    }

    pub(in crate::hierarchy) fn visit(
        &self,
        group: Group,
        part: Part,
        mut visit: impl FnMut(&Value) -> Result<(), LintFailure>,
    ) -> Result<(), LintFailure> {
        self.spool.visit(&group.key(part, &[]), |bytes| {
            let mut decoder = serde_json::Deserializer::from_slice(bytes);
            // The original AST nesting was measured before entering the larger
            // trace worker stack. Projected members have no additional nesting.
            decoder.disable_recursion_limit();
            let node = serde::Deserialize::deserialize(&mut decoder).map_err(spool_json)?;
            visit(&node)?;
            Ok(ControlFlow::Continue(()))
        })
    }

    pub(in crate::hierarchy) fn address_name(
        &self,
        group: Group,
        address: u64,
    ) -> Result<Option<String>, LintFailure> {
        let mut name = None;
        self.spool
            .visit(&group.key(Part::Address, &address.to_be_bytes()), |bytes| {
                name = Some(std::str::from_utf8(bytes).map_err(spool_json)?.to_owned());
                // Existing scope construction keeps the last declaration of an address.
                Ok(ControlFlow::Continue(()))
            })?;
        Ok(name)
    }

    pub(in crate::hierarchy) fn declarations(
        &self,
        group: Group,
        mut visit: impl FnMut(&Value) -> Result<(), LintFailure>,
    ) -> Result<(), LintFailure> {
        let mut previous = Vec::new();
        self.spool
            .visit_prefix(&group.key(Part::Name, &[]), |name, bytes| {
                // Slang emits the Port before its internal Net or Variable. Keep the
                // first declaration, but map every emitted symbol address to its path.
                if previous != name {
                    let node = serde_json::from_slice(bytes).map_err(spool_json)?;
                    visit(&node)?;
                    previous.clear();
                    previous.extend_from_slice(name);
                }
                Ok(ControlFlow::Continue(()))
            })
    }

    pub(in crate::hierarchy) fn body(&self, value: &Value) -> Result<Option<Group>, LintFailure> {
        if let Some(group) = Group::from_value(value) {
            return Ok(Some(group));
        }
        let Some(address) = value.as_str().and_then(symbol_address) else {
            return Ok(None);
        };
        let mut body = None;
        self.spool
            .visit(&Group(address).key(Part::Body, &[]), |bytes| {
                body = Some(Group(u64::from_be_bytes(
                    bytes.try_into().map_err(spool_json)?,
                )));
                Ok(ControlFlow::Continue(()))
            })?;
        Ok(body)
    }
}

fn spool_json(error: impl fmt::Display) -> LintFailure {
    LintFailure::Io {
        message: format!("reading the streamed signal trace AST failed: {error}"),
    }
}

pub(in crate::hierarchy) fn read_stream(
    path: &Path,
    root: &Path,
    cancel: &AtomicBool,
) -> Result<Streamed, LintFailure> {
    let mut file = open(path)?;
    check_nesting(&mut file, path, cancel)?;
    let writer = Writer {
        spool: RefCell::new(SpoolBuilder::new().map_err(spool_json)?),
        cancel,
        next_group: Cell::new(0),
        failure: RefCell::new(None),
    };
    let projected = decode(
        &mut file,
        cancel,
        true,
        Project {
            shape: Shape::Document,
            root,
            remaining: &Cell::new(PROJECTION_BUDGET),
            sites: &RefCell::new(Sites::default()),
            addresses: &HashSet::new(),
            stream: Some(&writer),
            sequence: None,
            procedure: None,
        },
    );
    if let Some(failure) = writer.failure.into_inner() {
        return Err(failure);
    }
    let root = projected?
        .as_ref()
        .and_then(|document| Group::from_value(&document["design"]["members"]))
        .ok_or_else(|| LintFailure::InvalidAstJson {
            message: "the AST JSON has no elaborated top instance".to_owned(),
        })?;
    let spool = writer.spool.into_inner().finish(cancel)?;
    Ok(Streamed { spool, root })
}
