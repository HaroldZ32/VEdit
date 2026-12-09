//! The Verible language-server client: process lifecycle, LSP requests and
//! diagnostics plumbing.
//!
//! Everything is async and free of UI types, so the whole lane is testable in a
//! headless container. JSON-RPC framing is provided by `async-lsp`; this module
//! never serializes a frame by hand.

use std::collections::{HashMap, VecDeque};
use std::ops::ControlFlow;
use std::process::Stdio;
use std::sync::{Arc, Mutex};
use std::time::{Duration, Instant};

use anyhow::{anyhow, bail, Context, Result};
use async_lsp::router::Router;
use async_lsp::{AnyNotification, AnyRequest, ErrorCode, MainLoop, ResponseError, ServerSocket};
use lsp_types::notification::{
    DidChangeTextDocument, DidChangeWatchedFiles, DidCloseTextDocument, DidOpenTextDocument,
    DidSaveTextDocument, Exit, LogMessage, PublishDiagnostics, ShowMessage,
};
use lsp_types::request::{
    CodeActionRequest, DocumentHighlightRequest, DocumentSymbolRequest, ExecuteCommand, Formatting,
    GotoDefinition, HoverRequest, References, Rename, Request, Shutdown, SignatureHelpRequest,
};
use lsp_types::{
    ClientCapabilities, ClientInfo, CodeActionOrCommand, CodeActionParams,
    DidChangeTextDocumentParams, DidChangeWatchedFilesParams, DidCloseTextDocumentParams,
    DidOpenTextDocumentParams, DidSaveTextDocumentParams, DocumentFormattingParams,
    DocumentHighlightParams, DocumentRangeFormattingParams, DocumentSymbolParams,
    DocumentSymbolResponse, FileChangeType, FileEvent, FormattingOptions, GotoDefinitionParams,
    GotoDefinitionResponse, Hover, HoverParams, InitializeParams, InitializeResult,
    InitializedParams, Location, LogMessageParams, Position, PublishDiagnosticsParams,
    ReferenceParams, RenameParams, ServerCapabilities, ShowMessageParams, SignatureHelp,
    SignatureHelpParams, TextDocumentContentChangeEvent, TextDocumentIdentifier, TextDocumentItem,
    TextDocumentPositionParams, TextEdit, Url, VersionedTextDocumentIdentifier, WorkspaceEdit,
};
use serde_json::Value;
use tokio::process::{Child, Command};
use tokio::sync::watch;
use tokio::task::JoinHandle;
use tokio_util::compat::{TokioAsyncReadCompatExt, TokioAsyncWriteCompatExt};

use crate::config::LspConfig;
use crate::diagnostics::{DiagnosticsSnapshot, DiagnosticsStore, PublishedDiagnostics};
use crate::documents::{DocumentStore, OpenDocument};

/// How many times a crashed server may be restarted before the client gives up.
pub const MAX_RESTARTS: u32 = 3;
const STDERR_TAIL: usize = 200;
const SERVER_LOG_TAIL: usize = 200;

#[derive(Debug)]
pub(crate) struct RequestTimeout {
    method: &'static str,
    budget: Duration,
}

impl std::fmt::Display for RequestTimeout {
    fn fmt(&self, formatter: &mut std::fmt::Formatter<'_>) -> std::fmt::Result {
        write!(
            formatter,
            "LSP request {} timed out after {:?}",
            self.method, self.budget
        )
    }
}

impl std::error::Error for RequestTimeout {}

/// State shared with the `async-lsp` router (it handles server-to-client traffic).
#[derive(Debug, Clone)]
pub(crate) struct ClientState {
    diagnostics: DiagnosticsStore,
    server_logs: Arc<Mutex<VecDeque<String>>>,
}

impl ClientState {
    fn new() -> (Self, watch::Receiver<DiagnosticsSnapshot>) {
        let (diagnostics, rx) = DiagnosticsStore::new();
        (
            Self {
                diagnostics,
                server_logs: Arc::new(Mutex::new(VecDeque::new())),
            },
            rx,
        )
    }

    fn record_log(&self, message: String) {
        let mut logs = self
            .server_logs
            .lock()
            .unwrap_or_else(|poisoned| poisoned.into_inner());
        if logs.len() == SERVER_LOG_TAIL {
            logs.pop_front();
        }
        logs.push_back(message);
    }
}

struct Session {
    server: ServerSocket,
    child: Child,
    mainloop: JoinHandle<Result<(), async_lsp::Error>>,
    stderr_reader: Option<JoinHandle<()>>,
    pid: u32,
}

impl Drop for Session {
    fn drop(&mut self) {
        self.mainloop.abort();
        if let Some(reader) = &self.stderr_reader {
            reader.abort();
        }
    }
}

