# Feature Specification: An assistant hears when its plan is not the music any more

**Feature Branch**: `feat/mg-4887-4889-mcp-true-music` (ledger id MG-4887)

**Created**: 2026-12-25

**Status**: Draft

**Input**: MG-4887: after a stored transpose, velocity or regenerate edit the assistant gets the plan text from before the
edit without a word; and a plan file that the person changes on disk while it is open is used in its old form without a word.
Evidence: research R289, findings 2 and 3 (both reproduced).

## Background (facts at c4f3744e99)

- `workspace.open_song` promises the song's plan text. After a stored `transpose`, `velocity_offset` or `regenerate_phrase` the
  text is the one from before the edit. A song made again from it has the music from before the edit (3 of 3 cases). This
  text is the only form in which such a song can leave the session.
- An open plan file is read once. When the person saves a new version, `workspace.open_project` answers with the old title and
  revision, and `edit.apply` and `export.midi` go on with the old music.

## Clarifications

### Session 2026-12-25

Autonomous run: each answer is a documented, reversible default, not an owner approval.

- Q: What does the assistant get when the plan no longer gives the song? → A: The plan text as before, a clear "does not match"
  with a sentence that says so, and the song's exact notes as a second plan text.
- Q: What happens to a call that works on the opened plan after the file changed? → A: It is refused, names the difference and says
  to open the project again. Going on with old music is the fault this feature ends.
- Q: And a call that works on a draft (candidate) made from the old file? → A: It works, so that no draft is lost, and its answer
  names the difference.
- Q: And when the file is gone? → A: The call works with the music that was opened, and the answer says that the file is gone.
- Q: May the answer quote the file, such as its new title? → A: No. It names the kinds of difference only; tempo, key and time
  signature with their values, because they hold no personal text.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - The song's text and its music agree, or the assistant is told (Priority: P1)

An assistant stores a transposition of a song and reads the song again. The answer says that the plan text does not hold
the stored edit, and gives the notes. A song made from those notes sounds like the stored song.

**Why this priority**: today the assistant hands the person music without the edits that it said were stored.

**Independent Test**: create a song, store one edit of each kind, read it, make a song from what was given, compare the notes.

**Acceptance Scenarios**:

1. **Given** a song after a stored transpose, velocity or regenerate edit, **When** it is read, **Then** the answer says that the plan
   does not match and gives a text whose notes are exactly those of the song.
2. **Given** a song just created, **When** it is read, **Then** the answer says that the plan matches and is otherwise as before.
3. **Given** a long song whose notes do not fit into one answer, **When** it is read in parts, **Then** the parts joined in order are the
   whole text.

---

### User Story 2 - A changed plan file is noticed (Priority: P1)

The person changes the tempo and a chord in the plan file while the assistant has it open. The next time the assistant opens,
edits or exports the project, it learns what changed, and no call uses the old music unnoticed.

**Why this priority**: the assistant's work on old music is wasted, and the person cannot see why.

**Independent Test**: open a plan file, change it, call each of the three tools.

**Acceptance Scenarios**:

1. **Given** an open plan file changed by the person, **When** the project is opened again, **Then** the answer has the new title, revision and
   counts and names what is different.
2. **Given** the same, **When** an edit or an export is asked for on the project itself, **Then** it is refused with
   `mcp.workspace.file_changed`, names what is different, says to open the project again, and nothing is stored or exported.
3. **Given** a draft made before the change, **When** it is edited further or exported, **Then** the call works and its answer names
   what is different.
4. **Given** a file saved with another layout but the same plan, **When** any of the calls is made, **Then** the answers are as before.

### Edge Cases

- The changed file is no valid plan: opening it is refused with the reason; the music opened before and all drafts are kept; calls
  on the project itself are refused, calls on drafts work and say so.
- The file is gone: every call works; the answer says that the file is gone.
- The changed file came from a song with private parts: refused as today, before anything about the difference is said.
- The project is a song or a session project without a file: nothing is compared.
- The file is saved while a call runs or half written: the call sees one state of it and answers for that one.
- The person changes the file back: the calls work as before the change.
- The project was opened again after a change: a draft from the earlier state still works and its answer still says so.
- A part of the notes text asked for beyond its end: an empty part and the end mark.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Reading a song MUST say whether its plan text, compiled, gives exactly the song's notes.
- **FR-002**: When it does not, the answer MUST say so in a sentence and MUST give a plan text that holds the song's exact notes. Text too
  long for one answer MUST be given in parts that can be asked for one after another.
- **FR-003**: The plan text that is given today MUST stay in the answer unchanged.
- **FR-004**: Before each tool call on an open plan file, the file MUST be compared with what was opened; opening, editing and exporting
  MUST name the difference.
- **FR-005**: A call on the project itself MUST be refused with `mcp.workspace.file_changed` when the file's plan differs; nothing is
  stored, exported or changed.
- **FR-006**: A call on a draft from another state of the file MUST work and MUST name the difference in its answer.
- **FR-007**: Opening the project again MUST take the changed file and keep every draft.
- **FR-008**: The difference MUST be named by kind: title, tempo, key, time signature, sections, chords, number of tracks, notes of how many
  tracks, names or sounds of how many tracks; "the plan text" when none of these differ. No title, name, lyric, path or address from the file is quoted.
- **FR-009**: A change of layout or comments alone MUST NOT count as a difference.
- **FR-010**: Private marks MUST keep their refusal, before any comparison is reported.
- **FR-011**: No existing description of a tool and no guide text changes; new text stands in the answers and their field descriptions.
- **FR-012**: No file is written, and no network is used.

### Key Entities

- **Song**: written in the session by id, with a plan text and its notes.
- **Open project**: a plan file as it was read, with its music.
- **Draft (candidate)**: a changed copy of an open project, kept in the session.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: For each of the 3 edit kinds, a song made from the given notes has the same notes as the stored song: 3 of 3.
- **SC-002**: After a change of the file, 0 calls on the project use the old music.
- **SC-003**: After a change of the file, every draft made before can still be read and exported.
- **SC-004**: While the file is unchanged, the answers of the three tools are the same as before.

## Assumptions

- The summary of a project that is read as a resource stays as it is, because the resource code is outside this feature.
- MG-4792 brings a rule for plans stored with other internal note numbers to the song files. Until it has joined, an edit that
  rewrites the same notes with new numbers may be told as "does not match"; the notes given are then right all the same.
- The assistant tells the person; the servers show no window.
