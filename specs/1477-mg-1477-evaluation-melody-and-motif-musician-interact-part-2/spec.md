# Feature Specification: Harmonicity dial on the melody generator

**Feature Branch**: `feat/g015-evaluation`

**Created**: 2026-12-19

**Status**: Draft

**Input**: MG-1477 (ledger AC-2): "A harmonicity dial on the melody generator moves the measured chord-tone share in the
same direction: higher settings give a higher harmony.chord_tone_ratio on the same seed." Test
`core.melody.harmonicity_dial` [fail: the dial is accepted but the consonance measure does not change]. Split part 2 of
CAP-0151 (artifact: melody generator, harmonicity dial); actor: musician (interact).

## Clarifications

### Session 2026-12-19

Autonomous run: each answer is a documented, reversible lead default.

- Q: In which fixed order are the on-beat non-chord tones dialled? → A: Bar downbeats first, then the other beats; within each group by onset, then by lower pitch. The dial fills that order from the front.
- Q: How is round(h × K) rounded at a half? → A: Half away from zero (0.5 × 3 = 1.5 → 2); h is clamped to 0..1.
- Q: Does the dial run before or after chord following (MG-1539) and the compile's section steps (variation, tension, cadence)? → A: Directly on the engine's notes, before every compile section step, so the dial acts on the generator's line; chord following then runs as before.
- Q: Which number formats does `--harmonicity` accept? → A: A plain decimal 0..1 (for example `0.7`, `1`, `0`); the metadata records it with up to three decimals (`0.7`).
- Q: Does a fallback engine (MG-636) get the dial? → A: Yes when the fallback is a lead engine; the dial is applied to the notes that were written.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Turn the melody more consonant or more free (Priority: P1)

A musician generating a lead line wants it to sit more on the chords. They set the harmonicity dial between 0 and 1 and
regenerate with the same seed. The higher the dial, the larger the share of on-beat melody notes that are tones of the
sounding chord; the line keeps its rhythm and contour as far as possible.

**Why this priority**: the musician needs a control whose effect they can predict and measure.

**Independent Test**: generate a lead line with one engine and seed at dial values 0, 0.25, 0.5, 0.75 and 1 and read
`harmony.chord_tone_ratio` of each result.

**Acceptance Scenarios**:

1. **Given** a lead engine, a chord map and a seed whose dial-0 line has on-beat non-chord tones, **When** the dial is
   raised step by step, **Then** `harmony.chord_tone_ratio` never falls, and at dial 1 it is strictly higher than at dial 0.
2. **Given** two dial values a < b, **When** both are generated on the same seed, **Then** every note changed at a is also
   changed at b to the same pitch (the higher setting changes a superset).
3. **Given** the dial is not set, **When** a line or a plan is generated, **Then** the output is byte-identical to the
   output before this feature.
4. **Given** the same engine, seed and dial, **When** run twice, **Then** the notes are identical.

---

### User Story 2 - Use the dial from an MGL compile and reproduce it (Priority: P2)

The musician compiles a plan with `--harmonicity 0.7`; every lead engine cell gets the dial. The value is stored in the
song's metadata, and reproducing the song replays it.

**Acceptance Scenarios**:

1. **Given** `mgl compile --harmonicity 0.7`, **When** the song is compiled, **Then** each lead engine cell is generated
   with dial 0.7 and the metadata records `mgl.harmonicity = 0.7`.
2. **Given** a value outside 0..1 or not a number, **When** passed, **Then** the CLI refuses it with a usage error before
   compiling.
3. **Given** a stored song with `mgl.harmonicity`, **When** reproduced, **Then** the replay uses the same dial and gives
   the same notes.

### Edge Cases

- No chord map: the dial changes nothing (there is no chord to fit).
- A note with no chord tone within a fourth inside the register stays as it is (the dial never leaves the register).
- Drums, percussion and non-lead tracks are never changed.
- Notes off the beat are never changed (the measure counts on-beat notes only).
- Dial 0 is the same as not set.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The melody generator MUST accept a harmonicity dial from 0 to 1; not set or 0 leaves every output unchanged.
- **FR-002**: With dial h > 0, the generator MUST rank the on-beat notes (onset on a beat of the bar) that are not tones of
  the chord sounding at their onset in one fixed order that does not depend on h (downbeats first, then other beats; by
  onset, then lower pitch), and move the first round(h × K) of them
  (K = number of such notes) to the nearest chord tone within a fourth (5 semitones) inside the register, lower first on a
  tie; a note with no such tone is skipped.
- **FR-003**: The fixed order MUST be deterministic for a given line (same notes, same order) and draw no random numbers, so
  a higher dial changes a superset of the notes a lower dial changes and the chord-tone share never falls as h rises.
- **FR-004**: Only lead engines are dialled; other roles are never changed.
- **FR-005**: `midigenesis mgl compile` MUST accept `--harmonicity X` (0..1) and apply it to every lead engine cell; the
  song metadata MUST record `mgl.harmonicity` (only when X > 0), and reproduce MUST replay it.
- **FR-006**: The definition of `harmony.chord_tone_ratio`, the CHART scoring and its lock rules MUST NOT change; the core
  stays Qt-free and offline.

### Key Entities

- **Harmonicity dial**: a number 0..1 per generation request.
- **Dialled note**: an on-beat non-chord tone moved to a chord tone by the dial.

## Success Criteria *(mandatory)*

- **SC-001**: On the test fixture, `harmony.chord_tone_ratio` is non-decreasing over dial 0, 0.25, 0.5, 0.75, 1 and strictly
  higher at 1 than at 0.
- **SC-002**: With no dial, the fixture's compiled output equals the output of the same compile with the option at its
  default.
- **SC-003**: Every note changed at dial 0.5 is changed identically at dial 1.

## Assumptions

- "The melody generator" means the lead engines of the generator registry (the engines whose roles include lead), used
  directly or through MGL compile.
- On-beat means on any beat of the bar (the same rule as `harmony.chord_tone_ratio`), not only the strong beats.
- Studio GUI and MCP surfaces are out of scope here.
