# Feature Specification: Save after Compose never writes over the old song's file

**Feature Branch**: `fix/mg-4457-4458-save-place`

**Created**: 2026-12-23

**Status**: Draft

**Input**: MG-4457: "Save after Compose never writes over the old song's file. After Compose replaced the song, Save asks for a place, also
Save at close; Undo back to the old song doesn't bring a silent overwrite; a song folder keeps working as today; section edits keep the
path." Predecessor: MG-4349.

## Words

- **Song with a file**: a song that was opened from, or saved to, a project file, and is not in a song folder.
- **Composed song**: a song that Compose made: offline, planned with Claude or with the local model, made offline because the AI plan failed, or
  put in place later with "Use the composed song". Also the song that a composer session makes when it was started from a brief: that session
  begins with a song of its own, not with the one shown.
- **Edit of the song shown**: every other change, for example of a section, a track or notes, or an AI change of a part.

## Clarifications

### Session 2026-12-23

The first two answers are decisions of the lead; the others are the recommended defaults. All are reversible.

- Q: Which file does a composed song have? → A: None, like an imported song or the empty song of File > New. Save asks for a place (FR-001).
- Q: Does Undo back to the old song bring its file back? → A: No. Save asks once more. It never writes over a file without being asked to
  (FR-003).
- Q: Is a question added before Compose? → A: No. Compose stays one step of Undo and does not ask (MG-4349). Scripts and running jobs are not
  stopped by a new question (FR-006).
- Q: A composed song was saved to its own file and the person undoes back to the song before it. Which file does Save use? → A: None; it asks.
  Otherwise the old song would be written over the composed one (FR-003).
- Q: Does a composer session that was started from the plan of the open song drop the file? → A: No, it changes the song shown (FR-005).

### Session 2026-12-26

Requirements review of 2026-12-25; answers are the recommended options, taken autonomously under the owner's standing
rule (decision 449) as reversible decisions.

- Q: Which saves must ask for a place after Compose? → A: Four: File > Save, the Save answer of the question at close,
  the Save answer of File > New's question, and the Save answer of the question before another song takes the window's
  place (MG-4349) (FR-001).
- Q: What does a kill of the studio before a place is chosen promise, and which test shows it? → A: Nothing new: no file
  is written before the person chooses a place, so old.mgproj stays byte for byte as it was. The user paths' KILL line
  names this; the tests show that nothing is written before a place is chosen (backlog.mg_4457.ac01) and no test of
  this feature kills the studio; recovering the composed song after a kill is MG-4434's journal, not part of MG-4457.
- Q: How do the user paths name their tests? → A: By CTest name and slot only, with no commit, source path or line
  number (User paths).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - My old song keeps its file (Priority: P1)

A person opens a song from its file, uses Compose, likes the new song and presses Save. Today the new song is written over the old one without a
word. With this feature Save asks where to put the new song, and the old file stays as it was.

**Why this priority**: a finished song is lost while the window says "Saved".

**Independent Test**: open a project file, compose, save, and compare the bytes of the old file.

**Acceptance Scenarios**:

1. **Given** a song with a file, **When** Compose puts its song into the window and the person chooses Save, **Then** Save asks for a place, the new
   file holds the composed song, and the old file is byte for byte the same.
2. **Given** a song with a file and a composed song in its place, **When** the person closes the studio and answers Save, **Then** Save asks for a
   place, and the old file is byte for byte the same.
3. **Given** a composed song without a place, **When** the person chooses no place, **Then** nothing is written and the song stays unsaved.
4. **Given** a song with a file, **When** the person approves the first change of a composer session that was started from a brief and saves, **Then**
   Save asks for a place, and the old file is byte for byte the same.

---

### User Story 2 - Going back is safe too (Priority: P1)

