# Feature Specification: Restore works for every rejection

**Feature Branch**: `feat/mg-2900-restore-every-rejection`

**Created**: 2026-12-26

**Status**: Draft

**Input**: User description: "MG-2900: a proposal rejected in the approval inbox, in the composer session, in Candidate decisions or with the command line is listed as rejected in Candidate decisions, and Restore makes it open again, with the same music and provenance, no request, song and task untouched; one shared reader of rejections with MG-4888."

## Clarifications

### Session 2026-12-26

No person was asked; each answer is the recommended one, recorded as a reversible lead decision.

- Q: Does the composer session's own row become open again after Restore? → A: No. The row keeps "rejected", the finished task isn't started again, and the restored proposal is used from Candidate decisions.
- Q: Which older rejections of the composer session can still be found? → A: Those in the saved session state of each branch. A state that a later session replaced is gone, and the proposal shows as open, as today.
- Q: What if the composer session can't store the rejection? → A: As today (MG-1590): the person reads that the decision could not be saved and is lost unless a later save succeeds. The next save that works stores it.
- Q: What does a damaged restoration do at promotion? → A: It opens nothing, as in the lists. The person can press Restore again.
- Q: Who may restore? → A: Only the person, in Candidate decisions, as today. The command line gets no new restore command.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Take back a rejection, wherever it was made (Priority: P1)

A person rejects an assistant's proposal in one of four places: the approval inbox, the composer session, Candidate decisions,
or the command line. Later they change their mind. Candidate decisions shows the proposal as rejected and Restore makes it
open again, without asking the assistant a second time.

**Why this priority**: Since MG-4888 a rejected proposal is refused at every promotion and the refusal tells the person to
reinstate it. For three of the four places Restore doesn't work today, so the music could never enter the song again.

**Independent Test**: Reject one proposal in each of the four places, close and reopen the song, press Restore, promote.

**Acceptance Scenarios**:

1. **Given** a proposal that waits in the approval inbox, **When** the person rejects it there, **Then** Candidate decisions lists it as rejected and offers Restore.
2. **Given** a change that waits in the composer session (running, reopened, or stored during a stopped run), **When** the person rejects it, **Then** Candidate decisions lists it as rejected and offers Restore.
3. **Given** a proposal rejected with `studio proposals reject`, **When** the person opens Candidate decisions, **Then** it is listed as rejected and Restore is offered.
4. **Given** a proposal rejected in any of the four places, **When** the song is closed, opened and Restore is pressed, **Then** the proposal is open and can be promoted; before Restore every promotion was refused.
5. **Given** a song from an older program in which the inbox, the composer session or the command line stored a rejection in its own way only, **When** it is opened, **Then** scenarios 1 to 4 hold as well.

---

### User Story 2 - The restored proposal is the same proposal (Priority: P1)

What comes back is what was rejected: the same notes and the same origin. Nothing is asked of a provider, and neither the song nor the finished task changes.

**Why this priority**: A repeated request costs money and gives other music; a copy without its origin can't be trusted.

**Independent Test**: Compare the proposal before the rejection and after the restore, with a counting stand-in provider.

**Acceptance Scenarios**:

1. **Given** a bass proposal with pitch 43 at tick 4800, length 240, velocity 90, **When** it is rejected in the inbox, the song is reopened and it is restored, **Then** the note, the content hash, the record hash, the role, the provider and the model are those from before the rejection.
2. **Given** the same steps, **When** the history of the proposal is read, **Then** it holds the rejection and then the restoration.
3. **Given** a counting stand-in provider, **When** the proposal is rejected, reopened and restored, **Then** it counts 0 requests.
4. **Given** the head of main and the state of the task before the restore, **When** Restore is pressed, **Then** both are unchanged.

---

### User Story 3 - The command line follows the newest decision (Priority: P2)

After Restore in the window, `studio proposals` lists the proposal as staged and accepts it.

**Why this priority**: Otherwise the two doors would disagree about the same proposal.

**Independent Test**: Reject on the command line, restore, list, accept.

**Acceptance Scenarios**:

1. **Given** a proposal rejected on the command line and restored, **When** `studio proposals list` runs, **Then** it is staged, **and When** it is accepted, **Then** the change is in the song.
2. **Given** a proposal that was rejected, restored and rejected again, **When** it is listed or promoted, **Then** it is rejected and refused.

---

### Edge Cases

