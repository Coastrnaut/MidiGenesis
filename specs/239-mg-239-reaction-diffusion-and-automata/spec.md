# Feature Specification: MG-239 Reaction-diffusion and automata

**Feature Branch**: `worktree-agent-a85ce6799e3cec1e9` (spec directory `239-mg-239-reaction-diffusion-and-automata`)

**Created**: 2026-11-30

**Status**: Draft

**Input**: User description: "MG-239 Reaction-diffusion and automata: Implement Gray-Scott-inspired rhythm mapping, excitable media, reversible elementary automata, cyclic automata and coupled cell rhythms. Define prioritized user stories, non-goals, constraints, error paths, and measurable acceptance: Five strategies with bounded grids and reference steps. Use existing MidiGenesis code and preserve historical gates."

## Clarifications

### Session 2026-11-30

Autonomous run: each answer is a documented, reversible default chosen by the implementing agent, not an owner approval. No genuine blocker found (no network, no data, no credentials; update rules are mathematics).

- Q: What exactly is the Gray-Scott-inspired update? → A: Full scale S = 4096; ring of N cells; per update u' = clamp(u + fl(lap u / 5) - r + fl(3 (S - u) / 100)), v' = clamp(v + fl(lap v / 10) + r - fl(9 v / 100)) with r = fl(u v^2 / S^2), lap x(i) = x(i-1) + x(i+1) - 2 x(i) on the ring, fl = floor division, clamp to [0, S] (F = 0.03, k = 0.06, D_u = 0.2, D_v = 0.1). Start u = S, v = 0 except cells c0, c0 + 1 with u = S/2, v = S/4; 20 updates per bar; onsets where v >= 512; pitch rank floor((v - 512) |chord tones| / 3585); if after a bar max v < 256, cells (c0 + 3(b + 1)) mod N and the next one are reseeded before the next bar.
- Q: What are the excitable-medium details? → A: Greenberg-Hastings rule with states 0 (resting), 1 (excited), 2-4 (refractory): 1 -> 2 -> 3 -> 4 -> 0, and a resting cell becomes excited when a ring neighbour is excited. Cells are the register's scale pitches (P cells). A seeded pacemaker c0 is excited at steps k with k mod Tp = 0 when resting, Tp = ceil(P / 2) + {0, 1, 2} (seeded). Excited cells sound at step k, then the rule is applied. At most two waves live at once, so at most four notes sound per step.
- Q: Which reversible automaton and how are bars ordered? → A: Fredkin's second-order construction x(t+1) = f_r(x(t)) XOR x(t-1) on a ring of N cells with r in {30, 90, 110, 150} (seeded), x(-1) = 0, x(0) = seeded non-empty bits. Bar b plays generation g = min(b, B - 1 - b); generations up to ceil(B / 2) - 1 are computed forward and the second half by the backward rule x(t-1) = f_r(x(t)) XOR x(t+1), which must reproduce them exactly. Live cell c sounds at the chord tone of rank c mod |chord tones|.
- Q: How are the cyclic automaton and the coupled cells read back exactly? → A: Cyclic: n in {3, 4, 5} states (seeded), random initial states; a cell advances to (s + 1) mod n when a ring neighbour holds (s + 1) mod n; bar 0 sounds every cell and each later bar the cells that advanced, at scale pitch index s (P - 1) / (n - 1), so the full state is recoverable from the notes. Coupled: three integer oscillators with period N, coupling e in {1, 2}, seeded phases; each step every phase grows by 1, oscillators reaching N fire, reset to 0 and add e to every oscillator that has not fired this step (which may then fire in the same step: absorption); voice j sounds in register third j at scale rank (firing count) mod (scale pitches in the third).
- Q: What are the hand-written reference steps? → A: Values computed by hand from the definitions and written into the test: one Gray-Scott update of a 3-cell state, the first excitable wave on a 9-cell ring, rule-90 generations x(1), x(2) from a single live cell on 8 cells, one cyclic update of a 6-cell state with n = 3, and the firing steps of three coupled oscillators with period 4; plus independent re-implementations in the test over the strategy horizons.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Trustworthy grids with reference steps (Priority: P1)

A composer wants each strategy named after a reaction-diffusion or automaton model to really run that model on a
small, bounded grid. Each model's update rule is exposed and checked against reference steps written by hand from
its definition for small inputs, and against an independent implementation over many generations.

**Why this priority**: "Bounded grids and reference steps" is the acceptance; a wrong rule would make the strategy name false.

**Independent Test**: The exposed update rules are compared with hand-written reference steps and independent implementations without generating music.

**Acceptance Scenarios**:

1. **Given** the Gray-Scott-inspired ring (integer fixed point), **When** one update is applied to a hand-picked 3-cell state, **Then** the result equals values computed by hand from the update formula; over 20 updates it stays within 0.02 (as a fraction of full scale) of the same model computed in real arithmetic (floor division biases the integer model downward; 0.0097 was measured on all seeded starts for 6, 8 and 12 cells during planning).
2. **Given** the excitable medium (5 states: resting, excited, three refractory), **When** a single cell is excited on a resting ring, **Then** the excited cells at step t are exactly the two cells at distance t until the fronts meet, after which the ring returns to rest.
3. **Given** the second-order reversible elementary automaton, **When** a hand-written first generation is evolved, **Then** the first generations equal the hand-computed rows, and running the rule backward from any later pair of generations recovers the initial pair exactly.
4. **Given** the cyclic automaton, **When** hand-written 6-cell states are updated, **Then** the result equals the hand-computed next state; a cell never moves by more than one state per generation.
5. **Given** the pulse-coupled oscillators, **When** hand-written initial phases are run, **Then** the firing steps equal those computed by hand, including a firing absorbed into the same step.

