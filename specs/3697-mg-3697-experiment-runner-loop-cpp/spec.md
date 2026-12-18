# Feature Specification: experiment runner loop decisions move behind the review server (MG-3697, slice 2)

**Feature Branch**: `feat/mg-3697-runner-loop`

**Created**: 2026-12-18

**Status**: Draft

**Input**: Ledger MG-3697 (main 2b9a70d16): "The run() loop of scripts/experiments/review/experiment.py (pool,
deadlines, cancel, capacity waits, reprove) moves into Qt-free C++ behind a studio command; experiment.py keeps
importable names for its tests." This is slice 2 of the four-way MG-3696 split approved under cycle-time rule 7:

- MG-3696 (slice 1) moves the pure row helpers behind `mg_evidence review-serve`.
- MG-3697 (this slice) moves the runner loop.
- MG-3698 (slice 3) moves the morph_stdio schemas.
- MG-3699 (slice 4) moves the review modules.

The work starts after MG-3696 is reported done; this pass stops after analyze.

## Why the loop is split into decisions and work

`run()` is about 350 lines. It does two different kinds of thing:

- **Decisions.** It decides from the plan, the rows so far, the clock and the machine state:
  - the budget and deadlines, and how a capacity wait extends them;
  - which choices run in which round, and which are skipped, aliased or left unresolved;
  - how many choices to dispatch at once, and with what time cap;
  - when to stop, and with which stop reason, including the mapping of a worker's failure to a stop;
  - how a finished comparison updates its row;
  - when to save and when to write a checkpoint;
  - after the rounds: alias sharing, ranking, selection, groups, control checks, the verification order, the
    finalists, the batch counts and costs, and the report itself.
- **Work.** It also does things that are not decisions:
  - It reads the clock and the CPU counters, samples machine pressure, and checks the cancel file.
  - It writes the workspace files.
  - It runs each comparison on a worker thread.
  - It calls helpers that live in review modules MG-3699 has not moved yet: comparing a choice through the review queue,
    acceptance, the card checks, the coverage receipt, reproof, the audibility and keymap guards, and the hand-off.

The review tests replace some of this work with test doubles: `ex.q.Pressure`, `Pressure.busy` and `ex.subprocess.run`.
A loop that took the work into C++ would bypass those doubles. It would also call Python review modules from C++, and
it would have to read the clock itself, which rules out exact replay. This slice therefore moves the **decisions** into
C++ and keeps the **work** in Python as small named steps that the loop calls.

## Clarifications

### Session 2026-12-18

- Q: The ledger scope says the pool moves to C++. Do the worker threads move? → A: No. The C++ decides the dispatch:
  which choice, how many at once (one while pressure is unknown, otherwise up to the worker count), with which time cap
  and in which order. The Python step script keeps a thread pool that runs the comparisons the C++ hands it. Reasons:
  the comparisons run the Python review queue (MG-3699 territory); the tests replace pressure and subprocess in
  Python; and a C++ program that starts Python would reverse the project's tooling direction. This is a reversible lead
  decision, reported with this spec.
- Q: How does the C++ get time and machine state without reading the clock? → A: Every reading is an input. The script
  passes each clock reading, CPU counter, pressure answer, cancel check and worker outcome to the C++ as an event, and
  the C++ answers with the next action. Given the same events in the same order, the C++ gives the same actions and
  the same report bytes.
- Q: How is byte identity shown before the old loop is removed? → A: The same way slice 1 does it, with two layers:
  - A recorder runs the old `run()` once on planted plans. It uses a scripted clock, scripted pressure, a scripted
    cancel file and scripted comparison outcomes, and records every file the run writes and its return value. These
    go into a committed fixture that names the base revision. An automated test replays the same scripts through the
    new loop and compares every byte, time fields included, because the clock is scripted.
  - One planted funk-002 dev-fixture run, made before and after the swap on the same binaries, compares result.json,
    the checkpoints, coverage.json and stdout with the time fields of FR-007 masked. Its digests are recorded in
    tasks.md.
- Q: Which server? → A: `mg_evidence review-serve`, the server slice 1 uses, with new `runner.*` operations. The
  ledger's "studio command" wording is met by the server's command, as in slice 1.
