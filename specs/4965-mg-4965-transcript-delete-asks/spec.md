# Feature Specification: Deleting transcripts asks first

**Feature Branch**: `feat/mg-4965-4362-ask-and-say`

**Created**: 2026-12-25

**Status**: Draft

**Input**: MG-4965: "'Delete all transcripts' and 'Delete the kept transcripts' delete on the first press, without a question. Ask first, name what is
deleted and how much, No is the default, Enter and Esc delete nothing (ruling 299)."

## The fault

The provider studio's part "Transcripts and sharing" has two buttons that delete stored transcripts. Both delete at once. One wrong press, or one press of
the space bar on a focused button, removes every kept exchange with the AI, and nothing brings it back. Lowering the retention time, which can delete the same files, does ask.

## Clarifications

### Session 2026-12-25

No one was asked; each answer is the writer's default and can be changed later.

- Q: What happens when a transcript is written while the question is open? → A: Nothing is deleted on that answer; the question comes again with the new
  numbers (FR-005). Deleting only the named part would need a second record of what was named.
- Q: Which entries does the question of "Delete the kept transcripts" count? → A: All that Yes deletes: the kept entries and any that have passed the time
  since. The number can be higher than the number of kept entries in the note (FR-002).
- Q: Are transcripts that can't be read part of the question? → A: No. They aren't deleted today either. The note names them after a Yes (FR-002).
- Q: Does the question appear when nothing would be deleted? → A: No (FR-006).
- Q: May the question use new wording now? → A: No (lead's decision, 2026-12-25). The question is asked now with sentences the program already has.

### Session 2026-12-26

- Q: Does this feature wait for the fuller wording (files, dates and folder in both questions, "can't be brought back")? → A: No (lead's decision, 2026-12-26). It is
  MG-5094 and waits for the owner. The owner approved both questions on 2026-12-27, with the sentence that MidiGenesis can't bring them back.
- Q: Do the question and the note count the same thing? → A: Not always. The question for "Delete all" counts entries and calls them transcripts; the note afterwards
  counts files, as before. Three entries in two files read "Delete all 3 stored transcripts?" and then "2 transcript file(s) deleted.". MG-5094 names both numbers in the question.
- Q: What does the question say about a stored file without entries? → A: "Delete all 0 stored transcripts?"; Yes deletes the file. Rare, and MG-5094 names the file.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - "Delete all transcripts" asks first (Priority: P1)

A person presses "Delete all transcripts", on purpose or by mistake.

**Why this priority**: it removes everything that is stored, for good. The question doesn't say "for good" yet (MG-5094).

**Independent Test**: store transcripts, press the button and answer the question in each of five ways (Enter, Escape, the window's close button, No, Yes). Only Yes deletes.

**Acceptance Scenarios**:

1. **Given** two stored transcripts with three entries, **When** the person presses the button, **Then** a question says that all 3 stored entries are to be deleted and
   what is kept, and nothing has been deleted yet.
2. **Given** that question, **When** the person presses Enter or Escape, closes the question or chooses No, **Then** every file is unchanged and the note
   says that nothing was deleted.
3. **Given** that question, **When** the person chooses Yes, **Then** the named transcripts are deleted and the note says how many, as before.
4. **Given** files in the folder that are not studio transcripts, **When** the person chooses Yes, **Then** those files stay and are named, as before.

---

### User Story 2 - "Delete the kept transcripts" asks first (Priority: P1)

A person said no earlier to deleting older transcripts. The button removes these kept ones later.

**Why this priority**: the person chose to keep exactly these entries.

**Independent Test**: keep older entries with a no, press the button and answer in the same five ways.

**Acceptance Scenarios**:

1. **Given** two kept entries, **When** the person presses the button, **Then** a question names how many entries go, how many files are deleted and
   how many are shortened, the dates and the folder, and nothing has been deleted yet.
2. **Given** that question, **When** the person presses Enter or Escape, closes the question or chooses No, **Then** the entries stay, they still count as kept, the button
   stays, and the stored answer of before is unchanged.
3. **Given** that question, **When** the person chooses Yes, **Then** the named entries are deleted and the setting counts as confirmed, as before.

---

### Edge Cases

- A stored file without entries: the question counts 0 transcripts, and Yes deletes the file.
- Nothing is stored: no question; the note says that 0 files were deleted, as before.
- A transcript is written, or changes, while the question is open: Yes doesn't delete what the question didn't name. The question comes again with the new numbers.
- The hourly check runs while the question is open: it neither deletes nor asks.
- Files that can't be read, or that aren't studio transcripts: not counted in the question; after Yes they are named as left in place, as before.
- Entries without a readable date: "Delete all transcripts" counts and deletes them, and leaves the dates out when no entry has one. "Delete the kept
  transcripts" keeps them while a time is set, as before.
- The kept entries are gone when the button is pressed (deleted by hand): no question.
- "Delete all transcripts" while entries are kept by an earlier no: after a Yes none counts as kept any more, and the second button goes.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Both buttons MUST ask before anything is deleted.
- **FR-002**: The question MUST say what is deleted and how many entries, and MUST say that the music is kept. For the kept transcripts it MUST also name the
  files, the dates and the folder.
- **FR-003**: No MUST be the preset answer. Enter, Escape, closing the question and No MUST delete nothing and change no stored setting.
- **FR-004**: After a refusal the note MUST say that nothing was deleted.
- **FR-005**: Yes MUST delete only what the question named. If that has changed in the meantime, the program MUST ask again.
- **FR-006**: With nothing to delete there MUST be no question.
- **FR-007**: The question MUST have its row in the list of question boxes of MG-4864, with the test that opens it.
- **FR-008**: moved to MG-5094 on 2026-12-26; not part of this feature.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: For both buttons, 4 of the 5 ways to answer (Enter, Escape, close, No) leave 100% of the stored bytes unchanged; only Yes deletes.
- **SC-002**: The numbers in the question equal the numbers that Yes deletes in every tested case.
- **SC-003**: 0 transcripts that the question did not name are deleted.
- **SC-004**: Each fault of this feature has a planted copy that turns a test red.

## Assumptions

- Deleting from the song's own window "Transcripts" already asks (MG-492) and is not changed.
- "Delete all transcripts" counts stored entries, not files; the program calls them transcripts.
- The question for a lower retention time and the question at the first start (MG-4173) are not changed.
- Transcripts are not moved to a bin: deletion stays final, as the guides say. The guides' text stays true and is not changed.
- MG-4864 owns the list of question boxes. It is on another branch, so the row is handed over and added where both meet.
- Untested here, by the lead's rule: three places open the computer's real key store by themselves, so no test of this feature may open them. The plan names them.
