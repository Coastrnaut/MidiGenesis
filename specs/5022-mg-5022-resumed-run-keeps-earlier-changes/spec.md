# Feature Specification: A resumed run keeps the earlier changes

**Feature Branch**: `feat/mg-4319-4448-no-answer-lost`

**Created**: 2026-12-26

**Status**: Draft

**Input**: MG-5022, acceptance: "When a resumed run ends before every role was reached, or the program stops during it, the change list still
holds each stored change of the earlier run that the resumed run has not replaced, and each can be approved or rejected. Nothing is sent."
The lead's extra case: after Cancel and closing the studio, all of these rows are still there and decidable on reopening.

## What was found

Read in the code; a test that fails on the code before this feature is part of the feature.

A run stored the changes of three roles, A, B and C, and was interrupted. The person resumed it and pressed Cancel after role A. From the first
stored answer on, the session's record named only A. B and C were gone from the change list, in the window and after a restart. A
cancelled run isn't offered for resuming again, so the paid work of B and C could not be decided any more.

The work itself was still in the song, as draft branches named "session/" and a number. The branch list shows these names, but not that they
are changes of this run, and offers no approve or reject for them. The approval inbox doesn't show them at all.

## Clarifications

### Session 2026-12-26

Decided by the author with the recommended answer; the owner was not asked.

- Q: Does a change that was rejected before the resume come back? → A: It stays listed as rejected until the run gives it again.
- Q: Are earlier changes offered while the plan waits for its decision? → A: No. The run may still replace them; the record keeps them.
- Q: What happens to the rest when one change is approved? → A: It is withdrawn, as in a run without an interruption.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Cancel a resumed run and still decide everything (Priority: P1)

A person resumes an interrupted run, stops it early and wants to approve or reject what the models had already delivered.

**Why this priority**: The answers can be paid for, and there was no way to reach them as changes.

**Independent Test**: Store at least three changes, interrupt, resume, cancel after the first role, and read the change list.

**Acceptance Scenarios**:

1. **Given** a run with three stored changes was interrupted and resumed, **When** the person cancels after the first role, **Then** all three
   changes are listed, the status counts them, and no request was sent.
2. **Given** scenario 1, **When** the person rejects one and approves another, **Then** the rejected one is marked rejected, the approved one is in
   the song, and the rest is withdrawn because it was made for the version before.
3. **Given** scenario 1, **When** the studio is closed and opened again, **Then** the same three rows are listed and can be decided.

### User Story 2 - The program stops during a resumed run (Priority: P1)

The studio is closed, or ends without warning, while a resumed run goes on.

**Why this priority**: The same work would be lost, without any press by the person.

**Independent Test**: Read what the song holds while the resumed run is between its first and second role; close the studio there and open it again.

**Acceptance Scenarios**:

1. **Given** a resumed run has stored its first role's answer, **When** the program ends at that moment, **Then** the song's record already
   names every earlier change that wasn't replaced.
2. **Given** the studio was closed during the resumed run, **When** it is opened again, **Then** all rows are there and can be decided, and nothing
   is sent.

### User Story 3 - A resumed run that finishes shows its own result (Priority: P2)

The person lets the resumed run go on to the end.

**Why this priority**: Old and new changes side by side would mislead.

**Independent Test**: Resume and let the run finish; compare the list with that of a run that was never interrupted.

**Acceptance Scenarios**:

1. **Given** a resumed run reached every role, **When** it has finished, **Then** the list holds this run's changes only, each once.
2. **Given** the resumed run gives a change again, **When** its answer is stored, **Then** it takes the place of the earlier one, never a second row.
3. **Given** the resumed run waits for the decision on the plan, **When** the person looks at the list, **Then** only the plan is offered; the earlier
   changes stay in the song's record.

### Edge Cases

- A lock or another title was set between the two runs: the earlier changes stay listed. Approving one that no longer fits is refused with the reason,
  as today.
- A change was rejected before the resume: it stays rejected in the list until the run gives it again.
- The run ends because its budget is used up, or with an error: as with Cancel, the earlier changes stay.
- The run is resumed several times: each time what was not replaced stays.
- A change that was never stored in the song isn't an earlier change in this sense; the window warns about it as today.
- A new run (not a resume) replaces the list, as today.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: From the start of a resumed run, every save of the session MUST name each stored change of the earlier run that this run hasn't replaced,
  with its role, summary, decision and stored draft.
- **FR-002**: When a resumed run ends cancelled, failed or out of budget, the change list MUST show these changes, and each that was undecided
  MUST offer approve and reject.
- **FR-003**: The same MUST hold after closing and opening the studio, and after the program ended during the run.
- **FR-004**: A change that the resumed run gives again MUST take the place of the earlier one: one row for each change.
- **FR-005**: When every role was reached, the list MUST hold only the changes of the resumed run.
- **FR-006**: While the run waits for the plan's decision, earlier changes MUST NOT be offered; the record keeps them.
- **FR-007**: Approving one change MUST withdraw the undecided earlier ones, since they were made for the version before.
- **FR-008**: The number of changes in the end text MUST include the earlier ones. While the run goes on, "stored so far" MUST count only what
  this run stored.
- **FR-009**: Listing, approving and rejecting MUST send nothing. When an answer couldn't be saved, the warning MUST NOT count the earlier changes, which are saved.
- **FR-010**: No new visible wording is added.

### Key Entities

- **Earlier change**: a change with a stored draft that an interrupted run left in the song.
- **Change list**: what the session offers the person to approve or reject.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: In all tested early ends of a resumed run (cancelled, cancelled and reopened, closed during the run), 100% of the earlier changes are listed and can be decided.
- **SC-002**: 0 requests are sent for changes that were already answered.
- **SC-003**: A resumed run that finishes gives as many rows as a run without an interruption.
- **SC-004**: The test fails when the earlier changes are left out of the record, and when a replaced change is added as a second row.

## Assumptions

- MG-4749 and MG-4319 are joined first: Resume is offered only for the same music, and a stored draft stands only for its own change.
- The "session/" branches stay in the branch list as they are; naming them better there or adding them to the inbox is not part of this feature.
- One row for each change is told by the change's short id, which a resumed run gives in the same order: a role
  is reached only when the roles before it were answered, and their recorded answers are read again (MG-4749).