/// A Verible language-server session.
///
/// The server is started lazily on the first call that needs it, restarted when
/// it dies (bounded by [`MAX_RESTARTS`]), and re-synchronised with every open
/// document after a restart. `shutdown` sends the LSP shutdown/exit handshake
/// and reaps the child, so no zombie is left behind.
pub struct LspClient {
    config: LspConfig,
    state: ClientState,
    diagnostics_rx: watch::Receiver<DiagnosticsSnapshot>,
    documents: DocumentStore,
    document_updated_at: HashMap<Url, Instant>,
    session: Option<Session>,
    capabilities: Option<ServerCapabilities>,
    initialize_params_json: Option<Value>,
    initialize_result_json: Option<Value>,
    restarts: u32,
    restart_pending: bool,
    stderr_tail: Arc<Mutex<VecDeque<String>>>,
}

impl std::fmt::Debug for LspClient {
    fn fmt(&self, f: &mut std::fmt::Formatter<'_>) -> std::fmt::Result {
        f.debug_struct("LspClient")
            .field("ls_path", &self.config.ls_path)
            .field("workspace_root", &self.config.workspace_root)
            .field("running", &self.is_running())
            .field("pid", &self.pid())
            .field("restarts", &self.restarts)
            .finish_non_exhaustive()
    }
}

impl LspClient {
    /// Create a client. No process is spawned until the first request
    /// (lazy start, as required by the lane contract).
    pub fn new(config: LspConfig) -> Self {
        let (state, diagnostics_rx) = ClientState::new();
        Self {
            config,
            state,
            diagnostics_rx,
            documents: DocumentStore::default(),
            document_updated_at: HashMap::new(),
            session: None,
            capabilities: None,
            initialize_params_json: None,
            initialize_result_json: None,
            restarts: 0,
            restart_pending: false,
            stderr_tail: Arc::new(Mutex::new(VecDeque::new())),
        }
    }

    /// The configuration this client was built with.
    pub fn config(&self) -> &LspConfig {
        &self.config
    }

    /// True once an initialized server's protocol loop is running.
    pub fn is_running(&self) -> bool {
        self.capabilities.is_some()
            && self
                .session
                .as_ref()
                .is_some_and(|session| !session.mainloop.is_finished())
    }

    /// True when a session was started and its main loop has since ended (the
    /// child exited or the transport closed). Distinguishes "never started",
    /// where nothing is wrong, from "died after Ready", which AC-3 must report.
    pub fn session_ended(&self) -> bool {
        self.session
            .as_ref()
            .is_some_and(|session| session.mainloop.is_finished())
    }

    /// PID of the running server, for lifecycle evidence.
    pub fn pid(&self) -> Option<u32> {
        self.session
            .as_ref()
            .filter(|_| self.is_running())
            .map(|session| session.pid)
    }

    /// How many restart attempts followed a server failure.
    pub fn restart_count(&self) -> u32 {
        self.restarts
    }

    /// Capabilities advertised by the server (`initialize` result).
    pub fn server_capabilities(&self) -> Option<&ServerCapabilities> {
        self.capabilities.as_ref()
    }

    pub(crate) fn server_version(&self) -> Option<&str> {
        self.initialize_result_json
            .as_ref()?
            .get("serverInfo")?
            .get("version")?
            .as_str()
    }

    /// The `initialize` request/result as JSON, for evidence transcripts.
    pub fn initialize_exchange_json(&self) -> (Option<Value>, Option<Value>) {
        (
            self.initialize_params_json.clone(),
            self.initialize_result_json.clone(),
        )
    }

    /// Last lines the server wrote to stderr (bounded).
    pub fn stderr_tail(&self) -> Vec<String> {
        self.stderr_tail
            .lock()
            .unwrap_or_else(|poisoned| poisoned.into_inner())
            .iter()
            .cloned()
            .collect()
    }

    /// Give the stderr reader a bounded chance to finish after a startup or
    /// transport failure. A child or descendant can keep the pipe open.
    async fn drain_stderr(&mut self) {
        if let Some(session) = self.session.as_mut() {
            if let Some(reader) = &mut session.stderr_reader {
                if tokio::time::timeout(Duration::from_millis(100), &mut *reader)
                    .await
                    .is_err()
                {
                    reader.abort();
                }
                session.stderr_reader = None;
            }
        }
    }

    /// Last `window/logMessage` / `window/showMessage` lines (bounded).
    pub fn server_logs(&self) -> Vec<String> {
        self.state
            .server_logs
            .lock()
            .unwrap_or_else(|poisoned| poisoned.into_inner())
            .iter()
            .cloned()
            .collect()
    }

    /// A receiver that observes diagnostics snapshots (for the UI task).
    pub fn diagnostics(&self) -> watch::Receiver<DiagnosticsSnapshot> {
        self.diagnostics_rx.clone()
    }

    /// Current diagnostics generation; pair with [`Self::wait_for_diagnostics`].
    pub fn diagnostics_generation(&self) -> u64 {
        self.diagnostics_rx.borrow().generation()
    }

