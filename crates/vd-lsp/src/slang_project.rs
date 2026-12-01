//! Private slang-server configuration for realtime editing.

use std::collections::{BTreeMap, BTreeSet};
use std::io::{self, Read};
use std::path::{Path, PathBuf};

use serde_json::{Map, Value};

use crate::session::create_private_file;
use crate::slang_flags::CompilerFlags;

const LOOSE_EXTENSIONS: [&str; 4] = ["sv", "v", "svh", "vh"];
const MAX_LOOSE_DIRECTORY_ENTRIES: usize = 256;
const MAX_LOOSE_NAMES: usize = 64;
const MAX_LOOSE_SOURCE_FILES: usize = 64;
const ACTIVE_BYTES: u64 = 256 * 1024;
const TOTAL_ACTIVE_BYTES: u64 = 1024 * 1024;
const CANDIDATE_BYTES: u64 = 16 * 1024;

pub(crate) fn loose_directory(files: &[PathBuf]) -> Option<&Path> {
    let directory = files.first()?.parent().filter(|path| path.is_absolute())?;
    files
        .iter()
        .all(|path| path.parent() == Some(directory))
        .then_some(directory)
}

pub(crate) fn loose_index_files(files: &[PathBuf]) -> Vec<PathBuf> {
    let Some(directory) = loose_directory(files) else {
        return files.to_vec();
    };
    let mut nearby = files.to_vec();
    let count = files.len().min(MAX_LOOSE_SOURCE_FILES);
    let bytes_per_file = ACTIVE_BYTES.min(TOTAL_ACTIVE_BYTES / count as u64);
    let mut names = BTreeSet::new();
    for (index, file) in files.iter().take(count).enumerate() {
        if let Ok(text) = read_prefix(file, bytes_per_file) {
            // Keep a share of the remaining name budget for the other tabs.
            let limit = names.len() + (MAX_LOOSE_NAMES - names.len()) / (count - index);
            collect_referenced_names(&String::from_utf8_lossy(&text), &mut names, limit);
        }
    }
    let mut unmatched = BTreeSet::new();
    for name in &names {
        let before = nearby.len();
        nearby.extend(conventional_candidates(directory, name));
        if nearby.len() == before {
            unmatched.insert(name.as_str());
        }
    }
    // A small directory can also contain definitions in differently named files.
    if !unmatched.is_empty() {
        nearby.extend(mismatched_filenames(directory, &unmatched, |path| {
            !files.iter().any(|file| file == path)
        }));
    }
    nearby.sort_unstable();
    nearby.dedup();
    nearby
}

pub(crate) fn adjacent_reference_at(text: &str, position: lsp_types::Position) -> Option<&str> {
    let length = text.floor_char_boundary(ACTIVE_BYTES as usize);
    let text = &text[..length];
    let offset = crate::position::position_to_byte(text, position).ok()?;
    // The scanner returns slices of this exact buffer, so their addresses
    // identify the occurrence even when the same name appears several times.
    let caret = text.as_ptr().addr() + offset;
    visit_referenced_names(text, |name| {
        let start = name.as_ptr().addr();
        (start..start + name.len()).contains(&caret)
    })
}

pub(crate) fn adjacent_definitions(directory: &Path, name: &str, active: &Path) -> Vec<PathBuf> {
    let mut candidates: Vec<_> = conventional_candidates(directory, name).collect();
    if candidates.is_empty() {
        candidates =
            mismatched_filenames(directory, &BTreeSet::from([name]), |path| path != active);
    }
    candidates
}

fn conventional_candidates<'a>(
    directory: &'a Path,
    name: &'a str,
) -> impl Iterator<Item = PathBuf> + 'a {
    LOOSE_EXTENSIONS.into_iter().filter_map(move |extension| {
        let path = directory.join(format!("{name}.{extension}"));
        defines_any(&path, |candidate| candidate == name).then_some(path)
    })
}

fn mismatched_filenames(
    directory: &Path,
    names: &BTreeSet<&str>,
    eligible: impl Fn(&Path) -> bool,
) -> Vec<PathBuf> {
    let Ok(entries) = std::fs::read_dir(directory) else {
        return Vec::new();
    };
    let entries: Vec<_> = entries.take(MAX_LOOSE_DIRECTORY_ENTRIES + 1).collect();
    if entries.len() > MAX_LOOSE_DIRECTORY_ENTRIES {
        return Vec::new();
    }
    entries
        .into_iter()
        .filter_map(Result::ok)
        .map(|entry| entry.path())
        .filter(|path| {
            eligible(path)
                && path
                    .extension()
                    .and_then(|value| value.to_str())
                    .is_some_and(|ext| LOOSE_EXTENSIONS.contains(&ext))
                && defines_any(path, |name| names.contains(name))
        })
        .collect()
}

