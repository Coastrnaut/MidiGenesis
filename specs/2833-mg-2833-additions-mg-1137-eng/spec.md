# Feature Specification: Reload an album run's log by its persisted run id (MG-2833, additions to MG-1137)

**Feature Branch**: `feat/r7-g144-album` (slot 1)

**Created**: 2026-12-22

**Status**: Draft

**Input**: User description: "MG-2833, rule-8 addition to the passed MG-1137 (`studio auto log --album-run N`). AC-1: reload
by the persisted run id via the CLI and compare log events; album loop success alone does not exercise reopening."

The words used here: the **album run id** is N of the branch `auto-album/run-N` that `studio auto album` stores; the
**decision log** is what `studio auto log --album-run N` prints (records, each with a step kind, and the hash chain); a
**reopened project** is a copy of the project folder opened by a new process.

## Clarifications

### Session 2026-12-22

- Q: If the album record lists more than one run place, which one is used? → A: The test makes exactly one album run, so
  the record must list exactly one place of kind run; more than one is a failure.
- Q: Does the original project's later read happen after the copy was read? → A: Yes; the original is read last, so the
  copy's reads cannot have changed what the original shows.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Find the run in what was saved and read its log again (Priority: P1)

A musician runs `studio auto album`, closes the session and later finds the album run in the project itself: `studio
album record` lists a place of kind run named `auto-album/run-N`, and `studio branch list` shows that branch. With that N
they run `studio auto log --album-run N` on the reopened project and get the same decision log as the one read right
after the run.

**Why this priority**: AC-1, reload by the persisted id and compare the log events.

**Independent Test**: CTest `cli.auto_log_album_reload`.

**Acceptance Scenarios**:

1. **Given** an offline clean-4 album run, **When** the album record and branch list are read, **Then** both name
   `auto-album/run-N` and N is taken from them.
2. **Given** N from the record, **When** `auto log --album-run N` runs on a copy of the project folder and on the
   original, **Then** each exits 0 with its chain intact and its records equal the first read's records text, and the
   sequence of step kinds is the same.
3. **Given** N, **When** `auto album-status --album-run N` runs on the copy, **Then** it names the same album id as the
   album record.

### Edge Cases

- A run id that no stored branch carries (N + 1) is refused on the reopened project with exit 5 orch.auto.run_unknown.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The test MUST run every command as a separate process against the real studio binary, offline, with no
  provider and no spend.
- **FR-002**: It MUST take the album run id from the persisted album record (place kind run) and check that the branch
  list carries the same branch; the run's printed result is used only to confirm it.
- **FR-003**: It MUST assert that `auto log --album-run N` on a copy of the project folder and on the original exits 0,
  has its chain intact, and gives records text identical to the read made right after the run, with the same step-kind
  sequence (at least one album_check and exactly one album_stop).
- **FR-004**: It MUST assert `auto album-status --album-run N` on the copy names the album id of the album record.
- **FR-005**: It MUST assert N + 1 is refused on the copy with exit 5 orch.auto.run_unknown.
- **FR-006**: No product code or existing golden changes.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: The run id found in the record equals the run's printed id.
- **SC-002**: 3 of 3 log reads (right after, reopened copy, original later) give identical records.
- **SC-003**: The unknown run id is refused with the named exit code.

## Assumptions

- Inputs are MG-1137's: main-01 imported, clean-4 album brief, offline provider, seed 1, fixed clock, two iterations.
- "Records text" is the JSON text of `result.records`.
