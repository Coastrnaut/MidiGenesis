# Feature Specification: MG-243 Minimalism and phase

**Feature Branch**: `worktree-agent-a34c28bbf27cd9294` (spec directory `243-mg-243-minimalism-and-phase`)

**Created**: 2026-11-30

**Status**: Draft

**Input**: User description: "MG-243 Minimalism and phase: Implement additive process, subtractive process, gradual phase shift, rhythmic permutation and register accumulation. Define prioritized user stories, non-goals, constraints, error paths, and measurable acceptance: Five distinctive transformations with bounded phase cycles. Use existing MidiGenesis code and preserve historical gates."

## Clarifications

### Session 2026-11-30

Autonomous run: each answer is a documented, reversible default chosen by the implementing agent, not an owner approval. No genuine blocker was found.

- Q: Where do the seeded cells come from and which ranks may they use? → A: Additive, subtractive and permutation cells draw ranks uniformly in [max(0, mid - 3), min(P - 1, mid + 3)]; the phase cell draws even ranks 0, 2, ..., 2 (floor(P / 2) - 1) so voice B (one rank higher) never coincides with voice A; the accumulation cell draws ranks in [0, P - 1 - 2J] so every layer stays in the register. Additive L is drawn from {4, 5, 6}; the subtractive removal order is a seeded shuffle of the N slots.
- Q: What is a "bounded phase cycle" for each transformation? → A: Additive: L stages (then the full cell repeats); subtractive: N bars; phase shift: 2N bars (offset floor(b / 2) mod N, returning to 0 in a locked bar); permutation: the number of distinct permutations of the duration multiset (n! / product of multiplicity factorials); accumulation: J + 1 bars until saturation. All are finite and stated per strategy.
- Q: How are the duration parts of the permutation drawn? → A: Start with {1, 2}; while the remainder R = N - sum > 0 draw a part uniformly from 1..min(3, R); sort ascending. This guarantees at least two distinct values, so successive bars differ.
- Q: How are the two phase voices told apart in the notes? → A: By rank parity (voice A even ranks, voice B odd ranks) and velocity (88 / 70); drift-bar onsets use integer division of the bar length by N + 1.
- Q: What happens with very short bars? → A: Bars with fewer than three half beats (for example 1/4 or 2/8) fail with `minimalism.infeasible`, because the permutation needs at least the parts {1, 2} and the subtractive cycle needs several slots.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Process transformations with visible, bounded cycles (Priority: P1)

A composer wants generic process-music transformations (no imitation of any named work) whose process is exactly
readable from the notes: a cell that grows, a cell that loses notes, two copies of a cell drifting apart and back
into phase, durations that step through their permutations, and a line that accumulates parallel layers. Every
process cycle is bounded and its length is stated.

**Why this priority**: The acceptance names five distinctive transformations with bounded phase cycles; each must be checkable and must not be a renamed copy of the existing additive and phasing strategies.

**Independent Test**: Each strategy's notes are checked against its process rule, independently reconstructed from the notes.