fn defines_any(path: &Path, matches_name: impl Fn(&str) -> bool) -> bool {
    if !path.is_file() {
        return false;
    }
    let Ok(bytes) = read_prefix(path, CANDIDATE_BYTES) else {
        return false;
    };
    let text = String::from_utf8_lossy(&bytes);
    let mut tokens = loose_tokens(&text);
    while let Some(token) = tokens.next() {
        if matches!(
            token,
            "module" | "macromodule" | "interface" | "program" | "package"
        ) && tokens
            .by_ref()
            .find(|token| !matches!(*token, "automatic" | "static"))
            .is_some_and(&matches_name)
        {
            return true;
        }
    }
    false
}

fn read_prefix(path: &Path, limit: u64) -> io::Result<Vec<u8>> {
    let mut bytes = Vec::new();
    std::fs::File::open(path)?
        .take(limit)
        .read_to_end(&mut bytes)?;
    Ok(bytes)
}

fn collect_referenced_names(text: &str, names: &mut BTreeSet<String>, limit: usize) {
    visit_referenced_names(text, |name| {
        names.insert(name.to_owned());
        names.len() >= limit
    });
}

fn visit_referenced_names<'a>(
    text: &'a str,
    mut visit: impl FnMut(&'a str) -> bool,
) -> Option<&'a str> {
    let mut previous: Option<&str> = None;
    let mut tokens = loose_tokens(text).peekable();
    while let Some(token) = tokens.next() {
        match token {
            "::" => {
                if let Some(name) = previous.take().filter(|name| visit(name)) {
                    return Some(name);
                }
            }
            "#" if previous.is_some() && tokens.next_if_eq(&"(").is_some() => {
                skip_delimited(&mut tokens, "(", ")");
            }
            token if identifier(token) => {
                if let Some(name) = previous {
                    while tokens.next_if_eq(&"[").is_some() {
                        skip_delimited(&mut tokens, "[", "]");
                    }
                    if tokens.peek() == Some(&"(") && visit(name) {
                        return Some(name);
                    }
                }
                previous = Some(token);
            }
            _ => previous = None,
        }
    }
    None
}

fn skip_delimited<'a>(tokens: &mut impl Iterator<Item = &'a str>, open: &str, close: &str) {
    let mut depth = 1;
    for token in tokens {
        if token == open {
            depth += 1;
        }
        if token == close {
            depth -= 1;
            if depth == 0 {
                break;
            }
        }
    }
}

fn identifier(token: &str) -> bool {
    token
        .as_bytes()
        .first()
        .is_some_and(|byte| byte.is_ascii_alphabetic() || *byte == b'_')
}

fn loose_tokens(mut text: &str) -> impl Iterator<Item = &str> {
    std::iter::from_fn(move || loop {
        text = text.trim_start();
        let first = text.chars().next()?;
        if text.starts_with("//") {
            text = text.split_once('\n').map_or("", |(_, rest)| rest);
        } else if let Some(comment) = text.strip_prefix("/*") {
            text = comment.split_once("*/").map_or("", |(_, rest)| rest);
        } else if let Some(string) = text.strip_prefix('"') {
            let mut escaped = false;
            text = string
                .char_indices()
                .find_map(|(index, c)| {
                    if c == '"' && !escaped {
                        return Some(&string[index + 1..]);
                    }
                    escaped = !escaped && c == '\\';
                    None
                })
                .unwrap_or("");
        } else if first == '\\' {
            text = text
                .find(char::is_whitespace)
                .map_or("", |end| &text[end..]);
        } else {
            let length = if identifier(text) {
                text.bytes()
                    .take_while(|byte| byte.is_ascii_alphanumeric() || matches!(byte, b'_' | b'$'))
                    .count()
            } else if text.starts_with("::") {
                2
            } else {
                first.len_utf8()
            };
            let (token, rest) = text.split_at(length);
            text = rest;
            return Some(token);
        }
    })
}