    /// Use the document's own version and send time, since a publication from
    /// another URI can also advance the session-wide generation.
    pub(crate) fn current_diagnostics(&self, uri: &Url) -> Result<Option<PublishedDiagnostics>> {
        let current = self.documents.version(uri)?;
        let updated_at = self.document_updated_at.get(uri);
        Ok(self
            .diagnostics_rx
            .borrow()
            .for_uri(uri)
            .filter(|entry| {
                entry.version.is_none_or(|version| current == Some(version))
                    && updated_at.is_none_or(|updated| entry.received_at >= *updated)
            })
            .cloned())
    }

    /// Wait until a diagnostics notification newer than `since_generation`
    /// arrives for `uri`.
    ///
    /// # Errors
    /// Times out with the configured budget, or when the channel closes.
    pub async fn wait_for_diagnostics(
        &mut self,
        uri: &Url,
        since_generation: u64,
        budget: Duration,
    ) -> Result<PublishedDiagnostics> {
        let mut rx = self.diagnostics_rx.clone();
        let deadline = tokio::time::sleep(budget);
        tokio::pin!(deadline);
        loop {
            let snapshot = rx.borrow_and_update().clone();
            if snapshot.generation() > since_generation {
                if let Some(entry) = snapshot.for_uri(uri) {
                    return Ok(entry.clone());
                }
            }
            tokio::select! {
                changed = rx.changed() => {
                    if changed.is_err() {
                        bail!("diagnostics channel closed while waiting for {uri}");
                    }
                }
                () = &mut deadline => {
                    bail!("no diagnostics for {uri} within {budget:?}");
                }
            }
        }
    }

    /// Open (or re-open) a document and announce it to the server.
    pub async fn open_document(
        &mut self,
        uri: Url,
        language_id: impl Into<String>,
        text: impl Into<String>,
    ) -> Result<()> {
        let server = self.ensure_session().await?;
        let document = self.documents.open(uri, language_id.into(), text.into())?;
        self.send_did_open(&server, &document)
    }

    /// True when this client already opened `uri` (a later change can reuse it).
    pub fn is_open(&self, uri: &Url) -> bool {
        self.documents.contains(uri)
    }

    pub(crate) fn document_matches(&self, uri: &Url, text: &str) -> Result<bool> {
        self.documents.matches_text(uri, text)
    }

    /// Apply incremental changes to a tracked document.
    pub async fn change_document(
        &mut self,
        uri: &Url,
        changes: Vec<TextDocumentContentChangeEvent>,
    ) -> Result<()> {
        let server = self.ensure_session().await?;
        let document = self.documents.change(uri, &changes)?;
        self.document_updated_at.insert(uri.clone(), Instant::now());
        server
            .notify::<DidChangeTextDocument>(DidChangeTextDocumentParams {
                text_document: VersionedTextDocumentIdentifier {
                    uri: document.uri,
                    version: document.version,
                },
                content_changes: changes,
            })
            .map_err(|error| anyhow!("didChange failed: {error}"))
    }

    /// Announce a save (`textDocument/didSave`).
    pub async fn save_document(&mut self, uri: &Url) -> Result<()> {
        let server = self.ensure_session().await?;
        server
            .notify::<DidSaveTextDocument>(DidSaveTextDocumentParams {
                text_document: TextDocumentIdentifier { uri: uri.clone() },
                text: None,
            })
            .map_err(|error| anyhow!("didSave failed: {error}"))
    }

    pub(crate) async fn notify_indexed_files(&mut self, files: Vec<Url>) -> Result<()> {
        let server = self.ensure_session().await?;
        let changes = files
            .into_iter()
            .map(|uri| FileEvent {
                uri,
                typ: FileChangeType::CHANGED,
            })
            .collect();
        server
            .notify::<DidChangeWatchedFiles>(DidChangeWatchedFilesParams { changes })
            .map_err(|error| anyhow!("didChangeWatchedFiles failed: {error}"))
    }

    /// Close a tracked document (`textDocument/didClose`).
    pub async fn close_document(&mut self, uri: &Url) -> Result<()> {
        let server = self.ensure_session().await?;
        let closed = self.documents.close(uri)?;
        self.document_updated_at.remove(uri);
        self.state.diagnostics.forget(uri);
        if closed.is_some() {
            server
                .notify::<DidCloseTextDocument>(DidCloseTextDocumentParams {
                    text_document: TextDocumentIdentifier { uri: uri.clone() },
                })
                .map_err(|error| anyhow!("didClose failed: {error}"))?;
        }
        Ok(())
    }

    /// A tracked document snapshot (text + version).
    pub fn document(&self, uri: &Url) -> Result<Option<OpenDocument>> {
        self.documents.get(uri)
    }

    pub(crate) fn inspect_document<T>(
        &self,
        uri: &Url,
        inspect: impl FnOnce(&OpenDocument) -> T,
    ) -> Result<Option<T>> {
        self.documents.inspect(uri, inspect)
    }

