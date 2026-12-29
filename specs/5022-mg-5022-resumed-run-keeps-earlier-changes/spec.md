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
- Q: Can a resumed run wait for the decision on a plan? → A: No. Only a run with the lead composer has that step: one from a brief,
  or one from an approved AI plan with Lead composer ticked. Neither can be resumed, and Resume is not offered for them.
- Q: What happens to the rest when one change is approved? → A: After an earlier change, every other undecided change is withdrawn. After a
  change of the resumed run, the undecided earlier ones are withdrawn; its own others are handled as in a run without an interruption.
- Q: What if the run's AI model can't be used at Resume? → A: Nothing starts and nothing changes. Going on offline would end the paid run and
  put offline changes in the place of the paid ones.

### Session 2026-12-27

Decided when this feature was joined with gate 9; the owner was not asked.

- Q: In whose words does the window refuse a Resume without the run's AI model? → A: In MG-4765's. That feature is on main and refuses such a
  Resume before anything changes. This feature adds no text of its own for it.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Cancel a resumed run and still decide everything (Priority: P1)

A person resumes an interrupted run, stops it early and wants to approve or reject what the models had already delivered.

**Why this priority**: The answers can be paid for, and there was no way to reach them as changes.

**Independent Test**: Store at least three changes, interrupt, resume, cancel after the first role, and read the change list.

**Acceptance Scenarios**:

1. **Given** a run with three stored changes was interrupted and resumed, **When** the person cancels after the first role, **Then** all three
   changes are listed, the status counts them, and no request was sent.
2. **Given** scenario 1, **When** the person rejects one and approves another, **Then** the rejected one is marked rejected, the approved one is in
   the song, and the rest is withdrawn, also what the resumed run gave again, because it was made for the version before.
3. **Given** scenario 1, **When** the studio is closed and opened again, **Then** the same three rows are listed and can be decided.
4. **Given** a run ended with an error because the song couldn't store a change, and the song is as it was at the start of the run, **When** the
   person presses Resume, which is offered as for an interrupted run, **Then** the run goes on with what is missing, and no request whose answer
   is recorded is sent again (FR-013).
5. **Given** the plan of one run waits for a decision and another run of the song shown was interrupted, **When** the person presses Resume,
   **Then** nothing starts, the window says which run's plan waits, both runs stay as they are, and nothing is sent (FR-011).

### User Story 4 - Resume without the AI model changes nothing (Priority: P1)

The person presses Resume and then Esc at the consent question, or is offline, or the key is gone.

**Why this priority**: An offline run in its place would finish, and its changes would replace the paid ones for good.

**Independent Test**: Press Resume, then Esc in the consent window; compare the rows and the song's record with those before.

**Acceptance Scenarios**:

1. **Given** an interrupted run that used an AI model, **When** the person presses Resume and gives no consent, **Then** no run starts, the rows and the
   stored record are as before, Resume is still offered, the window says so, and nothing was sent.
2. **Given** the same run and no model that can be reached, **When** the person presses Resume, **Then** the same holds.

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

### Edge Cases

- A lock or another title was set between the two runs: the earlier changes stay listed. Approving one that no longer fits is refused with the reason,
  as today.
- A change was rejected before the resume: it stays rejected in the list until the run gives it again.
- A change was approved before the resume: it is in the song, so the song isn't the version of the run any more and Resume isn't offered; the
  reason says so. When the person goes back to that version with Undo or the history, Resume is offered again, and the change stays listed as
  approved until the run gives it again (FR-001: with its decision). When the run stops before that, the change is still listed as approved
  although it isn't in the song after Undo, and the list doesn't approve it a second time: Redo, while it is offered, or restoring the version
  with it from the history brings it back. A role that has already begun when the person presses Cancel still gives its change again when its
  answers are stored: the change is then open again, nothing is sent, and it can be approved once more.
- The run ends because its budget is used up, or with an error: as with Cancel, the earlier changes stay.
- The run is resumed several times: each time what was not replaced stays.
- A change that was never stored in the song isn't an earlier change in this sense; Resume saves it first or doesn't start (FR-012).
- A new run (not a resume) replaces the list, as today.
- A request differs from the recorded one, for instance after an update, so a role gives other changes and an id is used for another change:
  both changes stay listed (FR-004).
- The run had the lead composer: it can't go on, since its brief isn't kept. Resume isn't offered, and the reason says so.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: From the start of a resumed run, every save of the session MUST name each stored change of the earlier run that this run hasn't replaced,
  with its role, summary, decision and stored draft.
- **FR-002**: When a resumed run ends cancelled, failed or out of budget, the change list MUST show these changes, and each that was undecided
  MUST offer approve and reject.