/// Preserve the server's three configuration layers and their merge order.
pub(crate) fn write_layers(
    private_root: &Path,
    workspace: &Path,
    environment: &BTreeMap<String, String>,
    patterns: Vec<String>,
    override_flags: &str,
    authoritative: bool,
) -> io::Result<bool> {
    let workspace_settings = workspace.join(".slang");
    let home = environment
        .get("HOME")
        .map(std::ffi::OsString::from)
        .or_else(|| std::env::var_os("HOME"));
    let private_settings = private_root.join(".slang");
    let private_home = private_root.join("home/.slang");
    std::fs::create_dir_all(private_settings.join("local"))?;
    std::fs::create_dir_all(&private_home)?;
    let mut compiler = CompilerFlags::new(workspace, private_root, environment, authoritative);
    let mut shared = read_layer(&workspace_settings.join("server.json"), workspace)?;
    let mut user = match home {
        Some(home) => read_layer(&Path::new(&home).join(".slang/server.json"), workspace)?,
        None => Map::new(),
    };
    let mut local = read_layer(&workspace_settings.join("local/server.json"), workspace)?;

    // The upstream loader selects nonempty shared flags in preference to the
    // user's flags, then appends the local flags. Keep ignored files untouched.
    let has_flags = |layer: &Map<String, Value>| {
        layer
            .get("flags")
            .and_then(Value::as_str)
            .is_some_and(|flags| !flags.is_empty())
    };
    let shared_has_flags = has_flags(&shared);
    if shared_has_flags {
        user.remove("flags");
    }
    let use_user_flags = !shared_has_flags && has_flags(&user);
    for layer in [&mut shared, &mut user, &mut local] {
        if let Some(Value::String(flags)) = layer.get_mut("flags") {
            *flags = compiler.rebase(flags)?;
        }
    }
    if !override_flags.is_empty() {
        // Slang takes the first -D for a name, including before nested -f/-F.
        let layer = if use_user_flags {
            &mut user
        } else {
            &mut shared
        };
        let mut flags = override_flags.to_owned();
        if let Some(Value::String(native)) = layer.get("flags") {
            flags.push_str(native);
        }
        layer.insert("flags".to_string(), Value::String(flags));
    }
    let live_discovery = if authoritative {
        for layer in [&mut shared, &mut user, &mut local] {
            for key in [
                "index",
                "indexGlobs",
                "excludeDirs",
                "build",
                "builds",
                "buildPattern",
            ] {
                layer.remove(key);
            }
        }
        shared.insert("index".to_string(), serde_json::json!([{"dirs": []}]));
        shared.insert("indexGlobs".to_string(), serde_json::json!(patterns));
        false
    } else {
        prepare_loose_layers(
            [&mut shared, &mut user, &mut local],
            workspace,
            &mut compiler,
            patterns,
        )?
    };
    write_layer(&private_settings.join("server.json"), shared)?;
    write_layer(&private_home.join("server.json"), user)?;
    write_layer(&private_settings.join("local/server.json"), local)?;
    Ok(live_discovery)
}

