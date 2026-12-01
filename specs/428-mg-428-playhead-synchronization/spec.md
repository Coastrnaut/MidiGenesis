# Feature Specification: MG-428 Playhead synchronization

**Feature Branch**: `worktree-agent-a63a7935fad8c7b7e` (spec directory `428-mg-428-playhead-synchronization`)

**Created**: 2026-12-01

**Status**: Draft

**Input**: User description: "MG-428 Playhead synchronization: Shared transport playhead, optional follow, loop region and cursor seek. Define prioritized user journeys, functional and nonfunctional requirements, non-goals, error states, data ownership and acceptance: Manual scroll temporarily disables follow; no frame-driven score writes. Preserve existing functionality and approved Round 3 decisions."

**Context**: The studio has one transport (MG-512) that plays the song, instrument previews and candidate auditions.
The layered roll does not show where playback is. Musicians expect a playhead line that moves with the audio, a view
that follows it page by page, a visible loop region, and a way to move playback to a chosen place. Following must
not fight the musician: when they scroll away during playback, following pauses until they ask for it again or start
playback anew. Playback display is view state; drawing the playhead many times per second must never write to the
song.

## Clarifications

### Session 2026-12-01

Autonomous run: documented reversible defaults, not owner approvals. No owner blockers identified.

- Q: How does the roll learn the transport position without polling the song or writing to it? → A: A small bridge reads the transport snapshot (owner, position, state, loop, stale) when the transport signals a state change and on a display timer only while playing (about 30 updates per second, display only); it calls a view-only setter on the roll. The bridge never holds the document for writing.
- Q: Which manual actions suspend follow? → A: Horizontal wheel/shift-wheel scrolling, horizontal zoom, keyboard view-width paging and fit commands made by the musician while playing; vertical-only scrolling does not suspend follow (it does not move the time axis).
- Q: What does F do when follow is off versus suspended? → A: Suspended -> resume; active -> off; off -> on (and jump to the playhead when off-screen). The F key is not used by the roll today.
- Q: Which time conversion is authoritative? → A: Exact tempo-map conversion of the song (microseconds to the largest tick whose time is not later, MG-513), clamped to the scene tick domain; seek converts a tick back to seconds exactly.
- Q: How is "no frame-driven score writes" demonstrated? → A: A widget test drives 1,000 playhead updates with follow, loop and seek requests through a recording edit sink and a byte-compare of the song: zero sink calls, identical bytes; the core follow controller is a pure function of its inputs.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - See where playback is (Priority: P1)

While the song plays, a vertical playhead line moves across the roll at the transport position, converted through the
song's tempo and meter map. When playback pauses or stops, the line stays at the transport position. Only the song
transport (not an instrument preview or a candidate audition of different material) moves the roll's playhead.

**Why this priority**: Core of the feature.

**Independent Test**: For transport positions in seconds over a song with tempo and meter changes, the playhead tick
equals the exact conversion and the drawn line is at that tick's x position.

**Acceptance Scenarios**:

1. **Given** 120 BPM 4/4 at 480 ticks per quarter, **When** the transport is at 2.0 s, **Then** the playhead is at tick 1920 (bar 2 beat 1).
2. **Given** the transport owner is an instrument preview, **Then** the roll's playhead does not move and shows the last song position.

---

### User Story 2 - The view follows, until I scroll (Priority: P1)

With follow on (default), when the playhead reaches the right edge zone of the view the view pages so the playhead is
near the left edge. If the musician scrolls or zooms horizontally by hand while playing, following is suspended and
the roll says "Follow paused (you scrolled). Press F to follow again." Follow resumes when the musician presses F,
seeks, or starts playback again. Follow can be switched off entirely.

**Why this priority**: Acceptance criterion "manual scroll temporarily disables follow".

**Independent Test**: A simulated playback of many position updates with random manual scrolls: after a manual
scroll during playback the view never scrolls by itself until a resume event; with follow on and no manual scroll the
playhead is always visible after each update.

**Acceptance Scenarios**:

1. **Given** follow on and playing, **When** the playhead passes 90% of the view width, **Then** the view scrolls so the playhead is at 10% of the width.
2. **Given** follow on and playing, **When** the musician scrolls left, **Then** later updates do not scroll the view and the status shows follow paused.
3. **Given** follow paused, **When** the musician presses F (or seeks, or starts playback), **Then** following resumes and the view jumps to the playhead if it is off-screen.

