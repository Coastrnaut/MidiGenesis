# Feature Specification: Release-tail stop at the documented point when an audition takes the transport (MG-2549)

**Feature Branch**: `feat/g-transport` (group branch; no per-feature branch)

**Created**: 2026-12-20

**Status**: Draft

**Input**: User description: "MG-2549: rule-8 extension of the passed MG-512 (transport state). Source R8-276, unit
codex-wave-009:251: switching to note audition during a release tail stops the tail at the documented point in the
render and moves the playhead owner. AC-1: release-tail stop at the documented point (residual after MG-512); test
backlog.r8_276.ac01."

**Predecessor**: MG-512 (one transport owner for the song, the instrument preview and candidate auditions; passed).
MG-512 already stops the previous owner when another claims the transport and logs a "preempted" event, but the
position it records is the last position the transport happened to read, not where the audio actually stopped, and
nothing says whether the cut fell in the release tail (the sound that keeps ringing after the last note ends).

## Clarifications

### Session 2026-12-20

Autonomous run: each answer is a reversible lead default under CLAUDE.md, reported in the agent's summary.

- Q: Should the tail be cut at once or faded out over a few milliseconds? → A: Cut at once at the cut point, as MG-512
  already stops a previous owner ("nothing keeps sounding"); a fade would be a new audible behaviour that needs
  listening evidence, so it is out of scope.
- Q: Is a position exactly at the end of the last note in the release tail? → A: No; only a position strictly after the
  content end is in the tail.
- Q: Is the cut point shown to the person? → A: No new display; it is recorded in the transport's session event log
  (which tests and diagnostics read). The visible status already names the new owner.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Audition during the song's release tail (Priority: P1)

A musician plays the song to its end. The last chord has finished and only its ringing tail is left (the render keeps
one second of release after the last note). They press a key to audition a note. The song's tail stops at once at the
point where the playhead was when they pressed, the audition takes the transport from its start, and nothing of the
song keeps sounding underneath. The transport's log records the cut point and that it lay in the release tail.

**Why this priority**: it is the whole acceptance (AC-1).

**Independent Test**: play a rendered song (offline, no device) from inside its tail, claim the transport for a note
audition, and read the log and the player state.

**Acceptance Scenarios**:

1. **Given** the song plays 0.5 s after its last note ends (inside its 1 s release tail), **When** the note audition
   claims the transport, **Then** the log has a "preempted" entry for the song whose position equals the player's
   position at the switch (within one audio frame) and is marked as in the release tail.
2. **Given** the same switch, **Then** the transport owner is the audition, its position is 0, the player holds only
   the audition's audio, and the song is no longer playing.
3. **Given** the song plays before its last note ends, **When** the audition claims the transport, **Then** the
   preempted entry carries the real position and is not marked as in the release tail.

### User Story 2 - The documented point (Priority: P2)

A person reading the guide learns where the song stops when an audition takes over: at the playhead position at the
moment of the switch, also inside the release tail; the tail is not played out.

**Independent Test**: the professional guide's transport section states the rule.

**Acceptance Scenarios**:

1. **Given** the professional guide, **When** a reader looks up the transport, **Then** it names the stop point and
   the release tail.

### Edge Cases

- A song that is paused in its tail: the cut point is the paused position; it is marked in the tail.
- A song whose last note has no tail (a render ending at the last note): no position is in the tail.
- The same owner reclaiming the same material changes nothing and logs nothing (MG-512 rule unchanged).
- A candidate audition taking the transport behaves exactly like the note audition.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: When another owner claims the transport, the previous owner's audio MUST stop at the playhead position
  read from the player at the moment of the claim (the cut point); no later audio of it is played.
- **FR-002**: The transport log's "stopped" and "preempted" entries for the previous owner MUST carry the cut point.
- **FR-003**: The transport MUST know where the loaded material's notes end (the content end: the end of the last note
  of the tracks the render includes, muted tracks left out and solo respected) and MUST mark a log entry
  as in the release tail when its position is strictly after the content end.
- **FR-004**: After the switch the new owner MUST hold the transport at position 0 with only its own audio loaded.
- **FR-005**: The professional guide MUST state the stop rule (cut at the playhead at the switch, also inside the
  release tail).
- **FR-006**: Everything else of MG-512 (refusals, stale handling, reclaim without reload) MUST stay unchanged; the
  state stays session-only and the computing core stays free of the GUI toolkit.

### Key Entities

- **Transport snapshot**: gains the content end (seconds, end of the last note; equals the duration when unknown).
- **Transport event**: gains a release-tail mark (position after the content end).

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: In the planted tail switch, the recorded cut point differs from the player's real position by at most
  one audio frame, and is marked in the tail (1 of 1).
- **SC-002**: After the switch, 0 samples of the song remain loaded and the owner is the audition at position 0.
- **SC-003**: Test backlog.r8_276.ac01 fails when the cut point is taken from the stale transport value (MG-512 state).

## Assumptions

- "Note audition" is the instrument preview owner; candidate auditions follow the same rule.
- The release tail is the render's tail after the last note (1 s by default); the content end is computed from the
  song's notes with its tempo map.
- Tests are logical playback (no audio device), as for MG-512; device listening stays owner-pending.