    /// `textDocument/definition`, normalised to concrete locations.
    pub async fn definition(&mut self, uri: &Url, position: Position) -> Result<Vec<Location>> {
        let response = self
            .request::<GotoDefinition>(GotoDefinitionParams {
                text_document_position_params: position_params(uri, position),
                work_done_progress_params: Default::default(),
                partial_result_params: Default::default(),
            })
            .await?;
        Ok(match response {
            Some(GotoDefinitionResponse::Scalar(location)) => vec![location],
            Some(GotoDefinitionResponse::Array(locations)) => locations,
            Some(GotoDefinitionResponse::Link(links)) => links
                .into_iter()
                .map(|link| Location {
                    uri: link.target_uri,
                    range: link.target_selection_range,
                })
                .collect(),
            None => Vec::new(),
        })
    }

    /// `textDocument/references`.
    pub async fn references(
        &mut self,
        uri: &Url,
        position: Position,
        include_declaration: bool,
    ) -> Result<Vec<Location>> {
        let response = self
            .request::<References>(ReferenceParams {
                text_document_position: position_params(uri, position),
                context: lsp_types::ReferenceContext {
                    include_declaration,
                },
                work_done_progress_params: Default::default(),
                partial_result_params: Default::default(),
            })
            .await?;
        Ok(response.unwrap_or_default())
    }

    /// `textDocument/documentSymbol`.
    pub async fn document_symbols(&mut self, uri: &Url) -> Result<Option<DocumentSymbolResponse>> {
        let text_document = TextDocumentIdentifier { uri: uri.clone() };
        self.request::<DocumentSymbolRequest>(DocumentSymbolParams {
            text_document,
            work_done_progress_params: Default::default(),
            partial_result_params: Default::default(),
        })
        .await
    }

    /// `textDocument/hover` (T16): the server's hover payload, or none.
    pub async fn hover(&mut self, uri: &Url, position: Position) -> Result<Option<Hover>> {
        self.request::<HoverRequest>(HoverParams {
            text_document_position_params: position_params(uri, position),
            work_done_progress_params: Default::default(),
        })
        .await
    }

    /// `textDocument/signatureHelp` (T16): the server's signature help, or none.
    pub async fn signature_help(
        &mut self,
        uri: &Url,
        position: Position,
    ) -> Result<Option<SignatureHelp>> {
        self.request::<SignatureHelpRequest>(SignatureHelpParams {
            text_document_position_params: position_params(uri, position),
            work_done_progress_params: Default::default(),
            context: None,
        })
        .await
    }

    /// `textDocument/rename`.
    pub async fn rename(
        &mut self,
        uri: &Url,
        position: Position,
        new_name: impl Into<String>,
    ) -> Result<Option<WorkspaceEdit>> {
        self.request::<Rename>(RenameParams {
            text_document_position: position_params(uri, position),
            new_name: new_name.into(),
            work_done_progress_params: Default::default(),
        })
        .await
    }

    /// `textDocument/documentHighlight`.
    pub async fn document_highlight(
        &mut self,
        uri: &Url,
        position: Position,
    ) -> Result<Vec<lsp_types::DocumentHighlight>> {
        let response = self
            .request::<DocumentHighlightRequest>(DocumentHighlightParams {
                text_document_position_params: position_params(uri, position),
                work_done_progress_params: Default::default(),
                partial_result_params: Default::default(),
            })
            .await?;
        Ok(response.unwrap_or_default())
    }

    /// `textDocument/formatting`; the caller applies the returned edits to its
    /// buffer (this crate never mutates a document itself).
    pub async fn formatting(
        &mut self,
        uri: &Url,
        tab_size: u32,
        insert_spaces: bool,
    ) -> Result<Vec<TextEdit>> {
        let response = self
            .request::<Formatting>(DocumentFormattingParams {
                text_document: TextDocumentIdentifier { uri: uri.clone() },
                options: formatting_options(tab_size, insert_spaces),
                work_done_progress_params: Default::default(),
            })
            .await?;
        Ok(response.unwrap_or_default())
    }

    /// `textDocument/rangeFormatting`.
    pub async fn range_formatting(
        &mut self,
        uri: &Url,
        range: lsp_types::Range,
        tab_size: u32,
        insert_spaces: bool,
    ) -> Result<Vec<TextEdit>> {
        let range_response = self
            .request::<lsp_types::request::RangeFormatting>(DocumentRangeFormattingParams {
                text_document: TextDocumentIdentifier { uri: uri.clone() },
                range,
                options: formatting_options(tab_size, insert_spaces),
                work_done_progress_params: Default::default(),
            })
            .await?;
        Ok(range_response.unwrap_or_default())
    }

    /// `textDocument/codeAction`.
    pub async fn code_actions(
        &mut self,
        uri: &Url,
        range: lsp_types::Range,
        diagnostics: Vec<lsp_types::Diagnostic>,
    ) -> Result<Vec<CodeActionOrCommand>> {
        let response = self
            .request::<CodeActionRequest>(CodeActionParams {
                text_document: TextDocumentIdentifier { uri: uri.clone() },
                range,
                context: lsp_types::CodeActionContext {
                    diagnostics,
                    only: None,
                    trigger_kind: None,
                },
                work_done_progress_params: Default::default(),
                partial_result_params: Default::default(),
            })
            .await?;
        Ok(response.unwrap_or_default())
    }

