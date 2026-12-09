#![cfg(unix)]

#[path = "fixtures/session_health_server.rs"]
mod server;

use std::os::unix::fs::DirBuilderExt;
use std::path::PathBuf;
use std::time::{Duration, Instant, SystemTime, UNIX_EPOCH};

use anyhow::{bail, Context, Result};
use vd_lsp::{
    LspBackend, LspConfig, PollOutcome, SessionHandle, SessionPhase, SessionRequest,
    SessionResponse, SessionStatus, SlangBuildInspection, MAX_RESTARTS,
};

const BUDGET: Duration = Duration::from_secs(5);

struct Project(PathBuf);

impl Project {
    fn new(name: &str) -> Result<Self> {
        let nonce = SystemTime::now().duration_since(UNIX_EPOCH)?.as_nanos();
        let pid = std::process::id();
        let path = std::env::temp_dir().join(format!("vd-lsp-health-{name}-{pid}-{nonce}"));
        std::fs::DirBuilder::new().mode(0o700).create(&path)?;
        let project = Self(path);
        std::fs::write(project.file(), "module top; endmodule\n")?;
        Ok(project)
    }

    fn file(&self) -> PathBuf {
        self.0.join("top.sv")
    }

    fn start(&self, mode: &str) -> Result<SessionHandle> {
        // Keep libtest stdout off the LSP pipe. In the lingering case the
        // supervised shell stays alive after its wire peer exits and fd 3 closes.
        let script = if mode == "lingering-transport" {
            concat!(
                "exec 3>&1 1>/dev/null; \"$0\" --exact startup_failure_includes_child_stderr --nocapture; ",
                "result=$?; exec 3>&-; if [ \"$result\" -eq 23 ]; then exec /bin/sleep 5; fi; exit \"$result\""
            )
        } else {
            "exec 3>&1 1>/dev/null; exec \"$0\" --exact startup_failure_includes_child_stderr --nocapture"
        };
        let mut files = vec![self.file()];
        if mode == "indexed-build-budget" {
            let first_source = self.0.join("z-first-compile.sv");
            std::fs::write(&first_source, "module first_compile; endmodule\n")?;
            files.insert(0, first_source);
        }
        let request_timeout = if matches!(
            mode,
            "context-timeout" | "outline-timeout" | "indexed-build-budget"
        ) {
            Duration::from_millis(600)
        } else {
            BUDGET
        };
        let mut config = LspConfig::new("/bin/sh", &self.0)
            .with_backend(LspBackend::Slang)
            .with_extra_arg("-c")
            .with_extra_arg(script)
            .with_extra_arg(std::env::current_exe()?)
            .with_environment([(server::MODE.to_string(), mode.to_string())].into())
            .with_timeouts(BUDGET, request_timeout, Duration::from_millis(500));
        if matches!(
            mode,
            "indexed" | "indexed-build-budget" | "indexed-delayed" | "indexed-saved-verdict"
        ) {
            config = config.with_project_index(&files)?;
        }
        if mode == "indexed-build-budget" {
            config = config
                .with_initial_document(self.file())
                .with_build_timeout(Duration::from_secs(2));
        }
        if mode == "indexed-delayed" {
            config = config
                .with_initial_document(self.file())
                .with_build_timeout(vd_lsp::INDEXED_BUILD_BUDGET);
        }
        SessionHandle::with_budgets(config, files, BUDGET, BUDGET)
    }

    fn events(&self) -> Result<String> {
        match std::fs::read_to_string(self.0.join(server::EVENTS)) {
            Ok(mut events) => {
                // A concurrent append may leave the last record incomplete.
                events.truncate(events.rfind('\n').map_or(0, |end| end + 1));
                Ok(events)
            }
            Err(error) if error.kind() == std::io::ErrorKind::NotFound => Ok(String::new()),
            Err(error) => Err(error.into()),
        }
    }

    fn pid(&self, launch: usize) -> Result<u32> {
        wait_for("fixture launch", || {
            self.events()?
                .lines()
                .filter_map(|line| line.strip_prefix("spawn "))
                .nth(launch)
                .map(str::parse)
                .transpose()
                .context("invalid fixture PID")
        })
    }