- Q: How does the recorder script the old loop, and why does the same script drive the new one? → A: The recorder
  replaces these module names on experiment.py: `time`, `uuid`, `wait`, `compare`, `entry` (wrapped), `reprove`,
  `acceptance`, `audibility_guard`, `conditional_limit`, `capacity_block`, `atomic` (wrapped, to log write order),
  `cpu_seconds`, `process_cpu`, `q.Pressure` and `q.tool_hashes`. The new step script looks these names up on the module at call time, as the old loop did, so
  the same replacements drive both loops. The thread pool runs one worker in the recorded scripts, so the completion
  order is fixed.
- Q: Does the old loop stay as a fallback after the swap? → A: No. It is removed in this slice once the fixture is
  committed and replays green. If the server is missing, `run()` fails as slice 1's wrappers do.
- Q: Which errors must still happen before the server starts? → A: Argument errors and JSON load errors (missing
  file, duplicate key, `--status` on an empty workspace) are raised before the server starts. This keeps
  `entry_points_test.py` byte-identical, because it runs with an empty `--bin-dir`.
- Q: Which tests are "the review tests" of SC-003? → A: Every `*_test.py` and `test_*.py` under
  `scripts/experiments/review/tests/`, together with the CTest entries that run them and the `cli.experiment_*`
  tests. None of these files may be edited, and `entry_points.expected.json` must not change.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - The runner's decisions are made by the C++ (Priority: P1)

A maintainer reads experiment.py. `run()` is now a short step loop: read the clock and the machine state, ask the
server for the next action, do it, and report what happened. A Music or research run, an arm run, or a morph stdio run
produces the same files as before.

**Why this priority**: The runner is the largest piece of logic left in experiment.py. Every experiment Music runs at
night goes through it.

**Independent Test**: The scripted planted runs are recorded from the old loop and replayed through the new one, and
every written file and return value is compared byte for byte.

**Acceptance Scenarios**:

1. **Given** a planted plan with scripted comparison outcomes and a scripted clock, **When** the new loop runs it,
   **Then** every file the run writes and the returned report are byte-identical to the recording of the old loop.
2. **Given** a scripted run where pressure never clears and `max_wait` is 0, **When** it runs, **Then** it stops with
   `CPU pressure` and its files match the recording.
3. **Given** a scripted run where pressure clears after two polls, **When** it runs, **Then** the wait is recorded
   with reason `cleared` and the run's files match the recording.
4. **Given** a scripted run where the cancel file appears mid-round, **When** it runs, **Then** it stops with
   `cancelled` at the same point as the old loop, and the files match the recording.
5. **Given** a scripted run where a comparison times out, and another where one fails, **When** they run, **Then**
   the stop reasons (`budget` and `required comparison failed`) and the row states match the recording.

### User Story 2 - Every importer keeps working unchanged (Priority: P1)

The review tests, arm.py and morph_stdio.py keep importing and patching experiment.py as before.

**Why this priority**: Twelve test files, arm.py and morph_stdio.py use these names, and some of them install test
doubles on the module.

**Independent Test**: Every review test, `cli.experiment_*` and arm's tests run unchanged against the new
experiment.py.

**Acceptance Scenarios**:

1. **Given** the tests that set `ex.q.Pressure` or `ex.q.Pressure.busy`, **When** `run()` runs, **Then** the new
   loop uses the replaced pressure exactly as the old loop did.
2. **Given** the tests that patch `ex.subprocess.run`, **When** `conditional_limit` or the guards run, **Then** the
   patched function is called with the same arguments as before.
3. **Given** `wait_for_capacity` called with a `sleep` double, **When** pressure clears after three polls, **Then**
   the sleeps are 1, 2 and 4 as before.

### User Story 3 - No number Music relies on moves (Priority: P1)

**Independent Test**: The planted funk-002 dev run gives the same scores, deltas, verdicts, ranking, shortlist,
recommendation and coverage before and after the swap.

**Acceptance Scenarios**:

1. **Given** the dev-fixture run, **When** it is made before and after the change on the same binaries, **Then**
   result.json, the checkpoints, coverage.json and stdout are byte-identical, apart from the fields listed in FR-007.

### Edge Cases

- **Clock and order.** The old loop reads `time.monotonic()` at fixed points: at the start, at each interruption
  check, each dispatch cap, each completion, each save and each checkpoint. The new step script reads the clock at
  exactly the same points, in the same order, and passes each reading in.
