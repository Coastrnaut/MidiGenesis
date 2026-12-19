# Feature Specification: final-chorus key lift

**Feature Branch**: `feat/w1-g014-evaluation`

**Created**: 2026-12-18

**Status**: Draft

**Input**: User description: MG-1463 "evaluation: form and tension, musician: create" (source CAP-0142). AC-1: An
arrangement template can lift only the final chorus by a stated interval (for example up 2 semitones); the realised song
has the key change at the final chorus only, and earlier choruses stay in the home key. Test
`core.arrangement.final_chorus_lift` [fail: the key change is applied to every chorus, or not encoded at all].

## Clarifications

### Session 2026-12-18

Autonomous run (CLAUDE.md: reversible choices take the recommended option and are recorded as lead decisions).

- Q: Which notes count as pitched and are lifted? → A: Every note of a track whose role is not Drums or Percussion and
  whose channel is not the MIDI drum channel (channel 10); drum notes never move.
- Q: Does the lift return to the home key after the final chorus? → A: No; it holds to the end of the song (one key
  change only).
- Q: Does a catalog template carry its own lift? → A: No catalog template changes; the lift is a request option applied
  to whatever form the request uses (template, preset form or explicit sections), so recorded template outputs stay.
- Q: When in the generation is the lift applied? → A: After every track is built, grooved and humanized and after the
  channels are assigned (so the drum channel is known), before ids are allocated; timing, velocities and random draws
  equal the unlifted song's.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Lift the last chorus (Priority: P1)

A musician generates a song from an arrangement template (for example the ballad with a final lift) and asks for the
final chorus to be lifted by a stated number of semitones, such as +2. The song they get keeps every earlier chorus in
the home key, changes key once, where the final chorus starts, and plays the final chorus (and anything after it) in the
lifted key. The key change is written into the song, so an export or a later reader sees it.

**Why this priority**: It is the whole feature: the "truck-driver" lift is a common way to raise tension at the end of a
song, and the catalog's own `song_key_lift` template says today that the change is "not encoded".

**Independent Test**: Generate the same template, seed and settings twice, once without the lift and once with +2.
Compare the two songs section by section.

**Acceptance Scenarios**:

1. **Given** the `song_key_lift` template, a seed and a lift of +2, **When** the song is generated, **Then** the song
   records exactly one key change, at the first bar of the final chorus, to the home tonic raised by 2 semitones with
   the same scale.
2. **Given** the same request without a lift, **When** both songs are compared, **Then** every note and chord before
   the final chorus is identical, every pitched note from the final chorus on is 2 semitones higher, drum and percussion
   notes are identical, and every chord from the final chorus on has its root and tones raised by 2 semitones.
3. **Given** a lift of 0 (the default), **When** the song is generated, **Then** it is identical to the song generated
   before this feature (no key change, no other difference).
4. **Given** a form with no chorus section and a non-zero lift, **When** the song is generated, **Then** generation
   fails with a named error and writes nothing.
5. **Given** a lift outside -11..+11, **When** the song is generated, **Then** generation fails with a named error.

### Edge Cases

- A form with only one chorus: that chorus is the final chorus and is lifted.
- Sections after the final chorus (an outro): they stay in the lifted key; there is no change back.
- A lifted note that would leave the MIDI range 0..127 is moved by octaves back inside it.
- A negative lift (down) is allowed; it is still one key change at the final chorus.
- A note that starts before the final chorus and rings into it keeps its pitch (only notes starting at or after the
  final chorus are lifted).
- A chord that starts before the final chorus and lasts into it keeps its tones (only chords starting at or after the
  final chorus are rewritten).

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The song request MUST accept a final-chorus lift in semitones, an integer in -11..+11; 0 (the default)
  means the existing route, unchanged.
- **FR-002**: The final chorus MUST be the last section whose type is `chorus` (the label without its trailing digits).
- **FR-003**: With a non-zero lift, every pitched note (not a Drums or Percussion track, not channel 10) starting at or after the first tick of
  the final chorus MUST be raised by the lift, moved by octaves into 0..127 when needed; every other note is unchanged.
- **FR-004**: With a non-zero lift, every chord starting at or after the final chorus MUST be rewritten in the lifted
  key from the same roman numeral (root, tones and symbol in the lifted key); earlier chords are unchanged.
- **FR-005**: With a non-zero lift, the song MUST record exactly one key change, at the final chorus's first bar, to
  the lifted key (home tonic plus the lift, modulo 12, same scale).
- **FR-006**: With a non-zero lift and no chorus section, generation MUST fail with `song.no_final_chorus`; a lift
  outside -11..+11 MUST fail with `song.bad_lift`.
- **FR-007**: The generation report MUST carry one note naming the lifted section and the interval.
- **FR-008**: The feature MUST stay in the Qt-free, network-free core.

### Key Entities

- **Final-chorus lift**: an interval in semitones applied from the final chorus to the end of the song.
- **Key change**: the song's recorded change of key (bar and new key).

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: In the acceptance test, 100% of the notes and chords before the final chorus match the unlifted song and
  100% of the pitched notes from the final chorus on are exactly the lift higher.
- **SC-002**: The lifted song carries exactly 1 key change, at the final chorus; the unlifted song carries 0.
- **SC-003**: With the default lift, the generated song is identical to the one generated without the feature.

## Assumptions

- The lift continues to the end of the song (the common practice for a final lift); there is no return to the home key.
- The lift is a request option that applies to any form with a chorus, arrangement templates included; no catalog
  template changes its own output (their recorded outputs stay as they are).
- The lift is applied after the notes are generated, so the rhythm, the velocities and the random draws are the same as
  in the unlifted song.
- Existing command-line and studio surfaces are not changed by this feature; the core option is what the test checks.
