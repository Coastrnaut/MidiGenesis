# Feature Specification: MG-426 Drum lanes

**Feature Branch**: `worktree-agent-a63a7935fad8c7b7e` (spec directory `426-mg-426-drum-lanes`)

**Created**: 2026-11-30

**Status**: Draft

**Input**: User description: "MG-426 Drum lanes: Named GM percussion rows and optional pitch view. Define prioritized user journeys, functional and nonfunctional requirements, non-goals, error states, data ownership and acceptance: Correct channel mapping; no pitched keyboard confusion. Preserve existing functionality and approved Round 3 decisions."

**Context**: The layered roll (MG-407..MG-425) labels every row with a piano key (MG-416 keyboard). For a drum track a
row is not a pitch but an instrument: MIDI note 36 on the General MIDI percussion channel (channel 10) is a bass
drum, not "C2". Showing a piano keyboard beside drum notes invites wrong readings ("the snare is a D") and wrong
edits. This feature names the rows of percussion tracks with the General MIDI percussion sounds, shows them as drum
lanes instead of piano keys, and keeps an optional pitch view for musicians who want the note numbers.

## Clarifications

### Session 2026-11-30

Autonomous run: documented reversible defaults, not owner approvals. No owner blockers identified.

- Q: Which exact names are shown, and in which spelling? → A: The 47 General MIDI Level 1 percussion key map names for notes 35..81 as published by the MIDI association (for example "Acoustic Bass Drum", "Bass Drum 1", "Side Stick"), verbatim in English; no GM2 or vendor additions.
- Q: Which keyboard shortcut toggles pitch view, and how is a clash avoided? → A: Ctrl+Shift+D on the roll and the strip, registered as a named action; the plan verifies it is unused by the roll's existing keys (B, Z, X, arrows, Page, Ctrl/Shift combinations of MG-416..MG-420) and the action map.
- Q: Where does the channel-mismatch notice appear? → A: In the roll's mode text (shown next to the tool/scope text) and in the accessible description of the roll and the strip; no modal dialog, it does not block editing.
- Q: How does audition reach the percussion channel when the audition seam only carries a pitch and velocity? → A: The lane presentation exposes the audition channel (9 for drum lanes, the track channel otherwise); the strip hands it to a channel-aware audition output when the host provides one (the MG-425 transport audition bridge), and tests use a recording output that records the channel.
- Q: How is "no pitched keyboard confusion" demonstrated? → A: Qt-free tests over the lane layout (no black-key flag and no pitch-name label in drum-lane rows, every label equals the oracle name or "Note N") plus an offscreen widget test that renders the strip for a drum track and checks that the painted labels and the accessible descriptions are drum names; randomized classification over at least 1,000 tracks.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Read drum rows by instrument name (Priority: P1)

The musician makes a drum track (on the percussion channel) the active track. The strip beside the roll changes from
a piano keyboard to drum lanes: each row shows its General MIDI percussion name (for example "Bass Drum 1",
"Acoustic Snare", "Closed Hi Hat"), with no black/white piano key pattern and no octave labels. Rows without a General
MIDI percussion sound show the note number only.

**Why this priority**: Core of the feature and the "no pitched keyboard confusion" acceptance criterion.

**Independent Test**: With a channel-10 track active, every visible row carries the expected percussion name from an
independent oracle table, no row is styled as a black key and no row label is a pitch name.

**Acceptance Scenarios**:

1. **Given** the active track is on channel 10, **When** the roll is shown, **Then** the row of note 36 reads "Bass Drum 1", note 38 "Acoustic Snare", note 42 "Closed Hi Hat", and no row reads "C2" or "D2".
2. **Given** the active track is on channel 10, **When** a row of note 20 (outside the General MIDI percussion map) is visible, **Then** it reads "Note 20" and is not given a drum name.
3. **Given** a screen reader user focuses the strip, **Then** each row's accessible description names the drum sound and the note number ("Drum lane Bass Drum 1 (36)").

---

### User Story 2 - Correct channel mapping (Priority: P1)

Drum names follow the track's MIDI channel, not its name, role or ordering. A track on channel 10 is a drum track; a
track on any other channel is pitched and keeps the piano keyboard, even if it is named or tagged "Drums". The view
tells the musician when a track tagged as drums is not on the percussion channel, so the mismatch is visible instead
of silently mislabelled.

**Why this priority**: Acceptance criterion "correct channel mapping".

**Independent Test**: For random songs with random channels, roles and names, the strip shows drum lanes exactly
when the active track's channel is the percussion channel; a drums-role track on another channel shows piano keys and
a mismatch notice.

**Acceptance Scenarios**:

1. **Given** a track named "Drums" with role Drums on channel 1, **When** it becomes active, **Then** the strip shows the piano keyboard and the notice "Track uses channel 2, not the percussion channel 10: rows show pitches".
2. **Given** a track named "Pad" on channel 10, **When** it becomes active, **Then** the strip shows drum lanes.
3. **Given** the musician switches the active track between a drum track and a pitched track, **Then** the strip switches between drum lanes and piano keys each time.

---

### User Story 3 - Optional pitch view (Priority: P2)