- **Worker completion order.** Comparisons finish on threads. The old loop handles the finished set returned by one
  wait in that set's iteration order. The new script passes the finished set as one event in the same order.
- **Exceptions from workers.** The old loop turns a worker exception into `budget` when it is a timeout, or when its
  text contains "timeout", "timed out", "budget" or "work incomplete"; otherwise it marks the row `failed` with the
  first 400 characters. The C++ applies the same rule to the exception text and type the script passes in.
- **Python number and key rules.** Floats print in Python's shortest round-trip form. `round(x, 4)` uses Python's
  rounding, which rounds halves to even on the binary value. Dicts keep insertion order. These rules are slice 1's
  and are reused.
- **Nested helpers that stay in Python.** When a step needs `acceptance`, `card.*`, `cov.*`, `reprove`, the guards or
  `handoff`, the C++ answers with a "call" action naming the helper and its arguments. The script calls the Python
  helper and returns its answer or its exception.
- **Server failure.** If the review server is missing or stops, `run()` raises the same RuntimeError that slice 1's
  wrappers raise. It never falls back to the old loop, which is removed in this slice.
- **Errors before the server.** Argument errors and JSON load errors are raised before the server starts, with the
  old messages and exit codes.
- **Out of scope.** `scaffold`, `step_edits` and `scaffold_main` stay in Python; the ledger lists them for this slice,
  but they depend on `run()` only as callers (see Kept in Python).

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The decisions of `run()` listed in "Why the loop is split" MUST be computed in Qt-free C++ behind
  `mg_evidence review-serve`, as `runner.*` operations that take events and return the next action.
- **FR-002**: `run()` in experiment.py and its action driver MUST together be at most 160 lines. It does only the work listed
  in "Why the loop is split": it reads the clock, CPU, pressure and the cancel file, writes files, runs comparisons on
  a thread pool and calls the Python helpers the C++ names.
- **FR-003**: Every name that the review tests, arm.py and morph_stdio.py import or patch MUST stay importable from
  experiment.py with its old signature and behaviour. These include `run`, `wait_for_capacity`, `capacity_block`,
  `STOPS`, `MAX_WAIT`, `budget_for`, `conditional_limit`, `reprove`, `cpu_seconds`, `process_cpu`,
  `coverage_records`, `action_result`, `q`, `subprocess` and `time`. Test doubles installed on `ex.q.Pressure`,
  `Pressure.busy`, `ex.subprocess.run` and the `sleep` argument MUST take effect as before.
- **FR-004**: The workspace files the run writes MUST be written at the same points and in the same order as before:
  experiment.json, intent.json, build.json, result.json at each save, checkpoint-N.json, coverage.json, quarantine.json
  and the audio request. The files the Python helpers write (the inputs/ edits and contracts, work/ from the
  comparisons, inputs/final-*.json from the hand-off) are written by the unchanged helpers, called in the old order.
- **FR-005**: The stop reasons MUST be the old strings, word for word: `running`, `round complete`, `cancelled`,
  `budget`, the four STOPS reasons, `conditional ceiling`, `required comparison failed`, `invalid required control`,
  `required control unresolved`, `reproof failed: ...`, `interrupted during verification` and `authorized choices
  exhausted`. The row reasons MUST also stay word for word: `unfinished at deadline`, `fixed timing ceiling`,
  `unresolved: ...`, the joined skip reasons, `changes card-frozen fields: ...`, `refused before scoring: ...`, and
  a failed comparison's text cut to 400 characters.
- **FR-006**: Equivalence MUST be recorded before the old loop is removed. A recorder runs the old `run()` on planted
  scripts and writes a committed fixture that names the base revision. The fixture holds every file written, in write
  order, and the returned report as `json.dumps` text with no key sorting, as stdout prints it. A test replays the scripts through the new loop and compares byte for byte. The
  scripts cover at least:
  - a run that finishes with a recommendation;
  - pressure that never clears with `max_wait` 0, and pressure that clears after two polls;
  - a cancel before the first round, a cancel mid-round and a cancel during verification;
  - a worker timeout and a worker failure;
  - a conditional timing ceiling;
  - aliases, skipped and unresolved choices across three rounds;
  - an invalid control and an unresolved control;
  - a reproof failure;
  - a card plan and a groups plan;
  - a 30-second checkpoint;
  - pressure unknown (one choice dispatched at a time);
  - two workers whose comparisons finish in a scripted order;
  - a remote run (`remote=True`, as morph_stdio runs it);
  - a rerun in a workspace that holds an old cancel file and a result.json.