    fn crash(&self, session: &SessionHandle, pid: u32) -> Result<SessionStatus> {
        std::fs::write(self.0.join(format!("exit-{pid}")), "")?;
        let failed = wait_status(session, "idle exit", |status| {
            status.phase == SessionPhase::Failed && status.message.contains("exited after Ready")
        })?;
        assert!(failed.message.contains(server::IDLE_STDERR), "{failed:?}");
        Ok(failed)
    }

    fn change(&self, session: &SessionHandle) -> Result<()> {
        session.change_document(&self.file(), server::UNSAVED.to_string())
    }

    fn push_context(&self, session: &SessionHandle) -> Result<()> {
        session.set_build_context(vec![self.0.clone()], vec![server::DEFINE.to_string()])
    }

    fn active_context(&self) -> Result<PathBuf> {
        Ok(std::fs::read_to_string(self.0.join("active-context-path"))?.into())
    }

    fn time_out_context(&self, session: &SessionHandle, define: &str) -> Result<SessionStatus> {
        std::fs::write(self.0.join("drop-context-reply"), "")?;
        session.set_build_context(vec![self.0.clone()], vec![define.to_string()])?;
        wait_status(session, "build context timeout", |status| {
            status.phase == SessionPhase::Failed
                && status
                    .message
                    .contains("workspace/executeCommand timed out")
                && !self.0.join("drop-context-reply").exists()
        })
    }
}

impl Drop for Project {
    fn drop(&mut self) {
        if let Err(error) = std::fs::remove_dir_all(&self.0) {
            eprintln!("fixture cleanup failed: {error}");
        }
    }
}

fn wait_for<T>(what: &str, mut poll: impl FnMut() -> Result<Option<T>>) -> Result<T> {
    let deadline = Instant::now() + BUDGET;
    loop {
        if let Some(value) = poll()? {
            return Ok(value);
        }
        if Instant::now() >= deadline {
            bail!("timed out waiting for {what}");
        }
        std::thread::sleep(Duration::from_millis(10));
    }
}

fn wait_status(
    session: &SessionHandle,
    what: &str,
    ready: impl Fn(&SessionStatus) -> bool,
) -> Result<SessionStatus> {
    wait_for(what, || {
        let status = session.status();
        Ok(ready(&status).then_some(status))
    })
    .with_context(|| format!("last status: {:?}", session.status()))
}

fn ready(session: &SessionHandle, restarts: u32) -> Result<SessionStatus> {
    wait_status(session, "Ready with the expected restart count", |status| {
        status.phase == SessionPhase::Ready && status.restarts == restarts
    })
}

fn wire_barrier(project: &Project, session: &SessionHandle) -> Result<()> {
    let id = session.request(SessionRequest::DocumentSymbols {
        file: project.file(),
    })?;
    wait_for("document symbols reply", || match session.poll(id) {
        PollOutcome::Pending => Ok(None),
        PollOutcome::Ready(SessionResponse::Symbols(nodes)) if nodes.is_empty() => Ok(Some(())),
        other => bail!("unexpected request outcome: {other:?}"),
    })
}

#[test]
fn outline_timeout_does_not_fail_a_live_session_or_its_queued_requests() -> Result<()> {
    let project = Project::new("outline-timeout")?;
    let session = project.start("outline-timeout")?;
    let pid = project.pid(0)?;
    assert_eq!(ready(&session, 0)?.server_pid, Some(pid));
    std::fs::write(project.0.join("drop-outline-reply"), "")?;
    let first = session.request(SessionRequest::DocumentSymbols {
        file: project.file(),
    })?;
    let queued = session.request(SessionRequest::DocumentSymbols {
        file: project.file(),
    })?;

    let error = wait_for("first outline timeout", || match session.poll(first) {
        PollOutcome::Pending => Ok(None),
        PollOutcome::Failed(error) => Ok(Some(error)),
        other => bail!("unexpected first request outcome: {other:?}"),
    })?;
    assert!(
        error.contains("textDocument/documentSymbol timed out"),
        "{error}"
    );
    assert!(project
        .events()?
        .contains(&format!("outline reply withheld {pid}")));
    wait_for("queued outline on the same server", || {
        match session.poll(queued) {
            PollOutcome::Pending => Ok(None),
            PollOutcome::Ready(SessionResponse::Symbols(_)) => Ok(Some(())),
            other => bail!("previous outline timeout poisoned the queued request: {other:?}"),
        }
    })?;
    wire_barrier(&project, &session)?;
    let status = ready(&session, 0)?;
    assert_eq!(status.server_pid, Some(pid));
    println!("OBSERVED {error}; queued and next outline answered by pid={pid} restarts=0");
    assert!(session.wait_for_stop());
    Ok(())
}