On a drum track the musician can switch to pitch view to see piano key labels and note numbers (for example to
match another product's note chart). The choice is view state of that roll: it applies to every percussion track
shown in the view while it is open and never changes the song.

**Why this priority**: Requested optional pitch view; secondary to correct naming.

**Independent Test**: Toggling pitch view on a drum track switches labels between drum names and pitch names, the
song is byte-identical before and after, and the mode is shown in text.

**Acceptance Scenarios**:

1. **Given** drum lanes on a drum track, **When** the musician toggles pitch view, **Then** rows read pitch names (with the note number) and the mode text says "Pitch view (percussion channel)".
2. **Given** pitch view, **When** toggled again, **Then** drum lanes return.

---

### User Story 4 - Audition and note labels name the drum (Priority: P2)

Clicking a drum lane auditions that drum on the percussion channel; note rectangles of a drum track that are large
enough to carry a label show the drum name after the track cue (badges and track number).

**Why this priority**: Keeps hearing and reading consistent with the rows.

**Independent Test**: A recording audition output receives note-on/note-off for the clicked row on channel 10 when a
drum track is active, and on the track's own channel otherwise; drum note labels end with the lane names.

### Edge Cases

- No active track, or the active track is unknown: piano keyboard (default), no notice.
- Active track on channel 10 with no notes: drum lanes still shown (the channel decides).
- Ghost (context) tracks of a different kind than the active track: their notes stay at their rows; only the active track decides the strip; ghost note labels follow their own track's channel.
- Channel value outside 0..15 in an imported song: treated as pitched, notice "invalid channel".
- Rows outside 0..127 (scroll margins): no lane.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The system MUST provide the General MIDI Level 1 percussion names for note numbers 35..81 (47 sounds) and MUST report "no drum name" for every other note number.
- **FR-002**: A track MUST be classified as percussion exactly when its MIDI channel is the percussion channel (channel 10, zero-based 9); name, role and order MUST NOT affect the classification.
- **FR-003**: When the active track is percussion and pitch view is off, the strip MUST show drum lanes: one row per note number aligned with the roll rows, labelled with the drum name (or "Note N" without a name), with no black/white key styling and no pitch-name labels.
- **FR-004**: When the active track is not percussion, the strip MUST show the existing piano keyboard unchanged (MG-416 behaviour).
- **FR-005**: When the active track's role is Drums or Percussion but its channel is not the percussion channel, the roll's mode text and accessible descriptions MUST include a notice naming the channel; when the channel is invalid, a notice MUST say so. The notice never blocks editing.
- **FR-006**: The musician MUST be able to toggle pitch view on a percussion track (Ctrl+Shift+D and an API); the current lane mode MUST be shown in text and in the accessible description. The choice is kept while a pitched track is active (where it has no effect) and applies again when a percussion track becomes active.
- **FR-007**: Lane labels MUST respect row height thresholds (rows below the minimum readable height are unlabelled; names are never truncated) and every visible lane MUST carry an accessible description with name and note number.
- **FR-008**: The lane presentation MUST expose the audition channel (zero-based 9 for drum lanes, the track's channel otherwise) and audition from the strip MUST use it when the output is channel-aware; pressing a row outside 0..127 MUST send nothing.
- **FR-009**: In drum-lane mode, the label drawn on a note of a percussion track (when wide enough, MG-410 rule) MUST be the existing cue text followed by the drum name or "Note N"; labels on pitched tracks and in pitch view stay unchanged.
- **FR-010**: Switching lane mode or active track MUST NOT change the song, its revision or the undo history.

### Non-functional Requirements

- **NFR-001**: The percussion name table, classification and lane layout MUST be Qt-free core logic; the widget only draws the layout.
- **NFR-002**: No network access and no file writes.
- **NFR-003**: Lane layout for a full visible strip MUST be computed without per-frame allocation proportional to the song size (it depends only on the viewport).

### Non-goals

- Compact lane view that hides unused drum rows or reorders rows (would require a non-linear row mapping in the roll; recorded for a later feature).
- Custom drum maps, General MIDI Level 2 or vendor kit names, editing a track's channel from the roll, drum step entry, per-lane mute/solo.

### Error states

- Invalid channel: notice, pitched presentation. Audition without output: existing pianoroll.audition_unavailable. Row out of range: no lane, no audition.

### Data ownership

- Channel, role and notes belong to the song and are only read. Lane mode (drum lanes / pitch view) is view state of the roll and is not saved in the song.

### Key Entities

- **Percussion name table**: note number -> General MIDI percussion sound name (35..81).
- **Lane presentation**: kind (piano keys, drum lanes, pitch view on a percussion track), notice text, visible rows with label and accessible description.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 100% of the 47 General MIDI percussion names match an independently written oracle table; 0 drum names for the other 81 note numbers.
- **SC-002**: Over at least 1,000 random tracks (random channel 0..15 plus invalid values, random role and name), the presentation is drum lanes if and only if the channel is the percussion channel.
- **SC-003**: In drum-lane mode, 0 visible rows carry a pitch-name label or black-key styling.
- **SC-004**: Toggling pitch view or switching active tracks 100 times leaves the song byte-identical.

## Assumptions

- General MIDI Level 1 percussion key map (MIDI Manufacturers Association / The MIDI Association) is the naming authority; source IDs from S660..S669.
- Channel 10 (zero-based 9) is the GM percussion channel, already the project constant kPercussionChannel.
- Lane rows keep the roll's linear pitch rows, so hit testing, snapping and editing are unchanged.
