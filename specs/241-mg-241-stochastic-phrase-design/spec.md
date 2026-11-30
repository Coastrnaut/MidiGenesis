# Feature Specification: MG-241 Stochastic phrase design

**Feature Branch**: `worktree-agent-a85ce6799e3cec1e9` (spec directory `241-mg-241-stochastic-phrase-design`)

**Created**: 2026-11-30

**Status**: Draft

**Input**: User description: "MG-241 Stochastic phrase design: Implement constrained first-order sampling with backward feasibility, renewal processes, correlated random walk, weighted grammar and duration-conditioned sampling. Define prioritized user stories, non-goals, constraints, error paths, and measurable acceptance: Five strategies using original fixtures, no learned commercial corpus. Use existing MidiGenesis code and preserve historical gates."

## Clarifications

### Session 2026-11-30

Autonomous run: each answer is a documented, reversible default chosen by the implementing agent, not an owner approval.

- Q: How is "constrained first-order sampling with backward feasibility" realised? → A: The first-order model is an unweighted successor relation (scale moves of +-1 and +-2 positions). Backward feasibility is a boolean reachability computation; forward sampling picks uniformly among successors that are feasible at the next step. Constraints: chord tone on every downbeat, tonic on the last note, start at the chord tone nearest the register middle.
- Q: What are the original fixtures? → A: Renewal interval weights over 1, 2, 3, 4 half beats: {4, 3, 2, 1}, {1, 4, 1, 2}, {0, 3, 3, 2} (one chosen per seed). Correlated walk: keep direction with probability 3/4, reflect at the register edges. Grammar: S -> A B (3) | C (1); A -> u u (2) | u r (1); B -> d d (2) | r d (1); C -> u d d u; R -> u d (1) | r r (1), with u/d/r = up/down/repeat by one scale position. Durations: chord tones 2, 3, 4 half beats with weights 3, 1, 2; non-chord tones one half beat, attempted with probability 1/3 when a stepwise resolution exists.
- Q: How are probability claims checked with seeded randomness? → A: Statistically over 20 000 draws from the exposed samplers with a fixed seed (frequency within 0.02 of the declared value; zero-weight values never drawn), and exactly where possible (finite grammar language, exact string probabilities, support of interval distributions, step sizes).
- Q: What is the grammar anchor and how is a bar filled? → A: Anchor = scale position clamp(P / 2, 3, P - 5) (P = scale positions in the register, at least 8); each bar of N half beats takes N / 4 S strings plus an R string when N mod 4 = 2; every bar restarts from the anchor, so pitches stay within anchor - 3 .. anchor + 4.
- Q: How are the duration-conditioned line's notes bounded? → A: Each note advances time by at least one half beat, so at most S notes are produced; chord-tone durations are cut at bar lines and the span end; a non-chord tone is used only if a chord tone one scale position away exists at the next half beat and that half beat is before the span end.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Stochastic samplers that do what they declare (Priority: P1)

A composer wants seeded randomness whose rules are explicit and checkable: constraints that are guaranteed when
feasible and reported when impossible, and declared probabilities that the sampler actually follows. All rules and
weights are original, hand-written fixtures; nothing is learned from music.

**Why this priority**: The acceptance names original fixtures and no corpus; samplers whose behaviour does not match their declared rules would make every strategy name false.

**Independent Test**: The samplers are checked against exact oracles and declared weights without generating music.

**Acceptance Scenarios**:

1. **Given** a successor relation, per-step allowed states and target end states, **When** the backward feasibility sets are computed, **Then** they equal hand-computed sets and the sets obtained by exhaustive enumeration; every sampled path satisfies all constraints.
2. **Given** constraints that cannot be met from the start state, **When** sampling is requested, **Then** it fails with a typed "infeasible" error instead of producing a path.
3. **Given** the weighted grammar, **When** 20 000 strings are sampled, **Then** every string belongs to the grammar's finite language and each string's frequency is within 0.02 of its exact probability.
4. **Given** the renewal interval and duration weights, **When** 20 000 draws are made, **Then** the frequencies match the declared weights within 0.02 and zero-weight values never occur; **Given** the correlated walk, **Then** every step is one position and the direction persists in 75% +- 2% of unforced steps.

### User Story 2 - Stochastic phrase strategies (Priority: P1)

The composer wants five phrase strategies whose notes satisfy exact structural rules for every seed.

