# Feature Specification: Zipf melody rhythm choice

**Feature Branch**: `feat/g-engines-2` (spec folder `specs/3787-mg-3787-zipf-melody-rhythm-choice`)

**Created**: 2026-12-20

**Status**: Draft

**Input**: MG-3787 (moved from MG-2121 AC-3 by the lead split of 2026-12-20; source CAP-0504). AC-1: "The Zipf melody
engine has a rhythm choice, and two different rhythm choices give different onset-interval histograms." Test
`backlog.cap_0504.ac03_zipf_melody_rhythm_choice` [fail: the rhythm choice is ignored, so both settings give the same
rhythm].

**Background**: the `zipf_melody` engine draws scale degrees by Zipf's law over a rank ordering (tonic, fifth, third,
...) but always plays them as steady eighth notes. Its rhythm cannot be chosen.

**Predecessor**: MG-2121 (same group branch, not yet recorded); this feature does not use its content.

## Clarifications

### Session 2026-12-20

Autonomous run: each answer is the recommended reversible default (owner rule 2026-12-04).

- Q: Are the rhythm 1 and 2 note values measured from the beat of the start bar or fixed tick counts? → A: From the beat of the start bar (eighth = half a beat), so they follow the meter; rhythm 0 keeps today's fixed 240-tick eighths for byte identity.
- Q: How many Zipf note values are drawn, and are they reused? → A: 64 values, drawn after the 64 degrees and reused in turn, the same way the degrees are reused.
- Q: Which onset intervals count in the histogram? → A: The distance between each pair of consecutive note starts in one render, in ticks; the cut last note adds nothing.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Choose the rhythm of a Zipf melody (Priority: P1)

A musician or an AI agent uses the Zipf melody engine and picks one of three rhythms: steady eighths (today's rhythm),
a Zipf rhythm (note values drawn by Zipf's law, the eighth most often, then the quarter, the sixteenth, the dotted
quarter and the half), or a long-short pattern (a quarter then an eighth). The melody keeps its pitch character; only
the rhythm changes.

**Why this priority**: it is the whole criterion.

**Independent Test**: render the engine on the catalogue fixture with each rhythm choice and the same seed; compare
the histograms of onset intervals (time from one note's start to the next).

**Acceptance Scenarios**:

1. **Given** the same seed and input, **When** the engine runs with rhythm 0, 1 and 2, **Then** every pair of choices
   gives a different onset-interval histogram.
2. **Given** rhythm 0 or no rhythm setting, **When** the engine runs, **Then** the output is identical to today's
   output (every interval an eighth note).
3. **Given** rhythm 2, **When** the engine runs, **Then** onset intervals alternate quarter, eighth (the last note may
   be cut at the end of the span).
4. **Given** rhythm 1, **When** the engine runs, **Then** the eighth is the most frequent interval and at least three
   different note values occur.
5. **Given** any rhythm choice and one seed, **When** the pitch sequences are compared, **Then** they are the same
   sequence of scale degrees (the rhythm choice does not change the drawn pitches).
6. **Given** an out-of-range rhythm value (for example 3 or -1), **When** the engine is run through the registry,
   **Then** it is refused with `registry.param_range`; **Given** a fraction (for example 0.5), **When** it is checked by
   the shared parameter check every plan surface uses (MGL, CLI, MCP), **Then** it is refused as not a whole number.

### Edge Cases

- A span shorter than one note value: the note is cut at the span end, as today.
- Rhythm settings do not change the seed policy or the engine version (1).
- Parameter samplers that leave opt-in parameters out keep reproducing earlier cycles.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The `zipf_melody` engine MUST offer a whole-number opt-in parameter `rhythm` with values 0, 1, 2 and
  default 0.
- **FR-002**: Rhythm 0 MUST give exactly today's output (steady eighths).
- **FR-003**: Rhythm 1 MUST draw 64 note values by Zipf's law (exponent 1) over the ranked values eighth, quarter,
  sixteenth, dotted quarter, half (measured from the beat of the start bar), after the degrees, used in turn.
- **FR-004**: Rhythm 2 MUST alternate a quarter and an eighth (one beat, then half a beat of the start bar).
- **FR-005**: For one seed the scale-degree sequence MUST be the same for every rhythm choice.
- **FR-006**: Two different rhythm choices MUST give different onset-interval histograms on the catalogue fixture.
- **FR-007**: The engine catalogue (parameter list, parameter contracts, verification matrix, strategies page) MUST
  list the parameter with its range, default, unit and opt-in flag; the default-output fingerprint stays unchanged.
- **FR-008**: A Qt-free check registered as `backlog.cap_0504.ac03_zipf_melody_rhythm_choice` MUST cover FR-001..FR-006
  and fail if the choice is ignored.
- **FR-009**: No CHART metric change; the core stays Qt-free.

### Key Entities

- **Rhythm choice**: 0 steady eighths, 1 Zipf note values, 2 long-short.
- **Onset-interval histogram**: count of each distance between consecutive note starts in one render.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 3 of 3 pairs of rhythm choices give different onset-interval histograms on the same seed.
- **SC-002**: The default output fingerprint equals the one listed before this feature.
- **SC-003**: 100% of scale degrees agree position by position across rhythm choices for one seed.
- **SC-004**: Invalid rhythm values (fraction, below 0, above 2) are refused in 100% of the planted cases.

## Assumptions

- Exposing the choice in MGL and on MCP or the CLI comes for free through the engine parameter list; no new command.

## Dependencies

- MG-051 registry parameters, MG-621 opt-in and whole-number parameters, MG-1477 opt-in pattern, MG-3611/3615/3616
  catalogue snapshots.
