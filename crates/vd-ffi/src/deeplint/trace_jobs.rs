//! Trace construction and retirement share one worker. The editor may poll
//! published indexes while the worker runs, but only the worker disposes of them.

use std::collections::BTreeMap;
use std::io;
use std::path::PathBuf;
use std::sync::atomic::{AtomicBool, Ordering};
use std::sync::{Arc, Condvar, Mutex, OnceLock};

use vd_deeplint::{elaborate_trace, HierarchyOptions, LintFailure, TraceIndex};

#[derive(Clone, PartialEq, Eq)]
pub(super) struct Query {
    pub(super) file: PathBuf,
    pub(super) line: u32,
    pub(super) column: u32,
    pub(super) direction: u32,
    pub(super) signal_path: Option<String>,
}

type Answer = Result<serde_json::Value, LintFailure>;

pub(super) enum QueryPoll {
    Pending,
    Done(Answer),
    Released,
}

mod inputs;
mod saved;
use inputs::InputSnapshot;
pub(super) use saved::Preparation;

// Bound all accepted slots together: queued work, active work, cached indexes
// and indexes waiting for retirement. Never enqueue a second disposal object.
const MAX_JOBS: usize = 4;

static RUNNER: OnceLock<io::Result<Arc<TraceRunner>>> = OnceLock::new();

type Jobs = BTreeMap<u64, Entry>;

pub(super) struct TraceRunner {
    jobs: Mutex<Jobs>,
    changed: Condvar,
}

pub(super) struct Project {
    pub(super) root: PathBuf,
    pub(super) preparation: Option<Preparation>,
}

pub(super) struct Request {
    pub(super) files: Vec<PathBuf>,
    pub(super) options: HierarchyOptions,
    pub(super) root: PathBuf,
    pub(super) preparation: Option<Preparation>,
}

pub(super) struct Slot {
    pub(super) result: Mutex<Option<Outcome>>,
    pub(super) cancel: AtomicBool,
    answer: Mutex<Option<(Query, Answer)>>,
}

pub(super) enum Outcome {
    Ready(Arc<TraceIndex>, ReadyDetails),
    Failed(LintFailure),
}

pub(super) enum ReadyDetails {
    QueryDependencies(Option<Vec<PathBuf>>),
    Preparation(String),
}

pub(super) enum PreparationPoll {
    Pending,
    Ready(String),
    Failed(LintFailure),
    Released,
}

struct Entry {
    slot: Arc<Slot>,
    pending: Option<Request>,
    requested: Option<Query>,
    pending_query: Option<Query>,
}

enum Work {
    Build(Arc<Slot>, Box<Request>),
    Query(Arc<Slot>, Query),
    Retire(u64, Arc<Slot>),
}

pub(super) fn get_or_start() -> io::Result<&'static TraceRunner> {
    RUNNER
        .get_or_init(|| {
            let runner = Arc::new(TraceRunner {
                jobs: Mutex::new(Jobs::new()),
                changed: Condvar::new(),
            });
            let worker = Arc::clone(&runner);
            std::thread::Builder::new()
                .name("vd-trace".to_owned())
                .spawn(move || worker.run())?;
            Ok(runner)
        })
        .as_deref()
        .map_err(|error| io::Error::new(error.kind(), error.to_string()))
}

pub(super) fn existing() -> Option<&'static TraceRunner> {
    RUNNER.get()?.as_deref().ok()
}

impl TraceRunner {
    pub(super) fn enqueue(&self, id: u64, request: Request) -> bool {
        let mut jobs = self.jobs.lock().unwrap_or_else(|error| error.into_inner());
        if jobs.len() >= MAX_JOBS {
            return false;
        }
        jobs.insert(
            id,
            Entry {
                slot: Arc::new(Slot {
                    result: Mutex::new(None),
                    cancel: AtomicBool::new(false),
                    answer: Mutex::new(None),
                }),
                pending: Some(request),
                requested: None,
                pending_query: None,
            },
        );
        self.changed.notify_one();
        true
    }