    /// Send `workspace/executeCommand` and return the server's answer.
    ///
    /// Used for the build context (batch-20261118 AC-1): slang-server 0.3.1
    /// ignores argv `-I`/`-D`, so the project's include dirs / defines / build
    /// file only reach it through its command surface. The answer is returned
    /// verbatim (most commands answer `null`); an error is the server's own
    /// message, never swallowed.
    pub async fn execute_command(
        &mut self,
        command: &str,
        arguments: Vec<Value>,
    ) -> Result<Option<Value>> {
        self.execute_command_with_timeout(command, arguments, self.config.request_timeout)
            .await
    }

    pub(crate) async fn execute_build_command(
        &mut self,
        command: &str,
        arguments: Vec<Value>,
    ) -> Result<Option<Value>> {
        let timeout = self
            .config
            .build_timeout
            .unwrap_or(self.config.request_timeout);
        self.execute_command_with_timeout(command, arguments, timeout)
            .await
    }

    /// A build refresh barrier keeps the original response budget even when
    /// accepting a new project build file allows more time.
    pub(crate) async fn execute_refresh_command(
        &mut self,
        command: &str,
        arguments: Vec<Value>,
    ) -> Result<Option<Value>> {
        let timeout = self
            .config
            .build_timeout
            .map_or(self.config.request_timeout, |budget| {
                budget.min(Duration::from_secs(45))
            });
        self.execute_command_with_timeout(command, arguments, timeout)
            .await
    }

    async fn execute_command_with_timeout(
        &mut self,
        command: &str,
        arguments: Vec<Value>,
        timeout: Duration,
    ) -> Result<Option<Value>> {
        self.request_with_timeout::<ExecuteCommand>(
            lsp_types::ExecuteCommandParams {
                work_done_progress_params: Default::default(),
                command: command.to_string(),
                arguments,
            },
            timeout,
        )
        .await
    }

    /// Graceful shutdown: `shutdown` request, `exit` notification, then reap.
    ///
    /// # Errors
    /// Only when the session could not be ended at all; a server that stopped
    /// answering is killed and reaped, which is not an error.
    pub async fn shutdown(&mut self) -> Result<()> {
        let running = self.is_running();
        let Some(session) = self.session.as_ref() else {
            return Ok(());
        };
        if running {
            let server = session.server.clone();
            if tokio::time::timeout(self.config.shutdown_timeout, server.request::<Shutdown>(()))
                .await
                .is_err()
            {
                self.record_stderr_line("shutdown request timed out");
            }
            if let Err(error) = server.notify::<Exit>(()) {
                self.record_stderr_line(&format!("exit notification failed: {error}"));
            }
            if let Some(session) = self.session.as_mut() {
                match tokio::time::timeout(self.config.shutdown_timeout, session.child.wait()).await
                {
                    Ok(Ok(_)) => {}
                    Ok(Err(error)) => {
                        self.record_stderr_line(&format!("shutdown wait failed: {error}"))
                    }
                    Err(_) => self.record_stderr_line("server did not exit after shutdown"),
                }
            }
        }
        self.reap_session().await?;
        self.restart_pending = false;
        if self.restarts > 0 {
            self.record_stderr_line(&format!("session ended after {} restart(s)", self.restarts));
        }
        Ok(())
    }

    /// Ensure a live, initialised session and return its socket.
    async fn ensure_session(&mut self) -> Result<ServerSocket> {
        if self.session.is_some() && !self.is_running() {
            self.retire_failed_session().await?;
        }
        if self.session.is_none() {
            if self.restart_pending || self.restarts > 0 {
                if self.restarts >= MAX_RESTARTS {
                    bail!("language server failed after {MAX_RESTARTS} restart attempts; refusing to restart again");
                }
                self.restarts += 1;
            }
            self.start_session().await?;
        }
        let session = self
            .session
            .as_ref()
            .ok_or_else(|| anyhow!("language server session is not available"))?;
        Ok(session.server.clone())
    }

    pub(crate) async fn retire_failed_session(&mut self) -> Result<()> {
        self.restart_pending = true;
        self.reap_session().await
    }

    async fn reap_session(&mut self) -> Result<()> {
        self.capabilities = None;
        let Some(session) = self.session.as_mut() else {
            return Ok(());
        };
        session.mainloop.abort();
        // Protocol EOF does not imply process exit. Signal only the Child we own,
        // and retain its handle if the bounded wait cannot confirm it was reaped.
        let outcome: Result<()> = async {
            if session
                .child
                .try_wait()
                .context("checking language server exit")?
                .is_none()
            {
                session
                    .child
                    .start_kill()
                    .context("terminating language server")?;
                tokio::time::timeout(self.config.shutdown_timeout, session.child.wait())
                    .await
                    .context("timed out reaping language server")?
                    .context("reaping language server")?;
            }
            Ok(())
        }
        .await;
        self.drain_stderr().await;
        outcome?;
        if let Some(mut session) = self.session.take() {
            match tokio::time::timeout(self.config.shutdown_timeout, &mut session.mainloop).await {
                Ok(Ok(Err(error))) => self
                    .state
                    .record_log(format!("language server transport ended: {error}")),
                Ok(_) => {}
                Err(_) => {
                    self.record_stderr_line("timed out closing the language server transport")
                }
            }
        }
        Ok(())
    }

