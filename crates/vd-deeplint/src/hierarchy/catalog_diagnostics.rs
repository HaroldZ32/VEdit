use std::fmt;
use std::fs::File;
use std::io::BufReader;
use std::path::Path;

use serde::de::{SeqAccess, Visitor};
use serde::Deserialize;

/// Structural decisions use Slang's codes. The compiler still reports and
/// counts every diagnostic in its original mode.
#[derive(Default)]
pub(crate) struct CatalogDiagnostics {
    pub(crate) timescale: Option<String>,
    pub(crate) first_design_error: Option<String>,
    pub(crate) limit_reached: bool,
    pub(crate) invalid_top: bool,
}

impl CatalogDiagnostics {
    pub(crate) fn for_ast(path: &Path) -> Option<Self> {
        Self::read(&path.with_extension("diagnostics.json"))
    }

    pub(super) fn read(path: &Path) -> Option<Self> {
        let file = File::open(path).ok()?;
        serde_json::from_reader(BufReader::new(file)).ok()
    }

    pub(crate) fn only_timescale_errors(&self) -> bool {
        self.timescale.is_some() && self.first_design_error.is_none() && !self.limit_reached
    }

    pub(super) fn timescale_reached_limit(&self) -> bool {
        self.timescale.is_some() && self.first_design_error.is_none() && self.limit_reached
    }
}

#[derive(Deserialize)]
struct Row {
    severity: String,
    code: String,
    message: String,
    location: Option<String>,
}

impl Row {
    fn summary(self) -> String {
        match self.location {
            Some(location) => format!("{location}: {}", self.message),
            None => self.message,
        }
    }
}

impl<'de> Deserialize<'de> for CatalogDiagnostics {
    fn deserialize<D: serde::Deserializer<'de>>(deserializer: D) -> Result<Self, D::Error> {
        struct Reader;
        impl<'de> Visitor<'de> for Reader {
            type Value = CatalogDiagnostics;

            fn expecting(&self, formatter: &mut fmt::Formatter<'_>) -> fmt::Result {
                formatter.write_str("Slang's diagnostic array")
            }

            fn visit_seq<S: SeqAccess<'de>>(self, mut seq: S) -> Result<Self::Value, S::Error> {
                let mut result = CatalogDiagnostics::default();
                while let Some(row) = seq.next_element::<Row>()? {
                    match row.severity.as_str() {
                        "warning" | "note" => continue,
                        "error" | "fatal error" => {}
                        _ => {
                            return Err(serde::de::Error::custom(
                                "unknown Slang diagnostic severity",
                            ))
                        }
                    }
                    match row.code.as_str() {
                        "MissingTimeScale" => {
                            result.timescale.get_or_insert_with(|| row.summary());
                        }
                        "TooManyErrors" => result.limit_reached = true,
                        _ => {
                            result.invalid_top |= row.code == "InvalidTopModule";
                            result
                                .first_design_error
                                .get_or_insert_with(|| row.summary());
                        }
                    }
                }
                Ok(result)
            }
        }
        deserializer.deserialize_seq(Reader)
    }
}
