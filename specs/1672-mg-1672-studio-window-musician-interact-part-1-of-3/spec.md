# Feature Specification: New song asks before replacing unsaved changes

**Feature Branch**: `feat/g-studio-window`

**Created**: 2026-12-20

**Status**: Draft

**Input**: MG-1672 (CAP-0240 AC-1): New song on a song with unsaved changes asks whether to save, discard or cancel.
Test `backlog.cap_0240.ac01_new_song_asks_to_save` [fail: The dirty song is discarded without asking.]

## Clarifications

### Session 2026-12-20

Resolved by the agent with documented defaults (autonomous run, never asked; reversible).

- Q: Does the same question also appear for other ways of starting a new song (the New song... wizard, the start
  screen)? → A: No, only File > New (Ctrl+N) is in scope; the wizard opens only when no song is open, and opening and
  importing already ask (MG-1672 is part 1 of 3 of CAP-0240).
- Q: After Discard, is the empty song itself marked unsaved? → A: It behaves as File > New does today (an empty song
  loaded as one step, no file path); the question is only about the earlier song.
- Q: What happens to the earlier song's file name after Save then New? → A: The new song has no file (as today); the
  saved file keeps the changes.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Do not lose my changes when I start a new song (Priority: P1)

A musician has edited a song kept as a project file (not in a song workspace) and has not saved. They choose File >
New. The studio asks whether to save the changes, discard them or cancel. Save keeps their work in the file first,
then starts the new song; Discard starts the new song without saving; Cancel leaves everything as it was.

**Why this priority**: today the unsaved song is replaced without a question; only Undo can bring it back, which a
musician may not know.

**Independent Test**: edit a song, choose File > New, answer each of the three choices in turn and check the song,
the file and the status line after each.

**Acceptance Scenarios**:

1. **Given** a song with unsaved changes kept as a project file, **When** the musician chooses File > New, **Then**
   the studio asks "Save, Discard or Cancel" before anything changes.
2. **Given** that question, **When** the musician chooses Cancel (or closes the question), **Then** the song and its
   unsaved changes stay as they were and the status line says nothing changed.
3. **Given** that question, **When** the musician chooses Discard, **Then** an empty new song starts and Undo still
   brings the earlier song back.
4. **Given** that question, **When** the musician chooses Save and the save succeeds, **Then** the changes are in the
   project file and an empty new song starts.
5. **Given** that question, **When** the musician chooses Save but the save is cancelled or fails, **Then** nothing
   changes and the song with its unsaved changes stays open.
6. **Given** a song with no unsaved changes, **When** the musician chooses File > New, **Then** the new song starts
   without a question.

### Edge Cases

- An untitled song with unsaved changes: Save asks for a file name first (the normal Save As); cancelling that keeps
  the song.
- A song in a song workspace: unchanged; the existing workspace question still appears and edits are kept by the
  workspace's own saving.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: File > New on a song with unsaved changes that is not in a song workspace MUST ask the musician to Save,
  Discard or Cancel before changing anything.
- **FR-002**: Cancel, and closing the question without an answer, MUST leave the song, its unsaved changes and its
  file unchanged and say "Nothing changed: the song is as it was." in the status line.
- **FR-003**: Discard MUST start an empty new song; Undo MUST still bring the earlier song back.
- **FR-004**: Save MUST run the normal save (asking for a file name when the song has none) and start the empty new
  song only when the save succeeded; otherwise nothing changes.
- **FR-005**: File > New on a song without unsaved changes MUST start the new song without a question.
- **FR-006**: The question MUST be answerable from the keyboard, with Save as the default button and Cancel as the
  Escape answer.
- **FR-007**: The behaviour of File > New for a song in a song workspace MUST NOT change.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: In 100% of tested cases, unsaved changes are never replaced by File > New without an answer from the
  musician.
- **SC-002**: Each of the three answers gives the result its name states (tested once each).
- **SC-003**: The test `backlog.cap_0240.ac01_new_song_asks_to_save` passes.

## Assumptions

- "The save decider" in the source is the studio's replaceable Save / Discard / Cancel answer used when closing a
  dirty song; New uses the same three answers.
- The wording of the question matches the existing import question ("The song has unsaved changes.").
