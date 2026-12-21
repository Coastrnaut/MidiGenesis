# Feature Specification: Piano roll findings and note menu from the keyboard

**Feature Branch**: `feat/g-pianoroll-2`

**Created**: 2026-12-20

**Status**: Draft

**Input**: MG-1565 (CAP-0198; actor musician; artifact piano roll; "interact", part 3 of 4; after the lead's split this id
keeps AC-1 and AC-2, AC-3/AC-4 moved to MG-3777 and AC-5 to MG-3778). AC-1: Pressing Enter on a voice-leading finding
selects the two notes, on their two voices, that the finding names. Test `backlog.cap_0198.ac01_enter_selects_finding_note_pair`
(fail: Enter selects the whole bar or one note). AC-2: Shift+F10 on a note opens its context menu at the note, and
closing the menu returns focus to the note. Test `backlog.cap_0198.ac02_shift_f10_note_menu` (fail: Shift+F10 does
nothing or focus goes to the window after close).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Jump from a voice-leading finding to its two notes (Priority: P1)

A musician checks the voice leading of the song. The piano roll lists each finding (for example "Parallel fifths,
bar 3 beat 1: Soprano and Bass"). The musician moves through the list with the arrow keys and presses Enter on one
finding: exactly the two notes the finding is about, one on each of its two voices, become the selection, and the note
cursor goes to the first of them, so the musician can hear, move or fix them at once.

**Why this priority**: a finding that cannot be reached from the keyboard is of no use to a keyboard-only musician.

**Independent Test**: plant a two-voice song with parallel fifths at a known tick, list its findings in the roll, press
Enter on the finding and check that the selection is exactly the two named notes.

**Acceptance Scenarios**:

1. **Given** a finding that names two voices at a tick, **When** the musician presses Enter on it, **Then** the
   selection is exactly the note of each voice at that tick (two notes, two tracks), nothing else in the bar.
2. **Given** a voice note that started before the finding's tick and still sounds at it, **When** Enter is pressed,
   **Then** that sounding note is the one selected for its voice.
3. **Given** a finding whose notes no longer exist (the song changed), **When** Enter is pressed, **Then** the
   selection is unchanged and the status says why (`pianoroll.finding_note_missing`, naming bar and beat).

---

### User Story 2 - Open a note's menu from the keyboard (Priority: P1)

A musician working with the keyboard has the note cursor on a note. Shift+F10 (or the Menu key) opens that note's
context menu at the note itself, not at the mouse pointer or the window corner. The menu holds the note actions (copy,
duplicate, delete, louder, softer). When the menu closes, chosen or cancelled with Escape, keyboard focus is back on
the piano roll with the same note under the cursor.

**Why this priority**: the context menu is how mouse users reach note actions; keyboard users need the same path.

**Independent Test**: set the note cursor on a note, press Shift+F10, check the menu is open with its top-left corner
inside or at the edge of the note's rectangle, press Escape and check focus and the cursor note.

**Acceptance Scenarios**:

1. **Given** a note under the note cursor, **When** Shift+F10 is pressed, **Then** the note's context menu opens at
   the note's rectangle on screen.
2. **Given** the open menu, **When** it is cancelled with Escape, **Then** the piano roll has keyboard focus and the
   note cursor is on the same note; no edit was made.
3. **Given** the open menu, **When** an action is chosen (for example Delete), **Then** that action runs once through
   the normal edit path (one undo step) and focus returns to the piano roll.
4. **Given** no note under the cursor, **When** Shift+F10 is pressed, **Then** no menu opens and the status says
   "No note under the cursor".

### Edge Cases

- A finding naming fewer or more than two voices (single-voice rules such as range): it is listed but Enter refuses
  with "This finding names one voice" and keeps the selection; the list says which voices it names.
- Two notes of one voice track start at the finding's tick (a chord in that track): the lowest pitch is taken, then
  the lowest note id (FR-001), so the result is always the same.
- A voice track outside the edit scope (focus mode on another track, hidden, locked): the roll selects only notes it
  can edit, so Enter refuses with `pianoroll.finding_out_of_scope`, names the tracks to include (multi-track edit) and
  keeps the selection; it never selects one note of the pair.
- The note cursor's note scrolled out of view: the menu opens at the nearest visible edge of the roll.
- The Menu key behaves like Shift+F10.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The product MUST map a voice-leading finding to its note pair: for each of the finding's two voice
  tracks, the note starting at the finding's tick, else the note sounding at it (start <= tick < end), ties by pitch
  ascending, then note id.
- **FR-002**: The mapping MUST refuse, without any change, a finding that names other than exactly two tracks
  (`pianoroll.finding_not_pair`), a track that does not exist (`pianoroll.finding_track_missing`) and a voice with no
  note at the tick (`pianoroll.finding_note_missing`); each message names the finding's bar and beat.
- **FR-003**: The piano roll MUST offer a keyboard-focusable voice findings list with one row per finding, worded
  "<rule id>, bar B beat b: <voice> and <voice>" (bar and beat 1-based); the list follows the roll in the Tab order and
  is hidden while it has no rows; Enter on a row MUST replace the selection with exactly the pair and put the note
  cursor on the first note of the pair (the upper voice's note).
- **FR-004**: Shift+F10 and the Menu key on the piano roll MUST open the note context menu of the note under the note
  cursor, its top-left corner at the top-left corner of that note's rectangle, clamped into the visible roll.
- **FR-005**: The note context menu MUST hold Copy, Duplicate, Delete, Louder and Softer; each runs the same action as
  its keyboard shortcut (one edit, one undo step).
- **FR-006**: When the note context menu closes for any reason, keyboard focus MUST return to the piano roll and the
  note cursor MUST be on the same note as before (unless the chosen action deleted it).
- **FR-007**: With no note under the cursor, Shift+F10 MUST open no menu and show "No note under the cursor".
- **FR-009**: Enter MUST resolve a listed finding against the current song each time (no cached note ids).
- **FR-010**: After Enter selects a pair, the roll's selection text and accessible description MUST name the two
  selected notes ("2 notes selected" with the cursor note's description), as for any other selection.
- **FR-011**: When a note of the pair is not selectable in the current edit scope, Enter MUST refuse with
  `pianoroll.finding_out_of_scope` naming the tracks to include, and keep the selection unchanged.
- **FR-008**: Selecting a finding's pair MUST NOT change the song (no edit, no undo step).

### Key Entities

- **Voice-leading finding**: a rule id, the two voice names and track indexes it names, and its tick, bar and beat
  (from the located voice-leading checkers).
- **Note pair**: the two notes, one per voice track, the finding is about.
- **Note context menu**: the actions available on the note under the cursor.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: In the acceptance test, one Enter press on a finding selects exactly 2 notes on exactly 2 tracks, and
  they are the planted pair (0 other notes of the bar selected).
- **SC-002**: In the acceptance test, Shift+F10 opens the menu with its anchor within the cursor note's rectangle, and
  after Escape the roll has focus and the same cursor note (2 of 2 checks), with 0 song changes.
- **SC-003**: Every refusal case of FR-002 and FR-007 leaves the song and the selection unchanged.

## Clarifications

### Session 2026-12-20

Answered with documented, reversible defaults (autonomous run, no owner question).

- Q: Where do the findings come from? → A: From the located voice-leading checker's definitions reading (version 1) run
  over the song's pitched tracks in track order, when the musician asks for it (menu "Check voice leading"), never in
  the background.
- Q: Which note of the pair gets the note cursor? → A: The note of the first voice the finding names (role order, the
  upper voice).
- Q: Which actions are in the note menu? → A: Copy, Duplicate, Delete, Louder (+8) and Softer (-8), the same as the
  existing shortcuts Ctrl+C, Ctrl+D, Delete, + and -.
- Q: What happens to the listed findings after the song changes? → A: The list stays until the musician checks again;
  each Enter resolves the finding against the song as it is now (FR-001), so a finding whose notes changed is refused
  (FR-002) rather than selecting other notes. Fixing a finding is out of scope.

## Assumptions

- The located voice-leading checkers (MG-742) and their finding records are reused unchanged.
- The note context menu holds actions that already exist; no new edit kind.
- Selection changes are view state and are never saved or undone.
- Dependencies: none open (MG-742 and the layered piano roll are passed).