    async fn start_session(&mut self) -> Result<()> {
        let mut command = Command::new(&self.config.ls_path);
        command
            .args(self.config.command_args())
            .current_dir(self.config.child_working_dir())
            .stdin(Stdio::piped())
            .stdout(Stdio::piped())
            .stderr(Stdio::piped())
            .kill_on_drop(true);
        // batch-20261115 AC-1.3: the imported selection reaches the language
        // server too. The packaged loader variables are still stripped: verible is
        // a bundled host-loader binary and the packaged glibc aborts it before
        // `main` (same rule as crates/vd-deeplint/src/binary.rs).
        for (name, value) in &self.config.environment {
            command.env(name, value);
        }
        command.env_remove("LD_LIBRARY_PATH").env_remove("LOCPATH");
        let mut child = command.spawn().with_context(|| {
            format!(
                "spawning {} language server at {}",
                self.config.backend.as_str(),
                self.config.ls_path.display()
            )
        })?;
        let pid = child
            .id()
            .ok_or_else(|| anyhow!("language server has no process ID"))?;
        let stdout = child
            .stdout
            .take()
            .ok_or_else(|| anyhow!("language server has no stdout pipe"))?;
        let stdin = child
            .stdin
            .take()
            .ok_or_else(|| anyhow!("language server has no stdin pipe"))?;
        self.stderr_tail = Arc::new(Mutex::new(VecDeque::new()));
        let stderr_reader = child.stderr.take().map(|stderr| {
            let tail = self.stderr_tail.clone();
            tokio::spawn(async move {
                use tokio::io::AsyncBufReadExt;
                let mut lines = tokio::io::BufReader::new(stderr).lines();
                while let Ok(Some(line)) = lines.next_line().await {
                    let mut tail = tail.lock().unwrap_or_else(|poisoned| poisoned.into_inner());
                    if tail.len() == STDERR_TAIL {
                        tail.pop_front();
                    }
                    tail.push_back(line);
                }
            })
        });

        let state = self.state.clone();
        let publisher = state.diagnostics.publisher();
        let (mainloop, server) = MainLoop::new_client(move |_socket| {
            let mut router = Router::new(state);
            router.notification::<PublishDiagnostics>(
                move |_, params: PublishDiagnosticsParams| {
                    publisher.record(params);
                    ControlFlow::Continue(())
                },
            );
            router.notification::<LogMessage>(
                |state: &mut ClientState, params: LogMessageParams| {
                    state.record_log(format!("[log] {}", params.message));
                    ControlFlow::Continue(())
                },
            );
            router.notification::<ShowMessage>(
                |state: &mut ClientState, params: ShowMessageParams| {
                    state.record_log(format!("[message] {}", params.message));
                    ControlFlow::Continue(())
                },
            );
            // A server may send an extension notification this client never
            // registered — slang-server v0.3.1 sends `slang/setConfig` *before*
            // its initialize response. async-lsp's default unhandled-notification
            // handler breaks the main loop on anything outside `$/`, which the
            // caller then observes as `initialize failed: service stopped`
            // (T11/T30: the slang direction of the backend switch). Log and
            // ignore instead; the registered handlers above still win, so
            // nothing known is swallowed.
            router.unhandled_notification(
                |state: &mut ClientState, notification: AnyNotification| {
                    state.record_log(format!("[unhandled notification] {}", notification.method));
                    ControlFlow::Continue(())
                },
            );
            // batch-20261118 AC-3: `client/registerCapability` is a server
            // request this client never acts on (slang-server registers a file
            // watcher fire-and-forget). Answer null instead of the default
            // MethodNotFound and log it, so the refusal is not mistaken for a
            // server fault.
            router.request::<lsp_types::request::RegisterCapability, _>(
                |state: &mut ClientState, params: lsp_types::RegistrationParams| {
                    state.record_log(format!(
                        "[unhandled request] client/registerCapability ({} registration(s))",
                        params.registrations.len()
                    ));
                    async move { Ok(()) }
                },
            );
            // Anything else stays METHOD_NOT_FOUND (the spec default); only a
            // log line is added, so the semantics do not change.
            router.unhandled_request(|state: &mut ClientState, request: AnyRequest| {
                state.record_log(format!("[unhandled request] {}", request.method));
                let method = request.method;
                async move {
                    Err(ResponseError::new(
                        ErrorCode::METHOD_NOT_FOUND,
                        format!("No such method {method}"),
                    ))
                }
            });
            router
        });
        let mainloop = tokio::spawn(async move {
            mainloop
                .run_buffered(stdout.compat(), stdin.compat_write())
                .await
        });
        self.session = Some(Session {
            server: server.clone(),
            child,
            mainloop,
            stderr_reader,
            pid,
        });

        if let Err(error) = self.initialize(&server).await {
            self.retire_failed_session()
                .await
                .with_context(|| format!("{error:#}; cleaning up after initialization"))?;
            return Err(error);
        }
        self.restart_pending = false;
        Ok(())
    }