The person undoes Compose, or goes on to the composed song again with Redo, and saves. No file is written over that belongs to the other song.
(Not for a composer session's song: see Assumptions.)

**Why this priority**: it is the same loss in the other direction.

**Independent Test**: compose over a song with a file, save the composed song to its own file, undo, save, and compare both files.

**Acceptance Scenarios**:

1. **Given** a song with a file and a composed song in its place, **When** the person undoes back to the old song and saves, **Then** Save asks for a
   place.
2. **Given** a composed song that was saved to its own file, **When** the person undoes back to the old song and saves, **Then** Save asks for a place,
   and the composed song's file is byte for byte the same.

---

### User Story 3 - Edits and song folders are as before (Priority: P2)

Someone who edits a song with a file, or works in a song folder, sees no difference.

**Why this priority**: a question at every Save would be a new nuisance.

**Independent Test**: edit a song with a file, undo, redo and save; compose in a song folder and save.

**Acceptance Scenarios**:

1. **Given** a song with a file, **When** the person edits it, undoes or redoes edits, and saves, **Then** the file is written without asking.
2. **Given** a composed song that was saved to a file, **When** the person edits it and saves, **Then** that file is written without asking.
3. **Given** a song in a song folder, **When** Compose puts its song into the window, **Then** it is a new version and Save asks nothing.

### Edge Cases

- Compose fails, is cancelled, or its song is not put in place: the song shown keeps its file.
- The old song had unsaved changes: they are in no file, as before; Undo brings them back.
- An import, a song text, a library entry of an exported bundle, and File > New behave as today: Save asks for a place. FR-003 holds for them too.
- The place chosen is the old file: the file window asks before it replaces the file. That is the person's answer.
- The composed song gets its place while a question or a file window is open: MG-4434 applies as before.

### User paths (B13.6)

Added 2026-12-24 by the spec writer (part S); describes the built code, no requirement changed.

```
PATH      window: studio (offscreen) > File > Open old.mgproj > Compose > put the composed song in place > File > Save
INPUT     a song with the file old.mgproj; Compose puts another song in its place
SEES      Save asks for a place; the suggested name is not old.mgproj
STORED    old.mgproj byte for byte as before; the composed song only where the person chose
KILL      not tested by a kill in this feature: nothing is written before a place is chosen, so old.mgproj stays as it was
          (backlog.mg_4457.ac01); the composed song after a kill is MG-4434's recovery journal
NOT       an edit of the old song, then Save: written into old.mgproj (FR-005)
TEST      backlog.mg_4457.ac01 (slots composedSongAsksForAPlace, composedSongWithoutAPlace) and backlog.mg_4457.ac02 (NOT: editsKeepTheFile,
          failedComposeKeepsTheFile); gate tier, offscreen
```
```
PATH      window: as above > Save As new.mgproj > Edit > Undo (back to the old song) > File > Save
INPUT     Undo brings the song before Compose back into the window
SEES      Save asks for a place
STORED    new.mgproj byte for byte as saved; old.mgproj unchanged
KILL      as above
NOT       Undo of an edit inside one song: the file is kept
TEST      backlog.mg_4457.ac01 (slot undoneComposeAsksForAPlace), gate tier, offscreen; the composer session's song: backlog.mg_4457.ac03
          (slot sessionFromABriefHasNoFile) and MG-4465
```

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: When a composed song has taken the place of a song with a file, the studio MUST treat it as a song without a file: File > Save, the
  Save answer of the question at close, the Save answer of File > New's question and the Save answer of the question before another song (MG-4349)
  MUST each ask for a place.
- **FR-002**: The file of the song before it MUST NOT be written, renamed or deleted unless the person chooses that very file.
- **FR-003**: When Undo or Redo brings another song into the window than the one shown, that song MUST count as a song without a file. This holds for
  Compose, an import, a song text, a library entry of an exported bundle and File > New.
- **FR-004**: When Save asks for a place, it MUST NOT suggest the name of the other song's file.
- **FR-005**: An edit of the song shown MUST keep its file, also across Undo and Redo. A song folder MUST behave as before.
- **FR-006**: Compose MUST NOT ask a new question, and MUST stay one step of Undo.
- **FR-007**: A composed song that is not put in place MUST leave the file of the song shown as it is.
- **FR-008**: The user guide MUST say that Save asks for a place after Compose. The page is the quickstart ("Where your song is",
  docs/guides/quickstart.md, in both of its parts).

### Key Entities

- **File of the song shown**: the project file that Save writes without asking. It belongs to one song and ends when another song is shown.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: After Compose, 0 of the ways to save (Save, closing with Save) change a byte of the old song's file. Before this feature: 2 of 2.
- **SC-002**: After Undo of Compose back to the old song, 0 files are written without a place being chosen.
- **SC-003**: For a song with a file that is only edited, Save asks 0 times.

## Assumptions

- MG-4349 (question before another song) and MG-4434 (the song is compared after the file was chosen) are in place and are not changed.
- Loading a plan in the MGL plan panel, and a composer session started from a plan, stay edits of the song shown.
- The song of a composer session stays, for Undo and for private marks, the same song as the one before it, because a running session reads the
  private marks of that song. So its first approval drops the file (FR-001), but FR-003 doesn't cover it: once it is saved to its own file, Undo to
  the old song and Save writes that file. This is reported to the lead for an id of its own.
- Nothing is sent to an AI by this feature: no request, no resend, no switch of provider. No message holds song text or a file path that was not
  shown before.