**Acceptance Scenarios** (h = half a beat; N = half beats per bar; ranks = positions among the key's scale pitches inside the register, ascending; P = number of ranks; mid = floor((P - 1) / 2); every cell is seeded and original):

1. **Given** `mp_additive_process`, **When** it runs, **Then** one note per half beat plays a seeded cell of L in {4, 5, 6} ranks in stages k = 1..L, stage k being the cell's first k notes played twice, after which the full cell repeats to the end; each stage repetition's first note has velocity 92, others 76.
2. **Given** `mp_subtractive_process`, **When** it runs, **Then** each bar b sounds N - (b mod N) half-beat slots of one fixed N-slot cell (each slot always the same pitch, velocity 80); within each cycle of N bars the sounding sets are nested, one slot removed per bar, and the cycle restarts full.
3. **Given** `mp_phase_shift`, **When** it runs, **Then** voice A (even ranks, velocity 88) plays a fixed N-slot cell every bar; voice B (velocity 70) plays the same cell one rank higher starting at offset d = floor(b / 2) mod N, locked on the half-beat grid in even bars and, in odd bars, with N + 1 notes at onsets bar + floor(j x barLength / (N + 1)) so that it gains one slot; the offsets cycle with period 2N bars.
4. **Given** `mp_rhythmic_permutation`, **When** it runs, **Then** every bar plays the same pitch sequence legato with durations (in half beats, each 1-3, at least one 1 and one 2) whose order in bar 0 is ascending and in each later bar is the lexicographic successor of the previous bar's order, wrapping to ascending after the last permutation; the first note of each bar has velocity 90, others 74.
5. **Given** `mp_register_accumulation`, **When** it runs, **Then** at each half beat of bar b the sounding ranks are r, r + 2, ..., r + 2 (n_b - 1) with n_b = min(1 + b, J + 1), J = min(3, floor((P - 1) / 2) - 1), the base rank r at each slot is the same in every bar, base notes have velocity 84 and added layers 66.

### User Story 2 - Bounded cycle computations (Priority: P1)

1. **Given** an N-slot cell, **When** the phase offset is queried for bar b, **Then** it is floor(b / 2) mod N and repeats with period 2N, visiting every offset once per cycle.
2. **Given** a multiset of durations, **When** its successor permutation is computed repeatedly, **Then** it equals the standard lexicographic successor and returns to the sorted order after exactly (number of distinct permutations) steps.
3. **Given** a bar of N half beats, **When** duration parts are drawn, **Then** they sum to N, lie in 1..3, contain at least one 1 and one 2 and are sorted.

### User Story 3 - Explicit failures, provenance, history (Priority: P1)

1. **Given** fewer than two bars, a register narrower than 12 semitones, fewer than three half beats per bar, or more than 8192 half-beat steps, **When** a strategy runs, **Then** it fails with a typed error; an unknown id fails with a typed error.
2. **Given** the catalog after the feature, **Then** the 118 baseline fingerprints and earlier fixtures are unchanged and the catalog grows from 244 to 249.

### Edge Cases

- Grid: half a beat (an eighth in 4/4 and 3/4, a sixteenth in 6/8).
- Short spans truncate the additive stages; the subtractive cycle restarts every N bars.
- Drift-bar onsets that do not fall on the half-beat grid are rounded down to whole ticks.
- Harmony is not used for pitch choice; context chords (locked or not) are only read.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Expose the bounded-cycle computations: phase offset, phase cycle length, lexicographic successor, permutation cycle length, duration parts, accumulation layer count.
- **FR-002 `mp_additive_process`** .. **FR-006 `mp_register_accumulation`**: as in User Story 1, scenarios 1-5.
- **FR-007 (common)**: category `minimalism`, role Lead, version 1; diatonic, inside span and register, velocity 1-127, no duplicate note (same start and pitch); deterministic per seed; work bounded by the step count.
- **FR-008**: Typed errors `minimalism.infeasible`, `minimalism.budget`, `minimalism.unknown_strategy`.
- **FR-009**: Each strategy's property fails for the other four and for `additive_process`, `phasing_process`, `isorhythm`, `rg_additive_grouping`, `motif_rhythm_rotation` and `ax_phase_shift` on at least one seed and context.
- **FR-010**: Generic techniques only: no named composer's work is imitated and no pattern is copied; 118 baseline fingerprints and earlier fixtures unchanged; catalog 244 -> 249; the core stays free of the UI toolkit; no network.

### Key Entities

- **Cell**: seeded sequence of ranks (and, for the permutation, durations).
- **Process stage / cycle**: additive stage k; subtractive cycle of N bars; phase cycle of 2N bars; permutation cycle of multinomial length.

## Success Criteria *(mandatory)*

- **SC-001**: Cycle computations agree with independent references (standard-library successor, offset enumeration) (100%).
- **SC-002**: For 5 strategies x 5 seeds x 5 contexts (4/4, 3/4, 6/8, a 12-semitone register, 4/4 without harmony) the generic rules and each property hold (100%) with at least 2 distinct outputs per 5 seeds, and FR-009 holds.
- **SC-003**: Typed failures (100%); catalog 244 -> 249 without aliases; 118/118 baseline fingerprints unchanged.

## Assumptions

- The transformations are generic process techniques described in the literature; parameters (stage repeats 2, layer step of two ranks, locked/drift alternation) are original choices.
- Non-goals: imitation of any named work, tempo-based continuous phasing, user-editable cells, any network access.
