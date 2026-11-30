# Feature Specification: MG-238 Dynamical systems research

**Feature Branch**: `worktree-agent-a85ce6799e3cec1e9` (spec directory `238-mg-238-dynamical-systems-research`)

**Created**: 2026-11-30

**Status**: Draft

**Input**: User description: "MG-238 Dynamical systems research: Implement Rössler, Thomas, Ikeda, tent, circle and standard-map musical mappings. Define prioritized user stories, non-goals, constraints, error paths, and measurable acceptance: Six finite bounded deterministic strategies, independent numeric references. Use existing MidiGenesis code and preserve historical gates."

## Clarifications

### Session 2026-11-30

Autonomous run: each answer is a documented, reversible default chosen by the implementing agent, not an owner approval. No genuine blocker found (no network, no data, no credentials; equations are not copyrightable).

- Q: What does the seed control, so that the mapping can be recovered exactly from the notes? → A: Only an index into small listed sets: initial condition index 0..15 for every system; tent map odd q in {11, 13, 19, 23, 25, 27, 29, 31} and p0 in 1..q-1; circle map Omega in {0.30, 0.38, 0.42, 0.50, 0.58, 0.62}; standard map K in {0.6, 0.97, 1.5} with an initial grid index 0..15. Tests recover the mapping by searching these sets.
- Q: What counts as an "independent numeric reference" and with which tolerances? → A: A second implementation in the test with a different construction (Runge-Kutta at one tenth of the step for the flows, max abs difference <= 1e-4 over the first 40 samples; complex arithmetic for Ikeda <= 1e-9 over 20 iterates; |x q - p| <= 1e-6 for the real tent map over 20 steps; independent standard-map code <= 1e-9 over 20 iterates), analytic special cases (rigid rotation for K = 0 within 1e-9; Rössler equilibrium within 1e-9; Ikeda Jacobian determinant u^2 and standard-map determinant 1 within 1e-5 by central differences), and exact identities (tent periodic orbits, Thomas cyclic symmetry bit-exact, circle-map lift strictly increasing).
- Q: Which value bounds are used for quantisation? → A: Fixed declared bounds that contain the attractors: Rössler x in [-12, 12], z spikes when z > 1, z rank in [1, 25]; Thomas each coordinate in [-5, 5]; Ikeda x in [-0.6, 1.9], y in [-2.5, 1.0]; standard map angle and momentum in [0, 2 pi). Values are clamped first; quantise(v, lo, hi, L) = min(L - 1, floor(L (v - lo) / (hi - lo))) after clamping v to [lo, hi].
- Q: How is "finite and bounded" guaranteed? → A: Every loop has a fixed count: transient + stride x steps integration steps, steps <= 8192 (else `dynamical.budget`); no search, no convergence loop; non-finite states fail with `dynamical.diverged`; at most two notes per step.
- Q: How do these differ from the existing `rossler_melody` and `tent_map_rhythm`? → A: They map different coordinates to different musical dimensions (Rössler z spikes as a second voice; exact rational tent orbit as inter-onset times and pitch rather than a floating gate on sixteenths); the matrix test (FR-010) shows each property fails for those strategies; the existing strategies and fingerprints are unchanged.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Trustworthy dynamical systems (Priority: P1)

A composer exploring mathematical material wants each strategy named after a dynamical system to really iterate that
system. Each of the six systems (Rössler flow, Thomas cyclically symmetric flow, Ikeda map, tent map, sine circle map,
Chirikov standard map) is exposed and checked against an independent numeric reference: a second implementation with a
different construction, a known analytic special case, or a known structural identity of the system.

**Why this priority**: "Independent numeric references" is the acceptance; a strategy that iterates the wrong system would make its name false.

**Independent Test**: The exposed orbits are compared with independent references without generating any music.

**Acceptance Scenarios**:

1. **Given** the Rössler and Thomas flows, **When** their samples are compared with an independent fine-step integration over a short horizon, **Then** they agree within a stated tolerance; the Thomas orbit started from a cyclic permutation of the initial point is exactly the cyclically permuted orbit; the Rössler orbit started at its equilibrium stays there within tolerance.
2. **Given** the Ikeda map, **When** compared with an independent complex-number formulation, **Then** the first iterates agree within tolerance, and the area contraction factor (Jacobian determinant) equals u squared.
3. **Given** the tent map on rationals p/q (q odd), **When** iterated, **Then** it equals an independent formula on every step, reproduces known short periodic orbits (2/5 -> 4/5, 2/7 -> 4/7 -> 6/7) and agrees with the real-valued tent map over a short horizon.
4. **Given** the sine circle map, **When** K = 0, **Then** the lift is a rigid rotation; for 0 <= K < 1 the lift is strictly increasing; from theta = 0 with Omega = 1/2 and K = 0.95 the orbit locks to period 2.
5. **Given** the standard map, **When** K = 0, **Then** momentum is constant and the angle advances by it; for any K the map preserves area (Jacobian determinant 1); an independent implementation agrees.

### User Story 2 - Bounded musical mappings (Priority: P1)

The composer wants each system mapped to one clear musical dimension, inside the register and the span, recoverable
from the notes, with no randomness beyond the seeded choice of initial condition and listed parameters.

**Acceptance Scenarios** (h = half a beat; one step per h; S = scale pitches of the register or of a zone):

