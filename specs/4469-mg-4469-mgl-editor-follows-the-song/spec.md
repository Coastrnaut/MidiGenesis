# Feature Specification: The MGL editor shows the plan text of the song and branch in the window

**Feature Branch**: `feat/mg-4469-mgl-editor-follows-the-song`

**Created**: 2026-12-23

**Status**: Draft

**Input**: MG-4469: "After a branch change the MGL editor keeps the old branch's text, and the next letter stores it on the new branch."

## The fault in this version

Read in the code, not reproduced.

- Every branch keeps its own unfinished plan text (the draft `mgl.source`). A branch change stores the text of the branch that is left (`src/gui/document.cpp:1364-1367`) and loads the drafts of the other one (`:1373`, `:1384`).
- The editor isn't filled again. The only place that fills it is the step after a song folder was opened (`src/gui/mainwindow.cpp:1915-1916`); the branch change (`:3287`) doesn't pass there. The editor hears of the change, but renews only its state line (`src/gui/mgl_editor.cpp:236`).
- The next letter stores the whole text shown as the draft of the branch that is active now (`:240-242`). The plan text that was stored there is replaced. The same happens with **Save draft** (`:276`), and **Apply** compiles the other branch's plan into this one.
- **Start from MGL plan** in the composer session takes the text of the editor (`mainwindow.cpp:586`), so the AI also gets the plan of the other branch.
- After opening a song folder without a stored text, the editor keeps what was typed before; the next letter puts it into that song (`mainwindow.cpp:1916` fills only when a text is stored).

What a person loses: the unfinished plan of a branch, without a message. The text can be long and written by hand.

## What is on main already (read 2026-12-31)

`MainWindow::switchBranchInteractive` was mended since: it stores the typed text on the branch that is left, refuses the change when that fails, and
fills the editor with the other branch's text (`tests/gui/test_branch_switch_song_text.cpp`). These rules stay as they are:

- a text that the song refuses (too large) refuses the branch change;
- a text typed in a read-only song stays in the editor at a branch change;
- a text typed before a song without a plan text was opened stays in the editor.

This feature adds what is still missing: showing a stored text writes nothing (an empty text was noted on a branch without one), what was found out
about the text before goes with it, and opening a song that has a plan text no longer drops the text that was typed before. Where a sentence below
says otherwise, this section wins.

## Clarifications

### Session 2026-12-23

Decided by the writer with the careful default.

- Q: What does the editor show on a branch that has no plan text of its own? → A: It is empty. Neither the accepted plan nor the other branch's text is put in; the state line below says whether an accepted plan exists. This is how opening a song behaves today.
- Q: Is a question asked at the branch change? → A: No. The text is stored on the old branch, so nothing is lost and there is nothing to decide.
- Q: Is text without a place put in by itself when the song opened has no plan text? → A: No, it is offered. Otherwise it would depend on the song whether a text gets into it, and a plan for another song could go to the AI. One press puts it in.
- Q: How long is text without a place kept? → A: Until the window is closed, as in the Brief tab (MG-4467). Closing asks nothing more than today.
- Q: Is the text shown after a change checked by itself? → A: Yes, after the short pause as after typing. The check only reads.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Each branch keeps its own plan text (Priority: P1)

A person writes a plan on `main`, tries another one on the branch "slow" and goes back and forth.

**Why this priority**: today one letter after the change replaces a plan written by hand.

**Independent Test**: two branches with different plan texts; change the branch, type one letter, look at both stored texts.

**Acceptance Scenarios**:

1. **Given** `main` with plan text A and "slow" with plan text B, **When** the person changes from `main` to "slow", **Then** the editor shows B.
2. **Given** scenario 1, **When** the person types one letter and changes back, **Then** the editor shows A as it was, and "slow" holds B with that letter.
3. **Given** a text just typed on `main` and not saved yet, **When** the person changes the branch, **Then** the text is stored on `main` first and is there again after the way back.
4. **Given** a branch without a plan text, **When** the person changes to it, **Then** the editor is empty, and the other branch's text isn't stored there.
5. **Given** a branch change without typing, **When** the texts of both branches are read, **Then** neither has changed, and the song has no new version and no unsaved change.
6. **Given** a dry run of A on `main` or a first press on Apply, **When** the person changes the branch, **Then** Apply needs a check and a dry run of the text shown now.

---

### User Story 2 - Text that no song could take isn't lost and isn't mixed in (Priority: P2)

A person types a plan before a song folder is open and then opens a song that has a plan text of its own.

**Why this priority**: it is rarer, but the text exists only in the window.

**Independent Test**: type without a song folder, open a song folder with its own plan text.

**Acceptance Scenarios**:

1. **Given** text typed without a song folder, **When** a song folder with a plan text is opened, **Then** the editor shows the song's text, and one line offers the typed text with a button.
2. **Given** that line, **When** the person presses the button, **Then** the typed text is in the editor and becomes this branch's text, and the text shown before is offered in turn.
3. **Given** that line, **When** the person ignores it, **Then** nothing of the typed text is stored in the song.

### Edge Cases

- A text that the song refuses (too large): the branch change is refused with the reason, and the editor stays as it is. In a read-only song the text stays in the editor.
- The song changes without a change of place (an edit, Undo, a background save): the editor, the caret, the selection and the editor's own undo steps stay.
- The branch change is refused (the save of the old branch failed): the editor stays as it is.
- After a branch change, Edit > Undo in the editor doesn't bring the other branch's text back into this one.
- A project file without a song folder: as today, the editor isn't touched by opening another one.
- A song that was just made from the music in the window ("New song" and the other ways that attach a folder): it has no plan text, so the text typed before stays in the editor.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: After a change of the branch the editor MUST show the plan text stored there, and be empty when there is none. After a song folder was opened it MUST show the plan text stored there; without one it stays as it is.
- **FR-002**: Showing a stored text MUST write nothing: no draft, no version, no mark "unsaved".
- **FR-003**: Text typed on a branch MUST be stored on that branch before another one is shown; when that fails the change is refused as today.
- **FR-004**: The state of the text before (problems found, offered fixes, dry run, first press on Apply, undo steps of the editor) MUST NOT be usable on the text shown now.
- **FR-005**: As long as song folder and branch stay the same, the studio MUST NOT fill the editor again.
- **FR-006**: Text that a song's own text replaces at opening MUST be offered with one line and one button in the editor, never be put into a song by itself, and never be dropped while the window is open. A text that waits already MUST stay the one that waits when another song's text is shown. The button swaps it with the text shown, which is offered in turn when it isn't empty.
- **FR-007**: What the composer session takes from the editor MUST be the text shown for this branch; no wording that is sent changes.
- **FR-008**: The guide MUST say that each branch keeps its own unfinished plan text.

### Key Entities

- **Place**: song folder and branch, as in MG-4467.
- **Text without a place**: typed text that no song took; kept in the window's memory only.

## Success Criteria *(mandatory)*

- **SC-001**: After "change the branch, type one letter, change back" both stored texts are what the person wrote there, in 100% of the tested pairs (text and text, text and none).
- **SC-002**: A branch change without typing leaves the stored drafts byte for byte the same.
- **SC-003**: No tested way drops a typed text without offering it.

## Assumptions

- Predecessor: MG-4467 (Brief tab, branch `feat/mg-4387-4359-typed-text`) sets the words and the way; this feature follows it. The code of the two doesn't depend on each other: MG-4469 can be built first.
- The plan editor of the composer page also keeps an unsaved plan of the branch before; MG-4467 names it for an id of its own. It isn't part of this feature.
- The accepted plan of a version isn't put into the editor, as today.
