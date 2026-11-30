# Feature Specification: MG-280 Local refinement

**Feature Branch**: `worktree-agent-aa0a7f043a17cf4b0` (spec directory `280-mg-280-local-refinement`)

**Created**: 2026-11-30

**Status**: Draft

**Input**: User description: "MG-280 Local refinement: Implement region-specific hill climbing, bounded beam refinement, simulated annealing and Pareto acceptance. Define prioritized user stories, non-goals, constraints, error paths, and measurable acceptance: Known objective tests and preserved constraints. Use existing MidiGenesis code and preserve historical gates."

## Clarifications

### Session 2026-11-30

Autonomous run: documented reversible defaults, not owner approvals. No genuine blocker.

- Q: How is a proposal produced? → A: An operator is drawn uniformly by seed from the configured list and applied with `applyMutation` to a copy of the current state, using the configured region as target (track index or automatic, bars). A refused mutation (typed error) counts as one proposal and is logged with its error code.
- Q: What does "outside the region" mean for the preservation audit? → A: Every note on every track whose onset lies outside the region's tick range [start of first bar, start of bar after the last). These notes must stay identical, as must controls and chords outside the target material, as guaranteed by MG-277.
- Q: How is the Pareto "best" chosen? → A: The archived state with the highest first objective (first in archive order on ties). `bestTrajectory` records the best first objective in the archive after each proposal.
- Q: What does a beam round count? → A: Each expansion is one proposal. A round stops early when the budget is reached. Kept states are deduplicated by their canonical JSON form.
- Q: How are worsening moves defined for annealing? → A: delta = candidate score - current score. Improvement means delta > 1e-12 (accepted without a random draw). Otherwise, when T > 0, one uniform draw u in [0, 1) is made and the move is accepted if u < exp(delta / T).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Improve one region without touching the rest (Priority: P1)

A producer is happy with a piece except for a few bars of one part. They pick the region (track and bars) and
an objective (any score function, for example a metric-based score or a critique-derived score). Local
refinement proposes small catalog mutations inside the region only, keeps those that improve the objective, and
returns the best version. Everything outside the region, every locked note, chord, track and section, and an
optional hard constraint stay intact.

**Why this priority**: Region-specific refinement is the safe, explainable way to iterate on a nearly finished
piece. Whole-piece evolution would disturb what the user wants to keep.

**Independent Test**: a known separable objective (distance of each region note to a target pitch) has a known
optimum: every unlocked region note at the target and locked notes unchanged. Hill climbing reaches exactly that
optimum, and material outside the region is byte-identical.

**Acceptance Scenarios**:

1. **Given** the known objective, **When** hill climbing runs with enough proposals, **Then** the best score equals the known optimum and every unlocked region note is at the target pitch.
2. **Given** any method, **Then** notes outside the region and locked notes are identical, and every accepted state satisfies the hard constraint.
3. **Given** the same seed twice, **Then** identical results.

---

### User Story 2 - Choose the search strategy (Priority: P2)

A researcher picks among hill climbing, bounded beam refinement (keep the best few distinct versions),
simulated annealing (accept some worsening moves early to escape local optima) and Pareto acceptance (several
objectives; keep the set of versions no other kept version beats on every objective).

**Acceptance Scenarios**:

1. **Given** annealing with zero starting temperature, **Then** its result is identical to hill climbing with the same seed.
2. **Given** annealing with a positive temperature, **Then** at least one worsening move is accepted and the best-so-far never decreases.
3. **Given** beam refinement with width W, **Then** never more than W states are kept, and it reaches the known optimum.
4. **Given** Pareto acceptance on two objectives, **Then** the archive is mutually non-dominated and each member satisfies the preservation guarantees.

---

### User Story 3 - Typed errors and bounds (Priority: P3)

**Acceptance Scenarios**:

1. **Given** invalid settings (no proposals, beam width 0, cooling outside (0, 1], Pareto without objectives, no score), **Then** `refine.bad_config`.
2. **Given** an unknown operator or a region outside the piece, **Then** `mutation.unknown_op` / `mutation.bad_target`.
3. **Given** a start state that violates the hard constraint, **Then** `refine.constraint_violated`.
4. **Given** cancellation before start, **Then** no proposals and stop reason "cancelled".

### Edge Cases

- Every proposal refused by the operator (for example everything locked): the start state is returned and the refusals are counted.
- A proposal that would change material outside the region is impossible by construction; a defensive audit returns `refine.invalid_result`.
- Beam duplicates (the same composition reached twice) are kept once.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Refinement MUST take a start composition, a region (track, start bar, bar count), a list of catalog operators (default all), a method, a proposal budget, a seed, an optional time budget and cancellation, a score function (scalar methods) or an objectives function (Pareto, all maximized), and an optional hard constraint.
- **FR-002**: Every proposal MUST be one MG-277 catalog mutation on the region, so locks and region bounds are honoured. Refused proposals count toward the budget.
- **FR-003**: Hill climbing: accept a proposal only when the score rises by more than 1e-12.
- **FR-004**: Simulated annealing: accept improvements as in hill climbing; otherwise accept with probability exp(delta / T), with T = T0 * cooling^k (k = proposal index). At T0 = 0 no extra random number is drawn, so the result equals hill climbing exactly. The best state so far is returned.
- **FR-005**: Beam: each round expands every kept state `beamExpansions` times, merges kept states with new distinct states, and keeps the best `beamWidth` (stable order on ties).
- **FR-006**: Pareto acceptance: a proposal is accepted when no archived state dominates it and its objective vector is not already archived. Archived states it dominates are removed. The current state moves to the accepted proposal. The archive holds at most 64 states.
- **FR-007**: Preservation: material outside the region must be identical in every accepted state (audited), locked material is never changed, and every accepted state satisfies the hard constraint.
- **FR-008**: Result: best state and score (Pareto: best on the first objective, plus front and front objectives), initial score/objectives, counts (proposals, accepted, refused by operator, rejected by constraint), maximum beam size, stop reason, best trajectory per proposal, step log (operator, applied, accepted, score/objectives, note).
- **FR-009**: Errors: `refine.bad_config`, `refine.constraint_violated`, `refine.invalid_result`, `mutation.unknown_op`, `mutation.bad_target`.
- **FR-010**: Deterministic per seed (no time budget); Qt-free and network-free; existing evolution unchanged.

### Key Entities

- **RefinementConfig**, **RefinementStep**, **RefinementResult**, **dominance** relation.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: Hill climbing and beam reach the exact known optimum of the test objective.
- **SC-002**: 100% of returned states keep material outside the region and locked material identical, and satisfy the constraint.
- **SC-003**: Annealing at T0 = 0 is identical to hill climbing; at T0 > 0 at least one worsening move is accepted.
- **SC-004**: The Pareto archive is 100% mutually non-dominated.
- **SC-005**: All error cases return their typed error; existing tests are unchanged.

## Non-Goals

- No claim of musical improvement beyond the supplied objective. No critic integration here (MG-281).

## Assumptions

- Objectives are supplied by the caller (metric scores, critique scores); refinement does not define taste.