- **FR-003**: The same MUST hold after closing and opening the studio, and after the program ended during the run.
- **FR-004**: A change that the resumed run gives again MUST take the place of the earlier one: one row for each change. A change with
  the same short id but another role or summary is not the same change: both stay listed, each with its own id.
  This also holds when the new change can't be stored, and then also for a change with the same role and summary: the earlier one stays.
- **FR-005**: When a resumed run that uses its AI model has reached every role, the list MUST hold only this run's changes, and
  the earlier changes of each role that can use the AI model but worked offline in this run, for whatever reason (for example no answer or no
  usable answer). Such offline work MUST NOT replace an earlier change with other music. When no calls or output tokens are left, the resumed
  run stops at that role instead (MG-4765, FR-018); every earlier change that this run hasn't given again MUST then stay listed (FR-004).
- **FR-006**: Approving an earlier change MUST withdraw every other undecided change of the list, also those the resumed run gave again. Approving a
  change of the resumed run MUST withdraw the undecided earlier ones; its own others are handled as in a run without an interruption.
- **FR-007**: The number of changes in the end text MUST include the earlier ones. While the run goes on, "stored so far" MUST count only what
  this run stored.
- **FR-008**: Listing, approving and rejecting MUST send nothing. When an answer couldn't be saved, the warning MUST NOT count the earlier changes, which are saved.
- **FR-009**: Four new or changed texts, for the owner: the reason shown in the row of a withdrawn change ("made for the version before an
  approved change"); the question about a lost answer ("Turn *n* of *role* was sent, but its answer was not saved. It may already have
  been charged. A change made from it may already be waiting in the list of changes."); the refusal of FR-012 ("Not resumed: *n* changes of the last AI answer are not saved
  in the song yet. Approve or reject them, or resume when the song can be saved. Nothing was sent.", for one change "1 change ... is not saved ... it") and the reason of FR-011 ("the lead composer worked in this run, and such a run cannot be continued; its stored changes
  stay listed").
- **FR-010**: When an interrupted run used an AI model and no model can be used at Resume (consent not given, Offline, no key, an imported song that
  the person doesn't confirm), the run MUST NOT start. The list, the stored changes and the offer to resume stay as they are, and nothing is sent.
  The window says so with the text of MG-4765 that fits the cause.
- **FR-011**: Resume MUST NOT be offered while a run goes on or waits for a decision, nor for a run with the lead composer. Nobody is asked about
  such a run first. When the plan of one run waits and another run of the song shown was interrupted, the Resume button stays, but it starts
  nothing: it only says which run's plan waits (MG-4765, FR-019). The reason that names the lead composer is for a run started from a plan. An
  interrupted run started from a brief gives MG-4783's reason instead, which says that a new start is paid for again. That warning is still
  missing for such a run that was cancelled, or whose session is closed or can't be read, for older records, and for a run from an approved
  plan with the lead composer (MG-5263, later).
- **FR-012**: Before Resume asks or changes anything, changes of the last answer that are not saved MUST be saved. If that fails, the run MUST NOT
  start, and the changes stay listed.
- **FR-013**: A run that ended with an error, for example because the song couldn't store a change, MUST be offered for Resume like an
  interrupted one, under the conditions that hold for every other run. What it recorded MUST NOT be asked for again.

### Key Entities

- **Earlier change**: a change with a stored draft that an interrupted run left in the song.
- **Change list**: what the session offers the person to approve or reject.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: In all tested early ends of a resumed run (cancelled, cancelled and reopened, closed during the run), 100% of the earlier changes are listed and can be decided.
- **SC-002**: 0 requests are sent for changes that were already answered.
- **SC-003**: A resumed run that finishes gives as many rows as a run without an interruption.
- **SC-004**: The test fails when the earlier changes are left out of the record, when a replaced change is added as a second row, when
  Resume goes on without its model, when only the earlier changes are withdrawn, when the id alone decides, when a run with the lead
  composer is offered, when changes only in memory are left behind, when offline work replaces an earlier change, when a role without calls left loses
  its earlier change, when only the words decide, and when ids are set apart only after storing.

## Assumptions

- MG-4749 and MG-4319 are joined first: Resume is offered only for the same music, and a stored draft stands only for its own change.
- The "session/" branches stay in the branch list as they are; naming them better there or adding them to the inbox is not part of this feature.
- A run with the lead composer is the only one that waits for a decision on its plan. It can't be resumed, so no resumed run waits. Its recorded
  answers can't be used again; its stored changes stay listed.
- The short id names the same change only while the earlier roles give the same changes again. After a changed request they may not, so role and
  summary are compared too.
- A request that differs from the recorded one is asked anew. Whether the person is asked before that is MG-4749's question.
