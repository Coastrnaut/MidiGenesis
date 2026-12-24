# Feature Specification: "Save & close" in Run controls really closes (MG-4405)

**Feature Branch**: `fix/studio-kept-answers`
**Created**: 2026-12-23
**Status**: Draft
**Input**: MG-4405 (lost work; found by reader CC by reading, fault 8): "'Save and close' in Run controls writes a normal close record
while the window stays open; a crash after it looks like a normal close."

## Checked in the code (2026-12-23)

- The button pauses the run, writes the record of a normal close and says "Saved (close checkpoint)." It then asks for the window to be
  closed, but nothing in the studio listens to that. The window stays open and the person goes on working.
- When the studio crashes after that, the newest record says "closed normally". The next start asks nothing, and typed text that was not
  part of a version yet isn't offered back.
- The record also holds no typed text, so it hides the text that the last automatic record had kept.

## Clarifications

### Session 2026-12-23

No one was there to ask; each answer is a recorded default that can be changed.

- Q: Should the button close the studio, or only stop writing the false record? → A: Close it. That is what the button says, and what the
  guide's table says.
- Q: Does the button ask a question of its own first? → A: No. The window's close asks what it always asks.
- Q: Does the run go on when the window stays open? → A: No. It stays paused, and Run controls say so. The person presses Resume. For a
  run that isn't paused (it was cancelled, or never started) they say only that the window stayed open.
- Q: Does the command line change? → A: No. It has no such command (see Assumptions).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - The button does what it says (Priority: P1)

A person has a run in progress and presses "Save & close" in Run controls. The run is paused, the song is saved and the studio's window
closes, as with the window's own close. At the next start the song opens without a recovery question, and the run waits for Resume.

**Why this priority**: today the button's promise is false, and the false record is what makes later work unprotected.

**Independent Test**: press the button in the studio window; look at the window and at the song's newest record; open the song again.

**Acceptance Scenarios**:

1. **Given** a song with a started run, **When** the person presses "Save & close", **Then** the run is paused, the window closes and the
   song has the record of a normal close.
2. **Given** a song closed that way, **When** it is opened again, **Then** no recovery question comes and the run waits for Resume.
3. **Given** a change made right before, **When** the person presses "Save & close", **Then** the change is in the song when it is opened
   again.

---

### User Story 2 - The window stays open: no false record (Priority: P1)

The window can't close: the song can't be saved, or the person takes back a question of the closing. The run stays paused and Run
controls say that the window stayed open. A crash after that is told as a crash, and typed text is offered back.

**Why this priority**: this is the loss that the reader found.

**Independent Test**: press the button while the closing asks a question and go back; then stop the studio without closing and open the
song again.

**Acceptance Scenarios**:

1. **Given** a closing question, **When** the person goes back, **Then** the window stays open, Run controls say so and that the run is
   paused, and the song has no new record of a normal close.
2. **Given** that state and typed text that isn't part of a version, **When** the studio stops without closing, **Then** the next start
   asks about recovery and offers the text.

### Edge Cases

- The session that Run controls show was never started: the button closes the window too.
- The run that Run controls show was cancelled: the button stays available, as today, and closes the window.
- Run controls show no session (the song has none, or its last run was cancelled or finished before the song was opened): all their
  buttons are off, as today. The window's own close is the way.
- Tasks still run when the window closes: they are shown as interrupted or uncertain at the next start, as today.
- Pausing or saving the run's state fails: nothing is closed and Run controls say why ("Not closed: ..."), as today.
- The run works on a draft branch and the window shows main: the closing is recorded for the branch that the window shows, as with every
  close of the window.
- The button is pressed twice quickly: the window closes once.
- A paid request is under way and the person stops it: Run controls say that the studio closes when the request has ended
  (MG-4399 US2-7), not that it stayed open.

## Requirements *(mandatory)*

- **FR-001**: "Save & close" in Run controls MUST close the studio's window by the same way as the window's own close: the same questions,
  the same saving, the same record.
- **FR-002**: The record of a normal close MUST be written only by the closing of the window. Run controls MUST NOT write it.
- **FR-003**: Run controls MUST still pause an active run first and record what was still open (running tasks, open decisions, counts).
- **FR-004**: What Run controls write MUST NOT hide typed text that an earlier automatic record of the same version keeps.
- **FR-005**: When the window stays open, Run controls MUST say so; while it only waits for a stopped AI request to end, they MUST say that
  the studio closes when the request has ended. They MUST say that the run is paused when it is, and only then.
- **FR-006**: When pausing or recording fails, the window MUST stay open and the reason MUST be shown.
- **FR-007**: The button MUST send nothing to a model.
- **FR-008**: The user guide MUST say that the button closes the studio, and what happens when it can't.

### Key Entities

- **Record of a normal close**: the newest record of a branch that says the studio was closed by the person. The next start reads it.
- **Automatic record**: a record of the version and of typed text that isn't part of a version yet.
- **What was open**: running tasks, open decisions and counts per state at the moment of the press.

## Success Criteria *(mandatory)*

- **SC-001**: While Run controls show a session, 1 press closes the window in 100% of the cases where the window's own close would
  close it.
- **SC-002**: After a press that leaves the window open, 0 records of a normal close are newer than the start of the studio.
- **SC-003**: Typed text of 1 editor is offered back after a stop without closing that follows such a press.
- **SC-004**: Each planted fault listed in quickstart.md makes the acceptance test named there fail.
- **SC-005**: docs/guides/ai-composer.md says that the button closes the studio and what happens when it can't.

## Assumptions

- Only the studio offers this button today. Any later user of the same service gets pausing and recording, and no record of a normal
  close.
- Songs that already hold a false close record stay as they are; the next real close writes a new record.
- MG-4260, MG-3939 and MG-4399 own the closing questions about unsaved AI answers. This feature only reaches them by the window's close.
- Pressing Pause also writes an automatic record without typed text. The window writes the text again with its next record. Changing that
  belongs to Pause (MG-370) and isn't part of this feature.
- The public page is docs/guides/ai-composer.md.
