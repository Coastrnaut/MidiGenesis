# Feature Specification: Closing with Save keeps the song you chose to save

**Feature Branch**: `feat/mg-4434-close-keeps-the-song`

**Created**: 2026-12-23

**Status**: Draft

**Input**: MG-4434: "closing the studio with Save (and File > New) asks for the file first and then stores whatever song is shown; a job
that ends meanwhile makes the first song vanish. The file is chosen first, the song compared and only then written; if a job has changed
it meanwhile, nothing is written, nothing closes, and the window says so. One shared way for Save, closing and New, not three copies. Look
also at the other places that ask for a file and then store what is shown; list them, and repair those that lose something."

## Words

- **Unsaved song**: as in MG-4349: the title shows a star and the song is in no song folder.
- **First Save**: the song has no file yet, so Save asks where to put it. While the file window is open, the program goes on.
- **The song changes meanwhile**: while a question or the file window is open, a Compose job (offline, planned with Claude or with the local
  model) ends and its song takes the place of the one shown, or any other step changes the song shown. The first song is then only in Undo.
  A step back to the same music counts as a change too.

## Clarifications

### Session 2026-12-23

Unattended run: each question was answered with the recommended default (lead standing rule); all are reversible.

- Q: Should the studio save the first song from Undo into the chosen file? → A: No. Nothing is written; the person sees the new song and
  decides. Undo gives the first song, and Save then asks again (FR-003).
- Q: What if the song changes while the question itself (Save, Discard, Cancel) is open? → A: The answer was about another song, so the
  question comes again for the song shown now, as in MG-4349 (FR-005). Cancel is taken as it is, because it changes nothing.
- Q: What if the song changed and the person also closed the file window without a file? → A: The window tells about the change, because that
  is what the person does not know yet (FR-004).
- Q: Does File > New keep its words "Nothing changed: the song is as it was." (MG-1672)? → A: Yes, for Cancel, no file and a failed Save. When
  the song changed meanwhile they would be untrue, so then the words of FR-004 come.
- Q: Are exports repaired too? → A: No. An export writes a copy; the song in the window stays unsaved with its star, and closing still asks
  about it. They are listed in FR-010.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Closing with Save never loses the first song (Priority: P1)

A person starts Compose, keeps working on the unsaved song they have, and closes the studio. They answer Save and choose a file. Meanwhile
Compose ends and shows its song. Today the file gets Compose's song, the studio closes, and the person's own song is gone for good. With this
feature nothing is written, the studio stays open and says why, and Undo gives the person's song.

**Why this priority**: the song is lost for good, and the person believes that it is saved.

**Independent Test**: close the window with an unsaved song, answer Save, let another song come in while the file window is open, choose a
file, and look at the file, the window, its words and Undo.

**Acceptance Scenarios**:

1. **Given** an unsaved song without a file, **When** the person closes the studio, answers Save, and the song changes while the file window is
   open, **Then** no file is written, the studio stays open, it says "Not saved: the song changed while you chose the file. The studio stays
   open.", the song shown now is unsaved, and Undo gives the first song.
2. **Given** the state after scenario 1, **When** the person closes the studio again, **Then** it asks about the song shown now.
3. **Given** an unsaved song without a file, **When** the person closes the studio, answers Save and chooses a file, and nothing changes meanwhile,
   **Then** the file holds exactly the song shown and the studio closes.
4. **Given** an unsaved song, **When** the person closes the studio, answers Save, and chooses no file or the file cannot be written, **Then** the
   studio stays open, says why the song is not saved, and the song is as it was.
5. **Given** an unsaved song, **When** the song changes while the question about closing is open and the person answers Save or Discard, **Then**
   nothing is saved or discarded and the question comes again for the song shown now. So a composed song, also one with a paid plan, is never dropped
   by a Discard that was meant for the song before it.
6. **Given** a song that has a file and unsaved changes, **When** the song changes while the question about closing is open and the person answers
   Save, **Then** the song's file is not overwritten with the other song, and the question comes again.

---

### User Story 2 - File > New saves the song it asked about (Priority: P1)

The person chooses File > New with an unsaved song and answers Save. If the song changes before the file is chosen, nothing is written and no
empty song comes.

**Why this priority**: the chosen file would hold another song than the person thinks, and the first one would be only in Undo behind two other steps.

**Independent Test**: as for User Story 1, with File > New in place of closing.

**Acceptance Scenarios**:

1. **Given** an unsaved song without a file, **When** the person chooses File > New, answers Save, and the song changes while the file window is
   open, **Then** no file is written, no empty song comes, the window says "Not saved: the song changed while you chose the file. Nothing was
   replaced.", the song shown now is unsaved, and one Undo gives the first song.
2. **Given** an unsaved song, **When** the song changes while the question of File > New is open and the person answers Save or Discard, **Then** the
   question comes again for the song shown now.
3. **Given** an unsaved song, **When** nothing changes meanwhile, **Then** Save, Discard and Cancel do what they do today.

---

### User Story 3 - The first Save writes the song that was shown (Priority: P2)

The person presses Save on a song without a file. If the song changes before the file is chosen, the studio does not write the other song under the
name meant for the first one.

**Why this priority**: the star would go and closing would no longer ask, so the first song would be lost at the next close.