#[test]
fn unreadable_indexed_active_document_does_not_open_a_different_buffer() -> Result<()> {
    let project = Project::new("missing-active")?;
    let missing = project.0.join("missing.sv");
    let files = vec![project.file(), missing.clone()];
    let config = LspConfig::new(project.0.join("unused-server"), &project.0)
        .with_backend(LspBackend::Slang)
        .with_initial_document(&missing)
        .with_project_index(&files)?;
    let session = SessionHandle::start(config, files)?;
    let failed = wait_status(&session, "unreadable active file", |status| {
        status.phase == SessionPhase::Failed
    })?;
    assert!(
        failed.message.contains("cannot open the active document")
            && failed.message.contains("missing.sv"),
        "{failed:?}"
    );
    assert!(session.wait_for_stop());
    Ok(())
}

#[test]
fn indexed_build_uses_its_own_budget_and_only_an_acknowledgment_recovers_it() -> Result<()> {
    let project = Project::new("indexed-build-budget")?;
    let session = project.start("indexed-build-budget")?;
    let pid = project.pid(0)?;
    assert!(!ready(&session, 0)?.build_context_ready);

    std::fs::write(project.0.join("delay-context-reply"), "")?;
    project.push_context(&session)?;
    assert!(matches!(
        session.inspect_slang_build(),
        SlangBuildInspection::Pending
    ));
    wire_barrier(&project, &session)?;
    assert!(session.status().build_context_ready);
    assert_eq!(session.status().server_pid, Some(pid));
    let wire_path = project.active_context()?;
    let compiler_inputs = std::fs::read_to_string(&wire_path)?;
    let SlangBuildInspection::Acknowledged(view) = session.inspect_slang_build() else {
        bail!("the server acknowledged a build file, but the inspection has no snapshot");
    };
    assert_eq!(view.path, wire_path);
    assert_eq!(view.text, compiler_inputs);
    assert!(compiler_inputs.contains(&format!(
        "\"{}\"\n\"{}\"",
        project.0.join("z-first-compile.sv").display(),
        project.file().display()
    )));

    std::fs::write(project.0.join("drop-context-reply"), "")?;
    session.set_build_context(vec![project.0.clone()], vec!["WIDTH=4".to_owned()])?;
    project.change(&session)?;
    let failed = wait_status(&session, "timed-out build context", |status| {
        status.phase == SessionPhase::Failed && status.message.contains("timed out after 2s")
    })?;
    assert!(!failed.build_context_ready);
    assert!(matches!(
        session.inspect_slang_build(),
        SlangBuildInspection::Failed
    ));
    wait_for("queued edit reaches the still-live peer", || {
        Ok(project
            .events()?
            .contains(&format!("change {pid} unsaved"))
            .then_some(()))
    })?;
    assert_eq!(session.status().phase, SessionPhase::Failed);
    assert!(!session.status().build_context_ready);

    session.set_build_context(vec![project.0.clone()], vec!["WIDTH=4".to_owned()])?;
    let recovered = wait_status(&session, "acknowledged build context", |status| {
        status.phase == SessionPhase::Ready && status.build_context_ready
    })?;
    assert_eq!(recovered.server_pid, Some(pid));
    wire_barrier(&project, &session)?;
    println!("OBSERVED slow build accepted separately; timed-out build retried and acknowledged by pid={pid}");
    assert!(session.wait_for_stop());
    Ok(())
}

#[test]
fn stopping_unacknowledged_indexed_build_reaps_the_server_without_waiting_for_its_reply(
) -> Result<()> {
    let project = Project::new("indexed-delayed")?;
    let session = project.start("indexed-delayed")?;
    assert!(!ready(&session, 0)?.build_context_ready);
    std::fs::write(project.0.join("reply-delay-seconds"), "3")?;
    project.push_context(&session)?;
    wait_for("server received the build request", || {
        Ok(project.active_context().ok())
    })?;
    assert!(matches!(
        session.inspect_slang_build(),
        SlangBuildInspection::Pending
    ));
    assert!(!session.status().build_context_ready);
    let stopped = Instant::now();
    assert!(session.wait_for_stop());
    let elapsed = stopped.elapsed();
    assert!(
        elapsed < Duration::from_secs(2),
        "build cancellation waited {elapsed:?}"
    );
    assert!(matches!(
        session.inspect_slang_build(),
        SlangBuildInspection::Unavailable
    ));
    Ok(())
}

