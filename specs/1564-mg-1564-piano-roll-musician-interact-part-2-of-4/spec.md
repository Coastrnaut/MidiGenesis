# Feature Specification: MG-1564 Initial-axis drag, keyboard reach in dense chords, open a finding in the roll

**Feature Branch**: `spec/mg-1564-roll-interact-2` (spec ahead; built later)
**Created**: 2026-12-23
**Status**: Draft
**Input**: Ledger MG-1564 (CAP-0197, R7-G119). AC-1/AC-2 merged into CAP-0192 AC3; AC-3 backlog.cap_0197.ac03_drag_keeps_initial_axis; AC-4 backlog.cap_0197.ac04_keyboard_reaches_dense_notes; AC-5 (AC-6 merged) backlog.cap_0197.ac05_open_finding_in_roll.

## What is there at 5a4c65af3e (refute first)

- AC-1/AC-2: met elsewhere. backlog.cap_0192.ac03_roll_uses_system_contrast_palette is registered. Nothing to build; only its pass is cited.
- AC-3: no initial-axis drag option exists in the roll. Open.
- AC-4: the keyboard note cursor walks only the notes that can be edited. Locked notes are skipped, so in a passage with locked notes some notes cannot be reached. None of the three new tests is registered. Open.
- AC-5: opening a finding from the roll's voice-leading findings list (MG-1565) selects the finding's notes, but it refuses when a note is outside the edit scope, never makes the finding's track active, and does not scroll. Open.

## Clarifications

### Session 2026-12-23

