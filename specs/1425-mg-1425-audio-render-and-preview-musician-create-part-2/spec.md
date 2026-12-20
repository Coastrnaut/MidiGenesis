# Feature Specification: Loop playback that takes changes at the next pass, in preview and on an external MIDI device

**Feature Branch**: `feat/g-audio-render`

**Created**: 2026-12-20

**Status**: Draft

**Input**: MG-1425 (CAP-0119 part 2, transport: loop playback). While a loop plays, a layer swap or a changed note takes effect at the next loop
start without stopping playback, and the changed note is heard in context with no stuck notes (AC-2). Looping selected bars to an external MIDI
output starts each pass at the loop start, sends nothing past the loop end and releases every note at each wrap (AC-3).

## Clarifications

### Session 2026-12-20

Answered with documented, reversible defaults (autonomous run, no owner question needed).

- Q: Are program changes sent again at every pass on the external output? → A: Yes. Each pass begins with every audible track's program
  change, so a queued change that switches an instrument is heard from its first note and the device state is the same on every pass.
- Q: Which notes belong to a pass? → A: Notes that start at or after the loop start and before the loop end. A note held over from before the
  loop start is not struck (as in the MG-1427 loop audition).
- Q: Where do the loop bounds for the external output come from? → A: From the same loop region the preview transport uses (start and end in
  seconds of the song); the external loop is started explicitly, never on its own.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Hear a change on the next pass (Priority: P1)

A musician loops bars 5 to 8 in the preview and changes one note of the bass (or swaps the bass layer for another take). The loop keeps playing;
the current pass finishes as it was, and the next pass plays the changed version from its first sample.

**Why this priority**: auditioning an idea in context means hearing it against the loop without stopping, and without a half-old, half-new pass.

**Independent Test**: start a looped preview, queue a changed version, advance playback through the rest of the pass and into the next one, and
compare the audio before and after the wrap with the old and new renders.

**Acceptance Scenarios**:

1. **Given** a loop playing in the preview and a changed version queued halfway through a pass, **When** playback reaches the loop end, **Then**
   every sample up to the loop end is from the old version and every sample from the loop start of the next pass is from the new version, and
   playback never stopped.
2. **Given** a changed version is queued while no loop is set, **When** the musician queues it, **Then** it is refused with a reason
   (`transport.no_loop`) and the playing audio is unchanged.
3. **Given** the musician stops and restarts the looped preview, **When** playback restarts, **Then** nothing from before the stop keeps sounding.

---

### User Story 2 - Loop selected bars on an external MIDI instrument (Priority: P1)

A musician plays the song on an external synthesizer and loops bars 5 to 8. Each pass starts at bar 5; nothing after bar 8 is sent; a note held
over the loop end is released at the loop end, so no note hangs across the wrap.

**Why this priority**: an external output that refuses loops, or sends notes past the loop end, makes loop practice on hardware impossible.

**Independent Test**: loop a region to a recording mock output with a controllable clock over several passes and inspect the messages sent.

**Acceptance Scenarios**:

1. **Given** a connected output and a loop of bars 5 to 8, **When** looped playback runs for three passes, **Then** each pass's first note-on is
   the first note starting in bar 5, and no note-on of a note starting at or after the loop end is ever sent.
2. **Given** a note that starts inside the loop and ends after the loop end, **When** the pass reaches the loop end, **Then** its note-off is
   sent at the loop end, and at every wrap no note is left sounding.
3. **Given** a changed version is queued during a pass, **When** the next pass starts, **Then** that pass plays the changed version, and
   playback did not stop.
4. **Given** looped playback runs, **When** the musician stops, **Then** the safe reset is sent as on every other stop and no note is sounding.

### Edge Cases

- A loop shorter than one millisecond, or with the end at or before the start, is refused on the external output (`midi.bad_loop`); in the preview such a loop is cleared, so a queued change is refused with
  `transport.no_loop`.
- A loop region with no note starting in it is refused as empty (`midi.empty`), as today for a song with no notes.
- A note that started before the loop start is not struck in the loop (only notes that start in the region belong to it).
- Losing the device during looped playback stops it and reports the loss as today; nothing is reopened.
- Queuing a second change before the wrap replaces the first; only the latest is applied.
- Queuing a change on the external output when it is not looping is refused (`midi.not_looping`); queuing in the preview by a
  transport user that does not hold the transport is refused (`transport.not_owner`).
- A swap in the preview needs the new version to have the same sample format; a streamed (very long) song refuses a queued swap
  (`transport.swap_unsupported`) and keeps playing.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The preview transport MUST accept a changed version of the loaded material while a loop is set, hold it, and start playing it
  exactly at the next loop start; samples before that point stay the old version.
- **FR-002**: Applying a queued change MUST NOT stop, pause or restart playback, and MUST NOT re-render on the next claim of the same content.
- **FR-003**: Queuing without a loop MUST be refused with `transport.no_loop`; for streamed material with `transport.swap_unsupported`.
- **FR-004**: The external MIDI output MUST offer looped playback of a region on the output the musician chose (nothing is opened
  automatically): each pass sends the region's messages from the loop start; notes
  that start at or after the loop end and controller changes at or after the loop end are never sent.
- **FR-005**: A note that starts in the region and ends after the loop end MUST get its note-off at the loop end; at every wrap the output MUST
  have no sounding note before the next pass starts.
- **FR-006**: The external output MUST accept a queued changed version during looped playback and use it from the next pass on.
- **FR-007**: Stopping looped playback (preview or external) MUST leave nothing sounding: the external output sends the existing safe reset.
- **FR-008**: The pass timing MUST NOT drift: pass k starts at k times the loop length after the first pass start, by the output clock.
- **FR-009**: Each external pass MUST begin with the program change of every audible track (mute and solo respected).

### Key Entities

- **Loop region**: start and end in seconds of the loaded material; end after start.
- **Queued change**: the latest changed version waiting for the next loop start; replaced by a newer queue, dropped on stop or a new load.
- **Pass**: one play-through of the region; counted, so the musician (and tests) can tell which pass is playing.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: In the preview fixture, 100% of samples before the wrap match the old render and 100% from the next loop start match the new one;
  playback stays on throughout (test `gui.transport.swap_at_next_loop_start`).
- **SC-002**: Over three external passes, 0 messages of notes past the loop end are sent, every pass starts with the region's first note,
  and the number of sounding notes is 0 at each wrap and after stop (test `gui.transport.external_midi_loop`).
- **SC-003**: Pass starts are exactly k times the loop length apart on the test clock (0 ms drift over three passes).

## Assumptions

- Tests use the logical preview transport (no audio device) and the mock MIDI output with a controllable clock; no claim is made about real
  speakers or hardware.
- "Cue the changed note in context" is the next loop pass playing the changed version against the rest of the loop.
- The studio's UI wiring for looped external playback is a small additive change; the transport and output services carry the behaviour.
- The audio renderer and export code are not changed.