    #[allow(deprecated)] // the server (v0.0-4298) still reads the legacy root_uri
    async fn initialize(&mut self, server: &ServerSocket) -> Result<()> {
        let root_uri = Url::from_directory_path(self.config.initialization_root())
            .map_err(|()| anyhow!("workspace root is not a valid file path"))?;
        let params = InitializeParams {
            process_id: Some(std::process::id()),
            client_info: Some(ClientInfo {
                name: "vedit".to_string(),
                version: Some(crate::CRATE_VERSION.to_string()),
            }),
            root_uri: Some(root_uri.clone()),
            workspace_folders: Some(vec![lsp_types::WorkspaceFolder {
                uri: root_uri,
                name: "workspace".to_string(),
            }]),
            capabilities: client_capabilities(),
            ..InitializeParams::default()
        };
        self.initialize_params_json = serde_json::to_value(&params).ok();
        let response = tokio::time::timeout(
            self.config.init_timeout,
            server.request::<lsp_types::request::Initialize>(params),
        )
        .await
        .map_err(|_| anyhow!("initialize timed out after {:?}", self.config.init_timeout))?
        .map_err(|error| anyhow!("initialize failed: {error}"))?;
        self.initialize_result_json = serde_json::to_value(capabilities_projection(&response)).ok();
        server
            .notify::<lsp_types::notification::Initialized>(InitializedParams {})
            .map_err(|error| anyhow!("initialized notification failed: {error}"))?;
        self.reopen_documents(server)?;
        self.capabilities = Some(response.capabilities);
        Ok(())
    }

    fn reopen_documents(&mut self, server: &ServerSocket) -> Result<()> {
        let documents = self.documents.snapshot()?;
        for document in documents {
            self.send_did_open(server, &document)?;
        }
        Ok(())
    }

    fn send_did_open(&mut self, server: &ServerSocket, document: &OpenDocument) -> Result<()> {
        self.state.diagnostics.forget(&document.uri);
        self.document_updated_at
            .insert(document.uri.clone(), Instant::now());
        server
            .notify::<DidOpenTextDocument>(DidOpenTextDocumentParams {
                text_document: TextDocumentItem {
                    uri: document.uri.clone(),
                    language_id: document.language_id.clone(),
                    version: document.version,
                    text: document.text.clone(),
                },
            })
            .map_err(|error| anyhow!("didOpen failed: {error}"))
    }

    /// Send a request that can be cancelled by the caller.
    ///
    /// Cancellation is a client-side abort with `biased` `select!`: the pending
    /// future is dropped and its response is discarded by `async-lsp`, so a
    /// keystroke never has to wait for a stale navigation or formatting result.
    pub async fn request_cancellable<R: Request>(
        &mut self,
        params: R::Params,
        token: &mut CancelToken,
    ) -> Result<R::Result> {
        let server = self.ensure_session().await?;
        let request = server.request::<R>(params);
        tokio::select! {
            biased;
            () = token.cancelled() => {
                bail!("LSP request {} cancelled before completion", R::METHOD)
            }
            outcome = tokio::time::timeout(self.config.request_timeout, request) => match outcome {
                Ok(Ok(value)) => Ok(value),
                Ok(Err(error)) => Err(anyhow!("LSP request {} failed: {error}", R::METHOD)),
                Err(_) => bail!(
                    "LSP request {} timed out after {:?}",
                    R::METHOD,
                    self.config.request_timeout
                ),
            },
        }
    }

    /// Cancellable `textDocument/definition`.
    pub async fn definition_cancellable(
        &mut self,
        uri: &Url,
        position: Position,
        token: &mut CancelToken,
    ) -> Result<Vec<Location>> {
        let response = self
            .request_cancellable::<GotoDefinition>(
                GotoDefinitionParams {
                    text_document_position_params: position_params(uri, position),
                    work_done_progress_params: Default::default(),
                    partial_result_params: Default::default(),
                },
                token,
            )
            .await?;
        Ok(match response {
            Some(GotoDefinitionResponse::Scalar(location)) => vec![location],
            Some(GotoDefinitionResponse::Array(locations)) => locations,
            Some(GotoDefinitionResponse::Link(links)) => links
                .into_iter()
                .map(|link| Location {
                    uri: link.target_uri,
                    range: link.target_selection_range,
                })
                .collect(),
            None => Vec::new(),
        })
    }

    async fn request<R: Request>(&mut self, params: R::Params) -> Result<R::Result> {
        self.request_with_timeout::<R>(params, self.config.request_timeout)
            .await
    }