**Acceptance Scenarios** (h = half a beat; scale positions = the key's scale pitches in the register, ascending):

1. **Given** `sp_constrained_first_order`, **When** it runs, **Then** one note per half beat starts on the chord tone nearest the middle of the register, moves by one or two scale positions, sounds a chord tone on every downbeat and ends on a tonic.
2. **Given** `sp_renewal_rhythm`, **When** it runs, **Then** notes are legato and cover the span, every inter-onset interval except a final cut one is 1-4 half beats within the support of one declared interval distribution, and note i sounds the (i mod n)-th chord tone of the register.
3. **Given** `sp_correlated_walk`, **When** it runs, **Then** one note per half beat moves by exactly one scale position each step.
4. **Given** `sp_weighted_grammar`, **When** it runs, **Then** each bar, read as steps up / down / repeat from a fixed anchor position, is a sequence of grammar strings (four-note S strings, then a two-note R string when the bar has a remainder).
5. **Given** `sp_duration_conditioned`, **When** it runs, **Then** notes are legato and cover the span; chord tones last 2, 3 or 4 half beats (or less when cut at a bar line); non-chord tones last one half beat and are approached and left by step from and to chord tones.

### User Story 3 - Explicit failures, provenance, history (Priority: P1)

1. **Given** fewer than two bars, a register narrower than 12 semitones, more than 8192 half-beat steps, or (grammar) fewer than eight scale pitches in the register, **When** a strategy runs, **Then** it fails with a typed error; an unknown id fails with a typed error.
2. **Given** the catalog after the feature, **Then** the 118 baseline fingerprints and earlier fixtures are unchanged and the catalog grows from 242 to 247.

### Edge Cases

- Grid: half a beat (an eighth in 4/4 and 3/4, a sixteenth in 6/8).
- The last renewal note may be cut at the span end; chord tones in the duration-conditioned line are cut at bar lines.
- A non-chord tone is never placed where it could not resolve by step before the span end.
- Without harmony, chord tones are the key's tonic triad.
- Context chords (locked or not) are only read.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Expose the samplers (weighted draw, successor model with backward feasibility and constrained sampling, renewal distributions, correlated walk, grammar, chord-tone durations) with their fixed, original fixtures.
- **FR-002 `sp_constrained_first_order`**: one note per half beat; each step moves by one or two scale positions; a chord tone sounds on every downbeat; the line starts on the chord tone nearest the register middle and ends on a tonic. Each note is sampled forward, uniformly among the successors that can still meet the constraints, determined by boolean backward reachability over an unweighted successor relation; when the constraints cannot be met the strategy fails with `stochastic.infeasible`.
- **FR-003 `sp_renewal_rhythm`** .. **FR-006 `sp_duration_conditioned`**: as in User Story 2, scenarios 2-5.
- **FR-007 (common)**: category `stochastic`, role Lead, version 1; monophonic, diatonic, inside span and register, on the half-beat grid, velocity 1-127; deterministic per seed; every loop bounded by the step count.
- **FR-008**: Typed errors `stochastic.infeasible`, `stochastic.budget`, `stochastic.unknown_strategy`.
- **FR-009**: Each strategy's property fails for the other four and for `random_walk_melody`, `markov_order1`, `poisson_onsets`, `brownian_bridge_melody`, `chord_tone_weighted` and `is_prime_gap_rhythm` on at least one seed and context.
- **FR-010**: No corpus or learned data: all weights and rules are hand-written in the source and listed in the research notes; 118 baseline fingerprints and earlier fixtures unchanged; catalog 242 -> 247; the core stays free of the UI toolkit; no network.

### Key Entities

- **Successor model**: states with an unweighted list of successors.
- **Feasibility sets**: per step, the states from which the constraints can still be met.
- **Fixture distributions**: interval weights, duration weights, grammar rule weights, persistence probability.

## Success Criteria *(mandatory)*

- **SC-001**: All sampler oracles pass (100%) and impossible constraints fail with the typed error (100%).
- **SC-002**: For 5 strategies x 5 seeds x 5 contexts (4/4, 3/4, 6/8, a 12-semitone register, 4/4 without harmony) the generic rules and each property hold (100%) with at least 2 distinct outputs per 5 seeds, and FR-009 holds.
- **SC-003**: Typed failures (100%); catalog 242 -> 247 without aliases; 118/118 baseline fingerprints unchanged.

## Assumptions

- "First-order" refers to an unweighted successor relation over scale positions; feasibility is boolean reachability.
- Musical meaning is limited and stated per strategy in research.md; no aesthetic or perceptual claim is made.
- Non-goals: learning from any corpus, user-editable weights, higher-order models, any network access.
