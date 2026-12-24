# Feature Specification: After a restart, a factory cell whose reply file is gone is shown incomplete, and nothing is resent (MG-3386)

**Feature Branch**: `feat/spec-ahead-9` (spec ahead; no implementation on this branch)
**Created**: 2026-12-22
**Status**: Draft
**Input**: Ledger MG-3386, full-review group DRAFT-08d (owner decision 297, group R7-G099): "Restart recognises
incomplete and completed takes" (CX004-0004, CX014-0045, CX015-0114, CX016-0058, CX016-0227; drafts-002.md).

## Background: what exists on main

- The song factory runner keeps one folder per run. Each cell's attempts are folders with a `record.json`; a reply is
  saved as `reply.txt`, and the record holds its sha256 (`reply_sha256`).
- When the runner is started again on a folder, it sends only cells that have no attempt yet. An attempt left
  `sending` (the runner stopped during the call) is read as `uncertain` and is never resent; only `factory rerun
  --cell N` makes a new attempt (MG-3669, MG-3675). AC-2 therefore already holds on main
  (src/ai/factory/factory_run.cpp, the work list, and `core.factory_run`); this feature adds the incomplete case to
  its test.
- What is missing: a record that says `replied` (or `held`) is shown as finished even when its `reply.txt` was
  deleted or changed, and the end-of-run count of open cells does not count it. The take history of posted songs
  (MG-3031, `factory takes`) already reports a missing song file; it does not look at replies.

## Clarifications

### Session 2026-12-22

Autonomous run; each answer is the recorded default (reversible lead-level choice, spec ahead).

- Q: What does a run with incomplete cells end with? → A: as for other open cells: state `incomplete`, code
  `factory.uncertain`, exit 3; the message is "N cells are pending, uncertain, refused, failed or incomplete; rerun them
  only with `factory rerun`" (refused counts since MG-4047).
- Q: Is the reply's sha256 checked on every status read, or only its presence? → A: both on every read; replies are
  small text files, and a changed file must not pass as complete.
- Q: Does a cell a live runner is sending now change? → A: no; it has no reply yet and stays `live` (MG-3772).

### Session 2026-12-23

Independent reader's repairs (reader acc0, 2026-12-23), recorded as answers of this autonomous run.

- Q: Which end message does a run with open cells give, now that refused cells count as open too? → A: "N cells are
  pending, uncertain, refused, failed or incomplete; rerun them only with `factory rerun`"; US2 AS1 names it.
- Q: Why are both stories P1? → A: a cell shown finished without its reply hides a lost song while the run reports
  done (US1); a restart that sends again pays twice for a request whose fate is unknown (US2).
- Q: Do the parity counts (`factory parity`) change? → A: no; they read the records, not the files, and keep their
  output. Showing incomplete cells there is a later item if wanted.
- Q: Which readers show the new state? → A: every reader of the shared cell states: `factory status`, the cells
  list, the watch (which lists `incomplete` among the cells that need a person) and the studio's factory page (which
  shows the state and code it reads, with no change of its own). Parity counts stay as they are (Q4).

## Which source ask each criterion stands for

| AC | Source ask | What it adds | Covered by |
|----|-----------|--------------|------------|
| AC-1 | CX004-0004, CX015-0114, CX016-0058 | A result row whose output file is absent is incomplete. | US1 |
| AC-2 | CX014-0045, CX016-0227 | Reopening never resends an uncertain request. | US2 |

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A missing reply is shown incomplete (Priority: P1)

**Why this priority**: a cell shown finished without its reply hides a lost song, and the run reports done.

**Independent Test**: a run folder made with the scripted mock route; cell 1 replied; its `reply.txt` is deleted.
`factory status` (and the cells list) shows cell 1 as `incomplete` with code `factory.reply_missing` and the advice
"the reply file is missing; factory rerun --cell 1 makes a new attempt"; the run is not `done`. Planted fault
"completed": a status that still says `replied` fails the test.

**Acceptance Scenarios**:

1. **Given** a replied cell whose reply file is deleted, **When** the status is read, **Then** the cell is
   `incomplete` (`factory.reply_missing`) and counts as open.
2. **Given** a replied cell whose reply file was changed, **When** the status is read, **Then** the cell is
   `incomplete` with `factory.reply_differs`.
3. **Given** a replied cell whose reply file is present and matches, **When** the status is read, **Then** it stays
   `replied` (completed).

---

### User Story 2 - Reopening sends nothing (Priority: P1)

**Why this priority**: a restart that sends an open cell again may pay twice for a request whose fate is unknown; only
a person's `factory rerun` makes a new attempt.

**Independent Test**: the same folder with one `uncertain` cell (attempt left sending), one `incomplete` cell and
one completed cell; the runner is started again on the folder with the scripted mock. The mock counts zero sends,
the three cells keep their attempt numbers, and the run ends `incomplete` naming the two open cells. Planted fault
"resend": a run that sends any of them fails the test.

**Acceptance Scenarios**:

1. **Given** the reopened folder, **When** `factory run` starts again, **Then** no send happens for uncertain,
   incomplete or completed cells; the run result gives the message "N cells are pending, uncertain, refused, failed or
   incomplete; rerun them only with `factory rerun`" with N the count of open cells, and the status of each open cell
   names `factory rerun --cell N`.

### Edge Cases

- A held record (seam unresolved) with its reply file missing: `incomplete` as well; `held` is shown only when the
  file is there.
- A record with no `reply_sha256` (a failed or refused reply): unchanged; it never had a reply file.
- `joined.txt` missing while `reply.txt` is present: unchanged (the joined text is derived and can be made again).
- A file that cannot be read: `incomplete` with `factory.reply_differs` and the read error in the advice.
- Status never changes or deletes any file in the run folder.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: A cell whose last attempt is `replied` or `held` and whose record has `reply_sha256` MUST be shown
  `incomplete` when that attempt's `reply.txt` is absent (`factory.reply_missing`) or its sha256 differs
  (`factory.reply_differs`). The check comes after the existing rules (no attempt, sending or uncertain, live runner,
  recovery file), so a cell gets exactly one state.
- **FR-002**: An `incomplete` cell MUST count as open at the end of a run and in the status, so the run is not `done`
  (state `incomplete`, code `factory.uncertain`, exit 3, Clarifications Q1).
- **FR-003**: The advice of an incomplete cell MUST be "the reply file is missing; factory rerun --cell N makes a new
  attempt" (or "the reply file was changed; factory rerun --cell N makes a new attempt"); nothing is resent
  automatically.
- **FR-004**: Starting the runner again on a folder MUST send nothing for a cell that already has an attempt
  (unchanged on main; now also tested with an incomplete cell).
- **FR-005**: Reading the status MUST NOT write, move or delete any file.
- **FR-006**: Folders whose reply files are all present give byte-identical status output to today's.

### Key Entities

- **Cell state**: adds `incomplete` to pending, sending (uncertain), replied, held, refused, failed.

## Success Criteria *(mandatory)*

- **SC-001**: The deleted-reply fixture shows `incomplete` and the run is not done; the fault "completed" fails.
- **SC-002**: The reopened folder gives zero sends; the fault "resend" fails.
- **SC-003**: Existing factory run, cells and take-history tests pass unchanged.

## Assumptions

- Offline: the scripted mock route only; no program, model or connection.
- Posted song files (`song.mid`) stay with MG-3031's take history; this feature covers replies only.