    pub(super) fn poll(&self, id: u64, query: Query) -> QueryPoll {
        let mut jobs = self.jobs.lock().unwrap_or_else(|error| error.into_inner());
        let Some(entry) = jobs.get_mut(&id) else {
            return QueryPoll::Released;
        };
        if entry.slot.cancel.load(Ordering::SeqCst) {
            return QueryPoll::Released;
        }
        let mut result = entry
            .slot
            .result
            .lock()
            .unwrap_or_else(|error| error.into_inner());
        match result.as_mut() {
            Some(Outcome::Failed(failure)) => return QueryPoll::Done(Err(failure.clone())),
            Some(Outcome::Ready(_, details)) => {
                let mut published = entry
                    .slot
                    .answer
                    .lock()
                    .unwrap_or_else(|error| error.into_inner());
                if published.as_ref().is_some_and(|(done, _)| *done == query) {
                    if let Some((_, mut answer)) = published.take() {
                        entry.requested = None;
                        entry.pending_query = None;
                        if let (ReadyDetails::QueryDependencies(dependencies), Ok(json)) =
                            (details, &mut answer)
                        {
                            if let Some(files) = dependencies.take() {
                                json["dependencies"] = serde_json::json!(files);
                            }
                        }
                        return QueryPoll::Done(answer);
                    }
                }
            }
            None => {}
        }
        if entry.requested.as_ref() != Some(&query) {
            entry.requested = Some(query.clone());
            entry.pending_query = Some(query);
            self.changed.notify_one();
        }
        QueryPoll::Pending
    }

    pub(super) fn preparation(&self, id: u64) -> PreparationPoll {
        let Some(slot) = self.find(id) else {
            return PreparationPoll::Released;
        };
        let result = slot
            .result
            .lock()
            .unwrap_or_else(|error| error.into_inner());
        match result.as_ref() {
            None => PreparationPoll::Pending,
            Some(Outcome::Ready(_, ReadyDetails::Preparation(status))) => {
                PreparationPoll::Ready(status.clone())
            }
            Some(Outcome::Ready(_, ReadyDetails::QueryDependencies(_))) => {
                PreparationPoll::Released
            }
            Some(Outcome::Failed(failure)) => PreparationPoll::Failed(failure.clone()),
        }
    }

    fn find(&self, id: u64) -> Option<Arc<Slot>> {
        let jobs = self.jobs.lock().unwrap_or_else(|error| error.into_inner());
        let entry = jobs.get(&id)?;
        (!entry.slot.cancel.load(Ordering::SeqCst)).then(|| Arc::clone(&entry.slot))
    }

    pub(super) fn release(&self, id: u64) -> bool {
        let removed = {
            let mut jobs = self.jobs.lock().unwrap_or_else(|error| error.into_inner());
            let Some(entry) = jobs.get(&id) else {
                return false;
            };
            if entry.slot.cancel.swap(true, Ordering::SeqCst) {
                return false;
            }
            if entry.pending.is_some() {
                // No worker has started it, so there is no index to dispose of.
                jobs.remove(&id)
            } else {
                self.changed.notify_one();
                None
            }
        };
        drop(removed);
        true
    }

    fn run(&self) {
        loop {
            match self.next() {
                Work::Build(slot, request) => build(&slot, *request),
                Work::Query(slot, query) => run_query(&slot, query),
                Work::Retire(id, slot) => self.retire(id, &slot),
            }
        }
    }

    fn retire(&self, id: u64, slot: &Slot) {
        // Take ownership even if a poll still holds another Arc to the slot.
        // Keep the slot charged until the index has actually been destroyed.
        let result = slot
            .result
            .lock()
            .unwrap_or_else(|error| error.into_inner())
            .take();
        drop(result);
        self.jobs
            .lock()
            .unwrap_or_else(|error| error.into_inner())
            .remove(&id);
    }

