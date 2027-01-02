# Feature Specification: The end check finds a lost song behind a pilot that isn't released

**Feature Branch**: `feat/small-s2-cost-consent`

**Created**: 2027-01-01

**Status**: Draft (the code was written before this revision of the spec)

**Input**: MG-5243: "The factory endcheck of an unreleased pilot doesn't pass a song that was started and is gone." The check counted such a song as "not run yet" and passed, although the event log names its start and it may have been paid. Acceptance: AC-1, such a song fails the check and is named as possibly paid; AC-2, a song that never started still counts as not run because of the pilot; AC-3, a planted fault that counts it as not run turns the test red.

## Clarifications

### Session 2027-01-01

Four questions. Answered with the default that is easiest to change back; no person was asked.

- Q: How is the song named? → A: With a finding of its own, `attempts.lost_maybe_paid`, and it is counted as uncertain. The older "missing" wouldn't say that money may be involved.
- Q: Does a start count that was taken back because nothing was sent (MG-4858)? → A: No.
- Q: Songs outside the pilot rule? → A: Unchanged. A missing one already fails the check.
- Q: A song was started several times and all its folders are gone: one finding or several? → A: One, with the first start that still counts. The song is what a person has to look for.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A lost song is found (Priority: P1)

A batch first makes a few pilot songs; the rest waits until a person releases it. A person checks the batch before the release. A song that had been started is gone from the folder. The check says so.

**Why this priority**: the song may have been paid. A check that passes would let the person release a batch whose count of paid songs is wrong.

**Independent Test**: remove a started song's folder from a checked batch and turn the batch into a pilot without a release.

**Acceptance Scenarios**:

1. **Given** the event log names a start of a song behind the pilot and its folder is gone, **When** the check runs, **Then** it fails and names the song as lost and maybe paid. This holds with its row in the status table, without the row and without the whole table.
2. **Given** a song behind the pilot that never started, **When** the check runs, **Then** it counts as not run because of the pilot and the check passes.
3. **Given** a song behind the pilot whose start was taken back because nothing was sent, **When** the check runs, **Then** it counts as never started.

### Edge Cases

- A start without its end: named as lost, and as before also as a start without an end.
- No event log: as before, the check fails when any song still has a trace of being sent. A song of which nothing at all is left can't be named then.
- The same song was started more than once and everything is gone: it is named once, with its first start that wasn't taken back.
- The batch is released, or the song belongs to the pilot itself: as before, the missing song fails the check as missing.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: A song behind a pilot that isn't released, without any folder, whose start stands in the event log and wasn't taken back, MUST fail the check and be named as lost and maybe paid.
- **FR-002**: It MUST be counted as uncertain, not as "not run because of the pilot".
- **FR-003**: A song that never started MUST count as before and MUST NOT fail the check.
- **FR-004**: The check MUST still write nothing into the batch and send nothing.
- **FR-005**: The handbook MUST name the new finding and say that the song may have been paid.

### Key Entities

- **Event log**: one line for each start and each end of a song, written by the run.
- **Pilot**: the first songs of a batch; the others wait for the person's release.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: All four tested ways to lose a started song (with its row, without the row, without the table, its start alone) fail the check.
- **SC-002**: Both tested ways of never having started (no start; a start taken back) pass.

## Assumptions

- The event log is written before a song is sent (MG-4833).
- A start that was taken back is marked in the log by its end with the reason (MG-4858).
- Songs outside the pilot rule aren't part of this feature: a missing one already fails the check.
