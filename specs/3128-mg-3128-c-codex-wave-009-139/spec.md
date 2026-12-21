# Feature Specification: A modest control change with the same seed changes the intended track

**Feature Branch**: `feat/g-checks-2`
**Created**: 2026-12-21
**Status**: Draft
**Input**: MG-3128 (review unit codex-wave-009:139): "A modest control change with the same seed changes the intended track's symbolic
features."

## Clarifications

### Session 2026-12-21 (documented defaults, no question to the owner)

- Q: Which controls are checked? → A: Three that musicians use most and that act differently: how busy the generator plays, which share
  of the notes is kept, and the register.
- Q: Must the other tracks be the same or only similar? → A: The same, note for note.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Turn one control and hear only that track change (Priority: P1)

A musician has a song plan and a seed. One track is a little too busy or too low. The musician changes one control of that track by
a small step, keeps the seed, and makes the song again. That track changes the way the control says. The other tracks stay as they
were, note for note.

**Why this priority**: if a small change does nothing, or changes the whole song, a control is of no use for shaping a song.

**Independent Test**: one plan with three tracks, made four times with one seed: as it is, and with one control changed on each track.

**Acceptance Scenarios**:

1. **Given** a plan and a seed, **When** the lead's density goes up one step, **Then** the lead has more notes and the other tracks
   are the same.
2. **Given** the same, **When** the bass keeps 60 instead of 80 per cent of its notes, **Then** the bass has fewer notes and the
   other tracks are the same.
3. **Given** the same, **When** the register of the arpeggio moves up a fifth, **Then** its notes are higher on average, all inside the
   new register, and the other tracks are the same.
4. **Given** a control change that has no effect, **When** the check compares the two songs, **Then** it rejects them.

### Edge Cases

- The plan made twice without a change gives the same notes, so a difference comes from the control and not from chance.
- A track that follows another track may change with it. The test plan has no such track.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: With the same seed, each of the three control changes MUST change the features of its own track in the stated direction.
- **FR-002**: With the same seed, every other track MUST keep its notes: pitch, start, length and loudness.
- **FR-003**: The same plan and seed MUST give the same notes twice.
- **FR-004**: The features MUST be read from the written MIDI file by a reader that shares no code with the product.
- **FR-005**: The check MUST reject a pair of songs in which the intended track did not change, and name the track.

### Key Entities

- **Control change**: one track, one control, its old and new value, and the expected direction.
- **Track features**: number of notes, average pitch, lowest and highest pitch.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: All three changes show their stated direction, with two of two other tracks unchanged each time.
- **SC-002**: The planted pair without an effect is rejected with the name of the track.
- **SC-003**: With the control ignored inside the product, the test fails.

## Assumptions

- "Modest" is one step of a whole-number control, 0.2 of a share, or a fifth of register.
- The controls and the fixed seed exist (MGL). This feature proves them together. If one does not hold, the product is corrected.
- Controls that go with a request to an AI are MG-2209 and out of scope.
- Offline; no provider is contacted.
