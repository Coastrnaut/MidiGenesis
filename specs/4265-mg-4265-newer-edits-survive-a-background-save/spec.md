# Feature Specification: An edit made while a background save runs is never thrown away

**Feature Branch**: `fix/mg-4265-newer-edits` (MG-4265)

**Created**: 2026-12-23

**Status**: Draft

**Input**: User description: "MG-4265 An edit made while a background save runs is never thrown away. When a running background save is refused, or finds nothing to save, newer edits made meanwhile are thrown away today; a save that did arrive but was reported as failed is announced as not saved. AC-1: an edit made while a background save runs is still pending and saved next when that save is refused [planted: today's code]. AC-2: the same when that save finds nothing to save [planted: today's code]. AC-3: a save that did arrive is never announced as not saved. AC-4: no edit is stored twice and no older song is written over a newer one."

## Words used here

- **Running save**: the save of one or more finished edits that the studio does in the background while the person goes on working.
- **Newer edit**: an edit finished after the running save started and before its answer came. It is made on top of the edits being saved.
- **Refused**: the song's store says no to the edit itself (for example a pitch that MIDI doesn't have; locked notes are already refused when the edit is made, MG-3931; or the song was changed elsewhere). Trying the same thing again gives the same answer.
- **Failed**: the store couldn't write (disk or file trouble). Trying again can help.
- **Nothing to save**: the edit being saved leaves the song exactly as it is already stored.
- **Changed elsewhere**: another window, an agent or a command stored a version of the song after the version this edit was made on.
- **Held**: a newer edit stays in the window, unsaved and shown as such, still belonging to the version it was made on. The save timer doesn't try it by itself.

## Clarifications

### Session 2026-12-23

Answered without the owner, with reversible defaults (standing rule for routine choices).

- Q: The song was changed elsewhere; should the save timer try the newer edits again by itself? → A: No. It would be refused for certain. They're held until the person's next step.
- Q: What does the newer edit's version contain when the edit before it was refused? → A: The whole song as the person sees it, so also what is left of the refused change. No separate version is made for the refused edit.
- Q: What happens when the newer edit is refused in its own turn? → A: It's then the refused edit and follows the existing rule (taken back with a message; before an action kept in the window). MG-4259 changes that rule.
- Q: How does the studio know that a version is its own save that arrived, when something else was stored on top? → A: A save is only written directly on the version the edit was made on. So only the versions that directly follow that version are compared, with the full content that the save would have written.
- Q: What happens to held edits later? → A: They're kept like every refused edit that MG-4132 (FR-007) keeps: refused again at every try and still in the window, until the person takes them out with Undo or closes the window without saving. Then "Save failed" goes away too.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - The next edit survives a refused save (Priority: P1)

A musician moves a note, and while the studio saves that in the background they already change the next one. The first
save is refused. Today the second edit disappears together with the first. Now the second edit stays in the window and is
saved next.

**Why this priority**: Finished work disappears without the person having done anything wrong.

**Independent Test**: Start a background save that will be refused, finish another edit before its answer, and look at the
window and at the stored song afterwards.

**Acceptance Scenarios**:

1. **Given** a running save that will be refused because one note has a pitch that MIDI doesn't have, and a newer edit
   that puts that note right and changes another, **When** the refusal comes, **Then** the newer edit is still shown and unsaved, and
   the next save stores it.
2. **Given** a running save that will be refused because the song was changed elsewhere, and a newer edit, **When** the
   refusal comes, **Then** the newer edit is still shown, the save status says that the save failed and why, and the
   version stored elsewhere is still the song's current version.
3. **Given** the situation of scenario 1, **When** the refusal comes while the person's Undo waits for the save, **Then**
   only the refused edit goes, nothing else is undone, and the newer edit is still shown and is saved by the save timer.
   (For every other click FR-009 holds: all edits stay in the window, MG-4132.)

---

### User Story 2 - The next edit survives a save that had nothing to save (Priority: P1)

The edit being saved changes nothing (a value was typed again, a note was moved and put back). The studio answers "nothing
to save". An edit made in the meantime disappears today without any message. Now it stays and is saved next.

**Why this priority**: The loss is silent: no message, no failed save.

**Independent Test**: Start a background save of an edit that changes nothing, finish a real edit before its answer, and
compare the stored song with it after the next save.

**Acceptance Scenarios**:

1. **Given** a running save of an edit that changes nothing and a newer edit that changes a note, **When** the answer
   comes, **Then** the newer edit is still shown, the save status says that there are unsaved changes, and the next save
   stores exactly that edit as one version.

---

### User Story 3 - A save that arrived is said to be saved (Priority: P2)

A save reaches the song file, but the answer says that it failed (the drive reported an error at the very end). When the
studio tries again, the song has moved on to that very save. Today a background retry then says that the song was changed
elsewhere and that the edit wasn't stored, and throws away everything unsaved. Now the studio sees that its own save arrived.

**Why this priority**: Rare, but the message is false and newer edits are lost with it.

**Independent Test**: Let a save arrive but be reported as failed, then retry in the background, with and without a newer
edit, and with and without a later version stored elsewhere.

**Acceptance Scenarios**:

1. **Given** an edit whose save arrived but was reported as failed, **When** the background save tries again, **Then** the
   status is "saved" with the stored version, and no second version was written.
