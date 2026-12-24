# Feature Specification: Undo back from a composer session's song never saves into the new song's file

**Feature Branch**: `spec/t1-parts` (part S, MG-4465)

**Created**: 2026-12-24

**Status**: Draft

**Input**: MG-4465 (T1 lost work; follow-up of MG-4457, its Assumptions): "Undo to the earlier song then Save never writes into the new song's file."
Ledger AC-1: Undo to the earlier song then Save never writes into the new song's file [planted: path kept].

## Words

- **Composer session's song**: the song a composer session started from a brief puts in the window at its first approval. For Undo and private marks it stays the same song as the one before it (MG-4457 Assumptions), because a running
  session reads that song's private marks.
- **File of the song shown**: the project file that Save writes without asking (MG-4457 Key Entities).

**The gap in this version** (read in the code at e38055a034, not reproduced; code places in plan.md, "Code places"):

- The session's first approval drops the file of the song shown, once.
- Save As then gives the session's song its own file.
- Undo back past that approval keeps that file, because for Undo the session's song counts as the same song as the one before it: File > Save writes the
  earlier song into the session song's file. The session song's work in that file is lost.
- In a song folder (the workspace), Save never takes a file name this way; this gap is the classic project file only. The test still runs both modes (FR-005).

## Clarifications

### Session 2026-12-24

Autonomous run: each answer is the writer's careful default, not an answer of the owner.

- Q: When Redo goes forward past the boundary again, does the session song's file come back? → A: No. Save asks once more, as MG-4457 FR-003 does for Compose: a file never comes back by itself.
- Q: Is the boundary kept when the undo history drops old steps (its byte cap)? → A: If the boundary step is dropped, nothing before it can be reached any more, so the file stays with the songs that remain; no question is added.
- Q: Does a Save As after Undo make a new boundary? → A: No. The file then belongs to the song shown, and edits keep it (FR-003); only a crossing of the remembered point drops it.
- Q: Is the boundary stored in the project file or the recovery journal? → A: No. It lives for the open window only; after reopening, the history starts with the opened file (as File > Open does today).
- Q: Does the person see a note when the file is dropped by Undo? → A: No new note or question; the title bar shows the song as without a file, as after Compose (MG-4457 FR-006).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Save As, Undo, Save: the new song's file is kept (Priority: P1)

The person opens old.mgproj, starts a composer session from a brief, approves its song, saves it as new.mgproj, undoes back to the old song and presses
Save. Today the old song is written into new.mgproj.

**Why this priority**: it loses the composed song without a question (T1 lost work).

**Independent Test**: offscreen, offline composer session (the session test's offline engine): after Undo, Save asks for a place; new.mgproj byte for byte
as saved; old.mgproj byte for byte as opened.

**Acceptance Scenarios**:

1. **Given** the session's song saved as new.mgproj, **When** the person undoes back past the first approval and saves, **Then** Save asks for a place and
   new.mgproj is unchanged.
2. **Given** the same, **When** the person then redoes to the session's song and saves, **Then** Save asks for a place again (nothing is written without being
   asked, MG-4457 FR-003), and both files are unchanged.
3. **Given** the person cancels the place window, **Then** nothing is written and the song stays unsaved.

### User Story 2 - Edits inside the session's song keep its file (Priority: P1)

**Independent Test**: after Save As new.mgproj, an edit, Undo of that edit, Redo, Save: written into new.mgproj without a question each time.

**Acceptance Scenarios**:

1. **Given** the session's song with new.mgproj, **When** an edit is undone or redone that does not cross the first approval, **Then** Save writes new.mgproj
   as today.
2. **Given** later approvals of the same session, **Then** they are edits of the session's song (no file dropped).

### User paths (B13.6)

```
PATH      window: studio (offscreen) > File > Open old.mgproj > Composer > start from a brief (offline engine) > Approve > File > Save As new.mgproj
          > Edit > Undo (past the approval) > File > Save
INPUT     the Undo crosses the session's first approval
SEES      Save asks for a place; the suggested name is neither new.mgproj nor old.mgproj
STORED    new.mgproj and old.mgproj byte for byte as before
KILL      close the window at the place window: both files unchanged; the recovery journal holds the shown song
NOT       Undo of an edit after the approval: Save writes new.mgproj without a question
TEST      backlog.mg_4465.ac01 (test_composer_session sessionSongUndoAsksForAPlace, new), gate tier, offscreen, offline
```

