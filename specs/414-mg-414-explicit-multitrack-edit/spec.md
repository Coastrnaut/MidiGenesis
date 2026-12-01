# Feature Specification: MG-414 Explicit multitrack edit

**Feature Branch**: `worktree-agent-a3091436b3dde4677` (spec directory `414-mg-414-explicit-multitrack-edit`)

**Created**: 2026-11-30

**Status**: Draft

**Input**: User description: "MG-414 Explicit multitrack edit: Enable selected tracks and display clear scope before bulk edits. Define prioritized user journeys, functional and nonfunctional requirements, non-goals, error states, data ownership and acceptance: Transactions verify all target IDs and locks, undo exact. Preserve existing functionality and approved Round 3 decisions."

**Context**: Focus mode (MG-413) edits one active track. This feature adds the explicit opt-in to edit several tracks
at once, with the scope shown before any edit that touches more than one track. Edits still go through the
studio-document sink (MG-327 seam).

## Clarifications

### Session 2026-11-30

Autonomous run: documented reversible defaults, not owner approvals. No owner blockers identified.

- Q: Who enforces the confirmation: the gesture code or the edit path? → A: The edit path (sink) is the authority: it refuses multi-track edits whose current scope token differs from the confirmed token (`pianoroll.scope_unconfirmed`), so no input route can bypass it. The rule itself is a Qt-free core function.
- Q: After a refused unconfirmed edit, is the edit kept and applied on confirmation? → A: No. Nothing is queued; the musician confirms (Enter or the confirm action) and repeats the gesture. This avoids applying an edit computed against an older state.
- Q: Does confirmation survive a song change that leaves the scope tracks the same? → A: Yes: the confirmation is bound to the scope token (mode + track IDs). Lock, visibility, editability or choice changes alter the token or remove tracks, so they require re-confirmation.
- Q: How is exact undo demonstrated? → A: Core: snapshot before each randomized edit equals the result of undoing through the same snapshot history type used by the studio document; GUI: a bulk drag and a keyboard transpose through StudioDocument followed by undo give byte-identical song JSON.
- Q: How are stale targets injected in the randomized test? → A: Between producing an edit and applying it, the driver randomly locks a target note or its track, deletes a target, moves a target to another track, or changes the chosen tracks; each must refuse with no change.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Choose the tracks to edit together (Priority: P1)

The musician wants to shift the bass and the chords one beat later. They switch the roll to multi-track editing and
pick bass and chords. The roll then states which tracks are in the edit scope and which visible tracks are not (and
why: hidden, locked, not editable, not chosen). Only notes of the chosen tracks can be selected or changed.

**Why this priority**: Scope: "enable selected tracks".

**Independent Test**: Build a multi-track scope from chosen tracks with a mix of hidden, locked and non-editable
ones; the scope contains exactly the chosen tracks that are visible, editable and unlocked; every other track appears
in the exclusion list with its reason; gestures on excluded tracks change nothing.

**Acceptance Scenarios**:

1. **Given** chosen tracks A and C (both visible, editable, unlocked), **When** multi-track mode is on, **Then** the scope is {A, C} and the scope text names both and the excluded tracks with reasons.
2. **Given** a chosen track that is locked, **When** the scope is built, **Then** it is excluded with reason "track locked" and cannot be edited.
3. **Given** multi-track mode, **When** the musician selects notes in A and C and drags, **Then** notes of both move together and track B is untouched.

---

### User Story 2 - See and confirm the scope before a bulk edit (Priority: P1)

