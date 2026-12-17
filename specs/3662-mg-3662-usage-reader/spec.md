# Feature Specification: Automatic usage reader for the Claude Code route

**Feature Branch**: `feat/mg-3660-factory-route`
**Feature ID**: MG-3662
**Created**: 2026-12-17
**Status**: Draft
**Input**: Ledger MG-3662 (owner decisions 194/195 and 200; factory parity checklist rows 64, 76, 79, 159, 176).

## Background

The Claude Code route (MG-3588) may send only with a fresh usage reading: it pauses at the configured 5-hour limit and
stops at 79% of the week. Today a person enters the reading by hand every 10 minutes, so an unattended run of many songs
cannot keep going. The hand-run factory read the figures every 5 minutes from Claude Code's own usage report. This
feature makes the app take the same reading by itself, record it, and pause with a named reason when a reading fails.

## Clarifications

### Session 2026-12-17

- Q: Is the raw text of the usage report kept? → A: No. Only the two figures (or the failure code and reason) are
  recorded; the report text is discarded, since it may carry account details.
- Q: Can the person still enter a reading by hand? → A: Yes. A hand reading stays allowed (source "entered"); the
  newest valid reading of either kind is the one the guard uses.
- Q: Does a failed reading clear a weekly stop? → A: No. A stop set at 79% of the week stays until a valid reading
  below 79%, as the MG-3588 guard already rules; a failure never clears it.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Readings taken automatically (Priority: P1)

The person runs songs through Claude Code. Before a send whose last reading is older than 10 minutes, and every 5
minutes while a run is going, the app asks Claude Code for its usage report and gives the 5-hour and weekly figures to
the send guard. The person no longer types figures.

**Why this priority**: an unattended run is impossible without it.

**Independent Test**: a fake Claude Code prints "Current session: 40%" and "Current week (all models): 50%"; the reader
returns 40 and 50 with its source and time, and the guard allows a send.

**Acceptance Scenarios**:

1. **Given** the fake prints session 40% and week 50%, **When** a reading is taken, **Then** the reading is 40 / 50,
   source "claude /usage", time now, and the guard allows a send.
2. **Given** the fake prints week 79%, **When** a reading is taken, **Then** the guard stops the session
   (cli.usage.weekly_stop) and nothing is sent.
3. **Given** the fake prints session 96% with the pause limit 95%, **When** a reading is taken, **Then** sends pause
   (cli.usage.five_hour_pause).

---

### User Story 2 - A failed reading pauses with a named reason (Priority: P1)

When the report cannot be read (program missing, no answer within 90 seconds, non-zero exit, figures missing or outside
0..100), sends pause with `cli.usage.reader_failed` and a plain reason. Nothing is guessed and nothing is sent until a
later reading succeeds.

**Independent Test**: the fake prints a malformed reply; the reader fails with `cli.usage.reader_failed`, the guard
sees no reading and refuses the send.

**Acceptance Scenarios**:

1. **Given** a malformed reply, **When** a reading is taken, **Then** the result is `cli.usage.reader_failed` naming
   "the figures were not found", and the send is refused.
2. **Given** the program is missing or exits non-zero or times out, **Then** the same code with that reason.
3. **Given** an API-key variable is set in the environment, **Then** the reader refuses before starting the program
   (`cli.usage.api_key_set`) and nothing runs.

---

### User Story 3 - Every reading is recorded (Priority: P2)

Each reading, successful or failed, is appended to the route's usage log with the time, both figures (or the failure
code and reason), the source and, when a run gives it, the number of songs delivered so far.

**Independent Test**: two readings and one failure give three log lines in order, each with time and source.

### Edge Cases

- The report has other lines or a different order: only the two named lines count; extra text is ignored.
- A figure like "41.5%" is read as 41.5; "141%" or "-3%" is out of range and fails.
- Only one of the two lines is present: fails (both are needed by the guard).
- The log cannot be written: the reading still goes to the guard and the failure to record is shown; the run pauses
  (a run must not continue without its record).
- The person closes the send preview while a reading is running: the reading finishes or reaches its 90-second limit
  (it is never left running), its line is logged, and nothing is sent.
- The studio is reopened: no reading is taken until the person clicks Send or starts a run.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The reader MUST take the 5-hour and weekly figures only from Claude Code's own usage report command, run
  with the route's isolation settings (project and local setting sources only, hooks disabled, no tools, strict MCP
  configuration, no session persistence, never the bare mode), and never from stored credentials or private files.
- **FR-002**: The reader MUST refuse to start when any API-key variable is set (`cli.usage.api_key_set`).
- **FR-003**: The reader MUST read the lines "Current session: N%" and "Current week (all models): N%"; both are
  required and each must be within 0..100.
- **FR-004**: Any failure (program missing, 90-second time limit, non-zero exit, a figure missing or out of range) MUST
  give `cli.usage.reader_failed` with a plain reason, and the guard MUST then refuse sends until a later valid reading.
- **FR-005**: A valid reading MUST go to the MG-3588 guard unchanged (its pause at the 5-hour limit and its stop at 79%
  of the week apply as they are) with source "claude /usage" and the reading time.
- **FR-006**: Each reading and each failure MUST be appended to the route's usage log with time, figures or code and
  reason, source, and the delivered count when given.
- **FR-007**: Readings MUST be taken only after a person's action: at Send when the last reading is older than 600
  seconds, and every 5 minutes while a run the person started is going. Never on reopen or at start-up.
- **FR-009**: Only the figures, or the failure code and reason, MUST be kept; the report text itself MUST NOT be
  stored or logged.
- **FR-011**: A reading in progress MUST end within its 90-second limit (the program is stopped at the limit); it is
  never left running, and closing the window never sends.
- **FR-010**: A reading entered by hand MUST stay allowed; the guard MUST use the newest valid reading of either source.
- **FR-008**: Tests MUST use a fake Claude Code program that prints planted reports; no real program runs in tests.

### Key Entities

- **Usage reading**: 5-hour percent, weekly percent, time, source (the guard's existing reading).
- **Reader failure**: code, reason, time.
- **Usage log line**: time, kind (reading | failure), figures or code and reason, source, delivered count.

## Success Criteria *(mandatory)*

- **SC-001**: With planted reports, 100% of valid reports give the planted figures and 100% of malformed reports give
  `cli.usage.reader_failed`; none is guessed.
- **SC-002**: A planted weekly 79% stops sends and a planted 5-hour figure at the pause limit pauses them, with 0 sends.
- **SC-003**: Every reading attempt leaves exactly one log line.
- **SC-004**: A run of any length needs no figure typed by a person.

## Assumptions

- The report format is the one the hand-run factory read on 2026-12-13 (two named lines with whole or decimal percents).
- The 90-second limit matches the hand-run guard.
- The runner (MG-3656) is not built yet; the reader is a self-contained part the studio's send path and the later runner
  both call. The 5-minute schedule is exercised by the runner when it lands; here the reader exposes it and the studio
  uses the at-Send reading.
- The usage log lives in the route's own folder (beside its call records).