### User Story 2 - Bounded musical mappings (Priority: P1)

The composer wants each model mapped onto the bar or onto the register so that the model state can be read back from
the notes. h = half a beat; N = half-beat positions per bar; one cell per position for bar-level models.

**Acceptance Scenarios**:

1. **Given** `ra_gray_scott_rhythm`, **When** it runs, **Then** bar b sounds exactly the positions whose inhibitor level v is at least one eighth of full scale after the bar's updates, each at the chord tone whose rank is the scaled excess of v; when the ring has died out the next bar starts from a reseeded pair of cells.
2. **Given** `ra_excitable_ring`, **When** it runs, **Then** the cells are the scale pitches of the register arranged in a ring, a pacemaker cell is excited every Tp steps when resting, and every half-beat step sounds exactly the excited cells (at most four).
3. **Given** `ra_reversible_palindrome`, **When** it runs, **Then** the bar rhythms (live cells) form a palindrome over the bars, the first half follows the second-order rule x(t+1) = f(x(t)) XOR x(t-1) for one of the listed rules, and the second half is obtained by running that rule backward.
4. **Given** `ra_cyclic_waves`, **When** it runs, **Then** bar 0 sounds every cell at the pitch of its state and each later bar sounds exactly the cells that advanced, at the pitch of their new state, following the cyclic rule.
5. **Given** `ra_coupled_cells`, **When** it runs, **Then** three voices (register thirds) sound exactly when their integer oscillators fire under pulse coupling.

### User Story 3 - Explicit failures, provenance, history (Priority: P1)

1. **Given** fewer than two bars, a register narrower than 12 semitones, or more than 8192 half-beat steps, **When** any strategy runs, **Then** it fails with a typed error; an unknown id fails with a typed error.
2. **Given** the catalog after the feature, **Then** the 118 baseline fingerprints and earlier fixtures are unchanged, existing automata strategies keep their outputs, and the catalog grows from 232 to 237.

### Edge Cases

- Grid: half a beat (an eighth in 4/4 and 3/4, a sixteenth in 6/8): N = 8, 6 or 12 cells per bar.
- A Gray-Scott bar may be silent (the pattern died out); the next bar is reseeded; the first bar always sounds.
- The reversible automaton never reaches two consecutive empty generations from a non-empty start (reversibility), so of any two consecutive bars at least one sounds.
- The cyclic automaton may fixate (no cell advances); later bars are then silent; bar 0 always sounds.
- Without harmony, chord tones are the key's tonic triad.
- Context chords (locked or not) are only read.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Expose the five update rules (and their bounded runs) with fixed, documented parameters and integer state.
- **FR-002 `ra_gray_scott_rhythm`** .. **FR-006 `ra_coupled_cells`**: as in User Story 2, scenarios 1-5.
- **FR-007 (common)**: category `automata`, role Lead, version 1; notes inside span and register, onsets on the half-beat grid, velocity 1-127, distinct pitches per onset, at most four notes per onset; deterministic per seed; all state is integer; every loop has a fixed iteration count.
- **FR-008**: Typed errors `automata.infeasible` (bars < 2; high - low < 12), `automata.budget` (more than 8192 half-beat steps) and `automata.unknown_strategy`.
- **FR-009**: Each strategy's mapping property fails for the other four and for `ca_rule30_rhythm`, `ca_rule90_texture`, `ca_rule110_melody`, `ca_rule184_pulse`, `life_texture` and `polyrhythm_layers` on at least one seed and context.
- **FR-010**: 118 baseline fingerprints and earlier fixtures unchanged; catalog 232 -> 237; the core stays free of the UI toolkit; no network.

### Key Entities

- **Grid**: ring of cells (half-beat positions of a bar, or scale pitches of the register), integer states, fixed update rule.
- **Mapping**: cell state -> onset, pitch rank or voice.

## Success Criteria *(mandatory)*

- **SC-001**: All five models pass their reference steps and independent implementations (100%).
- **SC-002**: For 5 strategies x 5 seeds x 5 contexts (4/4, 3/4, 6/8, a 12-semitone register, 4/4 without harmony) the generic rules and each mapping property hold (100%) with at least 2 distinct outputs per 5 seeds, and FR-009 holds.
- **SC-003**: Typed failures (100%); catalog 232 -> 237 without aliases; 118/118 baseline fingerprints unchanged.

## Assumptions

- "Gray-Scott-inspired" means the Gray-Scott reaction terms with explicit updates on a small ring in integer fixed point, plus reseeding when the pattern dies; it is not claimed to reproduce published two-dimensional patterns.
- Musical meaning is limited and stated per mapping in research.md; no aesthetic or perceptual claim is made.
- Non-goals: two-dimensional grids, user-editable rules, rule search, audio-rate synthesis, any network access.