Before the first edit that changes notes in more than one track, the roll shows the scope ("Editing 2 tracks:
1 Bass, 10 Chords. Not included: 6 Lead (not chosen), 15 Drums (hidden)") and asks for confirmation. Without
confirmation nothing changes. After confirming, bulk edits of that same scope proceed; any change of the scope
(another track chosen, a track locked or hidden) requires confirming again.

**Why this priority**: Scope: "display clear scope before bulk edits".

**Independent Test**: Attempt a two-track edit without confirmation: refused, song unchanged, scope text offered.
Confirm, repeat: applied. Change the scope: refused again until re-confirmed.

**Acceptance Scenarios**:

1. **Given** an unconfirmed multi-track scope, **When** an edit touches two tracks, **Then** it is refused with the scope description and nothing changes.
2. **Given** the scope confirmed, **When** the same edit is made, **Then** it is applied as one undoable step whose label names the number of notes and tracks.
3. **Given** a confirmed scope that later changes, **When** a bulk edit is attempted, **Then** confirmation is required again.
4. **Given** an edit touching only one track in multi-track mode, **When** made, **Then** no confirmation is needed (it is not a bulk edit).

---

### User Story 3 - Every target verified; undo is exact (Priority: P1)

Whatever the bulk edit (move, resize, transpose, velocity change, delete), before anything changes every target note
must still exist in its recorded track, the track must be in the scope and unlocked, and the note unlocked; otherwise
nothing changes. One undo restores the song exactly as it was.

**Why this priority**: Acceptance: transactions verify all target IDs and locks, undo exact.

**Independent Test**: Randomized bulk edits over random songs (with locks, moved and deleted notes injected between
gesture and apply) either apply fully or change nothing; after every applied edit one undo restores a byte-identical
song.

**Acceptance Scenarios**:

1. **Given** a bulk edit where one target note became locked, **When** applied, **Then** no note changes and the locked note is named.
2. **Given** a bulk edit where one target was deleted or moved to another track, **When** applied, **Then** nothing changes and the reason names the note.
3. **Given** any applied bulk edit, **When** undone once, **Then** the song equals the prior song exactly.

---

### User Story 4 - Keyboard bulk edits (Priority: P2)

With notes selected, the musician presses Up/Down (one semitone), Shift+Up/Down (one octave), Left/Right (one beat),
Plus/Minus (velocity), Ctrl+A (select every editable note in the scope); each key press is one edit through the same
checks and confirmation, so the whole workflow works without a mouse.

**Why this priority**: Keyboard access is a Round 3 requirement; nudges are the most common bulk edits.

**Independent Test**: Keyboard-only sequence selects all, transposes, shifts and changes velocity; each press is one
undo step; inactive tracks unchanged.

### Edge Cases

- Scope with no eligible track: nothing can be edited; the text says why.
- A chosen track ID that no longer exists: excluded "unknown track".
- Switching back to focus mode drops selected notes outside the active track.
- Ctrl+A selects only unlocked notes of scope tracks.
- Clamping keeps every result in range; a fully clamped nudge produces no edit.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The roll MUST offer an explicit multi-track mode in which the musician chooses the tracks to edit; focus mode remains the default.
- **FR-002**: The multi-track scope MUST contain exactly the chosen tracks that exist, are visible, editable and unlocked; all other tracks MUST be listed with a reason (not chosen, hidden, not editable, track locked, unknown track).
- **FR-003**: A human-readable scope description (tracks in scope with names, exclusions with reasons) MUST be available as text and shown whenever multi-track mode is on.
- **FR-004**: An edit touching more than one track MUST NOT apply unless the current scope has been confirmed; any change of the scope invalidates the confirmation.
- **FR-005**: Every edit MUST verify, before any change, that each target note exists, belongs to its recorded track, the track is in the current scope and unlocked, and the note is unlocked; failure changes nothing and names the first failing target.
- **FR-006**: Each applied edit MUST be one undoable step; one undo MUST restore the exact prior song.
- **FR-007**: Keyboard edits (transpose semitone/octave, shift one beat, velocity +/-, select all in scope, confirm scope with Enter) MUST each produce at most one edit.
- **FR-008**: The edit description MUST state counts per track (e.g. "Move 5 notes in 2 tracks: 3 in track 1, 2 in track 10").
- **FR-009**: Focus mode behaviour (MG-413) and all prior checks MUST be unchanged.

### Non-functional Requirements

- **NFR-001**: Scope, confirmation and verification rules are Qt-free core code.
- **NFR-002**: No network, no file writes, no write per pointer movement.

### Non-goals

- Persisting the chosen tracks or the confirmation (view state only); proposals/AI edits; MIDI channel changes; main-window integration.

### Error states

- pianoroll.scope_unconfirmed (bulk edit without confirmation), plus all MG-413 validation codes.

### Data ownership

- Song owns notes and track locks; layer model owns visibility/editability; the editor owns the chosen tracks and the confirmed scope token (transient).

### Key Entities

- **Multi-track scope**: mode MultiTrack, track IDs, exclusions with reasons, token "multi:<ids>".
- **Scope confirmation**: the token of the confirmed scope.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 100% of unconfirmed bulk edits are refused with no change; 100% of confirmed ones with valid targets apply.
- **SC-002**: Over at least 1,000 randomized bulk edits with injected stale targets and locks, every edit applies fully or not at all; tracks outside the scope never change.
- **SC-003**: After 100% of applied edits, one undo restores a byte-identical song.

## Assumptions

- "Enable selected tracks" = the musician chooses tracks for the scope (in the roll's editor API; a track-list UI comes with the studio shell).
- One beat = the song's ticks per quarter note.
- Sources: S501 (Logic: selection across regions with a count tag), S505 (NN/g: confirm/preview/undo for consequential actions), S502, S504.
