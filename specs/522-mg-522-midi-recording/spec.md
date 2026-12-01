# Feature Specification: MG-522 MIDI recording

**Feature Branch**: `522-mg-522-midi-recording`

**Created**: 2026-11-30

**Status**: Draft

**Input**: User description: "MG-522 MIDI recording: Capture timestamps into selected armed track and quantize preview. Acceptance: Explicit record arm, undo exact, no overwrite locked material."

**Dependency and seams**: This feature depends on MG-521, which supplies the chosen MIDI input with timestamped messages. It also depends on the single document path: `StudioDocument`, which in attached mode is the workspace `DocumentBridge` (MG-327). Every kept take becomes exactly one document step. In legacy mode that is one undo step; in a song workspace it is one committed version, which the workspace service checks again for locks and stale revisions. The feature does not open MIDI devices; that is MG-521's job.

## Clarifications

### Session 2026-11-30

These were resolved autonomously as documented, reversible defaults under the worktree agent rules. None of them is an owner approval.

- Q: What clock measures timestamps within a take? → A: The input's own driver timestamps (MG-521: milliseconds since the device was opened). A take's origin is the input clock reading when Record starts, so timing does not depend on how busy the UI thread is.
- Q: Is the arm persistent, and does it survive closing the studio? → A: No. Arming is a per-session control state; it is not stored in the song or the workspace. Disarming, or deleting the armed track, clears it.
- Q: Is the quantize preview stored anywhere? → A: No. Only the kept notes enter the song, as one document step. The grid and strength are dialog settings, defaulting to 1/16 and 100%.
- Q: How are notes kept when the armed track already has locked notes? → A: They are added. The lock authority (orch::lockViolations, the same rule the workspace service enforces on commit) must report no violation, and existing notes keep their order and bytes.
- Q: What label does the step get? → A: "Record notes" for the raw notes and "Record notes (quantized)" for the quantized notes. User-facing text says "recording" because the UX glossary (MG-308) reserves "take" as a word to avoid (it means Alternative there); "take" is used only in code and specs. In a song workspace the version is authored by the person (`user`), like every other manual edit through StudioDocument.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Record a take into an armed track (Priority: P1)

The musician chooses a MIDI keyboard (MG-521), selects a track and arms it for recording with an explicit command. They then start recording, play, and stop. The notes they played appear as a take to review, with the timing they played, placed on the song's timeline from the take's start position.

**Why this priority**: This is the feature itself.

**Independent Test**: With a mock input, arm track "Piano", start recording, and inject note on/off pairs at 0 ms, 500 ms and 1,000 ms (at 120 BPM). After stopping, the pending take holds 3 notes at ticks 0, 480 and 960 with the played durations and velocities. The song is unchanged until the take is kept.

**Acceptance Scenarios**:

1. **Given** no armed track, **When** Record is started, **Then** it is refused with the reason "Arm a track first", and nothing is captured.
2. **Given** an armed track and a connected input, **When** the musician plays and stops, **Then** the take holds the notes with their timestamps converted to song positions.
3. **Given** a key still held when Stop is pressed, **Then** that note ends at the stop time.

---

### User Story 2 - Review with a quantize preview, then keep or discard (Priority: P1)

After stopping, the musician sees the raw take and a quantize preview. The preview has a grid (1/4, 1/8, 1/16 or 1/32) and a strength from 0% to 100%, which moves note starts toward the grid. The musician chooses Keep (raw), Keep quantized, or Discard. The preview never changes the song by itself.

**Why this priority**: The scope names the quantize preview, and the acceptance requires undo to be exact.

**Independent Test**: For a take with starts at 10, 470 and 1,000 ticks, the 1/8 grid (240 ticks) at 100% gives 0, 480 and 960; at 50% it gives 5, 475 and 980. Keeping the quantized take adds exactly those notes as one step. Undo restores the song byte-for-byte. Discard leaves the song and history unchanged.

**Acceptance Scenarios**:

1. **Given** a pending take, **When** the grid or strength changes, **Then** only the preview changes and the song is untouched.
2. **Given** a pending take, **When** Keep is chosen, **Then** one undo step labelled "Record notes" is added, and in a song workspace exactly one new version is committed.
3. **Given** a kept take, **When** Undo is chosen, **Then** the song is byte-identical to the song before the take.

---

