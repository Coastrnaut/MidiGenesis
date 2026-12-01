# Feature Specification: MG-517 Per-track meters

**Feature Branch**: `517-mg-517-per-track-meters`

**Created**: 2026-11-30

**Status**: Draft

**Input**: User description: "MG-517 Per-track meters: Display observed audio levels, clipping and inactive tracks. Acceptance: No simulated activity; logical mode labeled in tests."

**Dependency and seams**: Depends on MG-516 (Track mixer dock, audibility rule, preview mix) and MG-512 (the one shared transport that owns the single preview player). Meters are a read-only view of audio the transport already rendered. They never change the song, the project file or any export.

## Clarifications

### Session 2026-11-30

Resolved autonomously as documented, reversible defaults (worktree agent rules). None is an owner approval.

- Q: When are the per-track stems measured: at every load, or only when the meters are shown? → A: Only when song audio is loaded and the meter view asks for it (lazily, once per loaded audio). Instrument previews and candidate auditions are never measured, so they pay no extra render cost.
- Q: What does a meter display at the playhead: the window under the playhead, or a decaying peak? → A: The window under the playhead (peak and RMS), with no ballistics or fall-off animation, so every shown value is a measured value (FR-005). A latched clip flag is the only held state.
- Q: Which window length and refresh rate? → A: 50 ms measurement windows and a 10 Hz view refresh while playing. S540 (EBU Tech 3341, 2.2) asks live loudness meters for an update rate of at least 10 Hz and asks a meter to say clearly when it uses non-standard parameters; these meters are sample-peak/RMS level meters, not loudness meters, and the view says "Peak/RMS dBFS (not loudness)". The window is configurable in code, not in the UI.
- Q: Does the master limiter count as clipping on the master meter? → A: The master meter measures the played buffer as it is; clipping there means a sample reached |x| >= 0.999 after the limiter. Track meters measure stems before the limiter, so they reveal tracks that drive the mix into the limiter.
- Q: Are meters persisted? → A: No. Meter data is session view state, discarded with the loaded audio. Nothing is stored in the workspace.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - See how loud each track really is (Priority: P1)

While the song plays, the musician opens the Track mixer and sees for every track a level that comes from the audio that was actually rendered for that track, plus a master level from the exact audio being played. A quiet pad reads low, a loud lead reads high, and a track with a rest at the playhead reads silent, because the values are measured, not animated from notes.

**Why this priority**: The acceptance gate is "no simulated activity". A level that does not come from real rendered audio is worse than no meter.

**Independent Test**: Render a song with one loud and one quiet track. The meter level for each track at a given time equals the peak and RMS measured from that track's rendered audio over the same window (within 0.01 dB), and is "silent" (no level) during a rest.

**Acceptance Scenarios**:

1. **Given** a loaded song with two tracks of different velocities, **When** the playhead is inside a passage where both play, **Then** the louder track shows a higher measured level than the quieter one, and both equal the measurement of their own rendered audio.
2. **Given** the playhead in a rest of one track, **When** the meters are read, **Then** that track shows silence, not a decaying fake level.
3. **Given** the transport is stopped at the start, **When** the meters are read, **Then** no level is shown for any track (nothing is sounding).

---

### User Story 2 - Know why a track is not moving (Priority: P1)

A track that is muted, preview-muted, silenced by a solo elsewhere, or has no notes shows "Inactive" with the reason in words and no level at all. The musician never sees activity on a track that is not heard.

**Why this priority**: Inactive tracks with moving meters would contradict the MG-516 audibility rule.

**Independent Test**: For mute, preview mute, solo elsewhere and empty tracks, the meter state is inactive with the matching reason, and no level value exists for that track at any position.

**Acceptance Scenarios**:

1. **Given** a soloed track A and a non-soloed track B, **When** playing, **Then** B shows "Inactive: soloed elsewhere" and no level.
2. **Given** a preview-muted track, **Then** it shows "Inactive: preview muted".

---

### User Story 3 - Notice clipping (Priority: P2)

When a track's rendered audio or the played mix reaches full scale, a "CLIP" indicator appears in text (not only in colour) and stays latched until the musician resets it or loads new audio.

**Independent Test**: A fixture track loud enough to reach full scale before the master limiter latches the track clip indicator once the playhead passes the clipping window; Reset clears it; a quiet fixture never latches it.

