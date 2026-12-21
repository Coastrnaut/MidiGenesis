# Feature Specification: Piano roll additions to the multi-track renderer

**Feature Branch**: `feat/g-pianoroll-3`

**Created**: 2026-12-21

**Status**: Draft

**Input**: ledger MG-2966. AC-1: non-colour cues, lasso, keyboard cursor, overlap picker, gesture undo steps, zoom/fit,
guides, GM drum lanes, keyboard strip; editing gestures, lasso, keyboard cursor, overlap picker, zoom/fit, guides, drum
lanes and keyboard strip are outside MG-411 [r8_covered R-IDEA-6223].

## Background: what exists

MG-411 draws the active track in front and the context dimmed, and nothing more. The nine named behaviours were built by
later features. Each has its own test on a roll widget made by that test; none is tested in the roll of the studio
window, where the shell chooses the tracks, the layers, the theme and the companion views.

| Named behaviour | Built by | Existing tests |
|---|---|---|
| Non-colour cues | MG-412, MG-1558 | `core.pianoroll_ghosts`, `core.noncolor_cues`, `test_noncolor_cues`, `test_layered_roll_raster` |
| Lasso | MG-419 | `core.pianoroll_selection`, `test_layered_roll_selection` (lassoModesAndRange) |
| Keyboard cursor | MG-419, MG-530 | `test_layered_roll_selection` (keyboardSelection), `test_layered_roll_accessibility` |
| Overlap picker | MG-415 | `core.pianoroll_overlap`, `test_layered_roll_overlap` |
| Gesture undo steps | MG-413, MG-420..422 | `test_layered_roll_focus`, `_create`, `_move`, `_clipboard` |
| Zoom and fit | MG-418, MG-1566 | `core.pianoroll_navigation`, `test_layered_roll_navigation` |
| Guides | MG-425 | `core.pianoroll_guides`, `test_layered_roll_guides` |
| GM drum lanes | MG-426, MG-1503 | `core.pianoroll_drums`, `test_layered_roll_drums` |
| Keyboard strip | MG-416 | `core.pianoroll_keyboard`, `test_layered_roll_keyboard` |

## Clarifications

### Session 2026-12-21 (autonomous defaults, recorded as reversible lead decisions)

- Q: Is anything to be built again? → A: no. A behaviour that exists is accepted by a real test in the studio window; code
  is written only where that test finds a behaviour missing or broken there.
- Q: What does "gesture undo steps" mean? → A: one completed gesture is one undo step, one undo gives the exact song back,
  and an abandoned gesture adds none.
- Q: One test or nine? → A: nine separate checks, one per named behaviour, so a failure names the behaviour.
- Q: Which other tracks can a gesture touch in the window? → A: none; the window starts in focus mode, so a gesture edits the
  active track only and context notes are never selected.
- Q: How is the missing behaviour proven to be noticed? → A: each behaviour is switched off in the program in a throwaway
  build and its own check must fail; the change is never committed.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Select and edit in the studio window's roll (Priority: P1)

A musician opens a song in the studio, goes to the Edit workspace and works in the piano roll: draws a lasso around
notes, walks the notes with the keyboard, picks one of two notes that lie on each other, moves a note and takes it back.

**Independent Test**: the window checks for lasso, keyboard cursor, overlap picker and gesture undo.

**Acceptance Scenarios**:

1. **Given** the active track has four notes and a context track has notes in the same area, **When** the musician drags
   a rectangle over empty space around two active notes, **Then** exactly those two are selected, the count is stated in
   words, and the song is unchanged.
2. **Given** the roll has the keyboard focus, **When** Ctrl+Right is pressed twice and then Ctrl+Shift+Right, **Then** the
   note cursor is on the second note and then two notes are selected.
3. **Given** two notes of the active track lie on each other, **When** the musician drags there, **Then** nothing moves
   and a list of both notes opens; Down and Enter select the other note.
4. **Given** a selected note, **When** it is dragged to another place, **Then** the song has one more undo step and one
   undo gives the exact song; a drag given up with Escape adds no step.

### User Story 2 - Read the roll (Priority: P1)

The musician tells active, context and selected notes apart without colour, sees the piano keys beside the rows, drum
names on a drum track, the key and chord guides when asked for, and brings the whole song into view.

**Independent Test**: the window checks for non-colour cues, zoom and fit, guides, drum lanes and keyboard strip.

**Acceptance Scenarios**:

1. **Given** an active and a context track, **When** the roll is drawn, **Then** context notes differ from active notes by
   outline or pattern, and selected notes by a wider outline, not by colour alone.
2. **Given** a song longer than the view, **When** X is pressed, **Then** every note of the song is in view; Ctrl+= then
   shows fewer ticks per pixel, and Z brings the selected notes into view.
3. **Given** guides are off, **When** K and J are pressed, **Then** the scale and chord guides are drawn with patterns and
   named in words; pressing both again gives the same picture as before.
4. **Given** the drum part becomes the active track, **When** the roll is drawn, **Then** its rows are named with General
   MIDI percussion names in the strip and in the description, not with piano keys.
5. **Given** a pitched active track, **When** the roll is scrolled or its rows are resized, **Then** every key of the strip
   beside it lies on the row of the same pitch, and clicking the strip never changes the song.

### Edge Cases

- A song with no notes: fit does nothing and says so (existing `test_layered_roll_navigation` emptySongNothingToFit).
- A locked track or note refuses the gesture without an undo step (existing `test_layered_roll_move`).
- Losing the focus during a drag gives the gesture up (existing `test_layered_roll_focus`).

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Context, active and selected notes in the window's roll MUST differ by outline or pattern as well as colour.
- **FR-002**: A drag on empty space MUST select exactly the active track's notes it covers and state their count in words.
- **FR-003**: Ctrl+Left and Ctrl+Right MUST move the note cursor; with Shift they MUST extend the selection.
- **FR-004**: A drag on overlapping notes MUST change nothing and open a list from which one note is picked by keyboard.
- **FR-005**: One completed gesture MUST be one undo step whose undo gives the exact song; an abandoned one MUST add none.
- **FR-006**: X MUST bring all notes into view, Z the selected notes, and Ctrl+= and Ctrl+- MUST change the time zoom.
- **FR-007**: K and J MUST switch the scale and chord guides, drawn with a pattern and named in words; off MUST restore the
  earlier picture exactly.
- **FR-008**: A track on channel 10 MUST show General MIDI percussion names as lanes, any other track piano keys.
- **FR-009**: The keyboard strip MUST show each key on the row of its pitch after every scroll and row zoom.
- **FR-010**: Only FR-005's completed gesture MUST change the song; every other action above leaves it byte-identical.

## Success Criteria *(mandatory)*

- **SC-001**: Nine named checks, one per behaviour of AC-1, pass in the studio window without a network or a sound device.
- **SC-002**: With each behaviour switched off in the program, one at a time or together, its own check fails.
- **SC-003**: No behaviour of AC-1 is left without a check; anything not met is named as open in the hand-back.

## Assumptions

- The window is the Studio 2.0 window at the Professional level, Edit workspace, software drawing.
- MG-411 and the features in the table are on the main line.

## Out of Scope

- New gestures, keys or drawing; frame time (MG-3081); listening and human judgement.
