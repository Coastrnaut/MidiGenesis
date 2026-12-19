# Feature Specification: MGL ENDING construct

**Feature Branch**: `feat/mg-3756-3761-mgl-arrange`
**Created**: 2026-12-19
**Status**: Draft
**Input**: ledger MG-3759 (owner decision 306, Music suggestion batch 4, MS-29; predecessor MG-3714). Music's
song-writing test drive of build-proto-f720663c14, finding S7 (WRITING-FINDINGS.md in MidiGenesis-tmp).

## Background

An MGL song today stops in the middle of its groove: the last bar is an ordinary bar. A final hit needed a
hand-written PATCH for every track, and a fade needed edits after the compile. Writers need one statement that says how
the song ends.

## Clarifications

### Session 2026-12-19 (autonomous defaults, recorded as reversible lead decisions)

- Q: Where is the ending written? → A: as an item of the last SECTION: `ENDING HIT [AT BEAT b]` or `ENDING FADE [n
  BARS]`. ENDING, HIT and FADE are not reserved words, so a section or track called ENDING still parses. An ENDING on
  any other section is a validation error.
- Q: Which ending types? → A: HIT (a final hit) and FADE (a velocity fade). A ritardando and a "button" are later
  work; the ledger acceptance asks for hit and fade.
- Q: What does a hit play? → A: from the hit beat of the last bar to the end of the section every track that plays in
  the section holds one hit: drums a kick (36) and a crash (49); bass the chord root; chord, keys, pad, guitar, strings
  and brass the chord's tones in their register; lead, arpeggio, winds and other one chord tone, the one nearest their
  last pitch. Notes that would sound after the hit are removed or cut at it. Velocity: the loudest velocity the track
  played in the last bar before the hit (100 when it played none).
- Q: Fade length? → A: `n BARS`, default 2, never more than the section; velocities fall on a straight line by onset
  from full at the start of the fade to 20 percent at the end of the section.
- Q: PATCH and locked notes? → A: PATCH notes are applied after the ending and stay; locked notes of a base keep their
  velocity and place.
- Q: Where do hit tones go when a chord tone does not fit the track's range? → A: each tone is placed in the track's
  REGISTER (else its instrument range) at the octave nearest the middle of that range; a tone that fits nowhere is left
  out. The ending acts after every other shaping step (ENERGY, TENSION, VELOCITY), so it decides the last bar.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - The song ends on a hit (Priority: P1)

**Independent Test**: compile a planted plan whose last section has `ENDING HIT`, read the last bar.

**Acceptance Scenarios**:

1. **Given** a planted plan with bass, keys and drums whose last section has `ENDING HIT`, **When** it is compiled,
   **Then** in the last bar every note starts at the hit beat (beat 1), every pitched note belongs to the chord at
   that beat and lasts to the end of the song, and the drum track has only a kick and a crash there.
2. **Given** `ENDING HIT AT BEAT 3`, **When** compiled, **Then** the hit starts on beat 3 of the last bar, notes before
   beat 3 of that bar stay, and nothing sounds after the end of the song.

### User Story 2 - The song fades out (Priority: P1)

**Acceptance Scenarios**:

1. **Given** `ENDING FADE 2 BARS` on a 4-bar last section, **When** compiled, **Then** the bars before the fade keep
   their velocities and the mean velocity of each of the last 2 bars is lower than the one before, falling to at most
   20 percent of the start in the last notes.

### User Story 3 - Songs without ENDING are unchanged (Priority: P1)

**Acceptance Scenarios**:

1. **Given** any plan without ENDING, **When** compiled, **Then** the output is byte-identical to today.
2. **Given** a plan with ENDING, **When** `mgl format` writes it and the text is parsed again, **Then** the plan is the
   same (round trip).

### Edge Cases

- ENDING on a section that is not the last: `mgl.sem.ending_not_last` (error).
- `AT BEAT b` outside the last bar's beats, or `n BARS` outside 1..section length: `mgl.sem.range`.
- ENDING twice in one section: `mgl.parse.duplicate_item`.
- A track that does not play in the last section stays silent there; no hit is added for it.
- No chord at the hit (a plan without harmony): pitched tracks keep their last sounding pitch as the hit.
- A plan without sections cannot carry ENDING (it is a section item).

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: MGL MUST accept the section item `ENDING HIT [AT BEAT b]` and `ENDING FADE [n BARS]`; the plan JSON
  stores `"ending": "hit"|"fade"`, `"ending_beat"` (a beat, default 1) and `"ending_bars"` (default 2); `mgl format`,
  the schema, the grammar export and the coverage matrix know them.
- **FR-002**: ENDING MUST be allowed only on the last section (`mgl.sem.ending_not_last`).
- **FR-003**: HIT MUST realise the hit described in the clarifications for every track that plays in the last section.
- **FR-004**: FADE MUST scale each note velocity in the last n bars by 1 - 0.8 t, t the note's onset position from the
  start of the fade (0) to the end of the section (1), rounded and kept within 1..127.
- **FR-005**: A plan without ENDING MUST compile byte-identically to today; historical fixture hashes stay.
- **FR-006**: No note may sound after the end of the last section.
- **FR-007**: The compile MUST give a note `mgl.compile.ending` naming the ending type and the tracks it shaped.

### Key Entities

- **Ending**: type (hit, fade), hit beat, fade bars; a property of the last section.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: In the planted HIT plan, 100 percent of the pitched notes starting in the last bar are tones of the final
  chord and start on the declared beat.
- **SC-002**: In the planted FADE plan, the mean velocity strictly falls over the faded bars.
- **SC-003**: Every MGL compile pin test stays green unchanged.

## Assumptions

- The final chord is the chord the plan's harmony realises at the hit beat; CADENCE goals still shape it beforehand.
- Planted fixtures only.
