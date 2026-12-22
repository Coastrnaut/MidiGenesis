# Feature Specification: The album run's decision log names its run and songs, and its chain verifies (MG-3032)

**Feature Branch**: `feat/r7-g145-album` (group R7-G145; no branch of its own)

**Created**: 2026-12-22

**Status**: Draft

**Input**: User description: "Decision log names album run and song ids and its chain verifies; a planted run where it does not must be rejected."

The words used here: an **album run** is one `studio auto album` run N (MG-768), on branch `auto-album/run-N`, with one
draft branch `auto-album/run-N/<track id>` per album track; its **decision log** is the album session's records of that
run (kinds album_budget, album_track, album_check, album_repair, album_stop and similar), each chained to the one before
by a hash; the **song ids** are the album's track ids.

## Clarifications

### Session 2026-12-22

- Q: Which records count as "track records" in FR-003? → A: The first-pass `album_track` records (one per album track, album order); later repair records name their track too but are not required to follow album order.
- Q: What is the naming check the planted logs must fail? → A: The test's own comparison: the budget record's `split[].track`, the `album_track` records' `track` and `branch`, and the stop record's `run`, `branch` and `track_branches` against run N and the album's track ids; it never reads the hashes.
- Q: How is a planted log made? → A: From a copy of the records read back, changed in memory (stop `run` + 1; one track record's `track` set to another id; one record removed; two track records swapped); the stored log is never written.
- Q: Does "every record checked" mean the whole session log or only this run? → A: The run's records as read for its log run number, in seq order; the chain check runs over those, which is the whole album session log for a run started in a fresh project.
- Q: Is a second run in the same project part of this feature? → A: Yes, briefly: a second run on the same world names run 2 and branches `auto-album/run-2/...` only, read from its own album session (each run opens its own session on its own branch).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - The log tells which run and which songs (Priority: P1)

A person auditing an album run reads its decision log and finds, in it alone, the run number, the run's branch and,
for each song, the song id and its draft branch, in album order; the chain check says the log is intact.

**Why this priority**: an album decision that cannot be tied to its run and songs cannot be audited or replayed.

**Independent Test**: CTest `core.album_order_log`.

**Acceptance Scenarios**:

1. **Given** the clean-4 album run offline, **When** its log is read, **Then** every record belongs to that run, the
   budget record names each track id once in album order, each track record names its track id and branch
   `auto-album/run-N/<id>`, and the stop record names run N, branch `auto-album/run-N` and the track branches in album
   order.
2. **Given** the same log, **When** the chain is checked, **Then** it is intact and every record is checked.

---

### User Story 2 - A log that does not hold is rejected (Priority: P1)

**Independent Test**: planted copies of the log in the same test.

**Acceptance Scenarios**:

1. **Given** the stop record edited to name another run, **When** checked, **Then** the chain breaks at that record and the
   naming check fails.
2. **Given** a track record edited to name another song id, **When** checked, **Then** the chain breaks there and the
   naming check fails.
3. **Given** a record other than the last removed, or two track records swapped, **When** checked, **Then** the chain breaks.

### Edge Cases

- A second album run in the same project has run number 2; its log names only run 2 and `auto-album/run-2/...` branches (Clarifications Q5).
- An album of no tracks is out of scope (it has no songs to name).

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Every record of the run's log MUST carry the run's log run number.
- **FR-002**: The budget record MUST name each album track id exactly once, in album order.
- **FR-003**: Each track record MUST name its track id and its branch `auto-album/run-N/<id>`; track records MUST appear in
  album order for the first pass.
- **FR-004**: The stop record MUST name run N, branch `auto-album/run-N` and the track branches in album order.
- **FR-005**: The chain check MUST report the log intact, with every record checked.
- **FR-006**: The planted logs of User Story 2 MUST be rejected: the chain check breaks at the changed position, and an
  edited name also fails the naming check.
- **FR-007**: No product change, offline, 0 USD; album checks advise and never reorder or change songs.

### Key Entities

- **Album run log**: ordered records (seq, run, kind, evaluation, previous hash, hash).
- **Naming check**: the test's comparison of the log's names with the run and the album's track ids.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 4 of 4 track ids named in the budget, track and stop records, in album order.
- **SC-002**: The chain of the real log is intact (all records checked).
- **SC-003**: 4 of 4 planted logs rejected.

## Assumptions

- The clean-4 brief (tests/r6/autonomy/album/albums/clean-4.json), offline provider, stop rule max_iterations 2, the
  memory workspace of the MG-768 album tests.
- Test: `core.album_order_log`.
