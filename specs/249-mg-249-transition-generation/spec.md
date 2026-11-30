# Feature Specification: MG-249 Transition generation

**Feature Branch**: `worktree-agent-a5ee0473a15c13ba4` (spec directory `249-mg-249-transition-generation`)

**Created**: 2026-11-30

**Status**: Draft

**Input**: User description: "MG-249 Transition generation: Implement harmonic pivot bridge, rhythmic thinning, motif pickup, drum fill, dropout, register sweep and energy ramp. Define prioritized user stories, non-goals, constraints, error paths, and measurable acceptance: Seven strategies respecting exact transition window. Use existing MidiGenesis code and preserve historical gates."

## Clarifications

### Session 2026-11-30

Autonomous run: each answer is a documented, reversible default chosen by the implementing agent, not an owner approval. No genuine blocker was found.

- Q: How is the body line drawn? → A: First a rank uniform over the register's scale pitches; then per note a duration of 1 or 2 half beats (uniform, truncated at bar lines and at ws) and, after the first note, a rank step uniform in {-1, 0, +1} reflected at the register edges; velocity 80. The body is drawn before any window draw.
- Q: How is the pivot triad chosen and voiced? → A: Candidates are the diatonic triads on scale degrees 1-7 (degrees d, d + 2, d + 4) sharing a pitch class with the chord at ws - 1 and with the arrival chord; one is drawn uniformly (none: `transition.infeasible`). Each window half beat takes a uniform register pitch with a pitch class of P; the last takes a uniform register pitch whose pitch class is in P and in the arrival chord.
- Q: How is the pickup placed and pitched? → A: k is the largest of 4, 3, 2 whose first-k body durations sum to at most the window length minus h; the pickup starts at t1 minus that sum. Its ranks are the motif's ranks shifted so the last equals R + s, where R is the rank of a register pitch with the arrival root's pitch class and s is -1 (from below) or +1 (from above); one valid (R, s) pair with every shifted rank inside the register is drawn uniformly (none: `transition.infeasible`). Pickup velocity is 80.
- Q: Which beats are strong for the drum body, and which velocities are used? → A: The bar line, beat 3 of four-beat bars and beat 4 of six-beat bars take the bass drum (velocity 100); other beats take the snare (velocity 90); hi-hat velocity is drawn per half beat from {60, 80}.
- Q: How are dropout pitches, sweep direction and ramp pitches drawn? → A: Dropout lower layer: per beat a uniform chord tone of the lower half (else any lower-half rank); upper layer walks -1..+1 ranks inside the upper half. Sweep direction is drawn once (up or down). Ramp ranks start at a uniform rank and step by 0 or +1 (staying at the top rank once reached). `window_bars` must be an integer in [1, 4] and smaller than the number of bars.

## User Scenarios & Testing *(mandatory)*

Common terms: the span ends at the **boundary** t1 (the start of the next section). The **transition window** is the
last W bars of the span, W = the integer parameter `window_bars` (1..4, default 1), starting at ws. The **body** is the
span before ws. **Respecting the exact window** means: every note lies entirely in the body [t0, ws) or entirely in the
window [ws, t1); the body follows its rule up to ws; the window follows the strategy's rule; the last note ends exactly
at t1. Unless stated otherwise the body is a monophonic legato line from t0 to ws with notes of 1 or 2 half beats
(h = half a beat; truncated at bar lines), seeded scale pitches moving at most one rank per note and velocity 80.

### User Story 1 - Melodic and harmonic transitions (Priority: P1)

A composer wants the last bars before a section change to lead into it in a stated, checkable way.

**Independent Test**: Split the notes at ws and check the body rule, the window rule and the boundary exactly.

**Acceptance Scenarios**:

