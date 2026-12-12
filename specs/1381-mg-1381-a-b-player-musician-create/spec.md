# Feature Specification: Choose what a switch between A and B keeps: the bar or the time

**Feature Branch**: `feat/b1000-studio-1`

**Created**: 2026-12-12

**Status**: Draft

**Input**: MG-1381: the A/B panel offers two alignment modes, "same bar and beat" (today's rule) and "same elapsed time";
with "same elapsed time" chosen, switching from A at 10.0 s lands B at 10.0 s, and after switching back to A and
returning to B the mode is still "same elapsed time".

## Clarifications

### Session 2026-12-12

Answered with documented, reversible defaults (no owner question needed).

- Q: Is elapsed time counted from the start of the song or from the chosen start bar? → A: From the start of each song, so
  "A at 10.0 s" lands on "B at 10.0 s" whatever the start bar is.
- Q: What does a loop do when the sides have different tempos and "Same elapsed time" is chosen? → A: The loop keeps its
  bars on each side; a landing outside the looped passage moves to its start and is named (Edge Cases).
- Q: Is the choice remembered after the studio is closed? → A: No; a new studio starts with "Same bar and beat" (FR-001).
- Q: Does changing the choice while the music plays move the playback? → A: No; it applies from the next switch (FR-007).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Compare two versions at the same moment in time (Priority: P1)

A musician compares an original with a candidate that has another tempo. Today a switch always keeps the bar and beat.
The musician can now ask for the same elapsed time instead, to hear how far each version has come after ten seconds.

**Why this priority**: with two tempos, "the same place" has two meanings, and only one of them could be heard.

**Independent Test**: load a pair whose tempos differ, choose "same elapsed time", and switch at 10.0 s.

**Acceptance Scenarios**:

1. **Given** a loaded pair with different tempos and "same elapsed time" chosen, **When** the musician switches from A at
   10.0 s, **Then** B continues at 10.0 s, playing only if A was playing.
2. **Given** a newly opened studio, **When** the musician switches without touching the choice, **Then** B continues at the
   same bar and beat, exactly as before this feature.
3. **Given** "same elapsed time", **When** the musician switches, **Then** the status sentence names the time as well as
   the bar and beat where the new side continues.

### User Story 2 - The choice stays as it was set (Priority: P1)

The musician switches back and forth many times and opens other candidates without choosing again.

**Why this priority**: a choice that resets silently would make the musician judge the wrong moments.

**Independent Test**: choose "same elapsed time", switch to B, to A and to B again, then load another pair.

**Acceptance Scenarios**:

1. **Given** "same elapsed time" chosen, **When** the musician goes A, B, A, B, **Then** each switch keeps the elapsed time
   and the panel still shows "same elapsed time".
2. **Given** "same elapsed time" chosen, **When** another candidate is loaded or the preview is stopped or cancelled, **Then**
   the choice is unchanged.

### Edge Cases

- The other side is shorter than the elapsed time: it continues at its last note's end and the sentence says so.
- The elapsed time is before the chosen start bar of the other side: it continues at that start bar and the sentence says
  so (a switch never lands before the start bar, as today).
- A loop is on: the loop keeps its bars on each side. When the elapsed time falls outside the looped passage of the other
  side, that side continues at the start of the passage and the sentence says so.
- Both sides have the same tempo: both choices land on the same spot.
- Nothing is loaded: the choice can still be read and changed; nothing plays.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The A/B panel MUST offer exactly two choices for what a switch keeps: "Same bar and beat" and "Same elapsed
  time". "Same bar and beat" is the choice in a newly opened studio.
- **FR-002**: With "Same elapsed time", a switch at T seconds MUST continue the other side at T seconds, except for the
  three limits in Edge Cases (end of the song, start bar, loop).
- **FR-003**: With "Same bar and beat", positions, texts and loop behaviour MUST stay as they are today.
- **FR-004**: The choice MUST stay as set across switches, stop, cancel, a new start bar and a newly loaded pair. Only the
  musician changes it while the studio is open.
- **FR-005**: After a switch with "Same elapsed time", the status sentence MUST state the time in seconds to one decimal,
  the bar and the beat, and MUST name the limit when one applied.
- **FR-006**: The choice MUST be reachable and changeable with the keyboard alone, have a spoken name, and be shown in words.
- **FR-007**: Changing the choice MUST NOT move, start or stop the playback; it applies from the next switch.

### Key Entities

- **Alignment choice**: what a switch keeps, one of the two values above.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: From A at 10.0 s, B continues at 10.0 s with a difference of at most 0.01 s.
- **SC-002**: After four switches in a row the choice is still the one the musician set.
- **SC-003**: The existing checks of the A/B player still hold without a change to their expected values.

## Assumptions

- Elapsed time is counted from the start of each song, not from the chosen start bar.
- The choice is not stored on disk; a newly opened studio starts with "Same bar and beat".
- The choice applies to the in-app sound and to an external MIDI output in the same way.

## Dependencies

None. Offline; no provider call.