- Q: How does the initial-axis option decide the axis? → A: A roll option "Keep the first drag direction" (in the roll's More menu, off at each start; like snap and "Hear notes while dragging them" it is not saved). With it on, a move-drag locks to the axis of the first 6 pixels of travel: mostly horizontal keeps every note's pitch, mostly vertical keeps every start. A tie (equal) locks to time. With it off, today's behaviour is unchanged: a free drag, and Shift held limits the move to the axis with the larger displacement so far, re-evaluated on every move (MG-421), which is how pitch can drift today.
- Q: How do the option and Shift combine? → A: With the option on, every move drag is locked to its first-6-px axis for the whole drag, with or without Shift; the axis is never re-evaluated. Resizes are not affected (as for Shift today).
- Q: What does "reach" mean for a locked note? → A: The note cursor stops on locked notes in the same order as other notes (start, pitch, id), the status line and accessible text say "locked", and the selection stays empty on that stop, so every edit key is refused with the existing refusals (`pianoroll.empty_selection` for selection edits; `pianoroll.note_locked` or `pianoroll.track_locked` for keys aimed at the cursor note); the song is unchanged. The scope's other rules (hidden tracks, other tracks outside a multi-track edit) are unchanged.
- Q: Which track becomes active when a finding spans two tracks? → A: The track of the finding's first note (the one the cursor lands on today). The other note is selected too when it is in the new edit scope; otherwise only the first track's note is selected and the status line names the other track (replacing today's refusal of the whole finding).

- Q: How does a musician get the findings list of the roll? → A: Today not at all: nothing in the studio fills it (MG-1565
  built the list, its tests fill it). FR-006 adds the entry "List voice-leading findings" to the roll's More menu. The other
  way to a finding, the Finding audition panel (MG-3113, MG-4127), stays as it is.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Drag along one axis (Priority: P2)

A musician drags notes sideways and wants their pitch to stay, even when the hand slips up or down.

**Why this priority**: a slip of the hand changes notes that should only move in time; the person can still use Shift today.

**Independent Test**: cap_0197.ac03 on the roll through the main window.

1. **Given** the option on and a selection of three notes, **When** a drag goes 40 px right and 5 px down and then on to 40 px right and 60 px down, **Then** every note's pitch is unchanged and the starts moved.
2. **Given** the option on, **When** a drag moves mostly up, **Then** every start is unchanged.
3. **Given** the option off, **Then** the same drag changes pitch.
4. **Given** a planted drag that picks the axis from the whole displacement so far instead of the first 6 px, **Then** scenario 1 fails.

### User Story 2 - Reach every note from the keyboard (Priority: P1)

A musician without a mouse wants to reach every note, locked ones too.

**Why this priority**: with locked notes skipped, a person who works by keyboard can't hear or check them.

**Independent Test**: cap_0197.ac04 on a dense chord passage (four bars of five-note chords, one chord's notes locked, the last bar's notes late in the bar).

1. **When** the musician presses Ctrl+Right from the first note to the end, **Then** the cursor visits every note once, locked ones included, in (start, pitch, id) order.
2. **Given** the cursor on a locked note, **When** an edit key (move, delete, velocity, length), **Then** it is refused (empty selection or lock refusal, see Clarifications; the note menu is refused there too, since it works on the selection) and the song revision is unchanged.
3. **Then** after the whole walk the song revision is unchanged.
4. **Given** a planted order that skips locked notes (today's), **Then** scenario 1 fails on the count.

### User Story 3 - Open a finding in the roll (Priority: P1)

A musician opens a finding and wants to see its notes at once.

**Why this priority**: a finding that can't be opened where it is can't be checked or repaired.

**Independent Test**: cap_0197.ac05 through the main window: a finding on another track, in a bar outside the view.

1. **When** the musician opens the finding (Enter on its row), **Then** the finding's track is active, the view shows the finding's bar, and its notes are selected.
2. **Given** the first note's track hidden, not editable or outside a multi-track edit, **Then** the finding is refused with that
   track's name and the selection stays.
3. **Given** the second note on another track outside the edit scope, **Then** the first track's note is selected and the status line names the other track.
4. **Given** a planted open that leaves the view at the song start, **Then** scenario 1 fails.
5. **When** the musician chooses List voice-leading findings, **Then** the findings between the tracks shown are listed below
   the roll (FR-006).

### Edge Cases

- A finding whose notes no longer exist: the existing refusal stays.
- Drag shorter than 6 px when released: the axis rule does not apply; nothing moves beyond today's behaviour.
- A passage where every note is locked: the cursor still walks; every edit is refused. A track locked as a whole is outside
  the edit scope and is not walked, as before.
- A finding whose first note is locked: its bar is shown and the cursor stops on the note; it is not selected. When the
  whole track is locked, its bar is shown and the status line says that the track is locked.
- Nothing found, or a song the rules do not read (another metre, notes off the grid): said in the status line, no list.

## Requirements *(mandatory)*

- **FR-001**: The roll MUST offer the initial-axis option; with it on a move-drag keeps the axis of its first 6 px.
- **FR-002**: The keyboard note cursor MUST reach locked notes as read-only stops; edits on them are refused.
- **FR-003**: Opening a finding MUST make its first note's track active, show its bar and select those of its notes that can be edited there;
  a note left out MUST be named in the status line, and a first note on a track that is hidden or not editable MUST be refused.
- **FR-004**: Each AC MUST have a test on the user's way and a planted fault that fails it. Planted faults are patch files
  outside the repository, never a switch in the code or a copy in the test.
- **FR-005**: The guide (docs/guides/professional.md, the piano roll and its cursor keys) MUST name the option, say that
  locked notes are stops and say what opening a finding does.

- **FR-006**: The roll MUST offer a way to list the voice-leading findings between the tracks shown, and say when there is
  nothing to list or the song cannot be checked.

## Success Criteria *(mandatory)*

- **SC-001**: the three new tests pass and their three planted faults are caught; cap_0192.ac03 is cited for AC-1/AC-2.
- **SC-002**: the existing selection, drag and findings tests (tests/core_standalone/pianoroll_selection_check.cpp, pianoroll_tools_check.cpp, the MG-1565 findings tests in tests/gui/test_layered_roll_interact.cpp) pass, with any change to the locked-note order named in the converge table, and the refusal of a finding with one note outside the scope, which goes.
- **SC-003**: docs/guides/professional.md names the option, says that locked notes are stops and says what opening a finding does (FR-005).

## Assumptions

- The locked-note change alters the MG-419 cursor order (editable notes only). That is a public behaviour change; we read the ledger as asking for it. If the lead rules otherwise, AC-4 needs a separate read-only walk instead.
- Size: about 4 h (AC-3 1.5 h, AC-4 1.5 h, AC-5 1 h); over 3 h, so a split AC-3 / AC-4+AC-5 is proposed.