#[test]
#[ignore = "real 46-second protocol delay"]
fn delayed_indexed_build_is_confirmed_by_matching_response_not_publications() -> Result<()> {
    let project = Project::new("indexed-delayed")?;
    let session = project.start("indexed-delayed")?;
    assert!(!ready(&session, 0)?.build_context_ready);
    std::fs::write(project.0.join("reply-delay-seconds"), "46")?;
    project.push_context(&session)?;
    let started = Instant::now();
    while started.elapsed() < Duration::from_secs(52) {
        if session.status().phase == SessionPhase::Failed {
            bail!("{}", session.status().message);
        }
        if matches!(
            session.inspect_slang_build(),
            SlangBuildInspection::Acknowledged(_)
        ) {
            assert!(started.elapsed() > Duration::from_secs(45));
            assert!(session.status().build_context_ready);
            assert!(session.wait_for_stop());
            return Ok(());
        }
        assert!(!session.status().build_context_ready);
        std::thread::sleep(Duration::from_millis(50));
    }
    bail!("matching delayed reply was never accepted")
}

#[test]
fn acknowledged_saved_verdict_does_not_recompile_but_dirty_edit_still_does() -> Result<()> {
    let project = Project::new("indexed-saved-verdict")?;
    let session = project.start("indexed-saved-verdict")?;
    let pid = project.pid(0)?;
    ready(&session, 0)?;
    project.push_context(&session)?;
    wait_status(&session, "saved compilation acknowledged", |status| {
        status.build_context_ready
    })?;
    session.change_document(&project.file(), std::fs::read_to_string(project.file())?)?;
    wire_barrier(&project, &session)?;
    assert!(!project.events()?.contains(&format!("save {pid}")));
    project.change(&session)?;
    wire_barrier(&project, &session)?;
    let events = project.events()?;
    assert!(
        events.contains(&format!("change {pid} unsaved")),
        "{events}"
    );
    assert_eq!(
        events
            .lines()
            .filter(|line| *line == format!("save {pid}"))
            .count(),
        1,
        "{events}"
    );
    assert!(session.wait_for_stop());
    Ok(())
}

#[test]
fn superseded_build_timeout_does_not_fail_the_current_ticket() -> Result<()> {
    let project = Project::new("indexed-build-budget")?;
    let session = project.start("indexed-build-budget")?;
    ready(&session, 0)?;
    std::fs::write(project.0.join("drop-context-reply"), "")?;
    project.push_context(&session)?;
    wait_for("server withheld the first build response", || {
        Ok(project.events()?.contains("reply withheld").then_some(()))
    })?;
    session.set_build_context(vec![project.0.clone()], vec!["WIDTH=13".to_owned()])?;
    wire_barrier(&project, &session)?;
    assert!(session.status().build_context_ready);
    let SlangBuildInspection::Acknowledged(view) = session.inspect_slang_build() else {
        bail!("newest build was not acknowledged");
    };
    assert!(view.text.contains("WIDTH=13"), "{}", view.text);
    assert!(session.wait_for_stop());
    Ok(())
}

#[test]
fn idle_exit_and_recovery_publish_the_current_pid() -> Result<()> {
    let project = Project::new("pid")?;
    let session = project.start("normal")?;
    let first = project.pid(0)?;
    assert_eq!(ready(&session, 0)?.server_pid, Some(first));
    let failed = project.crash(&session, first)?;
    assert_eq!(failed.restarts, 0);
    project.change(&session)?;
    let recovered = ready(&session, 1)?;
    let replacement = project.pid(1)?;
    assert_ne!(first, replacement);
    println!(
        "pid: original={first} failed={:?} replacement={replacement} public={:?}",
        failed.server_pid, recovered.server_pid
    );
    println!("idle failure: {}", failed.message);
    assert_eq!(
        recovered.server_pid,
        Some(replacement),
        "Ready must publish the replacement PID"
    );
    assert_eq!(
        failed.server_pid, None,
        "an exited server has no running PID"
    );
    assert!(session.wait_for_stop());
    Ok(())
}

