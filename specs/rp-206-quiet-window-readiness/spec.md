# Feature Specification: Quiet-window readiness check (RP-206, CR-23)

**Feature Directory**: `specs/rp-206-quiet-window-readiness`
**Created**: 2026-12-10
**Status**: Draft
**Input**: Research ledger RP-206 (bound 2026-12-10 from alloc-research.md; owner 18:05 EST "Draft and bind tonight";
steer.md 844e3741f §2 "Quiet window" and §10 "Lanes" row; closure register CR-23 at 93335f23b: "marker logged 'paused'
by every driver", before the quiet window, blocks "quiet window start"). Description block:
`docs/lab/research-review-audit/agents-1210b/b147-specify-inputs.md` (RP-206). Engineering backlog item B8
(alloc-research.md): PAUSE marker in every driver, lead-owned wrappers outside the repository.

## Context

E06, E29, E41, E46 and E49 run in one quiet window with nothing else on the machine (CLAUDE.md freeze transition;
steer.md §2). Every paid and offline driver must check a PAUSE marker at its boundaries and log that it paused, and
every lane must have logged "paused" before the window starts. The lead owns the drivers and wrappers
(`C:/GIT/MidiGenesis-tmp/`, outside the repository) and the CR-23 marker work (`cr23-pause-README.md`, `pause-lib.sh`,
`*.pause.sh`, `pause-test.sh` 30/0). b148 A2-3 found that `offline-run.sh`, `offline-run2.sh`, `offline-run3.sh` and
`o-run.sh` do not reference PAUSE.

This feature is research's readiness check: a per-driver static table now (marker path, check position, log wording,
from reading the driver text only), and a per-lane "paused" table filled at window time from the lead's reports. It
does not implement markers, set markers, run entries or read run results.

## Clarifications

### Session 2026-12-10

Autonomous run: each question resolved with the recommended default (reversible research decision).

- Q: Which driver list does the static check use before the lead sends the lane-to-wrapper list? → A: A research
  candidate list from the CR-23 README, b148 A2-3 and the driver files, marked "candidate, lead to confirm"; the static
  check counts as done only after the lead confirms or corrects the list.
- Q: Must the log line contain the literal word "paused"? → A: No. Each driver family's own pause wording is accepted
  as listed in the record (FR-005); the lead is asked to unify the wording, and a line that matches no listed wording
  does not count.
- Q: Which lanes and drivers need a row in the window table? → A: Every lane and driver the lead reports as running,
  queued or able to start before the window ends; a lane that has ended gives its ENDED reference instead.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Static readiness of every driver (Priority: P1)

**Why this priority**: a driver without a marker check can send or compute during the window.

**Independent Test**: For each driver in the lead's lane-to-wrapper list, the table gives sha256, whether it checks a
marker, which marker path, where, and the exact log wording, each re-checkable with one grep.

**Acceptance Scenarios**:

1. **Given** the lead's list, **When** the table is written, **Then** every listed driver has a row; drivers found by
   research but not listed are added as "not on the lead's list".
2. **Given** a driver without any marker reference, **Then** its row says "no marker check" and a handoff item asks the
   lead to add one or to confirm the driver will not run in or across the window.
3. **Given** drivers with different marker paths or log wording, **Then** the table lists the marker set the lead must
   create for the window and the wording research will accept as "paused".

### User Story 2 - Window start record (Priority: P1)

**Why this priority**: the window may start only after the last "paused" line and with no build or gate running.

**Independent Test**: The record has one cited "paused" line per active lane and driver (quoted by the lead), a start
time later than the last of them, and the lead's statement of 0 builds, gates and tokens in the window.

**Acceptance Scenarios**:

1. **Given** the lead reports each lane's "paused" line, **When** research fills the record, **Then** the window start
   time is after the latest line.
2. **Given** a lane with no "paused" line, **Then** the record says "not ready" and names it.
3. **Given** the window ends, **When** the lead reports the process log for the window, **Then** the record states the
   count of builds, gates and token holds in the window (acceptance 0).

### Edge Cases

- A lane has ended before the window: its row says "ended" with the lead's ENDED reference instead of "paused".
- A driver pauses only between rows: a row in flight at marker time finishes first; the "paused" line comes after it,
  and the window start waits for it.
- Key-switch continuations are not gated (README): the paused line comes after the continuation.
- The offline drivers run CPU work, not sends: they still count as "something else on the machine" and need a marker
  check or an end before the window.
- The runner of E06/E29/E41/E46/E49 itself is the one process allowed in the window and is not gated by the markers;
  its row says "window runner" and it is not counted as "something else".
- Watchdogs, chains and autocommit scripts (for example `lane-watchdog.sh`, `out-autocommit.sh`) are listed too; the
  lead states whether each stops, pauses or is harmless (no CPU-heavy work) in the window.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: One research file MUST hold the check: `docs/lab/research-review-audit/lanes/quiet-window-readiness.md`.
- **FR-002**: The static table MUST list each driver (candidate list until the lead confirms it) with path, sha256, mtime (EST), marker path(s) it checks, check
  position and log wording, from the driver text only.
- **FR-003**: The table MUST mark which drivers have no marker check and list them in a handoff note.
- **FR-004**: The record MUST state the marker set the lead must create for the window (every distinct marker path).
- **FR-005**: The record MUST define what counts as a "paused" line per driver family (the exact wording each driver
  logs), since the wording differs; a line matching no listed wording does not count.
- **FR-006**: The window table MUST have one row per lane and driver the lead reports as running, queued or able to
  start before the window ends, with the "paused" line (or ENDED reference) quoted
  by the lead, its time, and a verdict.
- **FR-007**: The window start time MUST be recorded only when every row is "paused" or "ended", and it MUST be later
  than the latest of them.
- **FR-008**: The record MUST state builds, gates and token holds in the window from the lead's process log (acceptance
  0).
- **FR-011**: The record MUST state the window end time and the resume time (markers removed by the lead), both from
  the lead's report, so the builds/gates count covers exactly the window.
- **FR-009**: Outcome-blind: no run folder, index, cells file, run-log result field, rulings-2026-12-10.md or holdout
  path (every find or grep prunes it); no marker is created or removed by research; no build, binary, token, ctest,
  send or driver run.
- **FR-010**: Lead-owned changes go to `specs/rp-206-quiet-window-readiness/handoff.md`.

### Key Entities

- **Driver row**: path, sha256, mtime, markers, position, log wording, verdict.
- **Lane row**: lane, driver, "paused" line or ENDED reference (lead-quoted), time, verdict.
- **Window record**: start time, marker set, builds/gates/tokens count, overall ready / not ready.

## Success Criteria *(mandatory)*

- **SC-001**: 100% of drivers on the lead's list (and any found by research) have a static row.
- **SC-002**: 100% of active lanes and drivers have a cited "paused" or "ended" line before the start time.
- **SC-003**: The start time is later than the latest paused line.
- **SC-004**: 0 builds, gates or token holds in the window.

## Assumptions

- The lead's lane-to-wrapper list does not exist yet (b148 A2-3 asked for it); research drafts a candidate list from the
  README and the driver files and marks it "candidate, lead to confirm".
- Reading driver script text is not reading run output.
- Times EST.
