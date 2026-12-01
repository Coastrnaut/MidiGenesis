# Feature Specification: MG-398 Context inspector

**Feature Branch**: `worktree-agent-ade5b958be22aaf8b` (spec directory `398-mg-398-context-inspector`)

**Created**: 2026-12-01

**Status**: Draft

**Input**: User description: "MG-398 Context inspector: Show selected track/notes/region, properties and lock state. Define prioritized user journeys, functional and nonfunctional requirements, non-goals, error states, data ownership and acceptance: Selection shared between views; edits routed through workspace service. Preserve existing functionality and approved Round 3 decisions."

**Context**: The Studio 2.0 shell (MG-392..MG-397) has one shared selection per window (MG-434/435/419: selected tracks
with an active track, one bar/tick range, selected note IDs) used by the arrangement timeline and the layered piano
roll. Properties and locks are scattered today: the Tracks panel (mute, solo, lock), the Track manager (name,
instrument, group), the Section inspector, region locks (MG-443) and the roll's velocity lane. The information
architecture places an inspector on the right of the Edit workspace at the Professional level. Every song change must
be one document step, which in a workspace is one compare-and-commit version with lock checks (MG-327).

## Clarifications

### Session 2026-12-01

Autonomous run: documented reversible defaults, not owner approvals. No owner blockers identified.

- Q: What does the inspector show when notes and a range are both selected? → A: Notes take precedence (the most specific selection); the range is summarised in one line below. With only tracks selected it shows the active track.
- Q: Are inspector edits applied while typing? → A: No. Each edit is committed by an explicit Apply button or Enter on the field (one gesture = one version); nothing is written while a value is being typed.
- Q: How are inspector edits checked against locks? → A: Twice: the inspector's Qt-free operation refuses locked notes, locked tracks and region-locked material before any change (reason names the lock), and the document/workspace commit path keeps its own lock check; a refusal from either changes nothing.
- Q: Does a multi-track note edit need the MG-414 bulk confirmation? → A: No separate confirmation: the inspector lists the affected tracks on its Apply button tooltip and spoken name, and the edit is one undo step; the roll's gesture confirmation stays for pointer edits.
- Q: Where does the inspector live in the classic studio? → A: Nowhere; it is a Studio 2.0 shell dock only (classic unchanged until parity), like the other shell-only panels.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - See what is selected and whether it is locked (Priority: P1)

The musician selects a track, some notes or a bar range in any view; the inspector shows what is selected and its
properties - track name, role, channel, instrument, mute/solo/lock; for notes the count, pitch range, velocity range,
start and end; for a range the bars, the tracks and the sections it covers - plus the lock state as text (track lock,
locked notes, locked chords and sections, region locks covering the selection).

**Why this priority**: The core acceptance: selection shared between views.

**Independent Test**: Change the selection through the shared selection model (as the timeline or roll does); the
inspector shows the same selection and properties computed independently from the song.

**Acceptance Scenarios**:

1. **Given** notes are selected in the piano roll, **When** the inspector is read, **Then** it lists those notes' count,
   pitch range and velocity range and how many of them are locked.
2. **Given** a bar range is selected on the timeline, **When** the inspector is read, **Then** it shows the bars, the
   tracks, the sections covered and the region locks overlapping it.
3. **Given** nothing is selected, **When** the inspector is read, **Then** it says "Nothing selected" and offers no edit.

---

### User Story 2 - Edit selected material through the workspace (Priority: P1)

From the inspector the musician sets the velocity of the selected notes, transposes them by semitones, locks or unlocks
them, renames the active track, changes its instrument or toggles its lock. Each edit is exactly one document step (one
workspace version when attached) and refuses locked material with a reason.

**Independent Test**: Each inspector edit produces exactly one new stored version with the expected change; an edit of
locked material is refused with the lock named and nothing is stored; undo reverts it.

---

### User Story 3 - Inspector follows the song (Priority: P2)

After undo, redo, an approval or another view's edit, the inspector shows the new values; when selected notes no longer
exist, it shows only the ones that do and says how many disappeared.

### Edge Cases

- Selected note IDs that no longer exist (deleted by undo): counted as missing, never edited.
- Notes across several tracks: shown per selection total, with the number of tracks; edits apply to all selected notes
  only when none is locked (all or nothing).
- A locked track: its properties are shown read-only with "Locked" text; Lock/Unlock remains available (the person may
  change locks).
- Read-only workspace (second window): every edit control is disabled with the reason.
- Velocity outside 1..127 or transposition beyond 0..127: refused before any change.
- Empty song: "Nothing selected".
- The song changed between display and Apply (another view, undo, approval): the edit is rebuilt from the current
  song and committed through the document path, which the workspace refuses when its base is stale; the inspector shows
  the refusal and refreshes.
- Notes and a range both selected: the notes are inspected; the range is summarised in one line.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The inspector MUST read the window's single shared selection (tracks with active track, range, notes);
  it MUST NOT keep its own selection.
- **FR-002**: The inspector MUST show for the active track: name, role, channel (1-16), instrument (GM program number
  and name), note count, mute, solo and lock; for selected notes: count, tracks, pitch range (note names), velocity
  range, first start and last end (bar.beat), locked count, missing count; for a range: bars, tracks, sections, note
  count, locked material and covering region locks.
- **FR-003**: Lock state MUST be shown as text (not colour alone) for track, notes, chords, sections and region locks.
- **FR-004**: Edits MUST be: set velocity (1..127) and transpose (-24..+24) of the selected notes, lock/unlock selected
  notes, rename the active track, set its instrument, lock/unlock it. Each MUST go through the document's single apply
  path (one undo step; one compare-and-commit version when attached), committed only by an explicit Apply or Enter.
- **FR-005**: Edits that change locked material (note lock, track lock, region lock) MUST be refused with a reason
  naming the lock; lock and unlock commands themselves are allowed for the person.
- **FR-006**: The inspector MUST refresh on every song publish and selection change, and show missing notes as a count.
- **FR-007**: The inspector MUST be one dock (`dockInspector`, "Inspector") in the Studio 2.0 shell, on the right, in
  the Professional Edit and Arrange layouts and reachable from View > Panels at both levels; classic unchanged.
- **FR-008**: Every inspector control MUST have a spoken name and be reachable by keyboard.
- **FR-009**: The property derivation and edit operations MUST be usable without the GUI toolkit (core build); the
  inspector never contacts a provider or the network.

### Non-Goals

- Editing tempo, key, meter, chords or sections from the inspector (section inspector, harmony lane exist); colour.

### Key Entities

- **Inspection** (derived): kind (nothing, track, notes, range), property rows (label, value, locked), lock lines,
  missing count, enabled edits.
- **Inspector edit**: kind, target IDs, value; produces one song mutation.

### Data ownership

The song (via the document / workspace) owns all values; the shared selection is view state of the window; the
inspector stores nothing.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: For 300 random selections over random songs, every inspector value equals an independent computation.
- **SC-002**: Selections made through the timeline's and roll's shared selection appear in the inspector with zero
  extra actions (same selection object).
- **SC-003**: On a real workspace, each of 6 inspector edit kinds (8 commands) yields exactly one new stored version; each locked
  case yields zero versions and a reason naming the lock.
- **SC-004**: Existing shell, roll, timeline, track manager and region lock tests pass unchanged.

## Assumptions

- Instrument names use the existing General MIDI program name table.
- Bar.beat positions use the song's time map (as the MG-396 transport readout).
