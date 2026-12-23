# Feature Specification: Guided export with the keyboard alone (MG-1522)

**Feature Branch**: `feat/r7-g092-export`
**Created**: 2026-12-22
**Status**: Draft
**Input**: CAP-0173 part 2 of 2, AC-1: the export dialog can be completed with the keyboard alone, writes the .mid
file, and an accessibility scan of the dialog finds no unnamed control. Test
`backlog.cap_0173.ac01_export_dialog_keyboard_only`; fail case: a control in the dialog has no accessible name, or a
step needs the mouse.

## Clarifications

### Session 2026-12-22

- Q: Which status text proves the keyboard-only export finished? → A: the dialog's existing completion line, starting "Exported " (no new text).
- Q: How are the planted contrasts made without changing the product? → A: in the test, on the open dialog: one control's accessible name and text are cleared, and one control's focus policy is set to no focus; each must be reported naming its object name.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Export a song without a mouse (Priority: P1)

A musician who uses only the keyboard (or a screen reader) opens File > Guided export, moves through every control
with Tab, types the folder, and presses Export with its shortcut; the song's MIDI file is written.

**Why this priority**: it is the whole acceptance (AC-1).

**Independent Test**: open the dialog on a planted song, drive it with key events only, and check that the song's .mid
file exists in the typed folder.

**Acceptance Scenarios**:

1. **Given** the guided export dialog is open, **When** the person presses Tab repeatedly, **Then** focus reaches each
   of its controls: the seven check boxes, the folder field, Browse, the name field, the two file lists, Export and
   Close, and comes back to where it started.
2. **Given** focus is on the folder field, **When** the person types an existing folder with the keyboard and presses
   the Export shortcut (Alt+E), **Then** `<folder>/<name>/<name>.mid` is written and the status line starts with "Exported ".

### User Story 2 - Every control has a name (Priority: P1)

A screen-reader user hears a name for every control of the dialog.

**Independent Test**: run the studio's accessibility naming scan over the dialog; it reports no defect.

**Acceptance Scenarios**:

1. **Given** the dialog, **When** the naming scan runs over it, **Then** it reports 0 unnamed controls.
2. **Given** a planted copy of the dialog with one control's name removed, **When** the scan runs, **Then** it reports
   that control.
3. **Given** a planted copy with one control taken out of the Tab order, **When** the Tab walk runs, **Then** that
   control is reported as unreachable.

### Edge Cases

- The status line is not a focus stop (it is read out when it changes); it is not counted as a control the Tab walk must
  reach.
- Export is disabled until a folder is given ("Choose a destination folder."), so the Tab walk counts it after the
  folder has been typed.
- The Browse button opens a folder chooser; the walk only needs to reach it, as the folder can be typed.
- A disabled control (section clips on a song without sections) is skipped by Tab; the planted song has sections so all
  seven boxes are enabled.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Every control of the guided export dialog that can take focus MUST be reachable with Tab, in a cycle.
- **FR-002**: The dialog MUST be completable with key events only: typing the folder and pressing Alt+E writes the
  song's .mid file.
- **FR-003**: The studio's naming scan MUST report no unnamed control in the dialog.
- **FR-004**: The test MUST include two planted contrasts made on the open dialog (one control's name and text cleared;
  one control set to take no focus) that are reported with the control's object name.
- **FR-005**: The dialog changes only if the test finds a defect; exported bytes do not change.

## Success Criteria *(mandatory)*

- **SC-001**: 14 of 14 focusable controls are reached by the Tab walk.
- **SC-002**: The export completed with keys only writes 1 song .mid file (plus the other files of the default answers).
- **SC-003**: The naming scan reports 0 defects; both planted contrasts are reported.

## Assumptions

- "The export dialog" is the studio's guided export (MG-524), the dialog that writes the song's .mid file.
- The scan is the studio's existing accessible naming check (used by the round 4 accessibility gate).
- The test runs offscreen with no audio device and no provider.
