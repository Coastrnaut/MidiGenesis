# Feature Specification: Song factory run control parity (concurrency, time limits, refusal classes)

**Feature Branch**: `feat/mg-3651-factory-batch`

**Created**: 2026-12-17

**Status**: Draft

**Input**: User description: "MG-3668 Song factory run control parity. Owner decision 200 (full parity with the funk and
industrial harness; factory-parity-checklist rows 53, 62, 69, 75, 175, 177; G-3). AC-1 concurrency up to 16 (default 8)
within the usage guard; AC-2 a per-call timeout ends the whole process tree and records the cell as uncertain, never
resent automatically; AC-3 refusals classed (model refusal, spend, rate limit, malformed, timeout) with the next action
per class; AC-4 tests with a fake claude."

## Context

The funk factory drove 12 songs at a time (peak 13), the industrial one peaked at 25, each call under a wall limit of
1500 to 3600 seconds that ended the call and everything it started. The harness renamed failed calls and a person
re-called them; a model-side safeguard refusal (industrial song 112, three times) was reworded by hand. MG-3656 runs a
pool with bounded jobs, guards and no resend. This feature brings the run control to parity: up to 16 calls at once,
a per-call time limit that ends the whole process tree, and named refusal classes each with its next action.

## Clarifications

### Session 2026-12-17

Autonomous run: each question was resolved with the recommended default (reversible lead decision under the standing
rule) and recorded here.

- Q: How can 16 calls run at once when a typed-in usage reading is valid only until the next send starts? → A: The
  runner asks a usage source for a reading before every send. The typed-in reading (MG-3656) is one source and allows
  one start per reading; the automatic reader (MG-3662) is another and gives a fresh reading for each start. Concurrency
  above one start per reading therefore needs MG-3662; the guard itself is never relaxed.
- Q: What is the wall limit's range and default? → A: `wall_limit_s` in the factory arm, 60..14400 seconds, default 3600
  (the funk run-one.sh value); it is part of the factory arm label.
- Q: What happens to a cell at the wall limit? → A: The call and every process it started are ended; the attempt is
  recorded with class `timeout` and state `uncertain` (the reply may have been billed and is unknown); it is sent again
  only by `factory rerun`.
- Q: Does a model refusal stop the run? → A: No. Class `refused_by_model` holds that cell only; the run goes on. The
  next action is to reword the brief (a recorded brief edit, MG-3653b) and `factory rerun`.
- Q: What counts as malformed? → A: A reply the route cannot read (no result event, broken stream, an empty reply);
  the cell is `failed` and the run goes on.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Many calls at once inside the guard (Priority: P1)

The operator runs a pool with `--jobs 12`. Up to 12 calls run at the same time, and every start still waits for a fresh
usage reading; when the reading says the five-hour use is at or above the pause limit, no new call starts while running
calls finish.

**Why this priority**: Concurrency is the largest parity gap; 200 songs at one call at a time take days.

**Independent Test**: A 12-cell run at jobs 12 with a usage source that gives a fresh reading per start: 12 sends in
flight at the peak; with the source planted at 96% after 4 starts, exactly 4 start and the run pauses.

**Acceptance Scenarios**:

1. **Given** jobs 16 and a fresh reading per start, **When** 20 cells run, **Then** at most 16 are in flight and all 20
   finish.
2. **Given** jobs 17, **When** run, **Then** refused before anything starts.
3. **Given** a reading at 96% (pause limit 95), **When** the next start is checked, **Then** no new call starts, running
   calls finish and are recorded, and the run pauses `cli.usage.five_hour_pause`.

### User Story 2 - A call that runs too long is ended with everything it started (Priority: P1)

**Why this priority**: A hung call held a job slot for an hour in the harness; children left behind use the machine.

**Independent Test**: A fake claude that hangs and starts a child of its own is ended at a 2-second limit; neither
process is left; the attempt is `uncertain` with class `timeout`; a resumed run does not send it again.

