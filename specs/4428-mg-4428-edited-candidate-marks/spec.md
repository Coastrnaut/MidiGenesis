# Feature Specification: MG-4428 An edited candidate keeps two authors: the person's notes and the model's

**Feature Branch**: `feat/mg-4428-edited-candidate-marks` (from integ/gate-1-ready 98f07900c8)

**Created**: 2026-12-23

**Status**: Draft

**Input**: Lead, 2026-12-23: "when a person edits a candidate and then approves it, the notes they wrote or changed carry the person's
mark and only the untouched ones the model's. ... Existing songs keep their stored marks; nothing is rewritten."

**Dependency**: MG-4145 (a kept candidate is edited as a child), MG-4146 (an applied AI edit names the model), MG-1567 (note marks in the
piano roll), MG-1225 (AI mark in exports).

## Background: the fault (read in the code at 98f07900c8, not yet run)

A person takes a kept candidate that a model wrote, changes some of its notes, keeps the result as a child and applies the child. This can
be started in two ways: "Edit as child" in the Kept candidates tab, or `midigenesis_ws candidate export` and `candidate edit`. Both ways keep the child without the model's name, so the applied version is stored as the person's
work alone. Two things that people see are then wrong:

- The piano roll marks every changed note as the person's, also the ones that the model wrote and nobody touched.
- An export with the AI mark switched on leaves the mark out, although a model wrote part of the song.