---

### User Story 3 - Loop region (Priority: P2)

The transport loop (MG-512) is shown as a shaded band with edge lines across the roll. The musician sets the loop from
the current selection's time span (Ctrl+L) or clears it (Ctrl+Shift+L); the roll asks the transport to set it.

**Why this priority**: Requested; secondary to playhead and follow.

**Independent Test**: Setting a loop from a selection sends the selection span (converted to seconds) to the transport
and the band is drawn at the converted ticks; clearing removes it.

---

### User Story 4 - Seek to a place (Priority: P2)

The musician moves playback to a place: Shift+double-click on the roll (pointer position, snapped when snapping is on),
or the keyboard: Ctrl+Shift+Home seeks to the note cursor's start (or the view's left edge). The roll asks the
transport to seek; it never moves notes.

**Why this priority**: Requested cursor seek; keyboard equivalent.

**Independent Test**: A seek gesture produces exactly one seek request at the expected tick/seconds and no edit.

### Edge Cases

- No song loaded in the transport: no playhead line; seek and loop requests are refused with "Nothing to play".
- Transport position beyond the song end: the playhead is clamped to the material duration (transport rule).
- Very long songs (tick domain end): conversions are exact and clamped to the scene tick domain.
- Stale transport material (song changed since it was loaded): playhead hidden, status "Playback is out of date with the song".
- Follow while the musician drags a note: following waits until the gesture ends (no scrolling under the pointer).
- Zero-length loop (start == end): treated as no loop.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The roll MUST show the song transport position as a playhead line at the exact tick converted from the transport's seconds through the song's tempo map.
- **FR-002**: Only song-transport positions MUST move the roll's playhead; other owners leave it at the last song position (hidden when none).
- **FR-003**: Follow (default on) MUST page the view when the playhead leaves the visible span or enters the right 10%, placing it at 10% of the width.
- **FR-004**: A manual horizontal scroll, horizontal zoom, view-width paging or fit command while playing MUST suspend follow (vertical scrolling does not); F, a seek or a new playback start MUST resume it; F resumes when suspended, otherwise toggles follow off/on.
- **FR-005**: The loop region MUST be drawn when the transport loop is active and set/cleared through the transport from the selection span (Ctrl+L / Ctrl+Shift+L).
- **FR-006**: Seek MUST be available by Shift+double-click and Ctrl+Shift+Home and MUST produce exactly one transport seek request per gesture.
- **FR-007**: Playhead, follow, loop and seek MUST NOT produce song edits, undo steps or file writes, regardless of update rate.
- **FR-008**: The follow state, playhead position (bar.beat.tick) and loop span MUST be available as text in the roll's status/accessible description.

### Non-functional Requirements

- **NFR-001**: Conversion, follow decisions and overlay commands MUST be Qt-free core logic; the widget only forwards transport updates and input.
- **NFR-002**: A playhead update MUST repaint without rebuilding the scene; update handling for 1,000 consecutive updates is measured.
- **NFR-003**: No network; no persistence of follow or playhead state.

### Non-goals

- A separate timeline ruler (arrangement phase MG-432..MG-446), metronome, count-in, scrubbing audio, recording.

### Error states

- transport.nothing_loaded / transport.stale (seek or loop refused, status text), no song owner (playhead hidden).

### Data ownership

- Position, loop and play state belong to the transport (MG-512); the roll reads them and sends requests. Follow state is roll view state. The song is never written.

### Key Entities

- **Playhead view state**: tick, visible flag, playing flag, loop tick range.
- **Follow controller**: enabled, suspended, reason; decides scroll offsets.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: Playhead ticks equal an exact oracle conversion for at least 10,000 random positions over songs with tempo changes.
- **SC-002**: Over at least 5,000 simulated updates with random manual scrolls, 0 automatic scrolls occur while follow is suspended, and with follow active the playhead is visible after 100% of updates.
- **SC-003**: 0 song edits and a byte-identical song after 1,000 playhead updates, follows, loop sets and seeks.
- **SC-004**: Each seek gesture yields exactly 1 seek request.

## Assumptions

- The transport's tempo map for the loaded song equals the song's map (MG-513 musicalPosition uses the loaded material's map; the roll converts with the song's map and hides the playhead when the transport reports stale material).
- Paging follow is a common DAW convention (sources S664, S665).
