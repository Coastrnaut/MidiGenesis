# Feature Specification: Lab prints raw semitones beside the normalised band

**Feature Branch**: `feat/mg-1232-1272-lab` (spec folder `specs/1265-mg-1265-lab-prints-raw-semitones-beside-the-normalised-band`)

**Created**: 2026-12-12

**Status**: Draft

**Input**: MG-1265 (Round 8 backlog, source group PG-41, key R-IDEA-44002; owner-started with Round 8, OD-R8-16).
Scope: "A lab cycle with a semitone range band prints raw semitones beside the normalised band and values." AC-1:
c04-style report shows "18 semitones" beside 0.375 [pass: replayed c04 report / fail: normalised values only].
Nearest passed: MG-255.

## Clarifications

### Session 2026-12-12

Autonomous run (lead brief): each answer is a documented reversible default; no blocking questions.

- Q: Which metrics count as "in semitones"? → A: Every registered metric whose raw units are `semitones` (today
  `pitch.range_semitones`, `interval.mean_abs` and the section-seam pitch jump); in the committed cycles that is c01, c04,
  c05 (range) and c02, c07 (mean interval). Their reports gain the raw parts.
- Q: How is the band's raw scale found? → A: From the registry formula text `min(1, raw / N)` (N = 60 for the range,
  12 for the mean interval); raw low/high = band low/high times N. No formula match: no raw band (edge case).
- Q: Where does the AC's "0.375" come from, and what does the test assert? → A: 0.375 would be 18/48; the registry
  scale is 60, so 18 semitones is 0.3000. The test asserts "18 semitones" beside 0.3000 for candidate -002 and that the
  pairing always equals the registry scale (raw / 60 = value). Reversible agent decision, reported in the hand-back.

## User Scenarios & Testing *(mandatory)*

A researcher reading a lab report sees `pitch.range_semitones` as 0.2000 .. 0.6000 and candidate values like 0.4333
and cannot tell what span of the keyboard that is. Musicians think in semitones.

### User Story 1 - Raw semitones beside normalised bands and values (Priority: P1)

For every target whose metric is measured in semitones, the report prints the raw semitone equivalent beside the
normalised band (for example `0.2000 .. 0.6000 (12 .. 36 semitones)`) and beside every candidate value (for example
`0.3000 (18 semitones)`).

**Why this priority**: AC-1, the whole feature.

**Independent Test**: CTest `catalog.lab_raw_semitones` replays the c04 brief, checks that candidate
`c04_sequence_stepwise-002` (collatz_melody, seed 1) records 18 raw semitones with normalised 0.3, that its Markdown row
reads `0.3000 (18 semitones)`, and that the c04 band reads `(12 .. 36 semitones)`; its planted defect (a report with the
raw values removed) must be detected.

**Acceptance Scenarios**:

1. **Given** the c04 brief, **When** the cycle is replayed, **Then** the target table row for `pitch.range_semitones`
   reads `0.2000 .. 0.6000 (12 .. 36 semitones)`.
2. **Given** the replayed c04 report shown with candidate -002 in a table, **When** the Markdown is rendered, **Then**
   its range cell reads `0.3000 (18 semitones)`.
3. **Given** a target whose metric is not in semitones (for example `melody.stepwise_ratio`), **When** the report is
   rendered, **Then** only the normalised value is shown, unchanged.

### Edge Cases

- A value clamped at 1.0 (raw above the scale): the raw value is still printed as measured (for example
  `1.0000 (64 semitones)`); the band's raw end is the scale bound.
- An unknown value prints `unknown` with no raw part.
- A metric in semitones whose registry formula does not state a linear scale: values still show the measured raw
  semitones; the band shows no raw part (it cannot be converted honestly).
- Ranking, success, shortlist and promotion use the normalised values exactly as before.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: For each target whose metric's raw units are semitones, the lab MUST record the raw measured value of
  every valid candidate beside the normalised value.
- **FR-002**: The report JSON MUST carry, for such targets, the raw band (`rawLow`, `rawHigh`, `units`) when the
  metric's registry formula gives a linear scale (`normalized = min(1, raw / N)`), and per candidate a `raw` array
  aligned with `values` (null for non-semitone targets and unknowns) when the cycle has at least one semitone target.
- **FR-003**: The Markdown target table MUST show the band as `<low> .. <high> (<rawLow> .. <rawHigh> semitones)` and
  candidate tables MUST show `<value> (<raw> semitones)` for those targets; other targets are unchanged.
- **FR-004**: Raw numbers MUST be printed in the Markdown with at most six significant digits and no trailing zeros
  (`18`, `9.6`, `45.8`); the JSON keeps the full value.
- **FR-005**: Committed cycle reports MUST be regenerated in the same change and reproduce byte for byte; promotions
  still reproduce.
- **FR-006**: A check MUST verify FR-001..FR-003 on the replayed c04 report and refuse a planted report without the raw
  values; it exits 0 when all hold and 1 otherwise, naming the failed expectation.

### Key Entities

- **Raw band**: target metric, raw low, raw high, units (semitones).
- **Raw value**: candidate, target, raw semitones.

## Success Criteria *(mandatory)*

- **SC-001**: The replayed c04 report shows `18 semitones` beside candidate -002's normalised value (0.3000).
- **SC-002**: 100% of semitone targets in the eight committed cycles show a raw band; 0 non-semitone targets do.
- **SC-003**: The planted raw-free report is refused in 100% of runs.
- **SC-004**: All eight committed cycles reproduce byte for byte.

## Assumptions

- The registry normalises `pitch.range_semitones` as `min(1, raw / 60)` (MG-257 registry formula), so 18 semitones is
  0.3000. The AC text pairs 18 semitones with 0.375, which corresponds to a 48-semitone scale that the registry does not
  use. The test checks the true pairing from the registry (18 semitones beside 0.3000); the AC's essential check (raw
  semitones are printed beside the normalised value) is unchanged. Recorded as a reversible agent decision.
- Only semitone units are converted (the feature's scope); other raw units are a possible later extension.
