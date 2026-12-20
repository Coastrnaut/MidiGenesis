# Feature Specification: An append-only attempt ledger the driver writes itself

**Feature Branch**: `feat/g005-runner` (ledger id MG-2092)

**Created**: 2026-12-19

**Status**: Draft

**Input**: User description: "MG-2092 AC-1: append attempt attempt ledger: driver writes every attempt automatically. Test
backlog.cap_0488.ac01_append_attempt_attempt_ledger [fail: second attempt overwrites the first ledger line]"

## Background

During a paid stage the per-stage attempt ledger was kept by hand and stopped part way: later attempts existed only in
the room log (research finding R-IDEA-44308). A lane that hits a spend refusal on its last key reruns the refused cell as
attempt 2 through the experiment runner's `lane-switch announce` step (MG-1220), but that step records the switch only in
the lane log and the attempt-2 specification; it writes no attempt ledger. Nothing in the runner keeps one ledger line per
attempt, and nothing stops a later write from replacing an earlier attempt's line.

## Clarifications

### Session 2026-12-19

Autonomous defaults (reversible decisions; nobody was asked).

- Q: What is the "attempt ledger"? → A: One file per stage run folder, `<run dir>/attempts-ledger.jsonl`: one JSON line per
  attempt event (stage, cell, attempt number, status, time). Lines are only ever added at the end.
- Q: Which "driver" writes it automatically? → A: The runner's driver steps: `lane-switch announce` appends the refused
  attempt 1 (when it is not already there) and the announced attempt 2 itself, in the same step that writes the attempt-2
  specification; the lane driver records every other attempt through `mg_evidence attempt-ledger append`. A driver never
  edits the file by hand.
- Q: What if the existing ledger is damaged (a line that is not a JSON object, or no final newline)? → A: Refused with
  nothing written; the ledger is never repaired or rewritten by the runner.
- Q: Can the same (cell, attempt, status) be written twice? → A: No: a repeat of the same cell, attempt and status is
  refused (`evidence.attempt_ledger.duplicate`); a new status for the same attempt (started, then finished) is a new line.
- Q: Why not the existing name `attempts.jsonl`? → A: That name belongs to the run journal of `mg_evidence run` and `kit
  run`, whose format is fixed; the stage ledger is a separate file so neither changes.
- Q: What may the free-text note hold? → A: At most 500 characters of one line; a note that looks like a secret (the
  runner's general secret-like argument check) is refused by that check (`evidence.validation.secret_like`, exit 5) before
  anything is read or written, so no key ever lands in the ledger.
- Q: Which backend values are allowed? → A: api, cli or none (default none).
- Q: Which exit codes? → A: 0 written or listed, 2 usage, 3 unreadable or unwritable file, 5 secret-like argument,
  7 refused (damaged, duplicate, order) with nothing written.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - The second attempt never replaces the first (Priority: P1)

A lane driver records attempt 1 of a cell in the stage's attempt ledger. Attempt 1 is refused on the lane's last key and
the driver runs the announced switch, which makes attempt 2. Afterwards the ledger still begins with attempt 1's line,
byte for byte, and attempt 2's line follows it.

**Why this priority**: it is the acceptance criterion.

**Independent Test**: CTest `backlog.cap_0488.ac01_append_attempt_attempt_ledger`.

**Acceptance Scenarios**:

1. **Given** a planted stage run folder whose ledger holds attempt 1 of a cell (written with `attempt-ledger append`),
   **When** the announced switch runs for that cell, **Then** the ledger's earlier bytes are unchanged and exactly one new
   line follows for attempt 2 (status `announced`, backend cli).
2. **Given** a planted run folder with no ledger yet, **When** the announced switch runs, **Then** the driver step writes the
   refused attempt 1 line and the attempt 2 line itself, in that order.
3. **Given** a ledger with two attempts, **When** a third event is appended, **Then** the first two lines are unchanged and
   `attempt-ledger list` returns three events in order.

---

### User Story 2 - A damaged or repeated write is refused (Priority: P2)

**Acceptance Scenarios**:

1. **Given** a ledger whose last line has no newline (a torn write), **When** anything is appended, **Then** it is refused
   (`evidence.attempt_ledger.damaged`) and the file is unchanged.
2. **Given** a ledger holding attempt 1 `started` of a cell, **When** the same cell, attempt and status is appended again,
   **Then** it is refused (`evidence.attempt_ledger.duplicate`) and the file is unchanged.
3. **Given** a refused `lane-switch announce` (any of its existing refusals), **Then** no ledger is written (a refusal
   writes nothing, unchanged).

### Edge Cases

- An attempt number below 1 or above 99, an empty stage or cell (or a stage over 120 or a cell over 200 characters),
  or a status outside the allowed list: usage error, nothing written.
- A run folder that does not exist: exit 3, nothing created (the ledger never creates folders).
- Attempt numbers of a cell never go backwards: appending attempt 1 after an attempt-2 line of that cell exists is refused
  as `evidence.attempt_ledger.order`.
- The ledger lives in the run folder named on the command line; no other file is read or written.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: `mg_evidence attempt-ledger append --run-dir DIR --stage S --cell C --attempt N --status STATUS [--backend B]
  [--note TEXT] [--now UTC]` MUST add exactly one line to `DIR/attempts-ledger.jsonl` (schema `mg.evidence.attempt/1`,
  fields schema, stage, cell, attempt, status, backend, note, utc) and never change an earlier byte.
- **FR-002**: Allowed statuses: started, ok, failed, spend_refusal, rate_limit, announced, not_run.
- **FR-003**: Before writing, the existing file MUST read back as LF-terminated lines that are each a JSON object of that
  schema; otherwise `evidence.attempt_ledger.damaged`, nothing written.
- **FR-004**: A repeated (cell, attempt, status) MUST be refused as `evidence.attempt_ledger.duplicate`; an attempt number lower
  than one already written for the same cell MUST be refused as `evidence.attempt_ledger.order`.
- **FR-005**: `lane-switch announce`, when it succeeds, MUST append to `<run dir>/attempts-ledger.jsonl` (stage = lane)
  the refused attempt 1 (status spend_refusal, backend api) unless the ledger already has an attempt-1 line for the cell,
  then attempt 2 (status announced, backend cli); its ledger check runs before any of its writes, so a damaged ledger
  refuses the whole step with nothing written.
- **FR-006**: `mg_evidence attempt-ledger list --run-dir DIR` MUST return every event in file order and refuse a damaged
  ledger.
- **FR-007**: No network, provider, key or credential is read or used.

### Key Entities

- **Attempt ledger**: `attempts-ledger.jsonl` in a stage run folder, append-only.
- **Attempt event**: one line: stage, cell, attempt, status, backend, note, utc.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: After the planted switch, the ledger's first line is byte-identical to the attempt-1 line written before it
  (1 of 1), and attempt 2 follows.
- **SC-002**: Each planted refusal (damaged, duplicate, order) leaves the ledger byte-identical (3 of 3).
- **SC-003**: Without a prior ledger, the switch step alone writes both attempts (2 lines).

## Assumptions

- The external lane driver calls `attempt-ledger append` for its own attempts; this feature ships the command and makes the
  runner's own driver step use it, it does not change any recorded stage.
- Times are UTC text as given by `--now` or the clock.
