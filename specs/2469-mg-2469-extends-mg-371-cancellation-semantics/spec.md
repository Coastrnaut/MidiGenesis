# Feature Specification: MG-2469 stale palette runs refused, late results kept and recorded after a cancel

**Feature**: `2469-mg-2469-extends-mg-371-cancellation-semantics` · **Created**: 2026-12-21 · **Status**: Draft
**Input**: ledger AC-1..AC-3 of MG-2469 (rule-8 addition to the passed MG-371, source R8-196); lead 2026-12-21: "a cancel
never resends, and it records what was done".

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A palette list built before the song changed does not run (Priority: P1)

As a person using the command palette, I want a command I pick from a list that was built before the song changed to be
refused rather than run against a song it no longer describes, so a cancelled or concurrent change never makes my choice
act on the wrong version.

**Independent Test**: build the palette at one revision, let another actor commit, then run an entry: it is refused with
`palette.stale_revision`, nothing runs, and the list is rebuilt at the new revision (backlog.r8_196.ac01).

**Acceptance Scenarios**:

1. **Given** a palette whose entries were built at revision A, **When** the song's head is still A and the person runs an
   entry, **Then** the run is allowed.
2. **Given** a palette built at revision A, **When** another actor commits revision B and the person then runs an entry,
   **Then** the run is refused with code `palette.stale_revision` and a plain reason naming both revisions, no command
   runs, nothing is sent, and the palette rebuilds its list at B.
3. **Given** the refused run of scenario 2, **When** the person runs the same entry from the rebuilt list, **Then** it is
   allowed.

### User Story 2 - A late result after a cancel changes nothing that was committed (Priority: P1)

As a person who cancelled a session, I want work that was committed before the cancel to stay exactly as it was, even
when a worker that was already past the provider delivers its result afterwards (backlog.r8_196.ac02).

**Independent Test**: commit material on the draft branch, cancel the session, store a late result: every branch head is
unchanged and the committed notes are still present note for note.

**Acceptance Scenarios**:

1. **Given** a session whose draft branch holds committed material, **When** the session is cancelled and a late result
   then arrives, **Then** no branch head moves and the material committed before the cancel is present unchanged.
2. **Given** the same cancelled session, **When** anything asks to admit a new request, **Then** it is refused
   (`orch.cancel.cancelled`) and the number of recorded requests does not grow.

### User Story 3 - A late result is kept and recorded (Priority: P2)

As a person reviewing a cancelled session, I want a late result kept as a stored candidate and listed as arriving after
the cancel, so I can see what was done and decide about it myself (backlog.r8_196.ac03).

**Independent Test**: after the cancel, store a late result; the canceller lists exactly that candidate as late; a
candidate stored before the cancel is not listed.

**Acceptance Scenarios**:

1. **Given** a cancelled session, **When** a late result is stored, **Then** it is kept as a candidate (not discarded,
   not applied) and the canceller's late list names it with its task.
2. **Given** a session with a candidate stored before the cancel, **When** the late list is read, **Then** that earlier
   candidate is not in it.
3. **Given** a session that was never cancelled, **When** the late list is read, **Then** it is empty.

### Edge Cases

- A palette built with no song open (no revision): the check never refuses (nothing can be stale).
- A palette built at a revision while the song now has none, or any other difference of the two revision texts: refused.
- Palette entries that only open a panel or a setting are checked the same way: the whole list is stale, not one entry.
- Two late results for the same task: both are listed, in the order they were stored.
- A late result identical to one already stored is not stored twice (existing candidate store rule) and is listed once.
- Reading the late list never writes anything and never admits or resends a request.

## Clarifications

### Session 2026-12-21

- Q: How does the canceller decide that a candidate is late rather than earlier work? → A: a candidate is late when its
  task is one the cancel record lists as cancelled and its stored time is at or after the cancel record time (FR-005);
  candidates of kept (succeeded) tasks are never late.
- Q: What does the studio do with the palette after a stale refusal? → A: it rebuilds the entries at the current
  revision, keeps the query text and shows the reason in the status line; the palette stays open (FR-003).
- Q: Which revision differences count as stale? → A: any difference of the recorded and current revision text, except
  when no revision was recorded (no song open at build time).

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The palette records the song revision its entry list was built at (empty when no song is open).
- **FR-002**: Running an entry is checked against the current head revision: equal (or no recorded revision) allows the
  run; different refuses it with code `palette.stale_revision` and the reason "the song changed since this list was
  built (built at <A>, now <B>); the list was refreshed, choose again".
- **FR-003**: A refused run runs no command, sends no request and leaves the song unchanged; the studio rebuilds the
  list at the current revision, keeps the person's query and shows the reason in the palette's status line.
- **FR-004**: After a session cancel, a late validated result is stored as a candidate only; no branch head of the song
  changes and every note committed before the cancel is still present.
- **FR-005**: The canceller lists the session's late candidates: candidates of the tasks the cancel record lists as
  cancelled whose stored time is at or after the cancel record time, in task order of the record and then store order,
  each with task, candidate revision, content hash and stored time only (no notes, prompts or transcript text); empty
  when the session has no cancel record.
- **FR-006**: After a cancel nothing is admitted or resent (MG-371 rule kept); reading the late list writes nothing.
- **FR-007**: Planted faults: each of the three tests fails when its behaviour is reverted to the MG-371 state (palette
  check always allows; late result applied to the draft; late list empty).

### Key Entities

- **Palette snapshot revision**: the revision the palette's entries describe.
- **Late candidate**: a candidate of a cancelled session stored at or after the cancel record time.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: backlog.r8_196.ac01, backlog.r8_196.ac02 and backlog.r8_196.ac03 pass in the agent's targeted run and the
  batch gate; the existing test_cancellation and test_cancellation_sqlite still pass.
- **SC-002**: Each planted fault of FR-007 makes its test fail (3 of 3 caught).
- **SC-003**: 0 requests admitted or resent after a cancel across the three tests; 0 existing goldens or song outputs
  change.

## Assumptions

- "Command search edit" means running an entry chosen from the palette's search list; the list is the thing that can
  be stale, so the check is per list, not per command.
- The late list reads the candidate store and the MG-371 cancel record; no new stored record is needed.
- Qt-free core (mg_core) holds the check and the list; the studio window wires the palette check.
- Tests use the in-memory store and scripted mocks only; no live provider.
