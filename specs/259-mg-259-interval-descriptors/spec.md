# Feature Specification: MG-259 Interval descriptors

**Feature Branch**: `worktree-agent-a294d65e9bdf6786d` (spec directory `259-mg-259-interval-descriptors`)

**Created**: 2026-11-30

**Status**: Draft

**Input**: User description: "MG-259 Interval descriptors: Add interval entropy, mean absolute interval, leap ratio, direction reversals, repeated interval n-gram and leap recovery — only where novel versus the baseline (melody.interval_entropy and melody.leap_recovery already exist; add distinct variants such as interval transition entropy and multi-note gap fill, documented). Raw value with units, normalized value, confidence, explicit unknown; registered in mg.metrics.v1. Acceptance: exact toy melody oracles; monophonic policy documented. Baseline 39 values byte-identical."

## Clarifications

### Session 2026-11-30

Autonomous run: documented reversible defaults, not owner approvals.

- Q: Should "repeated interval n-gram" reuse the baseline's fixed 4-gram recurrence share? → A: No; the new metric is the length of the longest interval sequence occurring twice without overlap (n is found, not fixed), normalized by the maximum possible length floor(intervals/2), so it differs from `melody.motif_recurrence`.
- Q: Does the gap-fill window count the leap's own continuation only, or any later notes? → A: The 1-3 intervals directly after the leap; filled when cumulative motion opposite to the leap reaches half the leap size.
- Q: How many notes are needed before each descriptor is known? → A: Magnitude metrics need two notes (one interval); reversal rate needs two non-zero intervals; repeat and transition entropy need two intervals; gap fill needs a leap followed by another interval. Otherwise unknown.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Describe melodic motion precisely (Priority: P1)

A composer comparing melody candidates wants interval descriptors that the baseline lacks: average
motion size, share of leaps, how often the contour turns (ignoring repeated notes), the longest
exactly recurring interval figure, and how predictable the next interval is given the current one.

**Why this priority**: The baseline has stepwise share, interval-size entropy, adjacent-sign turns and
4-gram recurrence only; magnitudes, leap share, repeat length and first-order predictability are missing.

**Independent Test**: The toy melody 60 62 64 60 67 65 63 63 62 60 yields exactly: mean |interval|
22/9 semitones, leap ratio 1/9, reversal rate 3/7, longest repeat 1, gap fill 1, transition entropy 0.5
bits (hand arithmetic recorded with the test).

**Acceptance Scenarios**:

1. **Given** the toy melody, **When** interval descriptors are computed, **Then** each equals the hand value within 1e-12.
2. **Given** a motif stated three times (60 62 64 62 x3), **When** the longest repeat is computed, **Then** it is 4 intervals (normalized 4/5).
3. **Given** a transposed copy of a fixture, **When** descriptors are recomputed, **Then** all are unchanged.

---

### User Story 2 - Leap handling beyond the immediate next note (Priority: P1)

Reviewers want to know whether leaps are answered by contrary motion filling the gap within a few
notes (gap fill), which the baseline's immediate-contrary-step rule misses.

**Independent Test**: Leap +7 followed by -3 -3: baseline leap recovery 0, gap fill 1. Leap +7 followed
by -1 +5: baseline counts a recovery, gap fill does not.

**Acceptance Scenarios**:

1. **Given** the two leap fixtures, **When** both metrics are computed, **Then** they disagree as stated.
2. **Given** a melody without leaps, **Then** gap fill is unknown (the baseline reports 1.0 at low confidence; the new metric does not invent a value).

---

### User Story 3 - Documented monophonic policy and unknowns (Priority: P2)

Users need to know which notes form "the melody" and get unknown instead of zero when it is too short.

**Acceptance Scenarios**:

1. **Given** a Lead track playing chords, **Then** only the top note per onset forms the line.
2. **Given** no Lead track, **Then** the pitched track with the highest mean pitch is the melody.
3. **Given** empty, drums-only or single-note material, **Then** all six descriptors are unknown; with two notes the magnitude metrics are known and sequence metrics unknown.

### Edge Cases

- Repeated notes: count in mean |interval| and leap-ratio denominators; ignored by reversal rate.
- Intervals beyond an octave: clamped to +/-12 only for transition entropy.
- Very long melodies: repeat search is bounded to the first 4096 intervals (documented).
- A leap as the final interval has no continuation and is excluded from gap fill.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Add six metrics: `interval.mean_abs`, `interval.leap_ratio`, `interval.contour_reversal_rate`, `interval.longest_repeat`, `interval.gap_fill`, `interval.transition_entropy`.
- **FR-002**: Register each with formula, units, direction, advisory target range, scope (including the monophonic policy), confidence, unknown conditions, kind and overlap class.
- **FR-003**: Each value carries raw value, units, normalized value, confidence, unknown flag and explanation.
- **FR-004**: Interval entropy and immediate leap recovery are NOT duplicated; the documentation states that they exist in the baseline and why each new metric differs.
- **FR-005**: The melody line uses the same policy as the baseline melody metrics (Lead track, else highest-mean pitched track; highest note per onset).
- **FR-006**: The independent oracle recomputes the interval family on all reference fixtures with 0 mismatches.
- **FR-007**: The 39 baseline values remain byte-identical; the round-1 metric list is unchanged.

### Key Entities

- **Melody line**: ordered top notes per onset of the selected track.
- **Interval sequence**: successive pitch differences in semitones.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 6 of 6 descriptors match the toy-melody hand values within 1e-12.
- **SC-002**: The four non-redundancy fixtures demonstrate disagreement with the corresponding baseline metric.
- **SC-003**: 100% of unknown cases reported unknown; oracle 0 mismatches over 7 fixtures.
- **SC-004**: Baseline regression 0 differences; registry 51 metrics.

## Assumptions

- Leap threshold: 5 semitones (perfect fourth) and above; gap-fill window 3 intervals and threshold half the leap (Meyer/Narmour-style gap-fill expectation, independently formulated).
- Normalizations: mean/12, transition entropy/log2(25), repeat length/floor(intervals/2); ratios as is. Targets advisory; values are not taste.