    async fn request_with_timeout<R: Request>(
        &mut self,
        params: R::Params,
        timeout: Duration,
    ) -> Result<R::Result> {
        let server = self.ensure_session().await?;
        let request = server.request::<R>(params);
        match tokio::time::timeout(timeout, request).await {
            Ok(Ok(response)) => Ok(response),
            Ok(Err(error)) => Err(anyhow!("LSP request {} failed: {error}", R::METHOD)),
            Err(_) => Err(RequestTimeout {
                method: R::METHOD,
                budget: timeout,
            }
            .into()),
        }
    }

    fn record_stderr_line(&self, line: &str) {
        let mut tail = self
            .stderr_tail
            .lock()
            .unwrap_or_else(|poisoned| poisoned.into_inner());
        if tail.len() == STDERR_TAIL {
            tail.pop_front();
        }
        tail.push_back(line.to_string());
    }
}

/// Fires cancellation for one in-flight request.
#[derive(Debug, Clone)]
pub struct CancelHandle {
    tx: watch::Sender<bool>,
}

/// Observed by [`LspClient::request_cancellable`].
#[derive(Debug, Clone)]
pub struct CancelToken {
    rx: watch::Receiver<bool>,
}

impl CancelHandle {
    /// Create a handle/token pair.
    pub fn new() -> (Self, CancelToken) {
        let (tx, rx) = watch::channel(false);
        (Self { tx }, CancelToken { rx })
    }

    /// Mark the request as cancelled.
    pub fn cancel(&self) {
        self.tx.send_replace(true);
    }
}

impl CancelToken {
    /// True once [`CancelHandle::cancel`] ran.
    pub fn is_cancelled(&self) -> bool {
        *self.rx.borrow()
    }

    async fn cancelled(&mut self) {
        if self.is_cancelled() {
            return;
        }
        if self.rx.changed().await.is_err() {
            // The handle was dropped; treat that as cancellation.
        }
    }
}

fn position_params(uri: &Url, position: Position) -> TextDocumentPositionParams {
    TextDocumentPositionParams {
        text_document: TextDocumentIdentifier { uri: uri.clone() },
        position,
    }
}

fn formatting_options(tab_size: u32, insert_spaces: bool) -> FormattingOptions {
    FormattingOptions {
        tab_size,
        insert_spaces,
        properties: std::collections::HashMap::new(),
        trim_trailing_whitespace: None,
        insert_final_newline: None,
        trim_final_newlines: None,
    }
}

fn client_capabilities() -> ClientCapabilities {
    use lsp_types::{
        CodeActionClientCapabilities, DocumentSymbolClientCapabilities,
        DynamicRegistrationClientCapabilities, GotoCapability,
        PublishDiagnosticsClientCapabilities, RenameClientCapabilities,
        TextDocumentClientCapabilities, TextDocumentSyncClientCapabilities,
    };

    ClientCapabilities {
        text_document: Some(TextDocumentClientCapabilities {
            synchronization: Some(TextDocumentSyncClientCapabilities {
                dynamic_registration: Some(false),
                will_save: Some(false),
                will_save_wait_until: Some(false),
                did_save: Some(true),
            }),
            definition: Some(GotoCapability {
                dynamic_registration: Some(false),
                link_support: Some(false),
            }),
            references: Some(DynamicRegistrationClientCapabilities {
                dynamic_registration: Some(false),
            }),
            document_symbol: Some(DocumentSymbolClientCapabilities {
                dynamic_registration: Some(false),
                symbol_kind: None,
                hierarchical_document_symbol_support: Some(true),
                tag_support: None,
            }),
            formatting: Some(DynamicRegistrationClientCapabilities {
                dynamic_registration: Some(false),
            }),
            range_formatting: Some(DynamicRegistrationClientCapabilities {
                dynamic_registration: Some(false),
            }),
            rename: Some(RenameClientCapabilities {
                dynamic_registration: Some(false),
                prepare_support: Some(false),
                prepare_support_default_behavior: None,
                honors_change_annotations: None,
            }),
            document_highlight: Some(DynamicRegistrationClientCapabilities {
                dynamic_registration: Some(false),
            }),
            code_action: Some(CodeActionClientCapabilities {
                dynamic_registration: Some(false),
                code_action_literal_support: None,
                is_preferred_support: None,
                disabled_support: None,
                data_support: None,
                resolve_support: None,
                honors_change_annotations: None,
            }),
            publish_diagnostics: Some(PublishDiagnosticsClientCapabilities {
                related_information: Some(false),
                tag_support: None,
                version_support: Some(true),
                code_description_support: Some(false),
                data_support: Some(false),
            }),
            ..TextDocumentClientCapabilities::default()
        }),
        ..ClientCapabilities::default()
    }
}

/// Serialisable projection of the server capabilities, for evidence transcripts.
fn capabilities_projection(result: &InitializeResult) -> Value {
    serde_json::json!({
        "serverInfo": result.server_info,
        "capabilities": result.capabilities,
    })
}