2. **Given** the same and an edit made while that save ran, **When** the save tries again, **Then** the first edit counts as
   saved, and the newer one is stored as one version on top of it.
3. **Given** the same as scenario 1 and a version stored elsewhere on top of the save that arrived, **When** the save tries
   again, **Then** the edit isn't announced as not saved, nothing is written, and the version stored elsewhere stays current
   and is shown.

### Edge Cases

- **The newer edit still contains the refused change.** Every edit is made on top of the one before. If the running save was
  refused because one note has a pitch that MIDI doesn't have and the newer edit leaves that note as it is, its own save is refused as well. It's then
  the refused edit itself and follows the rule for refused edits (today: taken back with a message; with MG-4259: kept until
  the person decides).
- **Changed elsewhere, with newer edits.** They can't be saved without overwriting the other version, so they're held. The
  next save the person causes (another edit, an action) is refused again and they stay; Undo takes them out, and closing the
  window asks first (MG-4132 FR-007).
- **Several newer edits.** All stay, in the order in which they were made, each still its own undo step.
- **Several edits in the save that arrived.** They were stored together or not at all; all count as saved.
- **Two failed answers in a row.** The edits of the save that arrived count as saved, later ones are stored once.
- **What is left after a save that arrived.** The answer said that the save failed, so every edit was kept from then on (MG-4132
  FR-007). The edits that turn out to be stored are done; the ones that aren't stay kept. When another version is stored
  before their own save, they stay in the window, too.
- **Someone else stored exactly the same music.** As before (MG-563): it counts as saved, nothing is written.
- **The running save fails** (disk trouble). As before: every edit stays, in order, and waits for the next edit or "Retry save".
- **The check itself can't read the song.** Then nothing is claimed as saved; the edit follows the rule for a refusal.
- **Closing while a save runs.** The answer is awaited, then newer edits are saved like any other edit. If an edit is refused
  and nothing was kept before, it's taken back, a notice names it, and the window stays open this once (MG-3934). If edits are
  kept, the window asks first: try again, save a recovery copy, or close anyway (MG-4132).
- **Windows logs off or shuts down while a save runs.** Nobody is asked then. The answer is awaited and newer edits are saved; one
  that is refused, or held, is lost. This is a known limit; MG-4370 removes it.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: When a running save is refused, every newer edit MUST stay unsaved and shown in the window, in order. What is left
  of the refused edit is part of the next one, so wherever that one is named (a message, the history), the refused edit MUST be
  named with it.
- **FR-002**: When the refusal has another reason than "changed elsewhere", the newer edits MUST be saved next by the save
  timer, without the person doing anything, also when the refusal came while Undo was waiting for the save.
- **FR-003**: When the song was changed elsewhere, newer edits MUST be held: they keep the version they were made on, the
  save status says that the save failed and why, and the stored song isn't changed. They then stay as long as MG-4132
  (FR-007) keeps a refused edit.
- **FR-004**: When a running save finds nothing to save, every newer edit MUST stay unsaved and shown, and MUST be saved next
  by the save timer; the save status says that there are unsaved changes.
- **FR-005**: Before the studio says that an edit wasn't saved because the song was changed elsewhere, it MUST check whether
  that edit is already stored: as the current version, or as the version or versions that directly follow the one it was
  made on. This holds for a save in the background and for one that the person waits for.
- **FR-006**: Edits found stored MUST count as saved and MUST NOT be stored again. Edits after them stay unsaved and are
  saved next, on top of the stored ones, when nothing else was stored in between; otherwise they're held (FR-003). Edits that
  were kept before the check MUST stay kept after it, whatever a later save answers.
- **FR-007**: No save MUST ever write a song made on an older version over a version stored since.
- **FR-008**: The save status MUST NOT say "saved" while an edit is unsaved.
- **FR-009**: Without a newer edit, a refused save and a save with nothing to save MUST behave as today. When a save runs
  because of a click other than Undo and is refused, all its edits stay in the window (MG-4132).

### Key Entities

- **Unsaved edit**: one finished edit with its name and the whole song after it; belongs to the version it was made on.
- **Stored version**: one entry in the song's history; follows exactly one earlier version.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: In every tested case with a newer edit (refused by the song folder, changed elsewhere, nothing to save, arrived but
  reported as failed), 0 newer edits are gone when the answer has been handled.
- **SC-002**: After a refusal by the song folder that the newer edit put right, and after "nothing to save", the newer edit is stored
  within the normal save pause (2 seconds at most after the answer), as exactly 1 version.
- **SC-003**: Of the tested saves that arrived but were reported as failed, 0 are announced as not saved, and 0 second
  versions are written.
- **SC-004**: In every tested case with a version stored elsewhere, that version is still the current one afterwards.
- **SC-005**: Today's program fails the tests for SC-001 and SC-003.

## Assumptions

- The rule for the refused edit itself isn't changed here. MG-4259 keeps it until the person decides.
- Joining a newer edit with a version stored elsewhere isn't part of this feature (MG-4259, "apply").
- Builds on MG-4132 (a refused save before an action keeps the edit in the window), MG-563 (a save that arrived is confirmed
  on a retry) and MG-547 (saves in the background).
- Nothing is sent anywhere; no provider is contacted.
