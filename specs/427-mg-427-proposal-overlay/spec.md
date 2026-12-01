# Feature Specification: MG-427 Proposal overlay

**Feature Branch**: `worktree-agent-a63a7935fad8c7b7e` (spec directory `427-mg-427-proposal-overlay`)

**Created**: 2026-12-01

**Status**: Draft

**Input**: User description: "MG-427 Proposal overlay: Render added/removed/changed candidate notes with pattern/outlines and track colors. Define prioritized user journeys, functional and nonfunctional requirements, non-goals, error states, data ownership and acceptance: Current score unchanged; accessible textual diff; stale preview invalidated. Preserve existing functionality and approved Round 3 decisions."

**Context**: Agents and offline generators produce candidate versions of the song (proposals). Before accepting one,
the musician must see exactly what it would change, in place, in the layered roll: which notes it adds, which it
removes and which it moves or alters, in the colour of the track they belong to and with a non-colour cue for each
kind of change. The preview is read-only (AutoCreator section 4: "Preview overlay additions/removals/moves is
read-only until an approved patch"). If the song changes after the proposal was made, the preview no longer describes
what accepting would do, so it must be marked out of date and removed rather than shown as if valid.

## Clarifications

### Session 2026-12-01

Autonomous run: documented reversible defaults, not owner approvals. No owner blockers identified.

- Q: What does the base fingerprint cover, given that the text uses bars and beats? → A: Every track (ID, order, lock, channel) and every note (ID, track, start, length, pitch, velocity, lock) of the scene the roll displays, plus the time map (ticks per quarter and meter changes); chords, sections and metadata are excluded because the overlay does not show them.
- Q: What if a proposal changes or removes a locked note or a note of a locked track? → A: It is still shown (the musician must see it), marked with the lock badge "L" and the text suffix "(locked: cannot be applied)"; the summary counts such changes. Applying is refused later by the existing lock checks of the approval path.
- Q: In which order are text lines listed? → A: By start tick (the old start for removed notes, the new start for added and changed notes), then the track's song order, then pitch, then note ID.
- Q: How long does the "preview removed" notice stay? → A: In the roll's status text and accessible description until a new preview is shown or the host clears the notice; no dialog.
- Q: How is "current score unchanged" demonstrated? → A: Byte comparison of the serialized song before and after show/scroll/zoom/clear cycles in the widget test, plus hit tests at every overlay rectangle centre returning only current notes.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - See a proposal in place (Priority: P1)

The host shows a candidate over the current song. Added notes appear with their track's colour, a diagonal hatch and
a thick outline; removed notes keep their place but show a cross-hatch, a dashed outline and an "x" badge; changed
notes show the old position as a dashed outline and the new position with a dotted pattern and a thick outline. The
musician can still read the current notes beneath. A summary line states the counts ("Proposal: 3 added, 1 removed,
2 changed in 2 tracks").

**Why this priority**: Core of the feature.

**Independent Test**: For a fixture base and candidate, the overlay lists exactly the expected added, removed and
changed notes (by note ID), each drawn with its track colour and the pattern/outline of its kind; the song is
byte-identical before and after showing, scrolling and clearing the preview.

**Acceptance Scenarios**:

1. **Given** a candidate that adds note 900 to track 3, **When** the preview is shown, **Then** a hatched, thick-outlined rectangle in track 3's colour is drawn at the new note's place and the song has no note 900.
2. **Given** a candidate without note 12, **Then** note 12 is shown with a cross-hatch, a dashed outline and an "x" badge, and it still exists in the song.
3. **Given** a candidate where note 15 moves from bar 2 to bar 3 and changes pitch, **Then** a dashed outline marks the old place and a dotted, thick-outlined rectangle marks the new place.

---

### User Story 2 - Read the change as text (Priority: P1)

A screen reader user or anyone who wants precision opens the change list: one line per change in musical order
(bar, beat, track), e.g. "Added: track 3 Bass, bar 5 beat 1, E2 (40), length 1 beat, velocity 90"; "Removed: ...";
"Changed: track 2 Lead, note 15: bar 2 beat 1 -> bar 3 beat 1, D4 (62) -> E4 (64)". The same list is the accessible
description of the overlay; the roll's accessible description includes the summary.

**Why this priority**: Acceptance criterion "accessible textual diff".

**Independent Test**: The text for a fixture equals a committed expected text; every change of the diff appears in
exactly one line.

---

### User Story 3 - Out-of-date previews disappear (Priority: P1)

The preview records which song it was computed from. When the song shown in the roll changes (a manual edit, undo, a
different proposal accepted), the preview is removed and a notice says "Proposal preview removed: the song changed
after it was made. Request a new comparison." The musician never sees an old preview over a new song.

**Why this priority**: Acceptance criterion "stale preview invalidated".

**Independent Test**: Over random edit sequences applied after a preview is shown, the preview is cleared exactly when
the song content differs from its base, and kept when the scene is rebuilt from an identical song.

---

### User Story 4 - Preview never edits (Priority: P2)

While a preview is shown, the musician can still select and edit the current notes; overlay rectangles are never hit
targets and never become edits. Accepting or rejecting the proposal is the host's action (workbench / workspace),
not the roll's.

**Why this priority**: Acceptance criterion "current score unchanged" and Round 3 human control.

**Independent Test**: Hit testing at the centre of every overlay rectangle returns only current notes (or nothing);
no edit is produced by clicking overlay-only places.

### Edge Cases

- A candidate with no differences: empty overlay, summary "Proposal: no changes".
- A note moved to another track (same ID): reported as changed, with old and new track.
- A changed note whose only change is velocity: no position outline; the text states the velocity change and the new rectangle carries the dotted cue.
- Overlay notes on hidden tracks: not drawn, but they stay in the text with "(track hidden)".
- Overlay notes outside the visible area: culled like other notes; text still lists them.
- Very large proposals (up to the scene bound): the text list is capped for display at 500 lines with "and N more"; counts stay exact.
- Base and candidate with duplicate note IDs or invalid notes: refused (no preview), with the reason.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The system MUST compute the difference between a base song and a candidate song by stable note ID: added (ID only in the candidate), removed (ID only in the base), changed (ID in both with a different track, start, length, pitch or velocity); unchanged notes are not part of the overlay.
- **FR-002**: The overlay MUST draw added, removed and changed notes in the colour of their track (new track for changed notes) with distinct non-colour cues: added = diagonal pattern + thick outline + "+" badge; removed = cross-hatch + dashed outline + "x" badge; changed = old place dashed outline, new place dotted pattern + thick outline + "~" badge.
- **FR-003**: Showing, scrolling, zooming or clearing a preview MUST NOT change the song, its undo history or any file; the overlay MUST NOT be hit-testable or editable.
- **FR-004**: The system MUST produce a textual diff, one line per change in musical order, using bar/beat positions, pitch names with numbers, lengths and velocities, plus a summary with exact counts; it MUST be exposed as the overlay's accessible text.
- **FR-005**: The preview MUST record a fingerprint of its base song (tracks with ID, order, lock and channel; notes with all fields and locks; the time map); whenever the roll receives a song whose fingerprint differs, the preview MUST be cleared and a notice shown; an identical song MUST keep the preview.
- **FR-006**: Invalid input (duplicate note IDs, notes outside the scene domain in base or candidate) MUST refuse the preview with an error code and no overlay.
- **FR-007**: The overlay MUST respect track visibility for drawing (hidden tracks not drawn) but list every change in the text.
- **FR-008**: Changes that touch a locked note or a note of a locked track MUST be marked with the lock badge "L" and the text suffix "(locked: cannot be applied)", and the summary MUST count them.
- **FR-009**: Text lines MUST be ordered by start tick (old start for removed, new start otherwise), then track song order, then pitch, then note ID.

### Non-functional Requirements

- **NFR-001**: Diff, fingerprint, overlay draw commands and text MUST be Qt-free core logic; the widget only displays them.
- **NFR-002**: Computing the diff for two songs of 100,000 notes each MUST complete in under one second on the reference host (measured and reported, not assumed).
- **NFR-003**: No network access; no persistence of the preview (it is view state; the proposal itself belongs to its owner, the workbench or workspace).

### Non-goals

- Accepting, rejecting or partially applying proposals (host features MG-497.. and the workspace approval path); synchronized side-by-side before/after rolls and A/B audio (comparison phase MG-497..MG-511); controller/pitch-bend lane differences.

### Error states

- pianoroll.proposal_duplicate_note_id, pianoroll.proposal_invalid_note (refused), stale preview notice (cleared).

### Data ownership

- Base song: the roll's current song (read only). Candidate: owned by the proposer (workbench/workspace); the roll holds a read-only copy of the diff. Nothing is saved.

### Key Entities

- **Proposal diff**: base fingerprint, candidate fingerprint, lists of added/removed/changed entries (note ID, old item, new item), counts.
- **Song fingerprint**: deterministic value over tracks, note IDs and note fields (plus locks) of a song.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: For at least 500 random base/candidate pairs, the diff equals a brute-force oracle exactly (every added, removed and changed note ID; nothing else).
- **SC-002**: The song is byte-identical before and after 100 show/scroll/clear cycles of a preview.
- **SC-003**: Over at least 1,000 random edits applied after showing a preview, 100% of content-changing edits clear the preview and 0% of identical rebuilds do.
- **SC-004**: 100% of changes appear in exactly one text line; the committed fixture text matches exactly.
- **SC-005**: 0 overlay rectangles are returned by hit testing.

## Assumptions

- Proposals are presented as complete candidate songs (the form the workbench and workspace candidates already use); patch-only candidates can be turned into a candidate song by the host.
- Pattern and outline cues extend the MG-410 cue vocabulary (kProposedAdd/kProposedRemove exist); sources from S662..S663.