The fault was first suspected the other way round (all notes marked as the model's). The code shows the opposite.

## Clarifications

### Session 2026-12-23

Documented reversible defaults of the autonomous run, not owner approvals.

- Q: Which notes are the person's? → A: Every note of the child that is not in the parent candidate with the same track, start, length,
  pitch, loudness, articulation and motif. A changed lock is no change of a note. This is the rule that the note marks already use for
  every other version.
- Q: And in a child of a child? → A: The person's notes of the first child stay the person's in the second one. A note that the person
  changed and later set back to the model's value stays the person's: they wrote it last.
- Q: Whose is a note that the person set back to what the song had before? → A: Its earlier author's. Applying the child does not change it.
- Q: Does the version name the model when no note of the model is left in the child? → A: Yes. The child was made from the model's work,
  and an AI mark too many is the honest side. The note marks still show only the person.
- Q: Where are the person's notes recorded? → A: With the kept child, when it is kept. The version itself gets no new field, because
  earlier builds report a version record with an unknown field as damaged.
- Q: How does a version say that a person edited the model's candidate? → A: Its provider is `candidate.edited` with the model's name,
  where an unedited candidate has `candidate.ai_verb`.
- Q: What if the kept child can't be read later? → A: The notes that the version changed are marked "author unknown". They are marked neither
  as the person's nor as the model's. The version still names the model.
- Q: What about children that were kept by a build without this feature? → A: They are applied and shown as before. No released build and no
  build of main can keep one: MG-4145 comes with the same gate as this feature's base.
- Q: Does a candidate from an offline engine change? → A: No. An edited variant or tool candidate is the person's work, as before.

- Q: Where are the source files, lines and function of the fault kept? → A: In plan.md; the spec says: both ways keep the child without the model's name, so the applied version is stored as the person's work alone.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - The roll shows who wrote which note (Priority: P1)

A person likes a model's candidate except for two notes. They choose Edit as child, correct one note, add another, keep the child and apply
it. In the piano roll the two notes are theirs. The rest of the candidate's notes say "AI".

**Why this priority**: today the studio says that the person wrote music that a model wrote.

**Independent Test**: in the studio window, keep a candidate of a stand-in model, edit it as a child, apply the child and read the marks.

**Acceptance Scenarios**:

1. **Given** a kept candidate of a model, **When** the person changes one of its notes and adds one in the Edit as child window, keeps the
   child and applies it, **Then** these two notes are marked as the person's, every untouched note of the candidate as the model's, and
   every note that the candidate left alone keeps the mark it had.
2. **Given** a child edited a second time as a child of the child, **When** the last child is applied, **Then** the notes of both edits
   are the person's and the rest the model's.
3. **Given** the applied child, **When** the person undoes it and redoes it, or closes and opens the song, **Then** the marks are the same.

---

### User Story 2 - The same for a candidate edited as a file (Priority: P1)

**Why this priority**: the second way to the same step; it must not say something else.

**Independent Test**: run `midigenesis_ws candidate export`, change the file, run `candidate edit`, and apply the child in the tab.

**Acceptance Scenarios**:

1. **Given** a kept candidate of a model, **When** the person writes it to a file, changes one note there, keeps the file as a child and
   applies the child in the Kept candidates tab, **Then** the marks are as in story 1.

---

### User Story 3 - The export and the history name the model (Priority: P1)

**Why this priority**: the person chose to have AI music marked; the mark is missing without a word.

**Independent Test**: export the song of story 1 with the AI mark on.

**Acceptance Scenarios**:

1. **Given** an applied child of a model's candidate, **When** the song is exported with the AI mark on, **Then** the mark is there and names
   the model.
2. **Given** the same version, **When** the person looks at the history, **Then** the person is its author and the model is named, with
   `candidate.edited`.
3. **Given** a child of an offline variant, **When** it is applied and exported, **Then** no model is named and no mark is written.

---

### User Story 4 - Songs of today stay as they are (Priority: P1)

**Why this priority**: the lead's condition.

**Independent Test**: read songs with stored approvals of each older kind before and after.

**Acceptance Scenarios**:

1. **Given** a song with versions stored before this feature, **When** it is opened, **Then** every note mark is the same as before and no
   stored record is changed.
2. **Given** a kept child without a note of who wrote what, **When** it is applied, **Then** it is stored as before.

### Edge Cases

- The parent candidate is discarded before the child is applied: the marks are the same. The child holds what is needed.
- The applied child is undone and then discarded, and its version is restored later: the marks are the same. The discarded record stays
  stored and is still read for the marks.
- The kept child is damaged: "author unknown" for the notes that its version changed; the version still names the model.
- A child's record names a note as the person's that the child does not hold: the record is damaged and is shown as such (MG-4186).
- The person only removes notes: the notes that remain are the model's. A removed note has no mark.
- The person changes only something besides notes (tempo, controllers): all of the candidate's notes stay the model's.
- The person copies a note of the model and moves the copy: the copy is a new note and the person's.
- The model of the candidate is not named: `unknown-model`, as for an unedited candidate.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: When a person keeps an edit of a candidate that is a model's work, the kept child MUST record the model and which of its notes
  the person wrote or changed. The same holds for an edit of such a child.
- **FR-002**: Both ways of editing, the window and the command line, MUST record it in the same way.
- **FR-003**: A child of a candidate that is no model's work MUST be kept as before, byte for byte.
- **FR-004**: Applying a child that records a model MUST store the person's approval with the provider `candidate.edited` and that model.
  Decision, approval event, label and song content stay as they are.
- **FR-005**: The note marks MUST show the person's notes of such a version as the person's and its other added or changed notes as the
  model's. A note that the version did not change keeps its author.
- **FR-006**: When the kept child can't be read, the notes that such a version added or changed MUST be shown as "author unknown".
- **FR-007**: The marks MUST be the same after undo and redo, after closing and opening, after the parent was discarded, and after the undone
  child was discarded.
- **FR-008**: An export with the AI mark on MUST carry the mark and name the model for such a version.
- **FR-009**: Versions and kept candidates stored before this feature MUST be read as before. Nothing stored is rewritten.
- **FR-010**: A version's own record MUST get no new field, so that earlier builds still read the song. A kept child does get one, the
  note of its edit. An earlier build passes over it: it lists the child as an ordinary kept candidate, reports no damage, and shows neither
  the model nor whose notes are whose. A child applied there is stored as the person's work alone, as before this feature.
- **FR-011**: A kept child whose record of the person's notes is malformed, or names a note that the child does not hold, MUST be listed as
  damaged and MUST NOT be applied.
- **FR-012**: The record holds note numbers and the model's label only. No provider is contacted, and no text, prompt or path is stored.
- **FR-013**: The guide and the command line page MUST say in plain words whose notes are whose after an edit of a candidate.

### Acceptance of the ledger item (proposed; each with a planted fault)

- **AC-1**: Edited in the window and applied: the person's two notes are theirs, the untouched ones the model's. Planted: the model is not
  recorded; every changed note is given to the model.
- **AC-2**: The same through `candidate export` and `candidate edit`, and through two edits in a row. Planted: the first edit's notes are
  forgotten.
- **AC-3**: The export carries the mark, and the history names person and model. Planted: the approval is stored without the model.
- **AC-4**: Older versions, unedited candidates and offline variants read and are stored as before. Planted: an offline variant's child
  names a model.
- **AC-5**: A child that can't be read gives "author unknown"; a discarded one still gives its marks. Planted: unknown is shown as the
  model's; discarded children are not read.

### Key Entities

- **Edit note of a kept child**: the model whose candidate was edited, and the numbers of the notes that the person wrote or changed.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: In the tests of both ways, 100% of the notes have the right mark: the person's, the model's, and those left alone.
- **SC-002**: Undo and redo, a new opening and a discarded parent change 0 marks.
- **SC-003**: The export's AI mark names the model in 100% of the edited model candidates and in 0% of the edited offline ones.
- **SC-004**: 0 bytes differ in the stored records of candidates that no person edited, and 0 marks differ in songs stored before.
- **SC-005**: Each planted fault makes the test of its point fail.

## Assumptions

- A candidate is applied in the studio. The command line has no command to apply a kept candidate, and this feature adds none.
- The marks in the piano roll and the AI mark in exports are the two places that say who wrote the notes. Other reports show the stored
  author and provider and follow by themselves.
- A connected assistant can't edit a kept candidate as a child; MCP offers no such tool. Every edit is therefore the person's.
- Accepting only a part of a draft (MG-508, MG-4112) is a choice among the model's notes, not an edit. It is not changed here.
- MG-4329 changes the same reading of note marks for merges. The branch that is merged second takes both rules.