**Independent Test**: press Save, let the song change while the file window is open, choose a file, and look at the file and the star.

**Acceptance Scenarios**:

1. **Given** an unsaved song without a file, **When** the person presses Save (menu, key or the button on the Compose page) and the song changes
   while the file window is open, **Then** no file is written, the window says "Not saved: the song changed while you chose the file.", and the star stays.
2. **Given** a song that has a file, **When** the person presses Save, **Then** no file window comes and the song shown is written to its file, as today.

---

### Edge Cases

- The chosen file exists already: it is not touched when the song changed meanwhile.
- The song has a file: no file window comes, so only the time of the question matters. Without this feature the other song would be written over the file
  that holds the last saved version.
- The song changes again and again while the question is open: the question comes again each time, never an answer for a song that was not asked about.
- The song in the window is in a song folder: closing, File > New and Save work as today; every finished change is a version already.
- Another song comes in by MG-4349's ways (File > Open..., library, recent songs, New song..., AI song): the same way of saving, with the words
  "Nothing was opened."
- A Compose job that is still running when the studio closes is stopped, as today. The studio does not name it before closing, even if its plan is paid
  for; that is not covered here and is reported to the lead for an id of its own.
- The recovery journal is not deleted when nothing was saved and the studio stays open.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Wherever the studio saves an unsaved song that has no file (Save, closing with Save, File > New with Save, and the question of MG-4349),
  it MUST let the person choose the file first, then compare the song shown with the one it asked about, and only then write.
- **FR-002**: These four MUST use one shared way of saving, so that they cannot differ.
- **FR-003**: When the song changed meanwhile, the studio MUST write no file, MUST NOT close and MUST NOT replace the song shown, and MUST keep the
  song shown now, its star, its Undo steps and the recovery journal.
- **FR-004**: The window MUST then say "Not saved: the song changed while you chose the file." and what did not happen: "The studio stays open." when
  closing, "Nothing was replaced." for File > New, "Nothing was opened." for another song.
- **FR-005**: When the song changes while the question about closing or File > New is open, an answer Save or Discard MUST NOT be used; the question MUST
  come again for the song shown now.
- **FR-006**: When no file is chosen or the file cannot be written while closing, the studio MUST stay open and say why the song is not saved and that
  the studio stays open. File > New keeps its present words for these two cases.
- **FR-007**: When nothing changes meanwhile, Save, closing and File > New MUST save, discard and cancel as today. A song saved while closing is listed in
  the library as after Save.
- **FR-008**: A song that has a file MUST be written there without a file window. A song in a song folder MUST be handled as today.
- **FR-009**: The user guide MUST say what happens when the song changes while a file is chosen.
- **FR-010**: Every other place that asks for a file and then writes MUST be listed with what it writes and whether anything can be lost by a change
  meanwhile; a place that can lose something MUST be repaired. The list (read on 2026-12-23):

| Place | What it writes | Can something be lost? |
|---|---|---|
| Export bundle, Export production MIDI (also the button on the Compose page), Export MIDI file | a copy of the song shown at the moment of writing | No: the song stays unsaved with its star, and closing asks. The copy can be of the song that came meanwhile. |
| Guided export | a copy of the song shown when Export is pressed | No, for the same reason. The folder is chosen before that press. |
| Save alternative as new song (arrangement templates) | the alternative that was previewed before the file was chosen | No |
| Export evaluation (two formats) | the evaluation shown | No |
| Export preview as MIDI (generators) | the preview | No |
| Save Recovery Copy, also from the question when a song folder cannot be saved | a copy of the song shown | No: in a song folder a waiting edit is stored before another song comes in, or the other song does not come in. |
| Export portable archive, backups | the song folder with its versions | No |
| Recover song > Export | the stored song, while no song is shown yet | No |
| Restore backup, import archive | a new folder from the chosen backup or archive, never the song shown | No |
| New song... | a new song folder; the question of MG-4349 comes first | No |
| Pool and arm files of the song factory | lists, no song | No |

### Key Entities

- **Song asked about**: the song shown when the question or the file window came up. It is compared with the song shown when the file is chosen.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: On 4 of 4 ways to save a song without a file, a song that changes while the file is chosen leaves 0 files written, and the first song is one
  Undo away. Before this feature: 1 of 4 (MG-4349's question).
- **SC-002**: After such a change, 0 of 1 closings end the studio and 0 of 1 File > New give an empty song.
- **SC-003**: On both questions (closing, File > New), a song that changes while the question is open is asked about: 2 questions for one change.
- **SC-004**: Without a change, the file holds exactly the song shown on 4 of 4 ways.
- **SC-005**: Of the 11 other places in FR-010, 0 can lose the song shown.

## Assumptions

- MG-4349 is in place (its question, its words and its rule for an answer about another song).
- MG-1672 owns the question of File > New and its words; only the case of a changed song is added.
- Nothing is sent to an AI by this feature: no request, no resend, no switch of provider. No question or message holds song text.
- An export of a song that came meanwhile is a wrong copy, not a loss; telling the person which song was exported is not built here.
- An AI reply that arrives while the question about closing is open is not covered here: the studio asks about unused replies before it asks about
  the song (MG-3939). It is reported to the lead for an id of its own.