- **FR-007**: A planted funk-002 dev-fixture run MUST give byte-identical result.json, checkpoints, coverage.json and
  stdout before and after the change. Only these fields may differ:
  - the clock fields `elapsed`, `time_to_stop_seconds`, `first_gain_seconds`, `verified_seconds`,
    `qualified_titles_per_minute`, `cpu_seconds`, `cpu_seconds_process`, each row's `seconds`,
    `capacity_waits[].seconds` and the checkpoint file names;
  - the random `run_id`;
  - the build identity, which changes by design because experiment.py and mg_evidence change: build.json's entries
    and result.json's `build`.
  - run-to-run noise of the old loop itself (found at T003: two runs of the same code differ there): the random job
    folder id inside each proof path, and the `manifest` digests, `bytes` and `peak_scratch_estimate` that include it;
    and the run `receipt`, whose hash covers the clock fields.

  These fields are listed in the test by name.
- **FR-008**: No Music-lane number may move. Scores, deltas, verdicts, categories, rankings, shortlists,
  recommendations, coverage and rule hashes MUST be unchanged on the dev-fixture run.
- **FR-009**: The C++ MUST be Qt-free, read no clock and start no process. It MUST sort with `std::stable_sort`, like
  slice 1.
- **FR-010**: These stay in Python in this slice and are listed in "Kept in Python" with their reason and the slice
  that takes them: the comparison through the review queue, acceptance, card, coverage, reproof, the guards, the
  hand-off, `normalized`, `expand`, `entry`, `budget_for`, the machine readings (`cpu_seconds`, `process_cpu`,
  `capacity_block`, pressure), `wait_for_capacity`'s poll loop, `scaffold`, `step_edits` and `scaffold_main`.

### Key Entities

- **Event**: one thing the step script tells the C++: a clock reading, a CPU reading, a pressure answer, a cancel
  check, a finished set of comparisons (each an outcome or an exception's type and text), or a helper's answer.
- **Action**: what the C++ tells the script to do next: dispatch named choices with a time cap, wait, sleep, write a
  file, call a named Python helper, or return the final report.
- **Script (planted)**: the events of one recorded run, with the old loop's files and report, kept in the fixture.

### Kept in Python

| Path | Reason | Slice |
|------|--------|-------|
| compare (review_queue.prepare, readback) | Runs the Python review queue | MG-3699 |
| acceptance, card.*, cov.*, reprove, audibility_guard, keymap_report, handoff | Review-module helpers | MG-3699 |
| normalized, expand, entry, binding checks | Read pinned files through review_queue | MG-3699 |
| budget_for | Tests import it directly; the engine calls it as a helper so its checks stay in one place | stays |
| cpu_seconds, process_cpu, capacity_block, Pressure | Machine readings; tests replace them | stays (work) |
| wait_for_capacity (poll and back-off) | Sleeps and polls; tests call it with a sleep double. The C++ decides what a wait does to the deadlines and the report | stays (work) |
| scaffold, step_edits, scaffold_main | Call `run()`; read notes through processes | MG-3699 |

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 100% of the planted scripts of FR-006 replay byte-identically, time fields included.
- **SC-002**: The dev-fixture run differs only in the fields listed in FR-007.
- **SC-003**: Every `*_test.py` and `test_*.py` under scripts/experiments/review/tests/ and every `cli.experiment_*`
  test passes with no edit to a test file, and `entry_points.expected.json` is unchanged.
- **SC-004**: `run()` and its action driver are together at most 160 lines, and experiment.py shrinks by at least
  150 lines against the base revision.
- **SC-005**: No Music-lane number moves on the dev-fixture run (FR-008).

## Assumptions

- MG-3696 (slice 1) lands first. Its row helpers, the `rows.*` operations and the review-server wrapper are reused.
- The review server is started once per Python process, as slice 1 does. Each run has its own session in it
  (research R6).
- The real machine-pressure and CPU readings are not part of the byte comparison. Planted runs script them.
- The fixture holds only synthetic plans and dev-fixture material, with no private data from MidiGenesis-tmp or
  MidiGenesis-out. The engine and the test make no network connection.
