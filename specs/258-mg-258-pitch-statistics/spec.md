# Feature Specification: MG-258 Pitch statistics

**Feature Branch**: `worktree-agent-a294d65e9bdf6786d` (spec directory `258-mg-258-pitch-statistics`)

**Created**: 2026-11-30

**Status**: Draft

**Input**: User description: "MG-258 Pitch statistics: Add pitch range, pitch-class entropy, pitch-class transition entropy, unique pitch count, repeated-pitch ratio and register histogram distance where absent from the 39-metric baseline. New metrics must be distinct and nonredundant, carry raw value with units, normalized value, confidence and explicit unknown when input is insufficient, and be registered in the mg.metrics.v1 registry. Acceptance: analytic fixtures, transposition tests and unknown handling. Baseline 39 metric values must stay byte-identical."

## Clarifications

### Session 2026-11-30

Autonomous run: documented reversible defaults, not owner approvals.

- Q: Should a single pitched note yield a known range of 0 or unknown? → A: Known (0 semitones, distinct count 1, entropy 0) with confidence 1/64; unknown is reserved for "no pitched notes", following the research-register entropy rule (unknown only on no events).
- Q: How are polyphonic tracks turned into lines for transition-based metrics? → A: Each pitched track contributes its own skyline line (highest note per onset); transitions are pooled across tracks and never cross track boundaries.
- Q: Which notes belong to a section for the register comparison? → A: Notes whose onset lies in the section's bar span, weighted by full duration; sections with no pitched notes are skipped and the remaining consecutive pairs are averaged.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Describe the pitch content of the whole texture (Priority: P1)

A composer or reviewer comparing candidates wants pitch descriptors over every pitched part, not
only the melody: how wide the texture spans, how evenly pitch classes are used over time, how many
distinct pitches appear, how predictable pitch-class succession is and how often lines repeat a pitch.

**Why this priority**: The baseline only describes one skyline melody line (range and count-based
pitch-class entropy); bass, pads and inner parts are invisible to it.

**Independent Test**: On a hand-built line (C4 E4 G4 C4 C4 E4 with known durations) every metric
equals the value computed by hand, with the arithmetic documented next to the expected value.

**Acceptance Scenarios**:

1. **Given** the analytic line fixture, **When** pitch statistics are computed, **Then** range = 7 semitones, distinct pitches = 3, repeated ratio = 0.2, weighted entropy = 1.4488157 bits and transition entropy = 0.5509775 bits (each within 1e-12 of the hand formula).
2. **Given** a narrow lead with and without a low bass, **When** metrics are computed, **Then** the texture range changes while the baseline melody range does not (demonstrating non-redundancy).
3. **Given** any composition, **When** all metrics are computed, **Then** each new metric reports raw value with units, a normalized value in 0..1, a confidence in 0..1 and an explanation.

---

### User Story 2 - Compare register use across sections and pieces (Priority: P1)

A reviewer wants to know whether consecutive sections move to a different register and how far two
compositions differ in register use.

**Why this priority**: Register shifts are a primary arrangement device; the baseline measures only
density contrast between sections.

**Independent Test**: Two one-bar sections with octave-band histograms (1,0) and (1/2,1/2) give a
Jensen-Shannon divergence of 0.3112781 bits; disjoint registers give 1; identical registers give 0.

**Acceptance Scenarios**:

1. **Given** the two-section register fixture, **When** the register shift is computed, **Then** it equals 0.3112781 bits (within 1e-12 of the hand formula).
2. **Given** two compositions, **When** their register distance is requested, **Then** a value in 0..1 is returned, 0 for identical material, and "not available" when either has no pitched notes.

---

### User Story 3 - Trust the numbers under transposition and missing data (Priority: P2)

Users need pitch-class and interval-free statistics to be unchanged by transposition, and metrics
with insufficient input to say "unknown" instead of zero.

**Independent Test**: Transpose fixtures by +5, -7 and +12 semitones; compare; compute on empty,
drums-only and single-note material.

**Acceptance Scenarios**:

1. **Given** a fixture transposed by +5, -7 or +12, **When** metrics are recomputed, **Then** range, weighted entropy, transition entropy, distinct count and repeated ratio are unchanged (1e-12); register shift is unchanged under +12.
2. **Given** an empty or drums-only composition, **When** metrics are computed, **Then** all six are unknown with value 0 and confidence 0.
3. **Given** a single note, **Then** range 0, distinct count 1 and entropy 0 are known (low confidence), while transition-based metrics and register shift are unknown.

### Edge Cases

- Zero-duration notes contribute no weight to duration-weighted histograms.
- Chords inside one track: transitions use the top note per onset of each track (documented monophonic policy).
- Sections without pitched notes are skipped when comparing consecutive sections.
- Drum and percussion tracks never count as pitched.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The system MUST add six metrics: `pitch.range_semitones`, `pitch.class_entropy_weighted`, `pitch.class_transition_entropy`, `pitch.unique_count`, `pitch.repeated_ratio`, `pitch.register_shift_jsd`.
- **FR-002**: Each metric MUST be registered with formula, units, direction, advisory target range, scope, confidence rule, unknown conditions, kind and overlap class, and the registry count MUST increase by six.
- **FR-003**: Each value MUST carry raw value (physical units), normalized value 0..1, confidence 0..1, unknown flag and explanation.
- **FR-004**: Unknown MUST be reported when input is insufficient (no pitched notes; no transitions; fewer than two sections with pitched notes) and never as a zero score.
- **FR-005**: A whole-composition register histogram distance between two compositions MUST be available.
- **FR-006**: The documentation MUST state for each new metric how it differs from the existing baseline metrics.
- **FR-007**: The 39 baseline values MUST remain byte-identical to the frozen fixture; the round-1 metric list consumed by scores and exports MUST NOT change.
- **FR-008**: An independent oracle MUST recompute the pitch family from note data and agree with the product implementation on all reference fixtures.

### Key Entities

- **Pitch metric value**: raw, units, normalized value, confidence, unknown, explanation.
- **Octave-band histogram**: duration per band (pitch div 12) for a section or composition.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 6 of 6 metrics match hand-computed analytic values within 1e-12.
- **SC-002**: 100% of transposition comparisons (3 fixtures x 3 transpositions x 5 metrics) are equal within 1e-12.
- **SC-003**: 100% of unknown cases (empty, drums-only, single-note transitions/register) are reported unknown.
- **SC-004**: Baseline regression shows 0 differences; registry reports 45 metrics.
- **SC-005**: The independent oracle reports 0 mismatches over the 7 reference fixtures.

## Assumptions

- "Pitched" excludes Drums and Percussion roles, as in the baseline.
- Normalizations: range / 60 semitones, entropies / log2(12), distinct count / 48, ratio and JS divergence already in 0..1. Target ranges are advisory, genre-neutral defaults, not goals; values are estimates, not taste.
- Baseline `melody.pitch_entropy` and `melody.range_usage` are not duplicated: the new metrics differ in scope (whole texture) and weighting (duration).