#[test]
fn idle_exit_stops_after_three_restarts() -> Result<()> {
    assert_eq!(MAX_RESTARTS, 3);
    let project = Project::new("limit")?;
    let session = project.start("normal")?;
    for restarts in 0..=MAX_RESTARTS {
        ready(&session, restarts)?;
        let failed = project.crash(&session, project.pid(usize::try_from(restarts)?)?)?;
        assert_eq!(failed.restarts, restarts);
        assert!(failed
            .message
            .contains(&format!("{restarts}/{MAX_RESTARTS}")));
        project.change(&session)?;
    }
    let final_status = wait_status(&session, "restart refusal", |status| {
        status.phase == SessionPhase::Failed && status.message.contains("refusing to restart")
    })?;
    let launches = project
        .events()?
        .lines()
        .filter(|line| line.starts_with("spawn "))
        .count();
    println!(
        "restart limit: launches={launches} public={} message={}",
        final_status.restarts, final_status.message
    );
    assert_eq!(launches, 4);
    assert_eq!(final_status.restarts, MAX_RESTARTS);
    assert!(final_status.message.contains("3/3 restart(s)"));
    assert!(session.wait_for_stop());
    Ok(())
}

fn diagnostics(project: &Project, session: &SessionHandle) -> Result<(bool, Vec<String>)> {
    let id = session.request(SessionRequest::Diagnostics {
        file: project.file(),
    })?;
    wait_for("diagnostics reply", || match session.poll(id) {
        PollOutcome::Pending => Ok(None),
        PollOutcome::Ready(SessionResponse::Diagnostics { published, rows }) => Ok(Some((
            published,
            rows.into_iter().map(|row| row.message).collect(),
        ))),
        other => bail!("unexpected diagnostics outcome: {other:?}"),
    })
}

#[test]
fn recovery_drops_old_publications_and_accepts_the_first_new_one() -> Result<()> {
    for (mode, expected) in [
        (
            "silent-replacement",
            vec![server::FIRST_DIAGNOSTIC.to_string()],
        ),
        ("silent-replacement-empty", Vec::new()),
    ] {
        let project = Project::new(mode)?;
        let session = project.start(mode)?;
        let initial = ready(&session, 0)?;
        assert_eq!(diagnostics(&project, &session)?, (true, expected));
        project.crash(&session, project.pid(0)?)?;
        project.change(&session)?;
        ready(&session, 1)?;
        wire_barrier(&project, &session)?;
        let silent = diagnostics(&project, &session)?;
        assert_eq!(
            silent,
            (false, Vec::new()),
            "{mode} inherited an old publication"
        );
        let silent_generation = session.status().generation;
        assert!(silent_generation >= initial.generation);

        session.change_document(&project.file(), server::PUBLISH_EMPTY.to_string())?;
        wire_barrier(&project, &session)?;
        let first_new = diagnostics(&project, &session)?;
        assert_eq!(first_new, (true, Vec::new()));
        let new_generation = session.status().generation;
        assert!(new_generation > silent_generation);
        println!("{mode}: generations {} -> {silent_generation} -> {new_generation}, silent={silent:?}, first new={first_new:?}", initial.generation);
        assert!(session.wait_for_stop());
    }
    Ok(())
}

#[test]
fn same_indexed_buffer_keeps_the_healthy_fast_path_and_cannot_revive_exhaustion() -> Result<()> {
    let project = Project::new("indexed-limit")?;
    let session = project.start("indexed")?;
    let first = ready(&session, 0)?.server_pid.context("initial PID")?;
    project.push_context(&session)?;
    project.change(&session)?;
    project.change(&session)?;
    wire_barrier(&project, &session)?;
    let events = project.events()?;
    assert_eq!(
        events
            .lines()
            .filter(|line| *line == format!("change {first} unsaved"))
            .count(),
        1,
        "{events}"
    );
    println!("indexed healthy: same text sent once to PID {first}");

    for restarts in 0..=MAX_RESTARTS {
        let pid = ready(&session, restarts)?
            .server_pid
            .context("active PID")?;
        project.crash(&session, pid)?;
        project.change(&session)?;
    }
    wait_status(&session, "restart refusal", |status| {
        status.phase == SessionPhase::Failed && status.message.contains("refusing to restart")
    })?;
    project.change(&session)?;
    project.change(&session)?;
    // No wire reply is possible after refusal. Observe the status while the
    // worker handles both resubmissions without a request that could mask it.
    let deadline = Instant::now() + Duration::from_millis(350);
    while Instant::now() < deadline {
        let status = session.status();
        assert_eq!(
            (status.phase, status.server_pid, status.restarts),
            (SessionPhase::Failed, None, 3)
        );
        std::thread::sleep(Duration::from_millis(10));
    }
    let launches = project
        .events()?
        .lines()
        .filter(|line| line.starts_with("spawn "))
        .count();
    assert_eq!(launches, 4);
    println!(
        "indexed exhausted: launches={launches}, {}",
        session.status().message
    );
    assert!(session.wait_for_stop());
    Ok(())
}

