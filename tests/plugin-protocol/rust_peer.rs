use serde_json::{json, Map, Value};
use std::collections::HashMap;
use std::env;
use std::error::Error;
use std::fs::OpenOptions;
use std::io::{self, BufRead, Read, Write};

const TITLE: &str = "Protocol Rust";
const MAX_FRAME: u64 = 1_048_576;

type FixtureResult<T> = Result<T, Box<dyn Error>>;

#[derive(Clone, Copy, Debug)]
enum After {
    Ignore,
    Register,
    Show,
    Tool,
    Stop,
    Context,
    Selection,
    ReplaceSelection,
    Emoji,
    Stale,
    ReplaceText,
    Navigate,
}

fn trace(kind: &str, fields: &Value) -> FixtureResult<()> {
    if let Some(path) = env::var_os("VEDIT_PROTOCOL_TEST_TRACE") {
        let mut record = fields.as_object().cloned().unwrap_or_default();
        record.insert("kind".into(), json!(kind));
        let mut file = OpenOptions::new().create(true).append(true).open(path)?;
        writeln!(file, "{}", Value::Object(record))?;
    }
    Ok(())
}

fn emoji_range() -> Value {
    json!({"start":{"line":0,"column":1},"end":{"line":0,"column":3}})
}

struct Peer<W> {
    stdout: W,
    controls: Vec<Value>,
    next: u64,
    pending: HashMap<u64, After>,
    startup: Option<Value>,
    registered: u8,
    active_path: Value,
    tool: Value,
}

impl<W: Write> Peer<W> {
    fn send(&mut self, mut message: Value) -> FixtureResult<()> {
        message["jsonrpc"] = json!("2.0");
        writeln!(self.stdout, "{message}")?;
        self.stdout.flush()?;
        Ok(())
    }

    fn call(&mut self, method: &str, params: Value, after: After) -> FixtureResult<()> {
        let id = self.next;
        self.next = self
            .next
            .checked_add(1)
            .ok_or_else(|| io::Error::other("request ID overflow"))?;
        self.pending.insert(id, after);
        self.send(json!({"id":id,"method":method,"params":params}))
    }

    fn status(&mut self, status: &str, after: After) -> FixtureResult<()> {
        let mut controls = self.controls.clone();
        if let Some(label) = controls.first_mut() {
            label["text"] = json!(status);
        }
        self.call(
            "dock.update",
            json!({"id":"hello","controls":controls}),
            after,
        )
    }

    fn control(&mut self, params: &Value) -> FixtureResult<()> {
        let control = &params["controlId"];
        trace("control", &json!({"id":control,"value":params["value"]}))?;
        match control.as_str() {
            Some("ping") => {
                self.status("Ping", After::Ignore)?;
                self.call(
                    "output.append",
                    json!({"text":format!("{TITLE}: Ping\n")}),
                    After::Ignore,
                )
            }
            Some("run" | "run-long") => {
                let script = if control == "run" {
                    "printf 'peer stdout\\n'; printf 'peer stderr\\n' >&2"
                } else {
                    "printf 'peer waiting\\n'; sleep 30"
                };
                self.call(
                    "tool.run",
                    json!({"program":"/bin/sh","args":["-c",script]}),
                    After::Tool,
                )
            }
            Some("stop") if !self.tool.is_null() => {
                self.call("tool.stop", json!({"id":self.tool}), After::Stop)
            }
            Some("edit") => self.call("editor.context", json!({}), After::Context),
            _ => Ok(()),
        }
    }

    fn event(&mut self, method: &str, params: &Value) -> FixtureResult<()> {
        match method {
            "command.invoked" if params["id"] == "show" => {
                trace("command", &json!({"id":"show"}))?;
                self.status("Opened", After::Show)
            }
            "dock.activated" if params["dockId"] == "hello" => self.control(params),
            "tool.exited" => {
                self.tool = Value::Null;
                trace(method, params)
            }
            "editor.activeChanged" | "editor.saved" | "editor.projectChanged" | "tool.output" => {
                trace(method, params)
            }
            _ => Ok(()),
        }
    }

    fn read_emoji(&mut self) -> FixtureResult<()> {
        self.call(
            "editor.getText",
            json!({"path":self.active_path,"range":emoji_range()}),
            After::Emoji,
        )
    }