    fn next(&self) -> Work {
        let mut jobs = self.jobs.lock().unwrap_or_else(|error| error.into_inner());
        loop {
            if let Some((&id, entry)) = jobs
                .iter()
                .find(|(_, entry)| entry.slot.cancel.load(Ordering::SeqCst))
            {
                return Work::Retire(id, Arc::clone(&entry.slot));
            }
            if let Some(work) = jobs.values_mut().find_map(|entry| {
                Some(Work::Build(
                    Arc::clone(&entry.slot),
                    Box::new(entry.pending.take()?),
                ))
            }) {
                return work;
            }
            if let Some(work) = jobs.values_mut().find_map(|entry| {
                Some(Work::Query(
                    Arc::clone(&entry.slot),
                    entry.pending_query.take()?,
                ))
            }) {
                return work;
            }
            jobs = self
                .changed
                .wait(jobs)
                .unwrap_or_else(|error| error.into_inner());
        }
    }
}

fn build(slot: &Slot, request: Request) {
    let outcome = std::panic::catch_unwind(|| {
        let build = || {
            if let Some(preparation) = &request.preparation {
                return saved::prepare(&request, preparation, &slot.cancel);
            }
            let snapshot = InputSnapshot::capture(&request, &slot.cancel)?;
            let (index, dependencies) = elaborate_trace(
                &request.files,
                &request.options,
                &request.root,
                &slot.cancel,
            )?;
            snapshot.finish(&slot.cancel)?;
            Ok(Outcome::Ready(
                Arc::new(index),
                ReadyDetails::QueryDependencies(Some(dependencies)),
            ))
        };
        build().unwrap_or_else(Outcome::Failed)
    })
    .unwrap_or_else(|_| {
        Outcome::Failed(LintFailure::Io {
            message: "the signal trace worker panicked; its result was discarded".to_owned(),
        })
    });
    let mut result = slot
        .result
        .lock()
        .unwrap_or_else(|error| error.into_inner());
    if !slot.cancel.load(Ordering::SeqCst) {
        *result = Some(outcome);
    }
}

fn run_query(slot: &Slot, query: Query) {
    let index = {
        let state = slot
            .result
            .lock()
            .unwrap_or_else(|error| error.into_inner());
        match state.as_ref() {
            Some(Outcome::Ready(index, _)) => Arc::clone(index),
            Some(Outcome::Failed(_)) | None => return,
        }
    };
    let answer = std::panic::catch_unwind(|| {
        index.query_at_signal(
            &query.file,
            query.line,
            query.column,
            query.direction.is_multiple_of(2),
            query.direction >= 2,
            query.signal_path.as_deref(),
            &slot.cancel,
        )
    })
    .unwrap_or_else(|_| {
        Err(LintFailure::Io {
            message: "the signal trace query panicked; its result was discarded".to_owned(),
        })
    });
    if !slot.cancel.load(Ordering::SeqCst) {
        let mut published = slot
            .answer
            .lock()
            .unwrap_or_else(|error| error.into_inner());
        *published = Some((query, answer));
    }
}

#[cfg(test)]
mod tests {
    use super::*;

    fn request() -> Request {
        Request {
            files: Vec::new(),
            options: HierarchyOptions::default(),
            root: PathBuf::from("/"),
            preparation: None,
        }
    }

