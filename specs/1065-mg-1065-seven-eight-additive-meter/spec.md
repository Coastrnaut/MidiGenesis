# Feature Specification: 7/8 2+2+3 through additiveMeter

**Feature Branch**: `round8/mg-1063-1067-rhythm` (group G15; spec folder
`specs/1065-mg-1065-seven-eight-additive-meter`)

**Created**: 2026-12-10

**Status**: Draft

**Input**: MG-1065 (Round 8, handle F18-c slice 3, group G15, wave 3). Plan entry "MG-1065 — F18-c (slice 3)" in
`docs/lab/engineering/rounds/round8/round8-plan.md` ("7/8 2+2+3 through additiveMeter and a non-4/4 drum pattern; no
4/4 fallback"; files: drum pattern units); master plan §R8F18 and §6 R8F18-AC06 (odd grouping). Predecessor MG-1064.
The plan places the slice "after POP-06": the code is pre-built here (Start: PRE) and any listening is an owner
session item, not evaluated.

Audit (this branch): the existing drum generator derives a 16th grid from the time map and fills it with 4/4
patterns (`i % 4`, `i % 8`); in 7/8 (28 sixteenths per bar) its kick and snare land by modulo, not on the 2+2+3 group
starts. The existing `additiveMeter` helper returns group-start offsets and is used only by the additive_meter_riff
strategy. This feature adds a drum pattern unit built on that helper; the existing styles stay unchanged.

## Clarifications

### Session 2026-12-10

Autonomous run: recommended reversible defaults; recorded as lead-reviewable decisions in the commit.

- Q: Is the new pattern a registered strategy or a function? → A: A function (drum pattern unit) beside the MG-1063
  guide; registering a strategy would change the catalog counts and listings pinned elsewhere. MG-1067 calls it.
- Q: Where does the snare go in 2+2+3? → A: On the last group start (eighth 5, tick 960 in the bar), the usual
  backbeat placement for 2+2+3; for any grouping the rule is "last group start".
- Q: Must the unit equal the meter's beat? → A: No; any unit is accepted when groups x unit fills the bar (7/8 with
  eighths, or 7/16 with sixteenths); the check is on bar length only.
- Q: Does the accent groove touch notes in bars that hold no note? → A: Bars without notes are not checked; the meter
  check runs only on bars that hold a note.

## User Scenarios & Testing *(mandatory)*

The users are a person writing in 7/8 who wants drums that follow the 2+2+3 grouping, and the loop-to-song composer
for odd meters (MG-1067).

### User Story 1 - A 7/8 drum loop on the 2+2+3 grouping (Priority: P1)

**Why this priority**: R8F18-AC06; without it odd-meter songs get 4/4 drums cut to the bar.

**Independent Test**: two bars of 7/8 at 480 PPQ (bar = 1680 ticks); compare every drum onset with a hand rhythm
fixture.

**Acceptance Scenarios**:

1. **Given** 7/8, groups 2+2+3, eighth unit 240 ticks, two bars, **When** the pattern is built, **Then** kicks are at
   0, 480, 960, 1680, 2160, 2640; snares at 960 and 2640; closed hats at every eighth (0, 240, ..., 3120); the last
   note ends at or before 3360 (the loop is exactly 2 x 1680 ticks) (R8F18-AC06).
2. **Given** groups 3+2+2 in 7/8, **When** built, **Then** kicks fall on 0, 720, 1200 of each bar and the snare on the
   last group start (1200).
3. **Given** a 4/4 time map and groups 2+2+3, **When** built, **Then** it is refused (`rhythm.meter_mismatch`):
   7 eighths do not fill an 8-eighth bar and no 4/4 pattern is substituted (R8F18-AC06 negative).
4. **Given** an empty group list or a group of 0, **When** built, **Then** it is refused (`gen.bad_meter`, the
   existing additiveMeter code).
5. **Given** a meter change inside the requested bars (7/8 then 4/4), **When** built, **Then** it is refused for the
   first mismatching bar with that bar number in the message.

---

### User Story 2 - Additive accents over any notes (Priority: P2)

A person applies the 2+2+3 accent groove to an existing eighth-note part.

**Independent Test**: straight eighths at velocity 80 over two 7/8 bars; accents only on group starts.

**Acceptance Scenarios**:

1. **Given** fourteen eighths at velocity 80 over two 7/8 bars, **When** the additive accent groove (accent +24,
   others unchanged) is applied with 2+2+3, **Then** notes at 0, 480, 960, 1680, 2160, 2640 have velocity 104 and the
   rest 80; no onset or duration changes.
2. **Given** a 4/4 map with 2+2+3, **When** applied, **Then** `rhythm.meter_mismatch` and no change.

### Edge Cases

- Velocities clamp to 1..127 after the accent.
- Notes off the unit grid keep their velocity (only exact group starts are accented).
- Default drum styles (four_on_floor, rock, ...) produce byte-identical output (no change to their code).

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The system MUST build an additive drum pattern for bars [startBar, startBar + bars) from positive groups
  and a unit in ticks: kick (GM 36) on every group start (velocity 110 on the bar start, 96 on other group starts),
  snare (GM 38, velocity 100) on the last group start of each bar, closed hat (GM 42) on every unit (velocity 84 on
  group starts, 66 elsewhere), each hit lasting min(60, unit) ticks; output sorted by start, then pitch; deterministic, no randomness.
- **FR-002**: For every requested bar the sum of groups x unit MUST equal the bar length of the time map; otherwise
  `rhythm.meter_mismatch` naming the bar, with no output (no implicit 4/4 conversion). Empty or non-positive groups, or a unit <= 0:
  `gen.bad_meter`; bars < 1 or startBar < 0: `rhythm.bad_span`.
- **FR-003**: The system MUST apply an additive accent groove: each note whose start is exactly a group start of its
  bar gets velocity + accent (default 24, range 0..64, else `rhythm.bad_accent`), clamped to 1..127; other notes,
  onsets and durations are unchanged; the same meter check as FR-002 applies to every bar that holds a note.
- **FR-004**: Existing drum styles, the additive_meter_riff strategy and every default output MUST stay byte-identical
  (the MG-1063 parity pins keep passing).

### Key Entities

- **Additive grouping**: groups (positive integers), unit ticks; group starts via the existing additiveMeter helper.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 100% of hand-fixture onsets (kick, snare, hat) match for 2+2+3 and 3+2+2, and the loop spans exactly
  bars x 1680 ticks (evidence: `core.additive_meter` ctest log).
- **SC-002**: The 4/4 mismatch and the mixed-meter request are refused with 0 notes (evidence: same log).
- **SC-003**: The accent groove changes exactly the group-start velocities (6 of 14 notes) and nothing else.
- **SC-004**: The MG-1063 default parity pins still match (evidence: `core.rhythm_guide` parity section).

## Assumptions

- Velocities and GM pitches are documented defaults; later recipes may override them.
- Integration into the song engine's preset roles is out of scope (no preset uses 7/8); MG-1067 uses the unit for
  odd-meter songs from a source.
- No provider, network or holdout input; Qt-free core.
