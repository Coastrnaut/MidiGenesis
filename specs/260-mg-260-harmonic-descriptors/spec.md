# Feature Specification: MG-260 Harmonic descriptors

**Feature Branch**: `worktree-agent-a294d65e9bdf6786d` (spec directory `260-mg-260-harmonic-descriptors`)

**Created**: 2026-11-30

**Status**: Draft

**Input**: User description: "MG-260 Harmonic descriptors: Add chord-tone weighted duration, accented nonchord resolution, harmonic rhythm variance, common-tone retention, chord progression entropy and cadence coverage where novel versus the 39 baseline metrics (harmonic rhythm variance is redundant with harmony.harmonic_rhythm_regularity: replace with change rate). Raw value + units, normalized, confidence, explicit unknown; registered in mg.metrics.v1. Acceptance: synthetic harmony comparisons and intentional dissonance settings. Baseline 39 values byte-identical."

## Clarifications

### Session 2026-11-30

Autonomous run: documented reversible defaults, not owner approvals.

- Q: Which notes count for chord-tone duration: all pitched tracks or only the melody? → A: All pitched tracks (bass, pads included), weighted by the time each note overlaps each chord; the accented-resolution metric uses the documented melody line.
- Q: How is an "accented" note defined in any meter? → A: A melody-line note whose onset is a multiple of the beat length at bar 0 (same beat definition as the baseline chord-tone ratio).
- Q: Where are phrase ends for cadence coverage when sections are long or absent? → A: Every 4 bars from the first chord to the end of the chord map, independent of sections; a phrase end needs two distinct merged chords before it, otherwise it is skipped.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Describe how notes sit on the harmony (Priority: P1)

A composer wants to know how much sounding time lies on chord tones at all metric positions, and
whether accented non-chord tones resolve by step, without penalising tensions they planned.

**Why this priority**: The baseline only counts on-beat note onsets that are chord tones; long
off-beat dissonances and appoggiaturas are invisible.

**Independent Test**: One bar of C with C5 (480 ticks, on beat) and D5 (1200 ticks, off beat): the
baseline on-beat chord-tone ratio is 1.0, chord-tone duration is 2/7; declaring the ninth as an
intentional tension raises it to 1.0. A melody with four accented non-chord tones, three resolving by
step, scores 0.75.

**Acceptance Scenarios**:

1. **Given** the one-bar fixture, **When** metrics are computed, **Then** chord-tone duration = 2/7 while the baseline ratio = 1.0.
2. **Given** the same fixture with the ninth declared as a tension (explicitly or via composition metadata), **Then** chord-tone duration = 1.0 and the explanation says tensions were honoured; baseline values do not change.
3. **Given** the appoggiatura fixture, **Then** accented non-chord-tone resolution = 0.75; with no accented non-chord tone it is unknown.

---

### User Story 2 - Describe the progression itself (Priority: P1)

A reviewer wants harmonic-rhythm speed, common tones between successive chords, variety of root
motion and how many four-bar phrase ends carry any cadence formula (authentic, plagal, deceptive, half).

**Independent Test**: I IV V I I IV V I: 0.75 changes/bar, common-tone share 2/9, root-motion entropy
0.9182958 bits, cadence coverage 1.0. Static I I I I: change rate 0 while baseline rhythm regularity is
identical. Half cadences: baseline tonic-ending score 0, coverage 1.0.

**Acceptance Scenarios**:

1. **Given** I IV V I I IV V I, **Then** the four progression values equal the hand arithmetic within 1e-12.
2. **Given** progressions ending phrases with half, deceptive, plagal and non-cadential motion, **Then** coverage is 1, 1, 1 and 0 respectively.
3. **Given** a progression and its transposition to another key (key, chords and notes moved together), **Then** all six values are unchanged.

---

### User Story 3 - Unknown when harmony is missing (Priority: P2)

**Acceptance Scenarios**:

1. **Given** an empty composition or notes without a chord map, **Then** all six are unknown.
2. **Given** drums over a chord map, **Then** note-based descriptors are unknown and chord-map descriptors are known.
3. **Given** a single (merged) chord, **Then** change rate is 0 and the remaining progression descriptors are unknown.

### Edge Cases

- Consecutive identical chords (same root and pitch-class set) are merged before progression descriptors.
- Notes partly overlapping a chord contribute only the overlapping time.
- Malformed tension metadata entries are ignored; values outside 0..11 are dropped.
- Accented non-chord tones on the final melody note are excluded (no resolution possible).

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Add six metrics: `harmony.chord_tone_duration`, `harmony.accented_nct_resolution`, `harmony.change_rate`, `harmony.common_tone_retention`, `harmony.progression_entropy`, `harmony.cadence_coverage`.
- **FR-002**: "Harmonic rhythm variance" is NOT added: it is the same information as the baseline `harmony.harmonic_rhythm_regularity` (coefficient of variation of chord durations); `harmony.change_rate` is added instead and the substitution is documented.
- **FR-003**: Users can declare intentional tensions (intervals above the chord root) that count as chord tones, either by an explicit setting or by composition metadata; the default declares none.
- **FR-004**: Each metric is registered with formula, units, direction, advisory target range, scope, confidence, unknown conditions, kind and overlap class; values carry raw value, units, normalized value, confidence, unknown flag and explanation.
- **FR-005**: Unknown is reported when the chord map or required material is missing (see US3), never as zero.
- **FR-006**: The independent oracle recomputes the family on all reference fixtures with 0 mismatches.
- **FR-007**: The 39 baseline values remain byte-identical and unaffected by tension settings.

### Key Entities

- **Harmonic settings**: list of tension intervals (0..11) above the chord root.
- **Merged chord**: start, end, root pitch class, pitch-class set.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: All synthetic comparisons in US1/US2 match hand values within 1e-12.
- **SC-002**: Declared tensions change the chord-tone descriptors in the stated direction and leave baseline values unchanged.
- **SC-003**: 100% of unknown cases reported unknown; oracle 0 mismatches over 7 fixtures.
- **SC-004**: Baseline regression 0 differences; registry 57 metrics.

## Assumptions

- Cadence degrees are relative to the declared key tonic; phrase length is 4 bars measured from the first chord.
- Normalizations: change rate / 4 changes per bar; entropy / log2(12); shares as is. Targets advisory; values are not taste; dissonance can be intentional.