### Edge Cases

- Several Undo steps at once (the Edit menu's history): any step that lands before the first approval drops the file.
- A session started from the plan of the open song (origin not "brief"): its approvals are edits; the file stays (MG-4457 FR-005).
- The session is still running when the person undoes: the session's song is no longer shown; the session is not stopped (MG-4457 FR-006).
- Save As over old.mgproj: allowed only by the person choosing that file (MG-4457 FR-002).
- A second session from a brief later: its first approval drops the file again.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The studio MUST remember the point in Undo where a composer session's song took the place of the song before it.
- **FR-002**: When Undo or Redo crosses that point, the song shown MUST count as a song without a file: Save, and Save in the question at close, File > New and
  MG-4349, MUST ask for a place, suggesting no name of either song's file.
- **FR-003**: Undo or Redo that does not cross that point MUST keep the file, as today.
- **FR-004**: No file MUST be written, renamed or deleted unless the person chooses that very file.
- **FR-005**: The song folder (workspace) mode MUST behave as today; the test runs it too.
- **FR-007**: The file MUST NOT come back by itself after a crossing (also not on Redo); the boundary lives for the open window only and adds no note or question.
- **FR-006**: No AI request, resend or provider switch comes from this feature; the session is not stopped.
- **FR-008**: The user guide's paragraph "Compose and the file of your song" (docs/guides/quickstart.md:164 and :517, both parts of the page) MUST gain one
  sentence: a song the composer makes from a brief is treated the same way; after Undo back past its first approval Save asks for a place, also when that song was
  saved under a new name before.

### Tests and planted faults

| Req | Test (where it runs) | Planted fault |
|-----|------|------|
| FR-001, FR-002 | `backlog.mg_4465.ac01` sessionSongUndoAsksForAPlace (new, tests/gui/test_composer_session.cpp), gate, offscreen | path kept on Undo (today) |
| FR-002 | same test: Redo back and Save, and cancel | path given back on Redo |
| FR-003 | `backlog.mg_4465.ac02` sessionSongEditsKeepTheFile (new) | file dropped on every Undo |
| FR-005 | `backlog.mg_4465.ac01` rows for both modes (classic file and song folder) | the song folder's Save changed (a file name taken there) |
| FR-004, FR-006 | `backlog.mg_4465.ac01`: no file written, renamed or deleted except the one chosen; the offline engine's request count unchanged by Undo; the session still running; `backlog.mg_4457.ac01..03` unchanged | a Save that writes old.mgproj, or a request sent on Undo |
| FR-007 | `backlog.mg_4465.ac01`: Redo past the point, then Save asks again; reopen the window: no boundary | the file given back on Redo |
| FR-008 | `docs.mg_4465_quickstart_text` (new, CI docs): the sentence in both parts of docs/guides/quickstart.md | page unchanged |
| SC-001 | `backlog.mg_4465.ac01` (three endings) | as FR-001 |
| SC-002 | `backlog.mg_4465.ac02` (edit, Undo, Redo) | as FR-003 |

### Key Entities

- **File boundary**: the Undo position of the composer session's first approval; the file belongs only to positions after it.

## Success Criteria *(mandatory)*

- **SC-001**: In the user path, both files are byte for byte unchanged in 3 of 3 endings (Save asks and is cancelled, Save to a third file, close); test
  `backlog.mg_4465.ac01`.
- **SC-002**: Edits after the approval keep the file in 3 of 3 steps (edit, Undo, Redo); test `backlog.mg_4465.ac02`.

## Assumptions

- MG-4457 (on main, cac1767b43) stays; its Assumptions name this gap. Its spec is not edited by this feature.
- Same place, other ids: MG-4457, MG-4349, MG-4434, MG-4303 (marks across another song), MG-4459 (recovery journal).
- Promise texts for converge (A8): the sentence of FR-008 in the paragraph "Compose and the file of your song" (docs/guides/quickstart.md:164, :517); test
  `docs.mg_4465_quickstart_text`.
