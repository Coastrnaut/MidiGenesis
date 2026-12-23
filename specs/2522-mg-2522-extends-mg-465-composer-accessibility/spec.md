# Feature Specification: MG-2522 Extends MG-465 Composer accessibility

**Feature Branch**: `feat/r7-g114-studio-window` (spec directory `2522-mg-2522-extends-mg-465-composer-accessibility`)

**Created**: 2026-12-22

**Status**: Draft

**Input**: "MG-2522 Extends MG-465 Composer accessibility. Rule-8 addition to the passed MG-465. Source R8-249. AC-1: show
note name lock state @ accessibility-tree (backlog.r8_249.ac01, planted). AC-2: an announcement includes an actionable next
step, with the selected note and focus identity unchanged: focus retained on a roll note selection while an outcome is
announced (covered codex-wave-010:99). AC-3: approval-failure announcement and narrow tab-strip reachability via keyboard;
real screen-reader output out of scope (covered CX013-0092)."

**Design basis**: MG-465 (composer controls reachable by keyboard, Narrator-compatible names, outcomes announced through
the MG-537 alert center), MG-413/MG-415 layered roll accessibility (each note an item of the roll's accessibility tree,
named with pitch, position, length, velocity, track and states), MG-443 region locks (a lock over a tick range with a
written reason), MG-2161 (a roll refusal shown in the status bar), MG-454 approval inbox (refused decisions kept in the
status line).

## Clarifications

### Session 2026-12-22

Autonomous run: documented reversible defaults under the owner's standing instruction, not owner approvals.

- Q: How is a refused approval produced in the check? → A: The waiting item is decided once through the workspace (as
  another window would), then Approve is pressed on the inbox row that still shows it; the workspace refuses the second
  decision. The next step is "Choose Refresh to read the inbox again, then decide the items that still wait."
- Q: What next step does each roll refusal kind give? → A: Track locked: "Unlock the track in Track controls, or choose
  another track with Alt+Down."; note locked (note or region lock): "Unlock it first, or choose another note with
  Ctrl+Right."; out of the edit scope: "Choose an editable track with Alt+Down."; any other refusal: "Choose another note
  with Ctrl+Right, or press Esc to clear the selection."
- Q: Which edit key triggers the refused roll edit in the check? → A: Alt+Shift+Left (shorten the end edge, MG-421) on a
  selected one-tick note, focus on the roll; the roll refuses it because a note cannot be shorter than one tick. Locked
  notes (note or track lock) cannot be selected on the roll, so no edit of them reaches a refusal (found at implement,
  lead decision under the standing autonomy rule).
- Q: How are the checks registered? → A: backlog.r8_249.ac01..ac03 with ac01_planted, ac02_planted and ac03_planted, each
  a slot of one Qt test, offscreen with a 600 s timeout. The planted variants apply the same oracle to a reproduction of
  MG-465's passed behaviour (names without region-lock words; a roll and an inbox wired to their status lines only), so
  the product carries no test-only switch.

## Gap found in MG-465's passed behaviour

- A note's spoken name says "locked" only for a note lock or a track lock. A note protected by a region lock (MG-443) is
  read as an ordinary editable note and its item is not marked read-only, although every edit of it is refused.
- When the roll refuses an edit (a lock, a track outside the edit scope), the reason is written in the status bar only.
  It is not announced, and it gives no next step.
- A refused approval decision is written in the inbox's status line only: it is not announced.
- MG-465 visited the composer tabs at the window's default width only; on a narrow composer pane the tab strip scrolls and
  no check proves that a tab scrolled out of view is reached by keyboard and brought into view.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - The lock state of a note is in its spoken name (Priority: P1)

A screen-reader user moves the note cursor through a song where a chorus is protected by a region lock. Each note in the
chorus is read as locked, with the lock's reason, and is read-only in the accessibility tree; notes with a note or track
lock keep their current wording.

**Why this priority**: Without it the person tries edits that are refused without knowing why.

**Independent Test**: A song with a note lock, a track lock, a region lock (reason "Chorus is final") over some notes and
a time-only region lock; read each note's item in the roll's accessibility tree.

**Acceptance Scenarios**:

1. **Given** a note inside a region lock with the reason "Chorus is final", **When** its item is read, **Then** the name
   contains "locked by a region lock: Chorus is final" and the item is read-only and not selectable for editing.
2. **Given** a note inside a time-only region lock, **When** its item is read, **Then** the name says that its start and
   length are locked by the region lock, and the item stays editable (pitch and velocity may change).
3. **Given** notes with a note lock or a track lock, **When** read, **Then** their names are exactly as before (", locked").
4. **Given** an unlocked note outside every region lock, **When** read, **Then** its name has no lock words.
5. **Planted**: with the region-lock words removed (MG-465's passed state), the region-locked note's name has no lock
   words and the check fails.

### User Story 2 - A refused roll edit is announced with a next step, without moving focus (Priority: P1)

The person has a note selected on the roll and presses a key that edits it (for example Alt+Shift+Left to shorten it), but the
roll refuses the edit. The studio announces the refusal, names the selected note and says what to do next; keyboard focus stays
on the roll, the same note stays selected and the note cursor does not move.

**Independent Test**: In the Studio 2.0 window, focus the roll, select a one-tick note, press Alt+Shift+Left; read the alert history,
the focus widget, the roll's selection and its cursor note.

**Acceptance Scenarios**:

1. **Given** a selected one-tick note and focus on the roll, **When** Alt+Shift+Left is pressed, **Then** one
   assertive announcement is posted whose text contains the refusal reason, the selected note's words and a next step
   (for this general refusal: choose another note with Ctrl+Right or press Esc to clear the selection).
2. **Given** the same, **Then** the focus widget is the roll, the selection holds the same one note and the cursor note is
   unchanged, before and after the announcement.
3. **Given** the same refusal twice, **Then** it is announced twice (each refusal is an outcome the person caused).
4. **Planted**: with the roll's refusal shown in the status bar only (MG-465's passed state), no announcement is posted.

