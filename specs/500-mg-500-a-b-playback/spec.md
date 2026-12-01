# Feature Specification: MG-500 A/B playback

**Feature Branch**: `500-mg-500-a-b-playback`

**Created**: 2026-12-01

**Status**: Draft

**Input**: User description: "MG-500 A/B playback: Audition original and candidate at identical position/instrument/volume settings. Define prioritized user journeys, functional and nonfunctional requirements, non-goals, error states, data ownership and acceptance: Switch safely at transport boundary; no stale audio. Preserve existing functionality and approved Round 3 decisions."

**Dependency and data ownership**: Depends on MG-499. The studio has one playback owner (MG-512 transport service: song,
instrument preview, candidate audition), a render cache keyed by exact material (MG-518), a track mixer with score
values and preview-only trims (MG-516) and an external MIDI output with a safe reset on stop (MG-523). What is missing
is an A/B audition that plays the original and a candidate so that only the notes differ, and switches between them
at the same musical position without overlapping or out-of-date sound. This feature owns only playback session state
(which side is active, the prepared render copies); it never writes the song, the candidate or the mixer.

## Clarifications

### Session 2026-12-01

Autonomous run (worktree agent rules): documented reversible defaults, not owner approvals. No owner blocker found.

- Q: If the candidate changes a track's instrument, which instrument does B use? → A: A's, so that only the notes differ; the replacement is listed in words ("Bass: program 34 -> 33 (A's)") so an instrument change made by the candidate is never hidden. Hearing the candidate's own instruments stays possible through the existing candidate audition.
- Q: Should B be loudness-matched to A? → A: No. Both use identical gains (same volume, pan and preview trims); a level difference caused by different notes is part of what is being compared.
- Q: What is a "transport boundary"? → A: The switch stops the current side first (the player stops; the transport records Stopped), then loads the other side, seeks, and plays again only if it was playing. Both sides stay one transport owner, so no preemption occurs between them.
- Q: How is "no stale audio" demonstrated without speakers? → A: Logical playback (no output device) with rendered PCM fingerprints: switching back reuses the identical fingerprint; after invalidation play is refused (ab.stale) and the transport material is stale; on the mock MIDI output no note-on of A follows the safe reset of a switch to B.
- Q: Is loop playback part of this feature? → A: No; loop regions are MG-501. A switch keeps an existing transport loop on the same ticks.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Hear A and B at the same place (Priority: P1)

The musician loads the original (A) and a candidate (B), plays, and switches to B: B continues from the same bar and
beat, still playing. Switching back to A continues A from the current place. Paused switches stay paused.

**Independent Test**: Logical playback without an output device: after a switch at 2.0 s the other side is at 2.0 s
(same tempo) and playing; the old side stopped before the new side started.

**Acceptance Scenarios**:

1. **Given** A playing at bar 2, **When** the person switches to B, **Then** B plays from bar 2 beat 1 and the
   transport records the stop of A before B starts (a transport boundary, no overlap).
2. **Given** B paused at 3.0 s, **When** switching to A, **Then** A is paused at 3.0 s.
3. **Given** a candidate with a different tempo map, **When** switching, **Then** the position is kept in bars and
   beats (same tick), not in seconds.

---

### User Story 2 - Only the notes differ (Priority: P1)

For every track both versions share, B is played with A's instrument (program and channel), mute and solo flags, MIDI
volume and pan, and the same preview mix (trims and preview mutes) applies to both. Every setting of B that was
replaced is listed in words; tracks only in B play with their own settings and are listed too.

### User Story 3 - Never hear stale audio (Priority: P1)

When the song or the candidate changes, the A/B audition is marked out of date: playback stops, play and switch are
refused until the comparison is loaded again, and nothing of the old material can resume. Rendered audio is reused
only for exactly the same material and mix. With an external MIDI output chosen, a switch first sends the safe reset
(note-offs and all-notes-off) so no note of the old side keeps sounding, and the in-app player stays silent (one sound
source).

### User Story 4 - Keyboard and words (Priority: P2)

Play/pause, "Hear A (original)", "Hear B (candidate)" and "Switch A/B" (Ctrl+T in the panel) are labelled buttons; the
active side and position are stated in words, not by colour.

### Edge Cases

- Nothing loaded: play and switch are refused with a clear message.
- Switching to the side already active: nothing happens.
- Switching beyond the end of the shorter side: the position is clamped to that side's end.
- External output chosen but not connected: choosing it is refused.
- Another owner (song playback) is playing when the audition starts: it is preempted once by the single transport.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: A/B MUST play both sides through the single studio transport owner (candidate audition); no second
  player is created.
- **FR-002**: Preparing the pair MUST give B, for every shared track (by stable ID), A's channel, program, mute, solo,
  tick-0 volume and pan, report each replaced setting, list tracks only in B, and apply the same preview mix to both;
  the inputs are not modified.
- **FR-003**: Each side MUST be identified by a content key naming the side, the exact material (base token / record
  hash) and the mix, so audio is reused only for identical material.
- **FR-004**: A switch MUST stop the current side, load the other, seek to the same tick (through each side's own tempo
  map, clamped to its end) and resume only when it was playing.
- **FR-005**: Invalidating MUST stop playback, mark the audition stale, refuse play and switch (`ab.stale`) until
  reloaded, and mark the transport material stale.
- **FR-006**: With an external MIDI output selected, play MUST stop the in-app transport, and a switch MUST send the
  safe reset before the other side's first message; the position follows a clock.
- **FR-007**: The panel MUST state the active side, play state and position in words and list the replaced settings.
- **FR-008**: Nothing in the A/B audition writes the song, the candidate or the mixer.

### Non-functional Requirements

- **NFR-001**: The pair preparation and switch planning are Qt-free and deterministic.
- **NFR-002**: No speaker, hardware or human listening is claimed; tests use logical playback, rendered fingerprints
  and the mock MIDI output.

### Key Entities

- **A/B pair**: render copies of A and B, content keys, replaced settings, tracks only in B.
- **Switch plan**: target seconds, resume flag, description.

### Non-goals

- Loop regions (MG-501), metrics (MG-502), blind (ABX) testing.

## Success Criteria *(mandatory)*

- **SC-001**: After every switch the position equals the planned same-tick position within 1 microsecond and the play
  state is preserved.
- **SC-002**: In the transport event log every switch shows the old side stopped before the new side played; no
  preemption between the two sides.
- **SC-003**: Switching back to an unchanged side renders nothing new (fingerprint identical).
- **SC-004**: After invalidation, play and switch are refused 100% of the time until reload.
- **SC-005**: On the mock MIDI output, no note-on of A follows the safe reset of a switch to B.

## Assumptions

- Rendering uses the instrument backend the host passes (the studio's preview backend); tests use the original
  oscillator.
- The A/B audition is a candidate-audition owner session; song playback resumes only when the person starts it.
