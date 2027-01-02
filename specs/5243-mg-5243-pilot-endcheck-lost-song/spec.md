# Feature Specification: The end check finds a lost song behind a pilot that isn't released

**Feature Branch**: `feat/small-s2-cost-consent`

**Created**: 2027-01-01

**Status**: Draft

**Input**: MG-5243: "The factory endcheck of an unreleased pilot doesn't pass a song that was started and is gone." The check counted such a song as "not run yet" and passed, although the event log names its start and it may have been paid.

## Clarifications

### Session 2027-01-01

Answered by the building agent with the default that is easiest to change back; no person was asked.

- Q: How is the song named? → A: With a code of its own, `attempts.lost_maybe_paid`, and it is counted as uncertain.
- Q: Does a start count that was taken back because nothing was started (MG-4858)? → A: No.
- Q: Songs outside the pilot rule? → A: Unchanged. A missing one already fails the check.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A lost song is found (Priority: P1)

A person checks a finished pilot before its release. A song that had been started is gone from the folder. The check says so.

**Why this priority**: the song may have been paid.

**Independent Test**: remove a started song's folder from a checked batch and turn the batch into a pilot without a release.

**Acceptance Scenarios**:

1. **Given** the event log names a start of a song behind the pilot and its folder is gone, **When** the check runs, **Then** it fails and names the song as lost and maybe paid, with its status row, without the row and without the status file.
2. **Given** a song behind the pilot that never started, **When** the check runs, **Then** it counts as not run because of the pilot and the check passes.

### Edge Cases

- A start without its end: named as lost, and as today also as a start without an end.
- No event log: as today, the check fails when any song was sent. A song of which nothing is left can't be named then.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: A song behind a pilot that isn't released, without any folder, whose start stands in the event log and wasn't taken back, MUST fail the check and be named as lost and maybe paid.
- **FR-002**: It MUST be counted as uncertain, not as "not run because of the pilot".
- **FR-003**: A song that never started MUST count as today and MUST NOT fail the check.
- **FR-004**: The check still MUST write nothing into the batch.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: All four tested ways to lose a started song fail the check; both ways of never having started pass.

## Assumptions

- The event log is written before a song is sent (MG-4833).