    fn responded(&mut self, after: After, result: &Value) -> FixtureResult<()> {
        match after {
            After::Ignore => Ok(()),
            After::Register => {
                self.registered = self.registered.saturating_add(1);
                if self.registered == 2 {
                    if let Some(id) = self.startup.take() {
                        self.send(json!({"id":id,"result":{"protocolVersion":1}}))?;
                    }
                }
                Ok(())
            }
            After::Show => self.call("dock.show", json!({"id":"hello"}), After::Ignore),
            After::Tool => {
                self.tool = result["id"].clone();
                trace("tool.started", &json!({"id":self.tool}))
            }
            After::Stop => trace("tool.stop.accepted", &Value::Null),
            After::Context => {
                self.active_path = result["activePath"].clone();
                trace("editor.context", result)?;
                if !self.active_path.is_null() {
                    self.call(
                        "editor.getSelection",
                        json!({"path":self.active_path}),
                        After::Selection,
                    )?;
                }
                Ok(())
            }
            After::Selection => {
                trace("editor.getSelection", result)?;
                if !result["range"].is_null() && result["text"] == "A" {
                    self.call("editor.replaceSelection", json!({
                        "path":self.active_path,"expectedRange":result["range"],"expectedText":"A","text":"Z"
                    }), After::ReplaceSelection)
                } else {
                    self.read_emoji()
                }
            }
            After::ReplaceSelection => {
                trace("editor.replaceSelection", &Value::Null)?;
                self.read_emoji()
            }
            After::Emoji => {
                trace("editor.getText", result)?;
                if result["text"] == "😀" {
                    self.call("editor.replaceText", json!({
                        "path":self.active_path,"range":emoji_range(),"expectedText":"stale","text":"Ω"
                    }), After::Stale)?;
                }
                Ok(())
            }
            After::Stale => trace(
                "error",
                &json!({"continuation":"stale","error":"the host accepted stale text"}),
            ),
            After::ReplaceText => {
                trace("editor.replaceText", &Value::Null)?;
                self.call(
                    "editor.open",
                    json!({"path":self.active_path,"position":{"line":0,"column":0}}),
                    After::Navigate,
                )
            }
            After::Navigate => {
                trace("editor.open", &Value::Null)?;
                self.status("Edited", After::Ignore)
            }
        }
    }

    fn response(&mut self, message: &Value) -> FixtureResult<()> {
        let Some(after) = message["id"]
            .as_u64()
            .and_then(|id| self.pending.remove(&id))
        else {
            return Ok(());
        };
        if let Some(error) = message.get("error") {
            if matches!(after, After::Stale) && error["code"] == -32002 {
                trace("editor.replaceText.conflict", &json!({"code":-32002}))?;
                return self.call(
                    "editor.replaceText",
                    json!({
                        "path":self.active_path,"range":emoji_range(),"expectedText":"😀","text":"Ω"
                    }),
                    After::ReplaceText,
                );
            }
            trace(
                "error",
                &json!({"continuation":format!("{after:?}"),"error":error}),
            )?;
            if let Some(id) = self.startup.take() {
                self.send(json!({"id":id,"error":error}))?;
            }
            return Ok(());
        }
        self.responded(after, &message["result"])
    }

    fn accept(&mut self, message: &Value) -> FixtureResult<bool> {
        let params = &message["params"];
        match message["method"].as_str() {
            Some("initialize") if params["protocolVersion"] == 1 => {
                self.startup = Some(message["id"].clone());
                self.call(
                    "command.register",
                    json!({"id":"show","title":format!("Show {TITLE}")}),
                    After::Register,
                )?;
                self.call(
                    "dock.create",
                    json!({"id":"hello","title":TITLE,"controls":self.controls}),
                    After::Register,
                )?;
            }
            Some("initialize") => {
                self.send(json!({"id":message["id"],"error":{"code":-32602,"message":"unsupported protocol version"}}))?;
                return Ok(false);
            }
            Some("shutdown") => {
                self.send(json!({"id":message["id"],"result":null}))?;
                return Ok(false);
            }
            Some(method) => self.event(method, params)?,
            None => self.response(message)?,
        }
        Ok(true)
    }
}

fn main() -> FixtureResult<()> {
    let mut peer = Peer {
        stdout: io::stdout().lock(),
        controls: serde_json::from_str(include_str!("controls.json"))?,
        next: 1,
        pending: HashMap::new(),
        startup: None,
        registered: 0,
        active_path: Value::Null,
        tool: Value::Null,
    };
    let mut input = io::stdin().lock();
    let mut frame = Vec::new();
    loop {
        frame.clear();
        if (&mut input)
            .take(MAX_FRAME + 2)
            .read_until(b'\n', &mut frame)?
            == 0
        {
            return Ok(());
        }
        if frame.last() != Some(&b'\n') || u64::try_from(frame.len())? > MAX_FRAME + 1 {
            return Err(io::Error::other("oversized or truncated input frame").into());
        }
        let message: Map<String, Value> = serde_json::from_slice(&frame)?;
        if !peer.accept(&Value::Object(message))? {
            return Ok(());
        }
    }
}
