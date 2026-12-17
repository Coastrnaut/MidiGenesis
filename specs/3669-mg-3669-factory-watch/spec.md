# Feature Specification: Song factory detach, restart, watch, stall alarm and the needs-a-person list (MG-3669)

**Feature Branch**: `feat/mg-3651-factory-batch` (group branch)

**Created**: 2026-12-17

**Status**: Draft

**Input**: Owner decision 200 (full parity with the funk and industrial harness), parity checklist G-8 (MG-3656d: the
harness's guard script, guard helper and `watch/status.tsv`). Ledger AC-1: a batch runs detached and resumes after a
restart; `midigenesis factory watch` shows status.tsv; no progress for the stall limit raises an alarm; items needing a
person are listed, never decided silently. AC-2: tests with a fake claude. Builds on MG-3656 (run folder, plan, consent,
pilot) and MG-3668 (attempt classes, next actions, wall limit).

## Clarifications

### Session 2026-12-17

- Q: Where may the detached runner be started from? → A: Only `midigenesis_ws` starts it, and only its own executable
  file (the path of the running program), with an argument list built from the user's own arguments; no shell.
- Q: What decides that a lock holder is gone? → A: The holder's process is not alive on this host, or its heartbeat is
  older than 120 s; a lock from another host is never taken over by the process test, only by the heartbeat age.
- Q: Does watch count a needs-a-person cell as the end of the run? → A: Watch ends with exit 3 only when no cell is
  waiting to be sent and at least one cell needs a person; while work is still being sent it keeps watching.
- Q: Is a stall counted while the run waits for a fresh usage reading (CLI route)? → A: No. A run paused for usage, a
  PAUSE/STOP file, the cap or the pilot release is not stalled; it is shown in the attention list instead.
- Q: Which `events.log` time format? → A: UTC ISO-8601 to the second, then tab-separated fields: kind, cell, attempt,
  state, code; the file is only appended to.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Start a batch and walk away (Priority: P1)

The person approves a plan and starts the run detached. The terminal comes back at once with the runner's process number
and the watch command. If the machine restarts or the runner dies, running the same command again picks up where the
run stopped: finished cells are not sent again and a send that never got an answer is marked uncertain, not resent.

**Why this priority**: the harness's long runs (hours, hundreds of cells) were only possible with a detached guard.

**Independent Test**: with the fake claude, `factory run --detach` on a 3-cell run returns at once; the run then ends
with all 3 cells replied, and nothing else was started.

**Acceptance Scenarios**:

1. **Given** an approved plan, **When** the person runs `factory run ... --detach` in `midigenesis_ws`, **Then** the
   command prints the runner's process number and `factory watch --run DIR`, exits 0, and the runner finishes the run.
2. **Given** a runner is alive on a folder, **When** a second `factory run` starts there, **Then** it is refused with
   `factory.runner_busy` and sends nothing.
3. **Given** the runner died (its process is gone, or its heartbeat is older than 120 s), **When** `factory run` starts
   again, **Then** it takes the lock over (a lock from another host only by heartbeat age), records the takeover, marks every attempt left `sending` as `uncertain`
   (class `uncertain`, next action `factory rerun --cell N`), never resends it, and sends only the cells with no attempt.
4. **Given** `midigenesis` (the Qt-free program), **When** `--detach` is given, **Then** it is refused with exit 7 naming
   `midigenesis_ws`, and nothing is started.

### User Story 2 - Watch the run (Priority: P1)

The person (or an agent) follows the run without reading record files: a table of every cell and a short log of what
happened, printed once each.

**Independent Test**: after a finished fake run, `factory watch --run DIR --once` prints the counts and every event
once and exits 0; `status.tsv` has one header and one row per cell.

**Acceptance Scenarios**:

1. **Given** a run in progress or finished, **When** the runner records an attempt start or end, a pause, a stop, a stall
   or a takeover, **Then** `events.log` gets one line for it and `status.tsv` is rewritten (columns: cell, title, state,
   class, attempts, last_change_utc, next_action), also every 30 s while the runner lives.
2. **Given** `factory watch --run DIR`, **When** it runs, **Then** it prints the counts per state and each new
   `events.log` line exactly once, checks every 5 s, and ends when the run is done, paused, stopped, waiting for
   release, or needs a person; `--once` prints once and exits. Exit codes: 0 done, 3 needs a person, 4 paused or waiting
   for release, 5 stopped, 6 stalled.

### User Story 3 - Stall alarm (Priority: P2)

**Acceptance Scenarios**:

1. **Given** cells still waiting to be sent or answered, the run not paused (for any reason: usage, PAUSE, cap), stopped or waiting for release, **When** no
   attempt started or ended for the stall limit (`--stall-minutes`, default 10, 1..240), **Then** watch prints one
   `STALL` line with the minutes, appends a `stall` event and writes `stall.json` once per stall, and exits 6 under
   `--once`. Watch never ends, restarts or resends anything itself.

### User Story 4 - The needs-a-person list (Priority: P1)

**Acceptance Scenarios**:

1. **Given** any run folder, **When** the person runs `factory status --run DIR --attention`, **Then** it lists every
   cell that is held, uncertain, refused or failed, and every run-level item (no consent for the plan, no fresh usage
   reading for the CLI route, a pilot waiting for release, a PAUSE or STOP file, a stall, a dead runner), each with the
   exact next command. An empty list prints `nothing needs a person`. Nothing on the list is decided by the program:
   no automatic rerun, release, consent, resume or brief edit.

### Edge Cases

- A lock file that cannot be read is treated as held (refused), never silently taken over.
- A takeover while the dead runner's attempt was `sending`: that attempt stays as it is, marked uncertain; its outcome is
  never guessed.
- watch on a folder that is not a factory run: refused `factory.run`, exit 2.
- `events.log` lines already printed are not printed again by the same watch; a new watch prints the whole log once.
- A detached runner whose start fails: the command reports `factory.detach_failed` and exits 2; nothing was sent.
- The detached runner keeps every guard of MG-3656/3668 (consent, fresh usage reading per send, PAUSE/STOP, cap,
  wall limit); detaching never makes a CLI run unattended beyond what the usage guard allows (MG-3662 still needed).

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: `factory run` and `factory rerun` in `midigenesis_ws` MUST accept `--detach`: start the same program once
  more, with the same arguments minus `--detach`, as its own process detached from the terminal; no shell, no other
  program; print the runner's process number and the watch command; exit 0. `midigenesis` MUST refuse `--detach`
  (exit 7, naming `midigenesis_ws`).
- **FR-002**: A runner MUST hold `runner.lock` (process number, start time, host name, heartbeat time) for its whole
  life, refresh the heartbeat every 30 s and remove the lock when it ends. A second runner MUST be refused
  `factory.runner_busy` while the holder lives. A holder whose process is gone or whose heartbeat is older than 120 s
  MUST be taken over, with a `takeover` event naming the old process number.
- **FR-003**: On start, a runner MUST mark every attempt left `sending` (no outcome) as `uncertain` with class
  `uncertain` and next action `factory rerun --cell N`, append an event per attempt, and never resend it.
- **FR-004**: The runner MUST append one line to `events.log` (UTC time, kind, cell, attempt, state, code) for each
  attempt start and end, pause, stop, release wait, stall, takeover and uncertain marking, and MUST rewrite
  `status.tsv` (tab separated: header then one row per cell in pool order) after each event and every 30 s.
- **FR-005**: `factory watch --run DIR [--once] [--stall-minutes N]` MUST print the counts per state and each new event
  line once; poll every 5 s; end with exit 0 done, 3 needs a person, 4 paused or waiting for release, 5 stopped, 6
  stalled.
- **FR-006**: The stall rule (FR-005, US3) MUST use the newest attempt start or end time as the last progress; it MUST
  fire once per stall (`stall.json` names the minutes and the last progress time) and never act on the run.
- **FR-007**: `factory status --attention [--json]` MUST list the needs-a-person items of US4 with their next commands
  and decide none of them.
- **FR-008**: Tests MUST use only the fake claude (absolute path) and the mock route: zero real calls, zero connections.
  A test-only seam `--stall-seconds` (fake and tests only) MAY shorten the stall limit.
- **FR-009** (owner decision 207): a runner started with `--detach` is unattended (target 80% delivered); every other run
  is attended (95%). `watch` prints the completion line (MG-3656 FR-020) after the counts, and the attention list adds a
  `completion` item when a run has ended (done, stopped or incomplete) below its target.

### Key Entities

- **Runner lock** `runner.lock`: pid, started_at, host, heartbeat_at.
- **Event line** `events.log`: time, kind, cell, attempt, state, code (one line, never rewritten).
- **Status table** `status.tsv`: cell, title, state, class, attempts, last_change_utc, next_action.
- **Stall note** `stall.json`: minutes, last_progress_utc, cells_waiting.

## Success Criteria *(mandatory)*

- **SC-001**: A detached 3-cell fake run ends with 3 replied cells and the starting command returns in under 5 s.
- **SC-002**: After a planted dead runner with one `sending` attempt, a restart sends 0 times for that cell and marks it
  uncertain; every other cell without an attempt is sent once.
- **SC-003**: A planted stall is reported exactly once and the run folder's records are unchanged by the watch except
  `events.log` and `stall.json`.
- **SC-004**: Every planted needs-a-person condition (7 kinds: a cell held, uncertain, refused or failed; no consent;
  no fresh usage reading; pilot waiting for release; PAUSE or STOP file; stall; dead runner) appears in the attention list with a next command; a
  clean finished run shows `nothing needs a person`.

## Assumptions

- Detaching is a new process start; it is limited to the program's own executable in one allow-listed file with a
  written justification (threat register), per the owner's process-launch rule.
- Heartbeat 30 s and takeover at 120 s, watch poll 5 s and default stall 10 minutes are documented defaults (lead
  decision, reversible).
- The run can still be followed with `factory status`; watch adds no new state beyond `events.log` and `stall.json`.