---

### User Story 4 - Honest labelling without an audio device (Priority: P2)

When playback runs without an audio output device (logical mode, as in tests and headless runs), the meters still show the measured levels at the logical playhead, and a label states that they follow the logical playhead and that no device output is being measured.

**Independent Test**: A transport without device output reports the meter mode as logical and the dock shows the logical label; tests assert the label text.

### Edge Cases

- Nothing loaded, or the transport belongs to another owner (instrument preview, candidate audition): meters show "No song audio loaded" rather than stale levels of an earlier render.
- Loaded song audio invalidated by an edit: meters clear until the next render; no stale values.
- Render failure for a stem: that track shows "Not measured" with the reason; other tracks are unaffected. Nothing is estimated.
- Seeking: the level shown is the measurement of the window at the new position immediately (no fall-off animation).
- A track deleted after loading: its row disappears; meters for remaining tracks still use the loaded audio.
- Very long songs: measurement memory is bounded (one small record per window per track, not a copy of the audio).

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Per-track levels MUST be measured from audio rendered for that track by the same instrument source and settings as the played song audio, with every other track silenced and the track's stereo position unchanged.
- **FR-002**: The master level MUST be measured from the exact audio loaded for playback.
- **FR-003**: Each measurement MUST report, per fixed time window, the peak and RMS in dBFS and whether any sample reached full scale (clipping).
- **FR-004**: A track that is not audible under the MG-516 rule (muted, preview muted, soloed elsewhere, no notes) MUST be reported inactive with that reason and MUST have no level values.
- **FR-005**: Levels MUST be derived only from rendered samples. No level may be produced from note timing, velocity, randomness or animation; a window with no signal MUST report silence.
- **FR-006**: The clip indicator MUST be a text indicator that latches once the playhead has passed a clipping window and clears on explicit reset or new audio.
- **FR-007**: When playback is logical (no audio device), the meter view MUST state that it follows the logical playhead and does not measure device output; this label MUST be asserted by tests.
- **FR-008**: Meters MUST clear when the song audio is invalidated, released or replaced by another transport owner.
- **FR-009**: Measurement and level lookup MUST be Qt-free and covered by core-only tests.
- **FR-010**: Meters MUST never change the song, the undo history, the project file or exports.
- **FR-012**: Meters MUST NOT add network access, persistence or telemetry, and the existing MG-512 transport and MG-516 mixer tests MUST keep passing.
- **FR-011**: Every meter row MUST expose an accessible text equivalent (track name, level in dBFS or state, clip).

### Non-Functional Requirements

- **NFR-001**: Measurement storage MUST be bounded to one record per window per track (window 50 ms by default), not a copy of the audio.
- **NFR-002**: The meter view refresh MUST be a cheap lookup (no rendering) while playing.

### Key Entities

- **Meter window**: peak dBFS, RMS dBFS, clipped flag for one time window.
- **Track meter**: track identity, active or inactive reason, measured windows, overall peak and clipped-sample count.
- **Meter timeline**: sample rate, window length, source label (observed render), master meter, track meters.
- **Meter reading**: levels at one playhead position plus mode (device or logical) and latched clip flags.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: For every fixture, each displayed level equals the independent measurement of the corresponding rendered audio window within 0.01 dB (100% of sampled windows).
- **SC-002**: 0 inactive tracks show a level across the mute/solo/preview-mute/empty truth table.
- **SC-003**: The clip indicator latches in 100% of clipping fixtures and in 0% of non-clipping fixtures.
- **SC-004**: Logical-mode tests assert the logical label in 100% of headless meter tests.
- **SC-005**: Measurement memory for a 10-minute stereo song with 16 tracks stays below 4 MB (about 12 bytes per 50 ms window per track; the audio itself is about 106 MB per stem).

## Assumptions

- Stems are rendered with the master limiter off so that per-track clipping reflects the track before mixing; the master meter uses the played (limited) mix. For the original oscillator the stems sum to the unlimited mix; a SoundFont synth with shared effects may differ slightly, which is documented, not hidden.
- Full scale for clipping is |sample| >= 0.999 (the existing MG-100 descriptor convention).
- Real speaker or device-output measurement is out of scope and remains owner-pending; no test claims device output.
- Meter measurement runs when song audio is loaded for the mixer view; caching rendered audio is MG-518 and worker rendering is MG-519.
