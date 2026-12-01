# Feature Specification: MG-512 Transport state

**Feature Branch**: `512-mg-512-transport-state`

**Created**: 2026-11-30

**Status**: Draft

**Input**: User description: "MG-512 Transport state: Unify playback state across workspaces and candidate auditions. Acceptance: No conflicting player ownership; seek/pause/stop consistent."

**Dependency and divergence**: The ledger predecessor MG-511 (candidate comparison phase) is pending. The lead moved the playback phase MG-512..MG-516 ahead of MG-497..MG-511, because playback does not depend on candidate comparison. The candidate audition that exists today (composer workbench, MG-293) is the one this feature unifies; later comparison features (MG-497+) will claim the same transport. The workspace service (MG-322+) is being built at the same time, so this feature changes no stored music and needs no workspace bridge.

## Clarifications

### Session 2026-11-30

These were resolved autonomously as documented, reversible defaults (worktree agent rules). None of them is an owner approval.

- Q: Does stop return to the loop start or to 0? → A: To 0, as today's player does. A loop region only affects wrap-around while playing. (Reversible: a "return to loop start" option can be added later.)
- Q: When main Play is pressed while a paused preview or candidate is loaded, should it resume that material? → A: No. Main Play always claims the transport for the song. It resumes only when the song is already the owner, its material is fresh, and the transport is paused. Preview and audition are started from their own panels.
- Q: Is any transport state persisted (workspace or settings)? → A: No. Owner, position and loop are session view state. Nothing is written to the score, the workspace or settings, so undo history is unaffected.
- Q: Does a song edit stop a playing candidate audition? → A: No. Only song material is invalidated by document changes. The workbench already marks its own candidate stale through its preview-invalidation logic (MG-293), and a backend change invalidates every owner.
- Q: What happens when two panels claim the transport within the same event-loop turn? → A: The last claim wins, and every earlier owner receives exactly one preempted notice. The UI is single-threaded, so there is no concurrent claim.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - One transport for everything that sounds (Priority: P1)

A musician plays the song, then auditions an instrument in the instrument preview, then auditions a candidate in the composer workbench. Today each of these loads its own material into the shared player without telling the others, so the main Play button can resume whatever was loaded last and the status line can describe the wrong thing. With this feature, a single transport knows which source currently owns playback (song, instrument preview or candidate audition) and what was loaded. Starting one source stops the previous one first, and the previous source is told it lost the transport.

**Why this priority**: Conflicting player ownership is the defect the acceptance gate names. Every later playback feature (tempo, mixer, meters, cache) builds on one owner.

**Independent Test**: Claim the transport as instrument preview, play, then claim it as song. The preview owner receives a "preempted" notice, the transport reports the song as owner, nothing from the preview keeps playing, and the position restarts at 0.

**Acceptance Scenarios**:

1. **Given** the instrument preview is playing, **When** the musician presses the main Play, **Then** the preview stops, the song is loaded and becomes the owner, and the header status names the song as the source.
2. **Given** a candidate audition is loaded, **When** the musician presses main Play, **Then** the song (not the candidate) plays. The candidate audition must be started from the workbench.
3. **Given** the song is playing, **When** the workbench loads a candidate, **Then** the song stops, the candidate becomes the owner and the workbench status says so.

---

### User Story 2 - Seek, pause and stop behave the same everywhere (Priority: P1)

Whatever the owner, pause keeps the position, play resumes from it, stop ends sound and returns to the start (or the loop start), and seek moves within the loaded material (clamped to its length). Pausing or seeking with nothing loaded is a harmless no-op that reports "nothing loaded".

**Independent Test**: Run the same sequence of play, seek 1.5 s, pause, play, stop and seek past the end against each owner kind. The positions and states must be identical.

**Acceptance Scenarios**:

