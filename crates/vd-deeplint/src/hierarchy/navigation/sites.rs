use serde_json::{Map, Value};
use std::collections::HashMap;
use std::path::{Path, PathBuf};

#[derive(Default)]
pub(super) struct Sites {
    references: Vec<Reference>,
    declarations: Vec<Declaration>,
    files: Vec<PathBuf>,
    file_ids: HashMap<String, usize>,
}

struct Reference {
    address: u64,
    location: Option<Location>,
}

struct Location {
    file: usize,
    line: u32,
    column: u32,
}

#[derive(Clone, Copy)]
pub(super) enum DeclarationKind {
    Net,
    Variable,
    Port,
}

impl DeclarationKind {
    pub(super) fn parse(kind: &str) -> Option<Self> {
        match kind {
            "Net" => Some(Self::Net),
            "Variable" => Some(Self::Variable),
            "Port" => Some(Self::Port),
            _ => None,
        }
    }

    fn as_str(self) -> &'static str {
        match self {
            Self::Net => "Net",
            Self::Variable => "Variable",
            Self::Port => "Port",
        }
    }
}

struct Declaration {
    kind: DeclarationKind,
    name: String,
    address: Option<u64>,
    location: Option<Location>,
}

pub(in crate::hierarchy) struct SignalDeclaration<'a> {
    pub(in crate::hierarchy) kind: &'a str,
    pub(in crate::hierarchy) name: &'a str,
    pub(super) address: Option<u64>,
    pub(in crate::hierarchy) position: Option<(&'a Path, u32, u32)>,
}

impl Sites {
    pub(super) fn insert<E: serde::de::Error>(
        &mut self,
        address: u64,
        fields: &Map<String, Value>,
        root: &Path,
        charge: impl Fn(usize) -> Result<(), E>,
    ) -> Result<Option<Value>, E> {
        // Charge the reference, its projection token and spare vector capacity.
        charge(128)?;
        let position = [
            DECLARATION_POSITION,
            (
                "source_file_start",
                "source_line_start",
                "source_column_start",
            ),
            ("source_file_end", "source_line_end", "source_column_end"),
        ]
        .into_iter()
        .find_map(|keys| source_position(fields, keys));
        let location = self.intern_position(position, root, &charge)?;
        let token = Token::Reference.encode(self.references.len())?;
        self.references.push(Reference { address, location });
        Ok(Some(token))
    }

    pub(super) fn insert_declaration<E: serde::de::Error>(
        &mut self,
        kind: DeclarationKind,
        mut fields: Map<String, Value>,
        root: &Path,
        charge: impl Fn(usize) -> Result<(), E>,
    ) -> Result<Option<Value>, E> {
        let Some(Value::String(name)) = fields.remove("name") else {
            return Ok(None);
        };
        if name.is_empty() {
            return Ok(None);
        }
        // A declaration, its compact token, the name allocation and spare capacity.
        charge(192 + name.capacity())?;
        let address = fields.get("addr").and_then(Value::as_u64);
        let location = self.intern_position(
            source_position(&fields, DECLARATION_POSITION),
            root,
            &charge,
        )?;
        let token = Token::Declaration.encode(self.declarations.len())?;
        self.declarations.push(Declaration {
            kind,
            name,
            address,
            location,
        });
        Ok(Some(token))
    }

    pub(super) fn declaration(&self, value: &Value) -> Option<SignalDeclaration<'_>> {
        let data = self.declarations.get(Token::Declaration.decode(value)?)?;
        Some(SignalDeclaration {
            kind: data.kind.as_str(),
            name: &data.name,
            address: data.address,
            position: data
                .location
                .as_ref()
                .and_then(|location| self.resolve(location)),
        })
    }

    fn intern_position<E>(
        &mut self,
        position: Option<(&str, u32, u32)>,
        root: &Path,
        charge: impl Fn(usize) -> Result<(), E>,
    ) -> Result<Option<Location>, E> {
        let Some((file, line, column)) = position else {
            return Ok(None);
        };
        let id = if let Some(&id) = self.file_ids.get(file) {
            id
        } else {
            let path = if Path::new(file).is_absolute() {
                PathBuf::from(file)
            } else {
                PathBuf::from(crate::tool_paths::absolute_path_str(file, root))
            };
            charge(128 + file.len() + path.as_os_str().len())?;
            let id = self.files.len();
            self.files.push(path);
            self.file_ids.insert(file.to_owned(), id);
            id
        };
        Ok(Some(Location {
            file: id,
            line,
            column,
        }))
    }

    fn resolve(&self, location: &Location) -> Option<(&Path, u32, u32)> {
        Some((
            self.files.get(location.file)?.as_path(),
            location.line,
            location.column,
        ))
    }

    pub(super) fn address(&self, reference: &Value) -> Option<u64> {
        Some(self.references.get(reference_id(reference)?)?.address)
    }

    pub(super) fn position(&self, reference: &Value) -> Option<(PathBuf, u32, u32)> {
        let location = self
            .references
            .get(reference_id(reference)?)?
            .location
            .as_ref()?;
        let (file, line, column) = self.resolve(location)?;
        Some((file.to_path_buf(), line, column))
    }
}

impl<'a> SignalDeclaration<'a> {
    pub(super) fn from_json(value: &'a Value) -> Option<Self> {
        let fields = value.as_object()?;
        let kind = fields.get("kind")?.as_str()?;
        DeclarationKind::parse(kind)?;
        let name = fields.get("name")?.as_str()?;
        if name.is_empty() {
            return None;
        }
        let position = source_position(fields, DECLARATION_POSITION)
            .map(|(file, line, column)| (Path::new(file), line, column));
        Some(Self {
            kind,
            name,
            address: fields.get("addr").and_then(Value::as_u64),
            position,
        })
    }
}

#[derive(Clone, Copy)]
enum Token {
    Reference = 0,
    Declaration = 1,
}

impl Token {
    fn encode<E: serde::de::Error>(self, index: usize) -> Result<Value, E> {
        let id = i64::try_from(index).map_err(E::custom)?;
        let offset = id
            .checked_mul(2)
            .ok_or_else(|| E::custom("trace projection token overflow"))?;
        // Raw AST numbers in the projection are unsigned. The negative range
        // stores tagged indices into the two compact tables without allocating.
        Ok(Value::from(i64::MIN + (offset | self as i64)))
    }

    fn decode(self, value: &Value) -> Option<usize> {
        let offset = value.as_i64()?.checked_sub(i64::MIN)?;
        if offset & 1 != self as i64 {
            return None;
        }
        usize::try_from(offset / 2).ok()
    }
}

pub(super) fn reference_id(value: &Value) -> Option<usize> {
    Token::Reference.decode(value)
}

pub(super) fn is_declaration(value: &Value) -> bool {
    Token::Declaration.decode(value).is_some()
}

const DECLARATION_POSITION: (&str, &str, &str) = ("source_file", "source_line", "source_column");

fn source_position<'a>(
    fields: &'a Map<String, Value>,
    (file, line, column): (&str, &str, &str),
) -> Option<(&'a str, u32, u32)> {
    Some((
        fields.get(file)?.as_str()?,
        coordinate(fields.get(line)?)?,
        coordinate(fields.get(column)?)?,
    ))
}

pub(super) fn symbol_address(text: &str) -> Option<u64> {
    text.split_once(' ')?.0.parse().ok()
}

fn coordinate(value: &Value) -> Option<u32> {
    Some(u32::try_from(value.as_u64()?).ok()?.saturating_sub(1))
}
