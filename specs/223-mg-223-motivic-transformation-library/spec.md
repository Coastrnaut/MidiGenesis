# Feature Specification: MG-223 Motivic transformation library

**Feature Branch**: `worktree-agent-ab447a3fe205dd9b9` (spec directory `223-mg-223-motivic-transformation-library`)

**Created**: 2026-11-30

**Status**: Draft

**Input**: User description: "MG-223 Motivic transformation library: Implement interval expansion/contraction, pitch rotation, rhythmic rotation, fragmentation, recombination, interpolation, displacement, augmentation/diminution variants and metric reinterpretation. Define prioritized user stories, non-goals, constraints, error paths, and measurable acceptance: Ten useful transforms with semantic identities and lock-aware fixtures. Use existing MidiGenesis code and preserve historical gates."

## Clarifications

### Session 2026-11-30

Autonomous run: documented reversible defaults, not owner approvals.

- Q: What exactly counts as "changing" a locked note? → A: Any difference in its degree, onset, duration or velocity. Pitch- and dynamics-only transforms skip locked notes; every other transform is checked after the fact and returns `motif.locked` if a locked note is not reproduced identically.
- Q: How are rational ratios and rounding handled? → A: Augmentation p/q (p >= q, q <= 8) and diminution p/q (p <= q) must produce whole ticks or fail with `motif.inexact`; interval scaling rounds half away from zero; progressive rhythm rounds each gap to the nearest tick.
- Q: How does a catalog strategy order its statements? → A: Each statement starts on a bar line and occupies whole bars; statements alternate seed, transform(seed, k-th parameter), seed, ... until the span is filled; the last statement is clipped at the span end.
- Q: What is the "lock-aware fixture"? → A: A reference motif (degrees 0,2,1,4; onsets 0,480,720,960; durations 480,240,240,960; span 1920) with hand-computed expected outputs for all twelve transforms, plus the same motif with its third note locked and the hand-computed lock-aware outcome (result or `motif.locked`) for each transform.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Develop a motif with named, predictable transforms (Priority: P1)

A composer (or the planner/tool router) holds a short motif (pitches as scale degrees, onsets,
durations, rests, velocities) and applies a named transform: widen or narrow its intervals, rotate
its pitches or its rhythm, take a fragment, recombine it with another motif, fill its gaps with
passing tones, displace it metrically, augment or diminish it by a rational ratio, write out a
ritardando/accelerando, or regroup its accents in another metre. Each transform does exactly what its
name promises and nothing else.

**Why this priority**: Motivic development is the core of thematic writing; the round-2 target is
at least 50 meaningful transforms overall.

**Independent Test**: For a reference motif, each transform's output equals a hand-computed
expected result; each transform satisfies its stated identities (for example, rotating by the motif
length is the identity, augmenting by 3/2 then diminishing by 2/3 restores the motif).

**Acceptance Scenarios**:

1. **Given** the reference motif, **When** each of the twelve transforms runs with its reference parameters, **Then** the output equals the committed hand-computed expectation exactly.
2. **Given** random motifs from 50 seeds, **When** each transform's identities are evaluated, **Then** all hold.

### User Story 2 - Locked notes are never altered (Priority: P1)

The user locked some notes. Pitch-only and dynamics-only transforms leave locked notes untouched and
transform the rest; transforms that would move, shorten, drop or re-pitch a locked note refuse with
an explicit "locked" failure instead of silently changing it.

**Why this priority**: Locks are a product-wide guarantee (constitution IV, fail closed).

**Independent Test**: The reference motif with one locked note: pitch transforms keep it and match a
hand-computed lock-aware expectation; timing transforms that would move it fail with `motif.locked`.

**Acceptance Scenarios**:

1. **Given** a motif whose third note is locked, **When** interval expansion runs, **Then** the locked note keeps its degree and the others follow the expected lock-aware result.
2. **Given** the same motif, **When** rhythmic rotation runs, **Then** the result is the typed failure `motif.locked` and no motif.

### User Story 3 - Catalog strategies that develop a seed motif (Priority: P2)

Each transform is also available as a catalog strategy that states a seed motif and answers it with
its transformed version, alternating through the requested bars.

**Independent Test**: Run each strategy with several seeds, keys and metres; every note is in
scale, register and span; the second statement equals the transform applied to the first.

**Acceptance Scenarios**:

1. **Given** seeds 1..5 and five contexts, **When** each motif strategy runs, **Then** the output is valid, deterministic and its second statement is the documented transform of its first.

### User Story 4 - Semantically distinct transforms and preserved history (Priority: P1)

