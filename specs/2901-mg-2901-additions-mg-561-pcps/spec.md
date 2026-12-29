# Feature Specification: An approved change is never shown as waiting after a stop

**Feature Branch**: `feat/mg-2901-approval-known-after-a-stop`

**Created**: 2026-12-26

**Status**: Draft

**Input**: MG-2901: "Every reopened state is either the old version with a waiting proposal or the new version with its decision, with no half-applied content, whatever the moment of the stop." The approval inbox already keeps this promise (MG-561). The composer session, `studio proposals accept` and the window's promotion don't.

## Clarifications

### Session 2026-12-26

No person was asked; each answer is a reversible lead decision.

- Q: Must version and decision be stored in one write? → A: No. The version already names its draft; the state is worked out from it when the song is opened. This also corrects songs that were stopped before this feature.
- Q: What does the session show when the version took only a part of the draft? → A: Applied, because the version names the draft. The rest is reachable in Candidate decisions.
- Q: Can an unknown proposal be rejected in the session? → A: No. A rejection could again store "rejected" for music in the song.
- Q: Does a hand edit count as an approval without a draft? → A: No. Only an approval does.
- Q: Which words does the unknown row show? → A: "It isn't known whether this change is in the song." New wording for the owner.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - The composer session knows what is in the song (Priority: P1)

A person approves a change in the composer session. The computer stops right after the new version is stored. After reopening,
the song holds the change, and the session says so. Today it lists the change as waiting; rejecting it then stores "rejected"
for music that plays in the song.

**Why this priority**: A wrong "rejected" also hides the music from every later promotion, and the person decides on a false picture.

**Independent Test**: Approve a change, stop after each step of storing, reopen, compare the song with the row.

**Acceptance Scenarios**:

1. **Given** version 7 and a proposal that changes bar 3 from pitch 40 to 43, **When** the person approves it and the program stops before version 8 is stored, **Then** the reopened song is version 7 and the proposal waits.
2. **Given** the same approval, **When** the program stops after version 8 is stored and before the session's own record is, **Then** the reopened song is version 8 with pitch 43 and the proposal is shown as applied.
3. **Given** scenario 2, **When** the song was edited or the change was undone before the session is opened again, **Then** the proposal is still shown as applied.
4. **Given** scenario 2, **When** the person tries to approve or reject the proposal, **Then** both are refused, and no version and no record is added.
5. **Given** scenario 2 and two more proposals made on version 7, **When** the session is opened, **Then** they are shown as withdrawn, as after a normal approval.

---

### User Story 2 - The proposal list knows it too (Priority: P2)

The same stop can happen in `studio proposals accept` and when the person promotes such a proposal in the window. The list
then shows the proposal as accepted.

**Why this priority**: The same fault at two more doors, with less harm: a second acceptance changes nothing in the notes.

**Independent Test**: Accept on the command line and promote in the window, stop before the accepted record, list.

**Acceptance Scenarios**:

1. **Given** a proposal accepted on the command line, **When** the program stops between the new version and the accepted record, **Then** the list says "accepted" and names the version that holds it.
2. **Given** a proposal promoted in the window, whole or for some tracks or bars, **When** the program stops at the same place, **Then** the list says the same.
3. **Given** either case, **When** it is accepted or rejected again, **Then** it is refused as already decided.

---

### User Story 3 - What can't be known is said (Priority: P3)

An approval from an older program names no draft. If such a version follows the version that the waiting proposals were made on, nobody can tell which proposal it holds.

**Why this priority**: Rare and only in older songs, but a guess would be worse than the question.

**Independent Test**: A song with an approval that names no draft, reopened with waiting proposals.

**Acceptance Scenarios**:

1. **Given** a waiting proposal made on version 7 and a version 8 that is an approval without a named draft, **When** the session is opened, **Then** the row says that it isn't known whether the change is in the song.

---

### Edge Cases

- The person made the next version by hand: the proposals wait as today, and approving one is refused as out of date.
- The draft was approved on another branch: on this branch the proposal still waits.
- A version took only some bars of the draft: it names the draft too, so the session shows the proposal as applied. The rest stays reachable in Candidate decisions.
- The song, or a part of its records (MG-5313), can't be read while the state is worked out: the session opens as today and says that it couldn't check whether a waiting change is already in the song.
- The song is open read-only: the rows are right, nothing is written.
- The person rejected a change and the program stopped before the session's record: the change is rejected, not waiting.
- The record that a promoted proposal was accepted can't be stored (MG-4112): the list says accepted, and the window says that the record is missing.
- Several stops one after another: the result is the same each time.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: When a saved composer session is opened, a waiting proposal whose draft is named as the source by an approval, or was promoted, on the same branch MUST be shown as applied.
- **FR-002**: The named draft MUST decide. The notes MUST NOT be compared, so later edits and an undo change nothing.
- **FR-003**: A proposal shown as applied by FR-001 MUST be neither approvable nor rejectable, and trying MUST store nothing.
- **FR-004**: The other waiting proposals made on the version that the approval replaced MUST be shown as withdrawn.
- **FR-005**: When an approval on the same branch replaced the version a waiting proposal was made on, and that approval names no draft, the row MUST say "It isn't known whether this change is in the song." It MUST NOT say applied. The proposal MUST then be neither approvable nor rejectable in the session; Candidate decisions still offers it.
- **FR-006**: `studio proposals` MUST show a proposal as accepted, with the version that holds it, when a version of the song is its promotion or its approval, also without the accepted record. This covers `studio proposals accept` and the window's promotion, whole or limited to tracks or bars.
- **FR-007**: Opening a song MUST send no request. Working out the state MUST write nothing by itself; the next ordinary save of the session stores it.
- **FR-008**: Before the new version is stored, nothing MUST say applied or accepted.
- **FR-009**: What MG-561 stores for the approval inbox MUST stay as it is.
- **FR-010**: When a saved session is opened, a waiting proposal whose draft is rejected now (MG-2900) MUST be shown as rejected, wherever that was decided: a stop between the rejection's record and the session's record MUST NOT show it as waiting again. FR-001 comes first.

### Key Entities

- **Proposal**: a change that waits for the person, with the stored draft that holds its music.
- **Version**: a state of the song. An approval names the draft it accepted; a promotion names the candidate.
- **Decision record**: what the session or the proposal list stored about the decision, in a write of its own.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: For a stop before and after each write of an approval, for a running, a reopened and a stored-during-run proposal, 100% of the reopened songs are "old version, waiting" or "new version, applied".
- **SC-002**: After a stop, a second approval and a rejection add 0 versions and 0 records.
- **SC-003**: The state is the same after a later edit and after an undo.
- **SC-004**: For the command line and the window, 3 of 3 stopped acceptances (command line, whole promotion, limited promotion) are listed as accepted.
- **SC-005**: Opening sends 0 requests.

## Assumptions

- This feature builds on MG-2900's branch and joins with it or after it.
- The two writes stay two writes. The first one, the version, already names the draft, so the second one can be worked out from it. No stored format changes.
- A rejection stored earlier for music that is in the song isn't corrected; the person can restore it (MG-2900).
