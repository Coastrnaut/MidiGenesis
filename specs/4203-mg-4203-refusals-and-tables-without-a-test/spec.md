# Feature Specification: Two stated refusals of the change walk get a test, and a table no longer names a retired check

**Feature Branch**: `fix/change-walk-tests`

**Created**: 2026-12-22

**Status**: Draft

**Input**: ledger entry MG-4203 (independent checklist read of 2026-12-22, finding on MG-2498)

## Context

**The change walk (MG-2498)** lets a person go through a proposal change by change, accept some and reject others, and apply the accepted ones as one
version. Its contract says that applying is refused, and nothing is written, when the changed part is locked (`ws.service.locked`) and when the song
is open for reading only (`ws.service.read_only`). Neither refusal is in its specification (FR-006 there) and no test looks at them. If one of them
stopped working, a locked part would be changed and nobody would see it in a test.

**The table of governance checks** (`tests/governance/dispositions.json`, MG-1004) says of itself that the check `governance.r8_dispositions` compares
it with the registered tests. That check was retired on purpose on 15 December 2026 (commit cf1b87619f, historical checks) and nothing took its
place. The table still names it, in its note and in two rows of its own, so a reader believes that the table is checked.

## Clarifications

### Session 2026-12-22

Answered with documented defaults in an autonomous run; each answer is reversible. The second answer is the lead's ruling.

- Q: How can a walk meet a lock, when setting a lock makes a new version of the song and the walk is then out of date? → A: In the normal course the
  walk is refused as out of date (`ws.service.stale`), and this stays so. The lock refusal is the second barrier, for a walk that is up to date with a
  locked song. The test makes such a walk by hand. Both are tested.
- Q: Is the retired check registered again? → A: No. It was retired on purpose. The table says so instead, and this feature lists what one last
  comparison finds.
- Q: Are the rows of the table corrected to today's tests? → A: Only what the table says about its own check. Its other rows are records of a review
  made for a rule that no longer applies; correcting them would suggest that somebody keeps the table. What the comparison finds is listed in this
  feature's evidence, and whether the table is kept at all is the lead's decision.
- Q: Which code does a person get when only some changes are accepted and the part is locked? → A: `review.walk.revalidate`, because the accepted part
  is checked against the song before it is applied; the message names the lock. With every change accepted it is `ws.service.locked`.
- Q: In which two ways can a proposal break a lock of an up-to-date song? → A: It changes notes that are locked, or it was made before the lock and
  would take the lock away. Both are refused with the same code but by different checks, so both are tested.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A locked part and a song open for reading only stay as they are (Priority: P1)

A person applies a walk. The part it changes is locked, or the song is open for reading only. The walk is refused, says why, and nothing is written.

**Why this priority**: a lock is a promise to the person. A broken one costs their work.

**Independent Test**: walks on a song made for the test; the song and the list of what was stored are compared before and after.

**Acceptance Scenarios**:

1. **Given** a walk with every change accepted that is up to date with a song in which the changed track is locked, **When** the person applies it,
   **Then** it is refused with `ws.service.locked` and nothing is written, both when the proposal knows the lock and changes the locked notes, and
   when it was made without the lock and would take it away.
2. **Given** the same walk with some changes accepted and the others rejected, **When** the person applies it, **Then** it is refused with
   `review.walk.revalidate`, the message names the lock, and nothing is written.
3. **Given** a walk that was started before the lock was set, **When** the person applies it, **Then** it is refused with `ws.service.stale` and
   nothing is written, with every change accepted and with some.
4. **Given** a song without a lock on the accepted part that is open for reading only, **When** the person applies a walk, **Then** it is refused with `ws.service.read_only` and nothing is
   written, with every change accepted and with some.
5. **Given** the song of scenario 4 is open for writing again, **When** the person applies the same walk, **Then** it is applied.

---

### User Story 2 - The table says truthfully whether something checks it (Priority: P2)

A person who adds or reads a governance test opens the table and sees that nothing compares it with the registered tests any more, since when and why.

**Why this priority**: a wrong statement about a check is worse than none, but no song depends on it.

**Independent Test**: reading the table and the list of registered tests.

**Acceptance Scenarios**:

1. **Given** the table, **When** a person reads its note, **Then** it says that the check was retired, when, by which commit, and that nothing replaced it.
2. **Given** the table, **When** a person looks for the retired check and its self-test, **Then** no row says that one of them is run.
3. **Given** the last comparison, **When** a person reads this feature's evidence, **Then** every row without a registered test and every registered
   governance test without a row is listed by name.

### Edge Cases

- A lock on something else in the song than what the walk changes: it is not in the way; the walk is applied. This shows that the refusal in
  scenario 1 comes from the lock that is hit and not from any lock.
- A walk on another branch: refused with `ws.bridge.branch` before the lock and the read-only state are looked at (tested in MG-2498).
- The song becomes read-only while it is open: the refusal comes when applying, since a walk itself stores nothing.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Applying a walk that is up to date with a song MUST be refused with `ws.service.locked`, writing nothing, when every change is accepted and
  one of them changes locked notes, or when the proposal would take a lock away.
- **FR-002**: For a walk that is up to date with the song, with only some changes accepted, a lock that is broken by an accepted one MUST refuse the walk with `review.walk.revalidate`, writing
  nothing, and the message MUST name the lock check.
- **FR-003**: Applying a walk on a song that is open for reading only MUST be refused with `ws.service.read_only`, writing nothing. A broken lock of an accepted part is
  reported first (FR-002).
- **FR-004**: A walk that is older than a lock of the song MUST be refused with `ws.service.stale`, writing nothing.
- **FR-005**: The table MUST NOT say of a check that it is run when it is not registered, as far as the table's own check and its self-test go. It MUST
  say when the check was retired, by which commit, and that nothing replaced it.
- **FR-006**: The differences between the table and the registered governance tests MUST be listed by name in this feature's evidence. No row is
  removed or changed because of them.

### Key Entities

- **Change walk**: a proposal and a choice for each of its changes. It is not stored.
- **Table of governance checks**: one row per check, with what it protects and what should become of it. Made for a review in Round 8.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: Each of the 5 scenarios of story 1 ends with the stated answer. In the refused ones the song and the number of stored events are the same
  as before.
- **SC-002**: When the check of locked notes is left out, scenarios 1 and 2 fail. When the read-only check is left out, scenario 4 fails.
- **SC-003**: No sentence or row of the table says that `governance.r8_dispositions` or its self-test is run.
- **SC-004**: The list in the evidence names every difference: its counts add up to the rows of the table and the registered governance tests.

## Assumptions

- **A person's way**: the walk has no screen and no command yet. MG-2498 left it to the studio window, and MG-4231 is to bring a
  window and a command (the lead's decision of 22 December 2026). The tests therefore use the walk itself.
- What the program does is not changed: both refusals were there already. If a test shows otherwise, that is a fault to be reported and fixed here.
- MG-2498 stays as recorded. Its amendment 001 adds the two refusals to its FR-006 and points here.
- The programs that used to read the table stay in the source tree; they are not registered as tests. Removing them or the table is not part of this
  feature.