### User Story 3 - A refused approval is announced; a narrow tab strip is reachable by keyboard (Priority: P2)

On a narrow composer pane the person reaches every composer tab by keyboard, selects a stale proposal and approves it. The
decision is refused; the refusal is announced with a next step, and focus stays on the inbox.

**Independent Test**: Composer pane 320 px wide with a song workspace open; the Right arrow on the focused tab bar through the composer tab bar from the
first tab to the last; then approve a waiting item that the workspace refuses.

**Acceptance Scenarios**:

1. **Given** the composer tab bar at 320 px with tabs scrolled out of view, **When** the Right arrow on the focused tab bar is pressed repeatedly,
   **Then** every tab becomes current in order (the Approvals view lives in the Review hub in the studio2 shell, MG-600), and the current tab's rectangle lies inside the
   visible part of the bar each time.
2. **Given** a waiting item whose decision the workspace refuses, **When** Approve is pressed, **Then** one assertive
   announcement is posted with "Not approved", the reason and a next step, and focus stays in the inbox. End to end in
   the studio window (review 2026-12-22): the waiting plan is in the window's own song workspace, the inbox is 320 px
   wide, the row is chosen with the arrow keys and Alt+A is pressed; the studio's own wiring posts the announcement.
3. **Planted**: with the refusal kept in the status line only (MG-465's passed state), no announcement is posted.

### Edge Cases

- A note covered by several region locks: the name names the first lock by id order that protects it fully; time-only and
  edit-only locks are named only when no full lock covers it.
- A note with a note or track lock that is also inside a region lock: the name keeps ", locked" and adds the region
  words after it ("..., locked, locked by a region lock: <reason>"), so both reasons are heard.
- A region lock on chosen tracks: notes on other tracks are not marked.
- A refusal while no note is selected: the announcement has no "Selected:" part; the reason and next step stay.
- A stored region lock value that cannot be read: notes are not marked (the edit path fails closed separately).
- A refusal without a known code: the next step is the general one (choose another note with Ctrl+Right or press Esc).
- An announcement while no assistive technology is active: the status text is still shown; nothing else changes.
- The Studio window's status bar shows the announcement text, so it now reads the roll's own words first (MG-2161 FR-008
  still holds: they are kept unchanged at the start) and then the next step (review 2026-12-22, macOS batch P finding:
  MG-2161's status bar test compared the whole text and now checks that it starts with the roll's words).

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: A note's spoken name MUST state a region lock that protects it: "locked by a region lock: <reason>" for a
  lock of all aspects, "start and length locked by a region lock: <reason>" for a time lock, "pitch and velocity locked
  by a region lock: <reason>" for an edit lock.
- **FR-002**: A note under a full region lock MUST be read-only and not selectable in the accessibility tree; under a time
  or edit lock it stays editable.
- **FR-003**: The names of notes without region locks MUST stay byte-identical to MG-465's.
- **FR-004**: A refused roll edit MUST be announced (assertive) with the reason, the selected note's words and a next step
  chosen from the refusal kind: a locked track "Unlock the track in Track controls, or choose another track with
  Alt+Down."; a locked note "Unlock it first, or choose another note with Ctrl+Right."; a region lock "Remove the region
  lock in the Region locks panel, or choose a note outside it with Ctrl+Right."; out of scope "Choose an editable track
  with Alt+Down."; otherwise the general step (review 2026-12-22: the lock wordings were not stated or checked).
- **FR-005**: The announcement MUST NOT move keyboard focus, change the selection or move the note cursor.
- **FR-006**: A refused approval decision MUST be announced (assertive) with "Not approved" or "Not rejected", the reason
  and a next step; focus stays where it was.
- **FR-007**: Every composer tab MUST be reachable with the Right arrow on the focused tab bar on a 320 px composer pane, and the current tab MUST be in
  the visible part of the tab bar.
- **FR-008**: Each acceptance criterion MUST have a planted variant that MG-465's passed behaviour fails.
- **FR-009**: No menu item, keyboard shortcut, stored song or project format changes; tests run offscreen with a timeout.

### Key Entities

- **Lock words**: the part of a note's name that states its lock and reason.
- **Refusal announcement**: reason + selected note + next step, posted as an assertive alert.

## Success Criteria *(mandatory)*

- **SC-001**: 4 of 4 lock cases read as specified (full region, time region, note/track unchanged, unlocked).
- **SC-002**: 1 announcement per refused roll edit, with focus, selection and cursor unchanged in 100 % of the checks.
- **SC-003**: Every composer tab (100 %) is reached by the Right arrow on the focused tab bar at 320 px and is visible when current.
- **SC-004**: A refused approval produces exactly 1 assertive announcement containing a next step.
- **SC-005**: 3 of 3 planted variants fail as expected.

## Assumptions

- Real screen-reader output (Narrator) is out of scope; the accessibility tree and the studio's alert history stand in
  for it (MG-540 stays owner-pending).
- The alert center is the one place outcomes are announced (MG-537); a new alert kind for roll edits is added.
- The 320 px width stands for a narrow pane; the tab bar scrolls (no wrapping), as now.