### User Story 3 - Locked material is never overwritten (Priority: P1)

A locked track cannot be armed, and a take is never written into a track that became locked. Recording only adds notes: existing notes, including locked notes on an unlocked track, and every other track stay exactly as they were.

**Independent Test**:
- Arming a locked track is refused with `edit.locked`.
- If the armed track is locked after arming, starting is refused, and so is Keep for a take that is already pending. In both cases the song is unchanged.
- Recording into a track that holds locked notes leaves those notes byte-identical.

---

### User Story 4 - Keyboard access and clear state (Priority: P2)

Arm and Record are menu commands with access keys. Record also has a shortcut, and both commands appear in the keyboard reference. The take review controls are named for assistive technology. While recording, the status reads "Recording into Piano"; it changes on start and stop and never moves the focus.

**Independent Test**: The Transport menu has Record arm and Record commands that are listed in keyboard.md and match the live map. The review dialog has no naming defects.

### Edge Cases

- **No input connected**: Record is refused with "Choose a MIDI input first (Transport > MIDI devices)".
- **Input lost while recording**: recording stops, and the notes captured so far become the pending take, marked "input lost". Nothing is kept automatically.
- **A take with no notes**: stopping reports "Nothing was recorded" and leaves no pending take.
- **The armed track is deleted**: arming is cleared, and Keep of a pending take is refused (`record.no_track`).
- **The song changed while a take was pending**: the take is added to the current song as one step, and the workspace token check applies. In attached mode the kept take is prepared against the current head, so no stale write is possible.
- **A note-off for a key held before recording started**: it is ignored.
- **Disarming while recording**: recording stops first and the take goes to review.
- **Record while a take is pending review**: refused ("Keep or discard the last take first").

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Recording MUST require an explicitly armed track and a connected MIDI input. Nothing is ever recorded without both.
- **FR-002**: Arming MUST refuse a missing track or a locked track.
- **FR-003**: While recording, note on/off messages from the input MUST be captured with their input timestamps relative to the take start, and converted to song positions on the song's tempo map from the take start position.
- **FR-004**: Stopping MUST close held notes at the stop time and produce a pending take. The pending take MUST NOT change the song.
- **FR-005**: The quantize preview MUST offer a grid and a strength in percent. It moves note starts toward the nearest grid line, keeps durations and pitches, and never changes the song.
- **FR-006**: Keep (raw or quantized) MUST apply the take as exactly one document step (one undo step; one workspace version when attached), and only add notes.
- **FR-007**: Undo of a kept take MUST restore the song exactly (byte-identical serialization).
- **FR-008**: A take MUST NOT be written into a locked track or change any locked material. The refusal leaves the song unchanged.
- **FR-009**: Discard MUST drop the pending take without changing the song or its history.
- **FR-010**: Losing the input while recording MUST stop recording and keep the captured notes for review.
- **FR-011**: Arm and Record MUST be keyboard reachable and listed in the keyboard reference. Status changes MUST NOT move focus.
- **FR-012**: Arm state, pending takes and quantize settings MUST NOT be persisted in the song or workspace; only kept notes are. Recorded notes never leave the machine (no network use).

### Key Entities

- **Armed track**: the one track that recording writes to; not set by default.
- **Take**: the captured notes (pitch, velocity, channel, start and end in milliseconds from the take start), plus the take's start position on the song timeline.
- **Quantize setting**: a grid (in ticks) and a strength (0..100%).

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: In 100% of attempts without an armed track or without a connected input, nothing is captured and the song is unchanged.
- **SC-002**: A kept take adds exactly its notes in one step. After undo, the serialized song equals the song before the take, byte for byte.
- **SC-003**: Every refusal (a locked track, or a locked track after arming) leaves the song serialization and history unchanged.
- **SC-004**: Captured onsets are placed within 1 tick of the exact conversion of their timestamp on the tempo map.

## Assumptions

- The take start position is the transport playhead when the song owns the transport, and the song start otherwise.
- Recording does not play the song or a click track at the same time. Recording against playback with latency compensation is a later concern, and so is a metronome.
- Recording is additive (overdub). Replacing a region is out of scope, because it would remove material.
- Only notes are recorded. Controllers, pitch bend and pressure are not captured in this feature.
- All tests use the MG-521 mock input. Recording from a real keyboard is owner-pending and not performed.