- The program is killed before the restoration is stored: the proposal is rejected. Killed after it: the proposal is open.
- Restore is pressed twice, or in two programs at once: the second one is refused and stores nothing.
- The record of a rejection or of a restoration is damaged. A damaged rejection counts as a rejection; a damaged restoration opens nothing, at promotion and in every list alike, and Restore can be pressed again.
- The rejected music was removed by an explicit clean-up: Restore stays refused.
- The composer session rejected something that has no stored version (its save failed earlier): the session behaves as today and there is nothing to list.
- The composer session's rejection can't be stored: the person is told, and the next save that works stores it. Until then it counts as not saved: the status names it when another song or branch is open, and closing the studio asks. One rejection that can't be stored keeps no other one back.
- The person restores the proposal before that later save: the restoration is the newer decision, and the late rejection is dropped.
- A proposal is rejected in Candidate decisions while the composer session or the inbox still offers it: approving it there is refused, and the person reads why.
- An older inbox decision or an older saved session state is damaged: it can't count, because nobody knows which proposal it meant. The proposal shows as open.
- A proposal was rejected and restored, and then rejected again in an older program's composer session, which stored that only in its own state: it shows as open, because that state has no time of its own (FR-005). The person can reject it again.
- A task was sent back for revision: that isn't a rejection.
- A later composer session replaced the saved state that held an older rejection: that rejection can't be found and the proposal shows as open, as today.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: A rejection in the approval inbox MUST be stored together with the rejection record that Candidate decisions writes, both or neither.
- **FR-002**: A rejection in the composer session of a proposal that has a stored version MUST store that rejection record. When it can't be stored, the person MUST be told as today, and the next save that works MUST store it.
- **FR-003**: Rejections of older programs MUST be read as rejections: the inbox's decision, the composer session's saved state, and the command line's own record.
- **FR-004**: There MUST be one reader of rejections. Candidate decisions, the promotion check of MG-4888, the approval inbox and the storage clean-up MUST use it; `studio proposals` MUST give the same state for every proposal that it lists.
- **FR-005**: The newest readable decision MUST count. A rejection saved only by the composer session has no time of its own and MUST count as the oldest one.
- **FR-006**: Only the person MUST be able to restore. Restore MUST be possible for every proposal that FR-004 shows as rejected and whose music is still stored. It MUST add one restoration record and change nothing else: not the music, its origin, the song, the task or the earlier records.
- **FR-007**: Rejecting and restoring MUST send no request.
- **FR-008**: A second Restore MUST be refused and store nothing. Restore MUST be stored completely or not at all.
- **FR-009**: A rejection whose record is damaged MUST count when the record still names its proposal (the shared record and the command line's own record do). A restoration whose record is damaged MUST NOT open a proposal, at promotion either. This replaces the sentence of MG-4888 that promotion goes by the kind of the record alone.
- **FR-011**: Approving a stored proposal, whole or in part, in the composer session, the inbox or the window MUST be refused with the promotion's
  refusal while the proposal is rejected, wherever it was rejected; after Restore it MUST work.
- **FR-010**: No lock, private mark or approval is weakened. Restore promotes nothing.

### Key Entities

- **Proposal**: an assistant's stored version with its record (role, provider, model, content).
- **Rejection / restoration record**: who decided what about which proposal, when and why; only added, never changed.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: For 4 places of rejection, plus the 3 older forms, 7 of 7 are listed as rejected, refused at promotion, restored, and then promoted on the first try.
- **SC-002**: After reject, reopen and restore, 6 of 6 properties (notes, content hash, record hash, role, provider, model) are the same.
- **SC-003**: 0 requests are counted from the rejection to the end of the restore.
- **SC-004**: The head of main and the task's state and transition count are the same before and after the restore.
- **SC-005**: In every tested state, Candidate decisions, the promotion check and `studio proposals` agree.
- **SC-006**: A kill at each step of the restore leaves the proposal either rejected or open, never anything else.

## Assumptions

- This feature joins together with MG-4888 and builds on its branch.
- The composer session keeps its own row as "rejected" after a restore; the proposal is used from Candidate decisions. Nothing in the task is started again.
- MG-5011 (alternatives of a task) decides from the inbox's own decision whether an alternative is rejected. Whoever joins second makes it use the one reader of FR-004, so that a restored proposal is open there too.
- Version and decision in one write for approvals is MG-2901, not this feature.
- No new visible sentence is needed.
