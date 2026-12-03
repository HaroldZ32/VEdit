use serde::de::{DeserializeSeed, IgnoredAny, MapAccess, SeqAccess, Visitor};
use serde::Deserializer;
use std::cell::{Cell, RefCell};
use std::collections::HashSet;
use std::fmt;

use super::{charge, DeclarationKind};

#[derive(Clone, Copy, PartialEq, Eq)]
enum Shape {
    Document,
    Member,
    Body,
    ScopeMember,
}

#[derive(Clone, Copy)]
pub(super) struct Scan<'a> {
    shape: Shape,
    addresses: &'a RefCell<HashSet<u64>>,
    remaining: &'a Cell<usize>,
}

impl<'a> Scan<'a> {
    pub(super) fn new(addresses: &'a RefCell<HashSet<u64>>, remaining: &'a Cell<usize>) -> Self {
        Self {
            shape: Shape::Document,
            addresses,
            remaining,
        }
    }

    fn as_shape(self, shape: Shape) -> Self {
        Self { shape, ..self }
    }
}

impl<'de> DeserializeSeed<'de> for Scan<'_> {
    type Value = ();

    fn deserialize<D: Deserializer<'de>>(self, deserializer: D) -> Result<(), D::Error> {
        deserializer.deserialize_any(self)
    }
}

impl<'de> Visitor<'de> for Scan<'_> {
    type Value = ();

    fn expecting(&self, formatter: &mut fmt::Formatter<'_>) -> fmt::Result {
        formatter.write_str("slang AST declarations")
    }

    fn visit_unit<E: serde::de::Error>(self) -> Result<(), E> {
        Ok(())
    }

    fn visit_str<E: serde::de::Error>(self, _: &str) -> Result<(), E> {
        // Deduplicated instance bodies are a reference to an indexed body.
        Ok(())
    }

    fn visit_bool<E: serde::de::Error>(self, _: bool) -> Result<(), E> {
        Ok(())
    }

    fn visit_i64<E: serde::de::Error>(self, _: i64) -> Result<(), E> {
        Ok(())
    }

    fn visit_u64<E: serde::de::Error>(self, _: u64) -> Result<(), E> {
        Ok(())
    }

    fn visit_f64<E: serde::de::Error>(self, _: f64) -> Result<(), E> {
        Ok(())
    }

    fn visit_seq<A: SeqAccess<'de>>(self, mut input: A) -> Result<(), A::Error> {
        while input.next_element_seed(self)?.is_some() {}
        Ok(())
    }

    fn visit_map<A: MapAccess<'de>>(self, mut input: A) -> Result<(), A::Error> {
        let mut kind = None;
        let mut address = None;
        let mut has_name = false;
        while let Some(key) = input.next_key::<String>()? {
            match key.as_str() {
                "design" if self.shape == Shape::Document => {
                    input.next_value_seed(self.as_shape(Shape::Member))?;
                }
                _ if self.shape == Shape::Document => {
                    input.next_value::<IgnoredAny>()?;
                }
                "kind" => kind = input.next_value::<Option<String>>()?,
                "addr" if self.shape == Shape::ScopeMember => {
                    address = input.next_value::<Option<u64>>()?;
                }
                "name" if self.shape == Shape::ScopeMember => {
                    has_name = input
                        .next_value::<Option<String>>()?
                        .is_some_and(|name| !name.is_empty());
                }
                "members"
                    if matches!(
                        kind.as_deref(),
                        None | Some(
                            "Root"
                                | "InstanceBody"
                                | "InstanceArray"
                                | "GenerateBlock"
                                | "GenerateBlockArray"
                        )
                    ) =>
                {
                    let shape = if self.shape == Shape::Body {
                        Shape::ScopeMember
                    } else {
                        Shape::Member
                    };
                    input.next_value_seed(self.as_shape(shape))?;
                }
                "body"
                    if self.shape != Shape::Body
                        && matches!(kind.as_deref(), None | Some("Instance")) =>
                {
                    input.next_value_seed(self.as_shape(Shape::Body))?;
                }
                _ => {
                    input.next_value::<IgnoredAny>()?;
                }
            }
        }
        if self.shape == Shape::ScopeMember
            && has_name
            && kind.as_deref().and_then(DeclarationKind::parse).is_some()
        {
            if let Some(address) = address {
                let mut addresses = self.addresses.borrow_mut();
                if !addresses.contains(&address) {
                    // The address is the only retained data, with room for hash
                    // table storage and spare capacity. Share the parse's limit.
                    charge(self.remaining, 32)?;
                    addresses.insert(address);
                }
            }
        }
        Ok(())
    }
}
