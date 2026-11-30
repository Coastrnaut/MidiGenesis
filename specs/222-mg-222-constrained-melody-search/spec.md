# Feature Specification: MG-222 Constrained melody search

**Withdrawn 2026-11-30 by owner decision: the strategies specified here were removed from the catalog; this specification is kept as a historical record.**

**Feature Branch**: `worktree-agent-ab447a3fe205dd9b9` (spec directory `222-mg-222-constrained-melody-search`)

**Created**: 2026-11-30

**Status**: Draft

**Input**: User description: "MG-222 Constrained melody search: Implement bounded dynamic programming, forward-checking, bidirectional phrase completion, cadence-targeted search, exact-endpoint search, interval-budget search and rhythm-conditioned search. Define prioritized user stories, non-goals, constraints, error paths, and measurable acceptance: Seven distinct strategies with feasibility oracle, impossible constraints and seed tests. Use existing MidiGenesis code and preserve historical gates."

## Clarifications

### Session 2026-11-30

Autonomous run: answers are documented reversible defaults chosen under the owner's standing
instruction, not owner approvals.

- Q: How long is a "phrase" for the phrase-based strategies (bidirectional, cadence, interval budget)? → A: Two bars by default; the cadence strategy exposes `phrase_bars` in [2, 4]; a trailing partial phrase is completed with the same rules over the remaining bars.
- Q: When a rule set is infeasible, may a strategy relax rules and return something anyway? → A: No. It returns a typed failure and no notes; relaxation is a caller decision (planner/tool router), never silent.
- Q: What resource bounds apply to a single search? → A: Each run is bounded (backtracking node budget 200000, beam width <= 64, budget dimension <= 256 semitones per phrase); an 8-bar fixture run completes well under one second in Debug.
- Q: How is "uniform sampling" of the exact-endpoint search verified? → A: On a small problem with a known solution count, 2000 seeded samples cover every solution and no solution's frequency deviates from the mean by more than 50%.
- Q: Does adding strategies change counts shown elsewhere (CLI `catalog` total, studio model manager)? → A: Yes; the registry total is the truthful count. The CLI test expectation is updated to the new total; the studio GUI test (`tests/gui`, outside this feature's write scope) still asserts 118 and is reported as an integration follow-up rather than masked.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Melodies that provably satisfy stated rules (Priority: P1)

A composer (or the planner acting for them) asks for a lead melody over an existing harmony and
states hard rules: stay in the key, stay inside a register, never leap more than a given interval,
put chord tones on strong beats and end on the tonic. They receive a melody that satisfies every
rule, or a clear refusal that names the rule set as unsatisfiable. They never receive a melody that
silently breaks a rule.

**Why this priority**: Hard musical validity comes before aesthetics (product requirement); a search
engine that can fail silently is worse than none.

**Independent Test**: Run each new strategy on the catalog fixture and on alternative keys, meters
and ranges with several seeds; check every rule on every note. Feed a deliberately impossible rule
set and confirm an explicit failure is returned.

**Acceptance Scenarios**:

1. **Given** D minor, 4/4, i-VI-III-VII, range 60-91, **When** any of the seven strategies runs with seeds 1..5, **Then** every pitch is diatonic, inside the range, no interval exceeds the leap limit, and every strong-beat note is a chord tone where that strategy states the rule.
2. **Given** a rule set with no solution (for example a register containing no scale tone, or an interval budget smaller than the distance between required endpoints), **When** the strategy runs, **Then** it returns a typed "infeasible" failure and no notes.

### User Story 2 - Seven musically different search behaviours (Priority: P1)

The composer can choose between seven named search behaviours, each with a documented musical
purpose: smoothest optimal line, rule-rich backtracking line, phrase completion between a fixed
opening and a fixed close, phrases that land on half and authentic cadence targets, a line between
exact start and end pitches, a line with a bounded amount of total motion, and a line whose pitch
rules depend on a generated rhythm.

**Why this priority**: The round-2 target is distinct, documented and tested strategies; a hash
difference alone is not a musical difference.

**Independent Test**: For each strategy, a signature property that the strategy guarantees across
seeds (for example "every phrase ends on degree 5 or 1 alternately") is checked; the same property
is shown to fail for the existing beam-search melody strategy on at least one seed.

**Acceptance Scenarios**:

1. **Given** five seeds, **When** each new strategy runs, **Then** its signature property holds for all five.
2. **Given** the existing `beam_search_melody` strategy, **When** each signature property is evaluated on it for the same seeds, **Then** at least one seed violates it.

### User Story 3 - Trustworthy feasibility answers (Priority: P2)

A developer or the agent tool router asks "is this rule set satisfiable?" before generating. The
answer agrees with an independent exhaustive check on small problems.

**Why this priority**: The planner needs to reject impossible requests before spending a budget.

**Independent Test**: Enumerate all small problems in a fixed family (few slots, small register,
varied leap limits and endpoint rules); compare the feasibility answer with brute-force enumeration
written independently in the test.

**Acceptance Scenarios**:

1. **Given** at least 200 small problems, **When** feasibility is evaluated, **Then** it matches brute-force enumeration on every problem, and every returned solution passes the brute-force rule checker.

### User Story 4 - History is preserved (Priority: P1)

Existing users' 118 baseline strategies keep their IDs and exact output fingerprints.

**Independent Test**: The catalog fixture test compares all 118 baseline fingerprints with the
committed fixture file; a dedicated test checks that the baseline set is a subset of the registry with
unchanged hashes.

**Acceptance Scenarios**:

1. **Given** the committed fixture file, **When** the catalog runs, **Then** the 118 baseline fingerprints are unchanged and the seven new IDs have committed fixtures.

### Edge Cases

- Register narrower than the leap limit or containing a single scale tone (solvable only with repeated notes).
- Meters other than 4/4 (3/4, 6/8) change which beats are strong and how many slots a bar holds.
- No harmony timeline: chord-tone rules fall back to the tonic triad of the key.
- Search budget exhausted (backtracking): explicit "budget exhausted" failure, never a partial line.
- Parameter at its documented minimum or maximum must still produce a valid line on the fixture.
- Seed changes must change the melody for most seeds while all rules stay satisfied.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The catalog MUST register seven new strategies: `search_dp_smooth`, `search_forward_check`, `search_bidirectional_phrase`, `search_cadence_target`, `search_exact_endpoint`, `search_interval_budget`, `search_rhythm_conditioned`, each with ID, version, category, role, description, provenance, parameters with bounds and a seed-driven run.
- **FR-002**: Bounded dynamic programming MUST return a line that minimises total weighted motion over all lines satisfying the rule set (optimality checked against brute force on small problems).
- **FR-003**: Forward-checking search MUST enforce history-dependent rules (a leap of a perfect fourth or more, i.e. |interval| >= 5 semitones, is followed by a step in the opposite direction; no more than two consecutive repeated pitches) in addition to the pairwise rules, with a bounded node budget and an explicit failure when it is exhausted.
- **FR-004**: Bidirectional phrase completion MUST keep a seed-chosen opening figure at the start of every phrase and a stepwise close to the tonic at its end, filling the middle by meeting forward- and backward-reachable pitch sets.
- **FR-005**: Cadence-targeted search MUST end odd phrases on the dominant degree (half cadence) and even phrases on the tonic approached by step (authentic cadence), with the cadence note lengthened.
- **FR-006**: Exact-endpoint search MUST start and end on exact pitches and sample uniformly among all lines satisfying the rule set.
- **FR-007**: Interval-budget search MUST keep total absolute semitone motion per phrase within a parameterised band.
- **FR-008**: Rhythm-conditioned search MUST derive pitch rules from a generated rhythm: long notes on strong positions are chord tones, short notes are approached and left by step, and leaps occur only between long notes.
- **FR-009**: A feasibility function MUST answer satisfiable/unsatisfiable for a rule set without generating, and agree with exhaustive enumeration on small problems.
- **FR-010**: Impossible rule sets MUST produce a typed failure (`search.infeasible`, `search.budget_exhausted` or `search.invalid`) and no notes.
- **FR-011**: All strategies MUST be deterministic for a given seed and input and honour key, meter and register for any supported key/meter.
- **FR-012**: The 118 baseline strategy IDs and fingerprints MUST remain unchanged; new fixtures are appended and documented in the catalog document.
- **FR-013**: The composition core MUST remain free of Qt and network dependencies.
- **FR-014**: Infeasible rule sets MUST never be silently relaxed; every search is resource-bounded (node budget, beam width, budget dimension) per the clarifications.

### Key Entities

- **Search slot**: an onset, duration, allowed pitches and step-in/step-out flags.
- **Melody problem**: ordered slots plus a leap limit; optional budget band.
- **Search result**: one pitch per slot, or a typed failure.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: Seven new strategies registered; catalog grows from 118 to 125 with 0 aliases and 125/125 committed fixtures.
- **SC-002**: 100% of notes across 7 strategies x 5 seeds x 4 contexts (two keys, three meters, a narrow range) satisfy the stated rules.
- **SC-003**: Feasibility agrees with brute force on 100% of at least 200 small problems.
- **SC-004**: Each of the seven signature properties holds on 5/5 seeds for its strategy and fails on at least 1/5 for `beam_search_melody`.
- **SC-005**: At least 4 of 5 seeds give distinct outputs for each strategy.
- **SC-006**: 118/118 baseline fingerprints unchanged.

## Assumptions

- Slot grid defaults to one note per beat of the current meter except where the strategy defines its own rhythm.
- Strong beats: downbeat of every bar, plus the middle beat of four-beat bars and beat 4 of six-eighth bars.
- Chord tones come from the context harmony; with no harmony the key's tonic triad is used.
- Provenance is textbook concepts (constraint satisfaction, dynamic programming, Fux-style melodic rules, cadence theory); no code or melodies are copied.
- Non-goals: aesthetic scoring, learned models, user-interface changes, modifying baseline strategies.