fn prepare_loose_layers(
    mut layers: [&mut Map<String, Value>; 3],
    workspace: &Path,
    compiler: &mut CompilerFlags<'_>,
    patterns: Vec<String>,
) -> io::Result<bool> {
    let build_relative = layers
        .iter()
        .rev()
        .find_map(|layer| layer.get("buildRelativePaths"))
        .and_then(Value::as_bool)
        .unwrap_or(false);
    let build = layers
        .iter_mut()
        .rev()
        .find_map(|layer| layer.get_mut("build"));
    let native_build = if let Some(Value::String(path)) = build {
        *path = compiler
            .rebase_build_file(path, build_relative)?
            .to_string_lossy()
            .into_owned();
        true
    } else {
        false
    };
    let pattern = layers
        .iter_mut()
        .rev()
        .find_map(|layer| layer.get_mut("buildPattern"));
    let native_pattern = match pattern {
        Some(Value::String(path)) => {
            rebase_path(path, workspace);
            true
        }
        Some(_) => false,
        None => {
            layers[0].insert("buildPattern".to_owned(), Value::Null);
            false
        }
    };

    // Slang's legacy globs take precedence over directory-based indexing.
    // Supply exact fallback paths only when neither native mode selected roots.
    let nonempty = |layer: &Map<String, Value>, key| {
        layer
            .get(key)
            .and_then(Value::as_array)
            .is_some_and(|values| !values.is_empty())
    };
    let legacy = layers.iter().any(|layer| nonempty(layer, "indexGlobs"));
    let legacy_exclusions = layers.iter().any(|layer| nonempty(layer, "excludeDirs"));
    let modern = layers.iter().any(|layer| nonempty(layer, "index"));
    if !legacy && (!modern || legacy_exclusions) {
        layers[0].insert("indexGlobs".to_owned(), serde_json::json!(patterns));
    }
    for layer in &mut layers {
        if let Some(Value::Array(globs)) = layer.get_mut("indexGlobs") {
            for path in globs.iter_mut().filter_map(|value| match value {
                Value::String(path) => Some(path),
                _ => None,
            }) {
                rebase_path(path, workspace);
            }
        }
        if let Some(Value::Array(entries)) = layer.get_mut("index") {
            for entry in entries {
                if let Some(Value::Array(dirs)) = entry.get_mut("dirs") {
                    for directory in dirs {
                        if let Value::String(path) = directory {
                            rebase_path(path, workspace);
                        }
                    }
                }
                if let Some(Value::Array(exclusions)) = entry.get_mut("excludeDirs") {
                    for exclusion in exclusions {
                        if let Value::String(path) = exclusion {
                            if path.starts_with("./") {
                                rebase_path(path, workspace);
                            }
                        }
                    }
                }
            }
        }
    }
    // Rebasing makes even workspace-relative roots look external to Slang.
    // An explicit empty entry disables its default scan in all cases.
    let index = layers[0]
        .entry("index".to_owned())
        .or_insert_with(|| serde_json::json!([]));
    if let Value::Array(entries) = index {
        entries.push(serde_json::json!({"dirs": []}));
    }
    let native_builds = layers.iter().any(|layer| nonempty(layer, "builds"));
    Ok(!(legacy || legacy_exclusions || modern || native_build || native_pattern || native_builds))
}

fn rebase_path(path: &mut String, workspace: &Path) {
    *path = workspace.join(&*path).to_string_lossy().into_owned();
}

fn write_layer(path: &Path, layer: Map<String, Value>) -> io::Result<()> {
    create_private_file(path, &Value::Object(layer).to_string())
}

fn read_layer(path: &Path, workspace: &Path) -> io::Result<Map<String, Value>> {
    let text = match std::fs::read_to_string(path) {
        Ok(text) => text,
        Err(error) if error.kind() == io::ErrorKind::NotFound => return Ok(Map::new()),
        Err(error) => {
            return Err(io::Error::new(
                error.kind(),
                format!("{}: {error}", path.display()),
            ))
        }
    };
    let mut layer: Map<String, Value> =
        serde_json::from_slice(&strict_json(&text)).map_err(|error| {
            io::Error::new(
                io::ErrorKind::InvalidData,
                format!("{}: {error}", path.display()),
            )
        })?;
    if let Some(Value::Array(directories)) = layer.get_mut("incdirs") {
        for directory in directories {
            if let Value::String(path) = directory {
                *path = workspace.join(&*path).to_string_lossy().into_owned();
            }
        }
    }
    Ok(layer)
}

// The pinned server accepts comments and trailing commas. Keep strings (and
// their escapes) verbatim while removing those two JSONC extensions.
fn strict_json(text: &str) -> Vec<u8> {
    let mut bytes = text.as_bytes().iter().copied().peekable();
    let mut result = Vec::with_capacity(text.len());
    let mut in_string = false;
    let mut pending_comma = false;
    while let Some(byte) = bytes.next() {
        if in_string {
            result.push(byte);
            if byte == b'\\' {
                result.extend(bytes.next());
            } else if byte == b'"' {
                in_string = false;
            }
            continue;
        }
        match (byte, bytes.peek()) {
            (b'/', Some(b'/')) => {
                for next in bytes.by_ref() {
                    if next == b'\n' {
                        break;
                    }
                }
                result.push(b'\n');
                continue;
            }
            (b'/', Some(b'*')) => {
                bytes.next();
                while let Some(next) = bytes.next() {
                    if next == b'*' && bytes.next_if_eq(&b'/').is_some() {
                        break;
                    }
                    if bytes.peek().is_none() {
                        result.push(b'/');
                    }
                }
                result.push(b' ');
                continue;
            }
            _ => {}
        }
        if pending_comma && !byte.is_ascii_whitespace() {
            if !matches!(byte, b'}' | b']') {
                result.push(b',');
            }
            pending_comma = false;
        }
        if byte == b',' && !pending_comma {
            pending_comma = true;
        } else {
            result.push(byte);
            in_string = byte == b'"';
        }
    }
    if pending_comma {
        result.push(b',');
    }
    result
}
