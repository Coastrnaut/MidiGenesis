# Feature Specification: Loop a passage with one lead-in, and try it in another key

**Feature Branch**: `feat/b1000-io-1`

**Created**: 2026-12-12

**Status**: Draft

**Input**: MG-1427 (CAP-0137): a loop audition plays its lead-in bars on the first pass only, and the musician can audition a region transposed by
N semitones while the stored MIDI notes stay unchanged.

## Clarifications

### Session 2026-12-12

Answered with documented, reversible defaults (no owner question needed).

- Q: Does the lead-out play on each pass? â†’ A: Yes. The acceptance text limits only the lead-in to the first pass.
- Q: Are drums shifted with the region? â†’ A: No. On the drum channel a note number names an instrument, not a pitch.
- Q: What happens to a note that would leave the MIDI range? â†’ A: The audition is refused and the note is named. Folding or dropping it would let the
  musician judge something else than the shift asked for.
- Q: Which notes belong to the region? â†’ A: Those that start in it. A note held over from before keeps its pitch.
- Q: How are the passes joined? â†’ A: End to end at the exact region times. Each pass starts silent, so a tail from the previous pass is cut at the
  join, as a transport jump does.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Loop without hearing the lead-in again (Priority: P1)

A musician loops bars 9 to 12 with one bar before them to find the pulse. The extra bar plays once; after that only the passage repeats.

**Why this priority**: repeating the lead-in on every pass breaks the loop's rhythm and hides how the passage joins itself.

**Independent Test**: plan and render a loop of several passes and compare each pass with the song's timeline.

**Acceptance Scenarios**:

1. **Given** bars 3 to 4 with one lead-in bar and three passes, **When** the loop is auditioned, **Then** pass 1 starts at bar 2 and passes 2 and 3
   start at bar 3.
2. **Given** the same loop with a lead-out bar, **When** it is auditioned, **Then** every pass ends after the lead-out bar.
3. **Given** a loop without a lead-in, **When** it is auditioned, **Then** all passes are equal.

### User Story 2 - Try the passage in another key (Priority: P1)

The musician hears the passage three semitones higher to judge whether it suits the singer. The song itself is not touched.

**Why this priority**: an audition that rewrites notes is an edit nobody asked for.

**Independent Test**: audition a region transposed and compare the song before and after.

**Acceptance Scenarios**:

1. **Given** a region and +3 semitones, **When** it is auditioned, **Then** every pitched note that starts in the region sounds three semitones higher,
   and notes outside the region and drum notes sound as written.
2. **Given** that audition, **When** the song is read again, **Then** its notes and file are unchanged.
3. **Given** 0 semitones, **When** the region is auditioned, **Then** it sounds exactly as the untransposed loop.

### Edge Cases

- Fewer bars exist before the region than asked for: the lead-in is cut at the song's start, as the loop planner does today.
- A shifted note would leave the MIDI range 0 to 127: refused with the track and note named; nothing is dropped or folded.
- The shift is larger than 24 semitones either way: refused.
- Zero passes, or more than 64: refused.
- The audition would be longer than 30 minutes: refused before rendering.
- A note starts in the lead-in and sounds into the region: it keeps its pitch in the first pass and is not heard on later passes.
- A note starts before the lead-in and sounds into it: it is not heard, because a pass plays only notes that start inside it.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The first pass MUST run from the start of the lead-in to the end of the lead-out; every later pass MUST run from the start of the region to
  the end of the lead-out.
- **FR-002**: A region MUST be auditionable shifted by -24 to +24 whole semitones.
- **FR-003**: The shift MUST apply to pitched notes starting inside the region, not to percussion and not to lead-in or lead-out notes.
- **FR-004**: The song and its file MUST stay unchanged by any audition.
- **FR-005**: A shift that takes a note outside 0 to 127 MUST be refused with the note named.
- **FR-006**: One command MUST write such an audition (bars, lead-in, lead-out, passes, shift) as an audio file and show the passes it holds.
- **FR-007**: The existing loop plan and the plain render MUST keep their results.

### Key Entities

- **Loop pass**: one play-through with its start and end on the song's timeline.
- **Transposed audition**: a temporary copy of the song in which the region's pitched notes are shifted.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: In an audition with N passes, the lead-in is heard exactly once.
- **SC-002**: After any audition, 100% of the song's stored notes are equal to those before.
- **SC-003**: Every pitched note starting in the region is shifted by exactly the requested number of semitones.

## Assumptions

- Scope is the plan, the temporary copy and the command that renders the audition. The studio's loop buttons belong to the A/B player, which another work item
  is changing at the same time; using the new plan there is handed to that work and stays open here.
- The ledger calls this part 1 of 2. Part 2 is not specified here.
- The lead-out repeats on each pass because the acceptance text limits only the lead-in to the first pass.
- Percussion means MIDI channel 10, the rule the built-in synth uses.