#[cfg(target_os = "linux")]
#[test]
fn failed_transport_reaps_its_old_child_before_replacement() -> Result<()> {
    let project = Project::new("lingering-transport")?;
    let session = project.start("lingering-transport")?;
    let old = ready(&session, 0)?.server_pid.context("initial PID")?;
    project.crash(&session, project.pid(0)?)?;
    project.change(&session)?;
    let new = ready(&session, 1)?.server_pid.context("replacement PID")?;
    assert_ne!(old, new);
    wire_barrier(&project, &session)?;
    assert!(
        !std::path::Path::new(&format!("/proc/{old}")).exists(),
        "old supervised child {old} survived replacement {new}"
    );
    println!("transport closed: old PID {old} reaped, replacement PID {new} answered");
    assert!(session.wait_for_stop());
    assert!(!std::path::Path::new(&format!("/proc/{new}")).exists());
    Ok(())
}

#[test]
fn startup_failure_includes_child_stderr() -> Result<()> {
    if let Ok(mode) = std::env::var(server::MODE) {
        return server::run(&mode);
    }
    let project = Project::new("startup")?;
    let session = project.start("startup-failure")?;
    let failed = wait_status(&session, "startup failure", |status| {
        status.phase == SessionPhase::Failed
    })?;
    println!("startup failure: {}", failed.message);
    assert!(failed.message.contains("initialize failed"), "{failed:?}");
    assert!(
        failed.message.contains(server::STARTUP_STDERR),
        "{failed:?}"
    );
    assert_eq!(failed.server_pid, None);
    assert!(session.wait_for_stop());
    Ok(())
}

#[test]
fn build_context_timeout_requires_wire_recovery() -> Result<()> {
    const B: &str = "WIDTH=32";
    for recovery in [server::DEFINE, B] {
        let project = Project::new("context-timeout")?;
        let session = project.start("context-timeout")?;
        let pid = ready(&session, 0)?.server_pid.context("initial PID")?;
        let push = |define: &str| {
            session.set_build_context(vec![project.0.clone()], vec![define.to_string()])
        };
        let text = |define: &str| {
            format!(
                "+incdir+\"{}\"\n-D\"{define}\"\n\"{}\"\n",
                project.0.display(),
                project.file().display()
            )
        };

        project.push_context(&session)?;
        wire_barrier(&project, &session)?;
        let confirmed = project.active_context()?;
        push("invalid\nmacro")?;
        wait_status(&session, "local input error", |status| {
            status.phase == SessionPhase::Failed && status.message.contains("line break")
        })?;
        project.push_context(&session)?;
        assert_eq!(ready(&session, 0)?.server_pid, Some(pid));
        assert_eq!(project.active_context()?, confirmed);

        let timed_out = project.time_out_context(&session, B)?;
        assert_eq!(timed_out.server_pid, Some(pid));
        let uncertain = project.active_context()?;
        assert_ne!(uncertain, confirmed);
        assert!(project.events()?.contains(&format!("reply withheld {pid}")));

        let confirmed_text = std::fs::read_to_string(&confirmed);
        let uncertain_text = std::fs::read_to_string(&uncertain);
        push(recovery)?;
        assert_eq!(ready(&session, 0)?.server_pid, Some(pid));
        let recovered = project.active_context()?;
        push(recovery)?;
        wire_barrier(&project, &session)?;
        let events = project.events()?;
        let applied = [server::DEFINE, B, recovery]
            .map(|define| {
                Ok(format!(
                    "applied {pid} {}",
                    serde_json::to_string(&text(define))?
                ))
            })
            .into_iter()
            .collect::<Result<Vec<_>>>()?;
        assert_eq!(
            events
                .lines()
                .filter(|line| line.starts_with("applied "))
                .collect::<Vec<_>>(),
            applied,
            "recovery must reach the live peer\n{events}"
        );
        assert_eq!(
            &recovered,
            if recovery == B {
                &uncertain
            } else {
                &confirmed
            }
        );
        assert_eq!(std::fs::read_to_string(&recovered)?, text(recovery));
        assert_eq!(confirmed_text?, text(server::DEFINE));
        assert_eq!(uncertain_text?, text(B));
        for retired in [&confirmed, &uncertain] {
            if *retired != recovered {
                assert!(!retired.exists(), "obsolete context retained: {retired:?}");
            }
        }
        assert!(session.wait_for_stop());
        assert!(!recovered.exists());
        println!("PID {pid}: recovered {recovery} after B timed out; files cleaned\n{events}");
    }
    Ok(())
}