1. **Given** `ds_rossler_spikes`, **When** it runs, **Then** every step has one lower-zone scale pitch whose rank is the quantised x-coordinate of the sampled Rössler orbit, and an upper-zone chord tone sounds exactly on the steps where the sampled z-coordinate exceeds 1 (the attractor's spikes); its rank among the upper-zone chord tones is quantise(z, 1, 25, their count).
2. **Given** `ds_thomas_rotation`, **When** it runs, **Then** every step has one note in register third j, where j is the index of the largest of the three Thomas coordinates, at the scale rank of that coordinate quantised within the third.
3. **Given** `ds_ikeda_dynamics`, **When** it runs, **Then** every step has one note whose scale rank is the quantised Ikeda x and whose velocity is 50 + the quantised Ikeda y (64 levels).
4. **Given** `ds_tent_rational_rhythm`, **When** it runs, **Then** consecutive notes are legato with inter-onset times of 1 + floor(4p/q) half beats and scale rank floor(p * |S| / q), where p follows the exact rational tent map p -> q - |q - 2p| from a seeded odd q and start p0; the last note is cut at the span end.
5. **Given** `ds_circle_map_lock`, **When** it runs, **Then** a note starts on step k exactly when the lifted circle-map orbit passes an integer between steps k and k + 1, the number of notes equals the number of integers passed, and pitches cycle upward through the current chord tones.
6. **Given** `ds_standard_map_two_voice`, **When** it runs, **Then** every step holds two notes: a lower-zone scale pitch at the quantised angle and an upper-zone scale pitch at the quantised momentum of the standard map.

### User Story 3 - Explicit failures, provenance, history (Priority: P1)

1. **Given** fewer than two bars, a register narrower than 12 semitones, or more than 8192 steps, **When** any strategy runs, **Then** it fails with a typed error; an unknown id fails with a typed error.
2. **Given** the catalog after the feature, **Then** the 118 baseline fingerprints and earlier fixtures are unchanged, the existing chaos strategies keep their outputs, and the catalog grows from 226 to 232.

### Edge Cases

- Grid: half a beat (an eighth in 4/4 and 3/4, a sixteenth in 6/8).
- Values outside the declared bounds of a system (Clarifications) are clamped before quantisation, so pitches never leave the register.
- The circle-map lift advances by less than 1 per step (Omega <= 0.62, K / (2 pi) < 0.152), so at most one note starts per step.
- A zone always holds at least two scale pitches (register of at least 12 semitones split in at most three parts).
- Without harmony, chord tones are the key's tonic triad.
- An upper zone of at least 6 semitones holds a tone of any triad; for sparser chord sets that leave it without a chord tone, the Rössler spike note on that step is omitted (the lower note still sounds) and the spike property is not claimed.
- A non-finite value (not reachable with the fixed parameters) fails with a typed error instead of producing notes.
- Context chords (locked or not) are only read.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Expose the six systems (orbit/sample functions) with fixed, documented parameters, step sizes, transients and sampling strides, plus the quantiser used by the mappings.
- **FR-002 `ds_rossler_spikes`** .. **FR-007 `ds_standard_map_two_voice`**: as in User Story 2, scenarios 1-6.
- **FR-008 (common)**: category `chaos`, role Lead, version 1; notes inside span and register, onsets on the half-beat grid, velocity 1-127, distinct pitches per onset, at most two notes per onset; deterministic per seed; the seed only selects an initial condition and the listed parameter values (Clarifications); every loop has a fixed iteration count.
- **FR-009**: Typed errors `dynamical.infeasible` (bars < 2; high - low < 12), `dynamical.budget` (more than 8192 steps), `dynamical.diverged` (non-finite state) and `dynamical.unknown_strategy`.
- **FR-010**: Each strategy's mapping property fails for the other five and for `rossler_melody`, `lorenz_two_voice`, `logistic_melody`, `tent_map_rhythm`, `henon_melody` and `poisson_onsets` on at least one seed and context.
- **FR-011**: 118 baseline fingerprints and earlier fixtures unchanged; catalog 226 -> 232; the core stays free of the UI toolkit; no network.

### Key Entities

- **System**: name, state dimension, fixed parameters, update rule, declared value bounds per coordinate.
- **Mapping**: coordinate -> musical dimension (pitch rank, zone, velocity, onset, duration).

## Success Criteria *(mandatory)*

- **SC-001**: All six systems pass their independent references (100%).
- **SC-002**: For 6 strategies x 5 seeds x 5 contexts (4/4, 3/4, 6/8, a 12-semitone register, 4/4 without harmony) the generic rules and each mapping property hold (100%) with at least 2 distinct outputs per 5 seeds, and FR-010 holds.
- **SC-003**: Typed failures (100%); catalog 226 -> 232 without aliases; 118/118 baseline fingerprints unchanged.

## Assumptions

- Flows are integrated with a fixed-step classical Runge-Kutta scheme in double precision with a fixed evaluation order; results are deterministic on the supported platform but chaotic orbits are not claimed to be bit-reproducible across compilers.
- Parameters are the classical published values (Rössler a = b = 0.2, c = 5.7; Thomas b = 0.208186; Ikeda u = 0.9; circle map K = 0.95; standard map K from a small listed set).
- Musical meaning is limited and stated per mapping in research.md; no aesthetic or perceptual claim is made.
- Non-goals: user-editable system parameters, other systems, audio-rate synthesis, Lyapunov estimation, any network access.