Each new transform is shown to be musically different from every other new transform and from the
existing six (inversion, retrograde, doubling augmentation, integer diminution, transposition,
sequence); the 118 baseline strategy fingerprints stay unchanged.

**Independent Test**: A distinctness matrix: each transform has an invariant predicate that holds
for its own output and fails for every other transform's output on a probe motif.

**Acceptance Scenarios**:

1. **Given** a probe motif, **When** each transform's invariant is evaluated against all 18 transform outputs, **Then** it holds only for its own transform.

### Edge Cases

- Motif with one note (interpolation, rotation and recombination degrade to identity or refuse with `motif.invalid` where a split is impossible).
- Rational ratios that produce fractional ticks: `motif.inexact`; notes shorter than 30 ticks: `motif.too_short`.
- Displacement that pushes a note past the motif span wraps cyclically and is truncated at the span end.
- Interpolation gap too short to subdivide into notes of at least 30 ticks: the gap is left unfilled.
- Parameters outside documented bounds: `motif.bad_param`.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The library MUST provide twelve transforms: interval expansion, interval contraction, pitch rotation, rhythmic rotation, fragmentation, recombination, interpolation, metric displacement, rational augmentation, rational diminution, progressive (written-out ritardando/accelerando) rhythm and metric reinterpretation.
- **FR-002**: Interval expansion/contraction MUST scale each scale-degree interval by a factor (expansion [1, 4], contraction [0.25, 1]), preserving contour direction; contraction never turns a non-zero interval into a repetition.
- **FR-003**: Pitch rotation MUST cyclically rotate the degree sequence over unchanged timing; rhythmic rotation MUST rotate onset gaps and durations over unchanged pitch order, preserving total span.
- **FR-004**: Fragmentation MUST return a contiguous sub-motif rebased to start at 0; recombination MUST join a head of one motif to a tail of another, keeping the second motif's junction interval, so that recombining a motif with itself at the same split is the identity.
- **FR-005**: Interpolation MUST insert stepwise passing degrees inside leaps, inside the earlier note's time span, keeping every original onset and the total span.
- **FR-006**: Metric displacement MUST shift onsets cyclically within the span; rational augmentation/diminution MUST scale onsets, durations and span by p/q exactly or fail; progressive rhythm MUST scale successive gaps linearly from 1 to an end factor.
- **FR-007**: Metric reinterpretation MUST keep pitches and timing and set accents (velocity) at the group starts of a new grouping (e.g. 3+3+2), idempotently.
- **FR-008**: Every transform MUST preserve locked notes: pitch- and dynamics-only transforms skip locked notes; any other transform that would change a locked note fails with `motif.locked`.
- **FR-009**: Each transform MUST document at least one semantic identity, verified by tests.
- **FR-010**: Twelve catalog strategies (`motif_interval_expansion`, `motif_interval_contraction`, `motif_pitch_rotation`, `motif_rhythm_rotation`, `motif_fragmentation`, `motif_recombination`, `motif_interpolation`, `motif_metric_displacement`, `motif_rational_augmentation`, `motif_rational_diminution`, `motif_progressive_rhythm`, `motif_metric_reinterpretation`) MUST be registered with ID, version, provenance, role, parameters and seed.
- **FR-011**: The 118 baseline fingerprints and the MG-222 fixtures MUST remain unchanged; the composition core stays Qt-free.

### Key Entities

- **Figure**: ordered notes (scale degree, onset, duration, velocity, locked) plus a span; notes non-overlapping and inside the span.
- **Transform info**: ID, name, kind (pitch, time, structure, dynamics), identity statement.

## Success Criteria *(mandatory)*

- **SC-001**: 12 transforms pass 12/12 hand-computed reference fixtures and the lock-aware fixtures.
- **SC-002**: All stated identities hold on 50 random motifs.
- **SC-003**: The 12x18 distinctness matrix is diagonal for the 12 new transforms.
- **SC-004**: 12 strategies valid on 5 seeds x 5 contexts; catalog 125 -> 137 with 0 aliases; 118/118 baseline fingerprints unchanged.
- **SC-005**: Motif transform count reaches 18 (6 existing + 12 new) toward the round-2 target of 50.

## Assumptions

- Degrees are scale-degree indices in the active key; register folding happens at placement.
- Velocity accents: 105 at group starts, 75 elsewhere (metric reinterpretation).
- Provenance: textbook motivic technique (Schoenberg, *Fundamentals of Musical Composition*; Caplin, *Classical Form*; Messiaen's added values for rhythmic devices as concept only). No code or melodies copied.
- Non-goals: aesthetic ranking, user-interface work, changes to existing motif functions.
