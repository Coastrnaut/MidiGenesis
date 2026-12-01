# Feature Specification: MG-499 Side-by-side roll

**Feature Branch**: `499-mg-499-side-by-side-roll`

**Created**: 2026-12-01

**Status**: Draft

**Input**: User description: "MG-499 Side-by-side roll: Synchronize scroll, zoom and selection for base/candidate. Define prioritized user journeys, functional and nonfunctional requirements, non-goals, error states, data ownership and acceptance: Both views immutable; no edit until intentional promotion. Preserve existing functionality and approved Round 3 decisions."

**Dependency and data ownership**: Depends on MG-498 (note diff). The layered roll (MG-407..431) can draw any song and
navigate by scroll, zoom and keyboard; stored candidates (MG-363) are approved only through the person's
compare-and-commit (the approval inbox MG-454 and the mode decisions). What is missing is a comparison view that shows
the base version and a candidate in two rolls that move together, where nothing can be edited. This feature owns only
view state (positions, zoom, selection); the songs are read-only copies and the only path to change the song stays the
existing approval path, reached by an explicit, confirmed promotion request.

## Clarifications

### Session 2026-12-01

Autonomous run (worktree agent rules): documented reversible defaults, not owner approvals. No owner blocker found.

- Q: Are the two rolls above each other or left and right? → A: Above each other (base on top, candidate below) so both share the full width and one time axis; the labels say which is which.
- Q: Which view properties are synchronized? → A: Horizontal scroll, vertical scroll, time zoom and row height; each roll keeps its own size, layer colours and the selection mapping described in FR-003.
- Q: What does "promotion" do inside this panel? → A: Only asks for confirmation and then emits a request carrying the candidate record; the host's existing approval path (MG-454 inbox decision or the person's compare-and-commit) commits or refuses it. The panel never writes.
- Q: How is immutability demonstrated? → A: Both rolls get an edit sink that refuses every note and controller edit (pianoroll.read_only) and counts refusals; the test tries delete, move, draw on both sides and compares the song bytes, the stored candidate bytes, the workspace event count and the main head before and after.
- Q: Can notes be selected in a read-only roll? → A: Yes (navigation and comparison need it); selection is view state and never written.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Look at base and candidate together (Priority: P1)

The musician opens a stored candidate side by side with its base: two rolls, each labelled with what it shows ("Base:
version ...", "Candidate: ... role, profile, scripted test result (mock)" where applicable). Scrolling or zooming
either roll, with the mouse or the keyboard, moves the other to exactly the same ticks and pitches.

**Why this priority**: The core of the comparison.

**Independent Test**: Scroll and zoom one roll by API and by keyboard; the other roll's horizontal position, vertical
position and zoom are equal afterwards.

**Acceptance Scenarios**:

1. **Given** both rolls shown, **When** the base roll is zoomed and panned, **Then** the candidate roll shows the same
   first tick, the same top pitch and the same zoom.
2. **Given** focus in the candidate roll, **When** the person pages up one octave and zooms in by keyboard, **Then** the
   base roll follows.

---

### User Story 2 - Select the same notes on both sides (Priority: P1)

Selecting notes on one side selects the same notes (by identity) on the other; notes that exist only on one side
(added or removed) are named as having no counterpart instead of being matched by guess.

---

### User Story 3 - Nothing can change here (Priority: P1)

Both rolls refuse every edit (delete, move, draw, keyboard edits) with a message that the view compares versions and
cannot be edited; the base, the stored candidate, the song and the workspace stay unchanged.

**Acceptance Scenarios**:

1. **Given** both rolls, **When** the person tries delete, move and draw on either side, **Then** each attempt is
   refused, and the songs, the stored candidate, the workspace events and the main branch head are unchanged.

---

### User Story 4 - Promote on purpose (Priority: P1)

"Promote candidate..." asks for an explicit confirmation naming the candidate and explaining that the change goes
through approval against the version it was made for. Declining changes nothing; confirming only hands the request to
the approval path (which may still refuse a stale candidate). The comparison itself never writes.

### Edge Cases

- A missing or damaged candidate, or an unreadable base version: an error in the status; nothing shown as compared.
- Showing two songs directly (no stored candidate): promotion is not available.
- A selection containing only notes absent on the other side: the other side's selection becomes empty and the notes
  are listed.
- Different meter or tempo maps on the two sides: positions are synchronized in ticks (the musical grid), not seconds.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The panel MUST show the base version and the candidate in two read-only rolls, each labelled with what
  it shows, including the mock flag when set.
- **FR-002**: Changing horizontal scroll, vertical scroll, time zoom or row zoom in either roll MUST set the other roll
  to the same values (its own size kept), by pointer or keyboard.
- **FR-003**: Selecting notes on either side MUST select the notes with the same stable IDs on the other side and list
  the selected IDs without a counterpart.
- **FR-004**: Every edit attempt on either roll MUST be refused with the code `pianoroll.read_only` and a message, and
  counted.
- **FR-005**: Showing, navigating, selecting and refused edits MUST NOT write to the workspace or change either song or
  the stored candidate.
- **FR-006**: Promotion MUST require an explicit confirmation; only after confirming does the panel request it (by
  candidate record); the panel itself never commits. Declining leaves everything unchanged.
- **FR-007**: All controls MUST have accessible names and be reachable by keyboard; side labels are text.

### Non-functional Requirements

- **NFR-001**: The synchronization and selection mapping logic has no Qt or network dependency.

### Key Entities

- **Synchronized view**: scroll x/y, zoom and row height shared by both rolls.
- **Mapped selection**: IDs present on the other side and IDs without a counterpart.

### Non-goals

- The diff overlay (MG-498) and audio (MG-500/501); merging parts of a candidate (MG-384 selective merge).

## Success Criteria *(mandatory)*

- **SC-001**: After every tested navigation, both rolls report equal scroll, zoom and visible first tick.
- **SC-002**: 100% of edit attempts are refused; 0 events written; candidate bytes and both songs unchanged.
- **SC-003**: Promotion without confirmation emits 0 requests; with confirmation exactly 1.

## Assumptions

- The roll shows the base and the candidate versions exactly as stored (no preview mix or overlay).
- The host connects the promotion request to the person's approval of the stored candidate.