**Acceptance Scenarios**:

1. **Given** a call past its wall limit, **When** the limit passes, **Then** the call and its descendants end, the
   attempt is `uncertain`, class `timeout`, and the run continues with other cells.
2. **Given** a timed-out cell, **When** the run resumes, **Then** that cell is not sent; `factory rerun --cell N` makes
   the next attempt.

### User Story 3 - Each refusal has a class and a next action (Priority: P2)

**Why this priority**: The person must know what to do with each failed cell without reading logs.

**Independent Test**: Planted replies of each class give the recorded class, the run effect and the next action in
`factory status`.

**Acceptance Scenarios**:

1. **Given** a model refusal, **Then** class `refused_by_model`, the cell is held, the run goes on, next action "reword
   the brief, then factory rerun --cell N".
2. **Given** a spend, usage-limit or login refusal, **Then** class `spend`, the run stops, next action "wait for the limit
   to reset or raise it, then run again".
3. **Given** a 429, **Then** class `rate_limit`, the run pauses, next action "run again later".
4. **Given** a reply that cannot be read, **Then** class `malformed`, the cell fails, the run goes on, next action
   "factory rerun --cell N".
5. **Given** a timeout, **Then** class `timeout`, the cell is uncertain, next action "factory rerun --cell N".

### Edge Cases

- A call that ends at the limit after its reply was complete is still `timeout` (the end is what was observed).
- A process that ignores the end request: the whole tree is ended forcibly; the attempt record is written regardless.
- Any other failure: class `other`, the cell fails, next action "read the record, then factory rerun --cell N".
- Wall limit outside 60..14400: the arm is refused.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: `--jobs` is 1..16, default 8. The runner asks the run's usage source for a reading before every send on a
  subscription route and applies MG-3656 FR-009 to it; the typed-in reading allows one start per reading, an automatic
  source (MG-3662) one reading per start. A guard pause or stop lets running calls finish and record.
- **FR-002**: The factory arm holds `wall_limit_s` (60..14400, default 3600), part of the label. Each call is ended at
  the limit together with every process it started (on Windows a job object whose last handle closes all members; on
  Linux and macOS its own process group ended as a group).
- **FR-003**: Every attempt record names `class`: `ok`, `refused_by_model`, `spend`, `rate_limit`, `malformed`,
  `timeout` or `other`, and `next_action`, a one-line instruction.
- **FR-004**: Run effects per class: `refused_by_model` holds the cell (state `held`), run goes on; `spend` stops the run;
  `rate_limit` pauses the run; `malformed` and `other` fail the cell, run goes on; `timeout` leaves the cell `uncertain`,
  run goes on. No class causes a resend, a switch or an offline song.
- **FR-005**: `factory status` prints each cell's class and next action; `--json` carries both.
- **FR-006**: Tests use only the fake claude by absolute path and a planted usage source; no model and no connection.

### Key Entities

- **Usage source**: gives the reading before each send (typed-in file today, automatic reader with MG-3662).
- **Refusal class** and **next action** on each attempt record.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: A 12-cell run at jobs 12 with a fresh reading per start reaches 12 calls in flight.
- **SC-002**: With the reading planted at 96% after 4 starts, 0 further calls start.
- **SC-003**: A hung call at a 2-second limit leaves 0 of its processes running within 10 seconds of the limit.
- **SC-004**: Each of the six failure classes is recorded with its run effect and next action on a planted case.
- **SC-005**: A timed-out cell is sent 0 times again without an explicit rerun.

## Assumptions

- MG-3656's runner, records and guards are the base; this feature changes the jobs range, adds the wall limit and the
  classes. MG-3662 supplies the automatic usage source; until it lands only the typed-in source exists in the product.
- The CLI child is started by the existing allowlisted Claude Code invoker (src/qt); no new start site is added.
- Post-step worker limits and priorities (checklist rows 69, 71) belong to the post-step ids (MG-3657).