1. **Given** `tr_pivot_bridge`, **Then** the window is a legato half-beat line at velocity 80 whose pitch classes all belong to one diatonic triad P that shares at least one pitch class with the chord sounding just before ws and at least one with the arrival chord (the context chord at t1, else the key's tonic triad); the last window note's pitch class belongs to the arrival chord and to P.
2. **Given** `tr_motif_pickup`, **Then** the window is silent from ws until a pickup of k in {2, 3, 4} notes that repeats the durations and the scale-rank steps of the body's first k notes and ends exactly at t1, its last note one rank below or above a register pitch whose pitch class is the arrival chord's root; at least one half beat of silence precedes it.
3. **Given** `tr_register_sweep`, **Then** the window holds n = min(M, P) notes (M half beats in the window, P scale pitches in the register) moving by exactly one rank each in one direction and ending on the top rank (upward) or the bottom rank (downward); the first note lasts (M - n + 1) h, the others h.

### User Story 2 - Rhythmic and energy transitions (Priority: P1)

1. **Given** `tr_rhythmic_thinning`, **Then** the window's inter-onset gaps in half beats are 1, 1, 2, 2, 4, 4, 8, 8, ... (the last truncated at t1), legato at velocity 80, with pitches moving at most one rank.
2. **Given** `tr_energy_ramp`, **Then** the window has one note on every quarter beat (q = beat / 4) lasting q, velocities 60 + floor(60 (j + 1) / M) for the j-th of M notes (non-decreasing, ending at 120) and scale ranks that never fall.
3. **Given** `tr_dropout`, **Then** the body has two layers - a lower layer of one note per beat (velocity 72, ranks in the lower half) and an upper half-beat legato layer (velocity 88, ranks in the upper half) - and the window keeps only the lower layer with the same rule; no upper note sounds in the window.

### User Story 3 - Drum fill (Priority: P1)

1. **Given** `tr_drum_fill` (General MIDI percussion keys), **Then** the body plays closed hi-hat (42) on every half beat with a seeded velocity in {60, 80}, bass drum (36) on strong beats and snare (38) on the other beats, each lasting h; the window plays exactly one tom on every quarter-beat slot j of M, key toms[floor(6 j / M)] with toms = 50, 48, 47, 45, 43, 41 (high to low), velocity 70 + floor(50 j / M), lasting q.

### User Story 4 - Explicit failures, provenance, history (Priority: P1)

1. **Given** a non-integer `window_bars` or one that leaves no body bar, a register narrower than 12 semitones (melodic strategies), fewer than 2 beats per bar, no pivot triad, or no pickup that fits with a half-beat rest, **Then** the strategy fails with `transition.infeasible`; more than 8192 half-beat steps fail with `transition.budget`; an unknown id fails with `transition.unknown_strategy`.
2. **Given** the catalog after the feature, **Then** the 118 baseline fingerprints and earlier fixtures are unchanged and seven ids are appended (277 -> 284 on this branch).

### Edge Cases

- `window_bars` = 4 on an 8-bar span leaves a 4-bar body; on a 4-bar span it fails (no body).
- Without harmony the chord before ws and the arrival chord are both the tonic triad (any triad containing a tonic-triad tone is a pivot).
- The drum fill ignores the pitch register (General MIDI keys), like the existing drum strategies; context chords are only read by all strategies.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Expose the window computation, the body line, the pivot-triad candidates and the strategies' entry point.
- **FR-002 `tr_pivot_bridge`** .. **FR-008 `tr_energy_ramp`**: as in User Stories 1-3.
- **FR-009 (common)**: category `transition`; role Lead (drum fill: Drums); version 1; parameter `window_bars` [1, 4] default 1; notes inside the span (melodic: in register, diatonic), velocity 1..127; deterministic per seed; bounded work.
- **FR-010**: Typed errors `transition.infeasible`, `transition.budget`, `transition.unknown_strategy`.
- **FR-011**: Each strategy's property fails for the other six and for `riser_build`, `pc_phrase_boundary_fills`, `pc_tom_fill`, `ne_controlled_release`, `rg_alternating_density` and `ot_sparse_to_dense` on at least one seed and context.
- **FR-012**: 118 baseline fingerprints and earlier fixtures unchanged; ids appended; core free of the UI toolkit; no network; no copied fills or patterns.

### Key Entities

- **Transition window**: the last `window_bars` bars before the boundary.
- **Body**: the material before the window.

## Success Criteria *(mandatory)*

- **SC-001**: For 7 strategies x 5 seeds x 5 contexts (4/4, 3/4, 6/8, a 12-semitone register, 4/4 without harmony) and window_bars in {1, 2}, the body rule, the window rule and the boundary hold (100%) with at least 2 distinct outputs per 5 seeds.
- **SC-002**: FR-011 holds for every strategy against every comparator.
- **SC-003**: Typed failures 100%; catalog grows by seven without aliases; 118/118 baseline fingerprints unchanged.

## Assumptions

- Transition devices (pivot chords, thinning, anacrusis, fills, breaks, sweeps, builds) are general practice; constants and implementation are original; no claim about perceived tension or listener expectation.
- Non-goals: generating the next section, tempo changes, multi-track arrangement, audio effects (filters, risers as sound design).
