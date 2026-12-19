# Feature Specification: Harmonicity dial on the melody generator

**Feature Branch**: `feat/g015-evaluation`

**Created**: 2026-12-19

**Status**: Draft

**Input**: MG-1477 (ledger AC-2): "A harmonicity dial on the melody generator moves the measured chord-tone share in the
same direction: higher settings give a higher harmony.chord_tone_ratio on the same seed." Test
`core.melody.harmonicity_dial` [fail: the dial is accepted but the consonance measure does not change]. Split part 2 of
CAP-0151 (artifact: melody generator, harmonicity dial); actor: musician (interact).

Note: the dial's code and test were written earlier, without a spec folder, under the compile-only batch (commit
1ff08e86cf, "written, not run"). This spec describes that capability, adds what is missing, and the test is built and run
here.

## Clarifications

### Session 2026-12-19

Autonomous run: each answer is a documented, reversible lead default.

- Q: Which melody generator carries the dial? → A: The `chord_tone_weighted` lead engine, the generator whose note choice is a chord-tone weighting, so the dial is that weight.
- Q: What range and default does the dial have? → A: 1 to 16, default 4 (the 4:1 weighting every stored song was made with), so the default output is unchanged.
- Q: Is the dial on by default? → A: It is an opt-in parameter: not set means 4; it is set per track with `PARAM harmonicity = X` in MGL or as an engine parameter in any caller.
- Q: What happens outside 1..16? → A: The registry refuses the run (parameter out of range), as for every engine parameter.
- Q: How is "moves in the same direction" tested, given a seeded weighted choice? → A: Per seed, 16 beats 1; pooled over seeds 1..5, the ratio rises 1 < 4 < 16.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Turn the melody more consonant or more free (Priority: P1)

A musician generating a lead line with the chord-tone weighted melody engine wants it to sit more on the chords. They set
the harmonicity dial and regenerate with the same seed. The higher the dial, the more of the on-beat melody notes are tones
of the sounding chord; at 1 the engine has no chord preference.

**Why this priority**: the musician needs a control whose effect they can predict and measure.

**Independent Test**: generate a line on the catalog fixture (D minor, i-VI-III-VII, 8 bars, register 60..84, lead role) at dial 1, 4
and 16 for seeds 1..5 and read `harmony.chord_tone_ratio` of each.

**Acceptance Scenarios**:

1. **Given** the fixture and any seed 1..5, **When** generated at dial 16 and at dial 1, **Then** the chord-tone ratio at 16
   is higher than at 1.
2. **Given** the five seeds pooled, **When** generated at 1, 4 and 16, **Then** the pooled ratio rises strictly: 1 < 4 < 16.
3. **Given** the dial is not set, **When** a line is generated, **Then** its notes equal those at dial 4 (stored songs and
   default output unchanged).
4. **Given** a dial value of 17 (or below 1), **When** run, **Then** the run is refused.

---

### User Story 2 - Use the dial from an MGL plan (Priority: P2)

A musician writes `ENGINE chord_tone_weighted` with `PARAM harmonicity = 12` on a lead track; the compiled lead uses that
weight, and the engine catalog lists the dial with its range, default and description.

**Acceptance Scenarios**:

1. **Given** the engine catalog, **When** the engine's parameters are read, **Then** `harmonicity` is listed as opt-in, min
   1, max 16, default 4, with a description that says higher settings give more chord tones.

### Edge Cases

- No chord at a time step: every scale pitch weighs 1 (no chord preference), as before.
- No scale pitch in the register: the engine refuses as before (`noScalePitch`).
- The dial changes only the chord-tone weight; rhythm (eighth notes), duration and velocity stay as before.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The `chord_tone_weighted` melody engine MUST accept an opt-in `harmonicity` parameter, 1..16, default 4.
- **FR-002**: The parameter MUST be the weight of chord tones against other scale pitches in the engine's weighted choice;
  not set MUST give exactly the 4:1 output of before.
- **FR-003**: Higher settings MUST give a higher `harmony.chord_tone_ratio` on the same seed: per seed 16 > 1 on the
  fixture, and pooled over seeds 1..5 strictly 1 < 4 < 16.
- **FR-004**: The engine catalog MUST list the parameter with its range, default, opt-in flag and description.
- **FR-005**: The definition of `harmony.chord_tone_ratio`, the CHART scoring and its lock rules MUST NOT change; the core
  stays Qt-free and offline.

### Key Entities

- **Harmonicity dial**: the `harmonicity` parameter of the chord-tone weighted engine.

## Success Criteria *(mandatory)*

- **SC-001**: On the fixture, for each of five seeds, the chord-tone ratio at dial 16 exceeds that at dial 1.
- **SC-002**: Pooled over the five seeds, the ratio rises strictly from dial 1 to 4 to 16.
- **SC-003**: Without the dial, the generated notes equal those at dial 4 for all five seeds.

## Assumptions

- The dial is a parameter of one engine; other melody engines keep their own controls (chord_snap, MG-1539 chord following).
- Studio GUI and MCP surfaces pick the parameter up from the engine catalog; no new surface is added here.