1. **Given** material of 4 s is playing, **When** seek(10) is requested, **Then** the position is clamped to 4 s and the transport is at the end (not playing).
2. **Given** a paused transport at 1.5 s, **When** play is requested, **Then** it resumes at 1.5 s.
3. **Given** a playing transport, **When** stop is requested, **Then** it is stopped at position 0 and no further audio frames are produced.

---

### User Story 3 - Stale material is never played (Priority: P2)

When the song changes (an edit, undo or a backend change), song material in the transport becomes stale. The transport stops if it is playing the song and marks the song material stale, so the next Play renders the current song. Edits to the song do not interrupt an instrument preview or candidate audition that is not song material. A backend change stops and invalidates every owner, because all rendered audio used the old instruments.

**Independent Test**: Load the song, edit the document, press Play: a fresh render is loaded (its content key differs). Load a candidate, edit the document: the candidate keeps playing.

### Edge Cases

- A claim with empty material (no audible notes) is refused with `transport.empty`, and the previous owner keeps the transport.
- A render failure during a claim leaves the transport stopped with no owner, so nothing stale is resumed.
- Releasing the transport by a source that is not the owner has no effect.
- Seek to a negative time clamps to 0. A loop whose end is not after its start disables looping.
- A device failure (no output device) leaves the transport logically playable in tests. With a requested device, play fails visibly with `playback.no_device` and the state stays stopped.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The studio MUST have exactly one transport, which owns the single preview player. The main transport, the instrument preview and the workbench audition MUST all go through it, and none of them may create its own player.
- **FR-002**: The transport MUST record the current owner (none, song, instrument preview, candidate audition), a content key describing the loaded material, its duration and the playback state (stopped, playing, paused).
- **FR-003**: Claiming the transport for a new owner MUST stop playback first, notify the previous owner that it was preempted, and reset the position to 0. A claim for the same owner and the same content key MUST keep the loaded material (no re-render).
- **FR-004**: Play, pause, stop, seek and loop MUST have one meaning for every owner (US2), with the clamping rules from the edge cases.
- **FR-005**: The transport MUST expose an invalidation that marks song material stale (stopping it if it is playing) and a full invalidation for backend changes.
- **FR-006**: The transport state machine MUST be usable without Qt, audio devices or a network, so that ownership and the seek/pause/stop rules are tested in the Qt-free core build.
- **FR-007**: Every state change MUST be observable (signal or event log) so that the header and the panels show the actual owner and state, without invented progress.
- **FR-008**: Existing behaviour MUST stay as it is: Space toggles play/pause, Period stops, the instrument preview plays its phrase, and the workbench audition loads the candidate or the current piece without changing the document.
- **FR-009**: Transport operations MUST NOT open a network connection, write to the document, workspace or settings, or change undo history. The transport only reads the score in order to render it.

### Key Entities

- **Transport owner**: none, song, instrument preview or candidate audition, plus an optional label (for example the candidate ID).
- **Transport snapshot**: owner, content key, duration in seconds, position in seconds, state, loop range and a stale flag.
- **Transport event**: claimed, preempted, played, paused, stopped, sought, invalidated and released, each with the owner it concerned.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: In automated tests, 0 cases where two owners are reported as loaded or playing at the same time, across every owner-transition pair (4 × 4 owner kinds).
- **SC-002**: The same play/seek/pause/stop script produces identical positions and states for all three owner kinds.
- **SC-003**: After stop or preemption, the player produces only silent frames (0 non-zero samples in the next read).
- **SC-004**: Existing studio, instrument preview, workbench and playback tests keep passing unchanged in intent.

## Assumptions

- Playback stays an offline render streamed through the existing player. Real speaker output is optional, and tests use logical playback (no device). Real-speaker checks stay owner-pending.
- Transport position is not persisted in the workspace (it is a view state). Saving the playhead is out of scope.
- Musical position (bars and beats) for the transport comes with MG-513. This feature uses seconds.
- Non-goals: a mixer (MG-516), meters (MG-517), a render cache (MG-518), and MIDI or audio device selection.
