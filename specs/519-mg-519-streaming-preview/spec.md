# Feature Specification: MG-519 Streaming preview

**Feature Branch**: `519-mg-519-streaming-preview`

**Created**: 2026-11-30

**Status**: Draft

**Input**: User description: "MG-519 Streaming preview: Research chunked rendering for long songs; use safe worker buffering. Acceptance: No GUI block; cancellation, underrun reporting and measured latency."

**Dependency and seams**: Depends on MG-518 (render cache) and MG-512 (the shared transport owning the single preview player). Streaming changes only how the preview audio is produced (in chunks on a worker thread instead of one blocking render on the GUI thread); the song, its revision and exports are unchanged.

## Clarifications

### Session 2026-11-30

Resolved autonomously as documented, reversible defaults (worktree agent rules). None is an owner approval.

- Q: What happens to the playhead when audio is missing (underrun)? → A: The playhead stalls: silence is served and the position does not advance, so no music is skipped. Silence before the first chunk is counted separately as startup wait; silence after it is an underrun.
- Q: Which songs stream? → A: Songs rendered by the original oscillator whose length exceeds 60 seconds. Shorter songs and the SoundFont backend keep the single render, which is cached (MG-518).
- Q: What does "measured latency" mean here? → A: The time from the start of streaming to the first ready chunk, measured with a monotonic clock on this host and recorded in evidence. It is offline render latency, not device output latency (S543); device latency is owner-pending.
- Q: How do loops behave while streaming? → A: Reaching the loop end restarts the stream at the loop start; any wait for the first chunk after the jump is reported as startup wait, not hidden.
- Q: Is anything persisted? → A: No. Streams are session-only; they are not stored in the render cache (whole renders only).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Long songs start playing without freezing the window (Priority: P1)

The musician presses Play on a long song. Playback starts as soon as the first chunk is ready; the window keeps responding while the rest renders in the background.

**Why this priority**: A whole-song render on the GUI thread freezes the studio for seconds on long songs.

**Independent Test**: Start a streamed preview of a long fixture; the call returns before the render finishes (the GUI thread is never blocked for the whole render), and the streamed samples equal the whole-song render exactly.

**Acceptance Scenarios**:

1. **Given** a song longer than the streaming threshold, **When** Play is pressed, **Then** the transport returns at once and audio starts from the first rendered chunk.
2. **Given** streaming is in progress, **When** the musician uses the window, **Then** it responds (the render runs on a worker thread).

---

### User Story 2 - Stop, seek and edits cancel cleanly (Priority: P1)

Stopping, seeking, a new transport owner, an edit that makes the audio stale or closing the studio cancel the background render promptly. Nothing keeps rendering or sounding after cancel, and no worker outlives its player.

**Independent Test**: Cancel during a long stream; the worker stops within a bounded time (well under one chunk render), no more chunks are produced, reads return silence.

---

### User Story 3 - Underruns are reported, not hidden (Priority: P2)

If playback consumes audio faster than it is rendered, the missing audio is played as silence and counted: the number of underruns and the missing duration are reported in the transport status and in tests.

**Independent Test**: A throttled renderer (test hook delaying each chunk) with fast reads reports underruns and silent frames; a normal run on this host reports none for the fixture.

---

### User Story 4 - Measured latency and bounded memory (Priority: P2)

The time from Play to the first ready chunk is measured and reported (offline render latency on this host, not device output latency). The worker never holds more than a fixed number of chunks ahead of playback.

**Independent Test**: The stream reports a first-chunk latency measured with a monotonic clock, and its peak buffered audio never exceeds the configured bound.

### Edge Cases

- Song shorter than the threshold: the existing single render is kept (and cached by MG-518).
- Render error in a chunk: the stream stops, the error is reported, playback ends in silence; nothing is shown as playing.
- Seek beyond the end: clamped; stream finishes.
- Instrument backend that cannot render regions (SoundFont backend): streaming is not used; the existing render (cached by MG-518) is kept and the status says the preview was rendered in one piece. Streaming such a backend from a worker would outlive the backend when the instrument source changes, which is unsafe.
- Loop region while streaming: looping is applied only when the loop range is rendered; otherwise the stream plays through (documented).
- Meters (MG-517) need the full played audio: while streaming, meters report "Not measured: streaming".

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Songs longer than a streaming threshold (default 60 s) MUST be rendered in chunks (default 2 s) on a worker thread; the transport call that starts playback MUST NOT wait for the whole render.
- **FR-002**: The concatenated streamed audio MUST be sample-identical to the whole-song render with the same inputs.
- **FR-003**: The worker MUST keep at most a fixed number of chunks (default 4) ahead of the read position; memory MUST stay bounded independently of song length.
- **FR-004**: Stop, seek, new owner, invalidation, release and destruction MUST cancel the worker; after cancel no further chunk is produced and reads return silence.
- **FR-005**: A read that finds no ready audio MUST return silence immediately (never block the audio pull) and count an underrun with the number of silent frames.
- **FR-006**: The stream MUST report first-chunk latency (monotonic clock), chunks rendered, underruns, underrun frames, peak buffered bytes, finished and any error.
- **FR-007**: The chunked renderer, region rendering and the stream buffer MUST be Qt-free and covered by core-only tests.
- **FR-008**: Streaming MUST NOT change the song, persist anything or contact the network.

### Key Entities

- **Stream options**: chunk seconds, chunks ahead, threshold.
- **Chunk**: start frame, immutable samples.
- **Stream statistics**: first-chunk latency, chunks rendered, underruns, underrun frames, peak buffered bytes, finished, error.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: The start call returns before the full render completes for a fixture several chunks long (asserted by the stream not being finished when the call returns, under a throttled renderer).
- **SC-002**: Streamed output equals the whole render sample-for-sample (0 differing samples).
- **SC-003**: After cancel, 0 chunks are produced and the worker has exited within 2 s.
- **SC-004**: Peak buffered audio is at most (chunks ahead + 1) x chunk size in 100% of runs.
- **SC-005**: First-chunk latency is reported for every stream; the measured value on this host is recorded in evidence as a measurement, not a target.

## Assumptions

- Device output latency (shared-mode engine buffers, S544) is not measured; it is owner-pending with real hardware.
- The original oscillator renders note by note, so any frame range can be rendered independently and exactly; the SoundFont backend renders whole songs only and keeps the synchronous cached path in this feature.
- The chunk size of 2 s keeps worker wake-ups rare while the first chunk stays short; values are configurable in code.