#[test]
fn a_context_failure_retires_queued_diagnostics_before_buffer_recovery() -> Result<()> {
    let project = Project::new("context-queued-diagnostics")?;
    let session = project.start("context-timeout")?;
    let pid = ready(&session, 0)?.server_pid.context("initial PID")?;
    std::fs::write(project.0.join("drop-context-reply"), "")?;
    project.push_context(&session)?;
    let id = session.request(SessionRequest::Diagnostics {
        file: project.file(),
    })?;
    project.change(&session)?;

    // The wire sees the change only after the worker processed the earlier
    // diagnostics command. That ticket must still report its original failure.
    let changed = format!("change {pid} unsaved");
    wait_for("editor buffer after context timeout", || {
        let events = project.events()?;
        Ok(events.lines().any(|line| line == changed).then_some(()))
    })?;
    let outcome = session.poll(id);
    assert!(
        matches!(&outcome, PollOutcome::Failed(reason) if reason.contains("workspace/executeCommand timed out")),
        "{outcome:?}"
    );
    assert!(matches!(session.poll(id), PollOutcome::Unknown));
    assert!(session.wait_for_stop());
    Ok(())
}

#[test]
fn consecutive_unknown_contexts_keep_one_candidate_until_shutdown() -> Result<()> {
    let project = Project::new("context-timeout-repeated")?;
    let session = project.start("context-timeout")?;
    let pid = ready(&session, 0)?.server_pid.context("initial PID")?;
    project.push_context(&session)?;
    wire_barrier(&project, &session)?;
    let confirmed = project.active_context()?;

    assert_eq!(
        project.time_out_context(&session, "WIDTH=32")?.server_pid,
        Some(pid)
    );
    let candidate = project.active_context()?;
    assert!(std::fs::read_to_string(&candidate)?.contains("WIDTH=32"));
    // A buffer reply leaves the uncertain build context in use.
    project.change(&session)?;
    assert_eq!(ready(&session, 0)?.server_pid, Some(pid));

    assert_eq!(
        project.time_out_context(&session, "WIDTH=64")?.server_pid,
        Some(pid)
    );
    assert_eq!(project.active_context()?, candidate);
    assert!(std::fs::read_to_string(&candidate)?.contains("WIDTH=64"));
    assert!(std::fs::read_to_string(&confirmed)?.contains(server::DEFINE));
    assert!(session.wait_for_stop());
    let events = project.events()?;
    assert!(
        events.contains(&format!("context readable at shutdown {pid}")),
        "{events}"
    );
    assert!(!candidate.exists());
    assert!(!confirmed.exists());
    println!("PID {pid}: reused the candidate for different timed-out requests and read it during shutdown");
    Ok(())
}