    #[test]
    fn poll_waits_for_the_current_cursor_and_delivers_dependencies_once() {
        let runner = TraceRunner {
            jobs: Mutex::new(Jobs::new()),
            changed: Condvar::new(),
        };
        assert!(runner.enqueue(1, request()));
        let Work::Build(slot, _) = runner.next() else {
            panic!("first request did not start");
        };
        let empty = vd_deeplint::parse_ast_json(include_str!(
            "../../../vd-deeplint/tests/fixtures/hierarchy/ast.json"
        ))
        .unwrap_or_else(|error| panic!("{error}"));
        *slot
            .result
            .lock()
            .unwrap_or_else(|error| error.into_inner()) = Some(Outcome::Ready(
            Arc::new(TraceIndex::from_report(empty)),
            ReadyDetails::QueryDependencies(Some(vec![PathBuf::from("/include.svh")])),
        ));
        let first = Query {
            file: PathBuf::from("/untouched.sv"),
            line: 1,
            column: 1,
            direction: 0,
            signal_path: None,
        };
        let second = Query {
            line: 2,
            ..first.clone()
        };
        assert!(matches!(runner.poll(1, first.clone()), QueryPoll::Pending));
        let Work::Query(active, query) = runner.next() else {
            panic!("first query was not queued");
        };
        assert!(query == first);
        assert!(matches!(runner.poll(1, second.clone()), QueryPoll::Pending));
        run_query(&active, query);
        assert!(matches!(runner.poll(1, second.clone()), QueryPoll::Pending));
        let Work::Query(active, query) = runner.next() else {
            panic!("second query was not queued");
        };
        assert!(query == second);
        run_query(&active, query);
        let QueryPoll::Done(Ok(answer)) = runner.poll(1, second.clone()) else {
            panic!("second query was not returned");
        };
        assert_eq!(answer["dependencies"], serde_json::json!(["/include.svh"]));

        assert!(matches!(runner.poll(1, second.clone()), QueryPoll::Pending));
        let Work::Query(active, query) = runner.next() else {
            panic!("repeat query was not queued");
        };
        run_query(&active, query);
        let QueryPoll::Done(Ok(answer)) = runner.poll(1, second.clone()) else {
            panic!("repeat query was not returned");
        };
        assert!(answer.get("dependencies").is_none());
        assert!(runner.release(1));
        assert!(matches!(runner.poll(1, second), QueryPoll::Released));
    }

    #[test]
    fn stale_work_is_retired_before_the_latest_request_and_never_fills_the_queue() {
        let runner = TraceRunner {
            jobs: Mutex::new(Jobs::new()),
            changed: Condvar::new(),
        };
        assert!(runner.enqueue(1, request()));
        let Work::Build(active, _) = runner.next() else {
            panic!("first request did not start")
        };
        for id in 2..100 {
            assert!(runner.enqueue(id, request()));
            assert!(runner.release(id));
            assert!(runner.find(id).is_none());
        }
        assert!(runner.enqueue(100, request()));
        assert!(runner.enqueue(101, request()));
        assert!(runner.enqueue(102, request()));
        assert!(!runner.enqueue(103, request()));

        // Model concurrent polling: release must never wait for the result lock.
        let mut reader = active
            .result
            .lock()
            .unwrap_or_else(|error| error.into_inner());
        let ast = include_str!("../../../vd-deeplint/tests/fixtures/hierarchy/ast.json");
        let report = vd_deeplint::parse_ast_json(ast).unwrap_or_else(|error| panic!("{error}"));
        *reader = Some(Outcome::Ready(
            Arc::new(TraceIndex::from_report(report)),
            ReadyDetails::QueryDependencies(None),
        ));
        std::thread::scope(|scope| {
            let (sent, received) = std::sync::mpsc::channel();
            let runner = &runner;
            scope.spawn(move || sent.send(runner.release(1)));
            let released = received.recv_timeout(std::time::Duration::from_secs(2));
            let still_cached = reader.is_some();
            drop(reader);
            assert_eq!(
                released,
                Ok(true),
                "release must not wait for the poll lock"
            );
            assert!(still_cached);
        });
        assert!(runner.find(1).is_none());
        assert!(!runner.release(1));

        let Work::Retire(1, stale) = runner.next() else {
            panic!("stale result was not retired first")
        };
        assert!(
            !runner.enqueue(103, request()),
            "retirement remains charged until disposal"
        );
        runner.retire(1, &stale);
        assert!(active
            .result
            .lock()
            .unwrap_or_else(|error| error.into_inner())
            .is_none());
        assert!(runner.enqueue(103, request()));
        let Work::Build(current, _) = runner.next() else {
            panic!("replacement did not start")
        };
        assert!(runner
            .find(100)
            .is_some_and(|slot| Arc::ptr_eq(&current, &slot)));
    }
}