#[test]
fn restart_reopens_the_buffer_and_the_caller_reapplies_build_context_once() -> Result<()> {
    let project = Project::new("context")?;
    let session = project.start("normal")?;
    ready(&session, 0)?;
    let first = project.pid(0)?;
    project.push_context(&session)?;
    project.change(&session)?;
    wire_barrier(&project, &session)?;
    let events = project.events()?;
    assert!(
        events
            .lines()
            .any(|line| line == format!("change {first} unsaved")),
        "{events}"
    );
    project.crash(&session, first)?;
    project.change(&session)?;
    ready(&session, 1)?;
    let replacement = project.pid(1)?;
    wire_barrier(&project, &session)?;
    let before = project.events()?;
    assert!(
        before
            .lines()
            .any(|line| line == format!("open {replacement} unsaved")),
        "{before}"
    );
    let count = |events: &str, pid| {
        let event = format!("context {pid}");
        events.lines().filter(|line| *line == event).count()
    };
    assert_eq!(count(&before, first), 1, "{before}");
    assert_eq!(count(&before, replacement), 0, "{before}");
    project.push_context(&session)?;
    wire_barrier(&project, &session)?;
    assert_eq!(count(&project.events()?, replacement), 1);
    println!("context: initial=1 replacement_before_caller_push=0 replacement_after_caller_push=1; unsaved didOpen replayed");
    assert!(session.wait_for_stop());
    Ok(())
}

#[test]
fn recovery_coalesces_only_successful_identical_build_contexts() -> Result<()> {
    let project = Project::new("context-interleave")?;
    let session = project.start("context-interleave")?;
    let initial = ready(&session, 0)?.server_pid.context("initial PID")?;
    project.push_context(&session)?;
    wire_barrier(&project, &session)?;
    project.crash(&session, initial)?;
    project.change(&session)?;
    let sampled = ready(&session, 1)?.server_pid.context("sampled PID")?;
    project.crash(&session, sampled)?;

    // The old Ready sample triggers recovery itself. The next sample requeues
    // the same push against the replacement that already received it.
    project.push_context(&session)?;
    let pid = ready(&session, 2)?.server_pid.context("replacement PID")?;
    project.push_context(&session)?;
    wire_barrier(&project, &session)?;
    let original = |include: &std::path::Path, define: &str| -> Result<String> {
        let text = format!(
            "+incdir+\"{}\"\n-D\"{define}\"\n\"{}\"\n",
            include.display(),
            project.file().display()
        );
        Ok(serde_json::to_string(&text)?)
    };
    let first = original(&project.0, server::DEFINE)?;
    let replayed = project.events()?;
    assert!(
        replayed.contains(&format!("open {pid} unsaved\n")),
        "{replayed}"
    );
    let initial_context = format!("context {initial} {first}");
    assert_eq!(
        replayed
            .lines()
            .filter(|line| *line == initial_context)
            .count(),
        1
    );
    assert!(
        !replayed.contains(&format!("context {sampled} ")),
        "{replayed}"
    );
    let same = format!("context {pid} {first}");
    let replay_count = replayed.lines().filter(|line| *line == same).count();

    // Change one input at a time and compare the actual .f read by that PID.
    let define = "WIDTH=32";
    session.set_build_context(vec![project.0.clone()], vec![define.into()])?;
    wire_barrier(&project, &session)?;
    let macro_change = format!("context {pid} {}", original(&project.0, define)?);
    assert!(project.events()?.lines().any(|line| line == macro_change));

    let include = project.0.join("new-inc");
    std::fs::create_dir(&include)?;
    std::fs::write(project.0.join("reject-context"), "")?;
    session.set_build_context(vec![include.clone()], vec![define.into()])?;
    let rejected = wait_status(&session, "build context error", |status| {
        status.phase == SessionPhase::Failed
            && status.message.contains("fixture rejected build context")
    })?;
    assert_eq!(rejected.server_pid, Some(pid));
    session.set_build_context(vec![include.clone()], vec![define.into()])?;
    assert_eq!(ready(&session, 2)?.server_pid, Some(pid));
    wire_barrier(&project, &session)?;
    let updated = original(&include, define)?;
    let events = project.events()?;
    assert!(
        events
            .lines()
            .any(|line| line == format!("context rejected {pid} {updated}")),
        "{events}"
    );
    assert!(
        events
            .lines()
            .any(|line| line == format!("context {pid} {updated}")),
        "{events}"
    );

    // A user can also explicitly restore an older context in the same process.
    project.push_context(&session)?;
    wire_barrier(&project, &session)?;
    let events = project.events()?;
    assert_eq!(
        events.lines().filter(|line| *line == same).count(),
        replay_count + 1
    );
    assert!(session.wait_for_stop());
    println!("sampled PID={sampled}, replacement PID={pid}, identical recovery pushes={replay_count}\n{events}");
    assert_eq!(
        replay_count, 1,
        "the replacement received the same build context twice"
    );
    Ok(())
}
