# Feature Specification: MG-219 Critique iteration

**Feature Branch**: `worktree-agent-ac14d72a933857341` (spec directory `219-mg-219-critique-iteration`)

**Created**: 2026-11-30

**Status**: Draft

**Input**: User description: "MG-219 Critique iteration: Generate candidate, analyze, critique, revise, accept/reject with budget and stagnation stop. Define prioritized user stories, non-goals, constraints, error paths, and measurable acceptance: Traceable before/after and rollback; no unbounded autonomous calls. Use existing MidiGenesis code and preserve historical gates."

## Clarifications

### Session 2026-11-30

Autonomous run: documented reversible defaults, not owner approvals. No genuine blocker (symbolic, offline by default, deterministic, bounded).

- Q: What exactly is the "finding load" that decides acceptance? → A: the sum of |deviation| over the critic's findings (MG-216, same options every round); also reported: finding count, and the targeted finding's deviation before/after and the guarded objective values from the MG-217 candidate. A round is accepted when load_after <= load_before - margin (margin default 0.01, >= 0) and the finding count does not grow.
- Q: What are the defaults and ranges? → A: maxRounds 3 (1..8), margin 0.01 (finite, >= 0), patience 1 (1..3 consecutive rejected rounds), provider calls 0..8 (default 2) and output tokens 0..16384 (default 2048) across the iteration, time budget 0..600000 ms (default 0 = no time limit; offline runs are bounded by rounds), critic options as MG-216 (default flag threshold 0.15), revision request as MG-217 with candidatesPerFinding 1..8 (default 2), seed.
- Q: Which patch is applied in a round? → A: the first candidate of the MG-217 result (best Pareto front, then preference, then remaining deviation); seeds for round r use ctx.seed + 100000 x r so rounds explore different variants deterministically; a round with no candidate stops with `no_candidate` (or `no_findings` when the critique has none).
- Q: How is a rollback point turned into a proposal? → A: `iterationProposal(snapshot, result, round)` builds one MG-202 transaction authored by `revision_specialist` with the accepted rounds' operations in order up to `round` (1..last accepted round index; rejected or unknown rounds -> `orch.iter.bad_round`); its dry run must reproduce the recorded revision of that round, else `orch.iter.not_reproducible`. Round 0 (no accepted change) gives `orch.iter.bad_round`.
- Q: When does the provider budget stop the loop? → A: the critic receives at most min(1, remaining) call per round; the loop stops with `budget` before a round when a provider is configured and the call or token budget is spent; offline runs never stop by budget. The time budget is checked before each round (`time`).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Bounded critique and revision rounds (Priority: P1)

The producer starts an iteration on the current composition. Each round measures the current candidate with the
independent critic, asks the revision specialist for a minimal patch for the critic's findings, applies the best patch
to a private copy, measures again, and accepts the patch only when the measured finding load (the critic's total
absolute deviation) drops by at least a stated margin; otherwise the patch is rejected and the candidate rolls back to
the previous round. The loop stops at the first of: the round limit, stagnation (no accepted round for a stated number
of consecutive rounds), no revisable finding, the provider or time budget, or cancellation. The shared composition is
never changed by the loop.

**Why this priority**: The scope is the critique-revise loop with budget and stagnation stop.

**Independent Test**: on a compiled fixture, the loop runs at most the round limit, every accepted round lowers the
independently re-measured load by at least the margin, every rejected round leaves the candidate unchanged, and the
shared state is untouched.

**Acceptance Scenarios**:

1. **Given** a round limit of 3, **Then** at most 3 rounds run and the stop reason is one of the documented reasons.
2. **Given** a margin that no patch can reach, **Then** every round is rejected and the loop stops by stagnation after the stated patience.
3. **Given** the same inputs and seed, **Then** the report is identical.

---

### User Story 2 - Traceable before/after and rollback (Priority: P1)

Each round records what was measured before and after (finding count, finding load, the targeted finding's deviation,
guarded objective values), which finding, track, bars and seed the patch used, the transaction, the content revision
before and after, the change counts, the decision and its reason. The producer can roll back to any earlier accepted
round: the iteration yields one combined proposal containing the accepted patches up to that round, which reaches the
score only through the composition state and the user's approval, and which reproduces exactly that round's result.

**Why this priority**: The acceptance names "traceable before/after and rollback".

**Independent Test**: the combined proposal up to round k, staged and approved, yields the same content revision as
round k's recorded result; up to round 0 there is nothing to propose.

**Acceptance Scenarios**:

1. **Given** an iteration with accepted rounds, **When** the user approves the proposal up to the last round, **Then** the score equals the final candidate.
2. **Given** a rollback to an earlier round, **Then** the proposal holds only that round's patches and reproduces its recorded revision.

---

### User Story 3 - No unbounded autonomous calls; honest reporting (Priority: P2)

With a provider enabled (optional), the critic may add a commentary each round; the provider calls of the whole
iteration are bounded, and the loop stops with reason `budget` once the budget is spent rather than continuing to call.
Offline, the loop is bounded by the round limit. The report states that improvements are measured symbolic deltas on
registered metrics, not listening results or quality claims.

**Why this priority**: The acceptance names "no unbounded autonomous calls"; honesty is a project rule.

**Independent Test**: a counting mock provider receives at most the call budget; the report text contains no listening
or quality claim.

**Acceptance Scenarios**:

1. **Given** a provider call budget of 2, **Then** at most 2 requests reach the provider and the stop reason is `budget` if more rounds were allowed.
2. **Given** cancellation before the first round, **Then** no round runs and the stop reason is `cancelled`.

### Edge Cases

- A score without critic findings: zero rounds, stop reason `no_findings`.
- Findings that cannot be revised (locked, protected, track-wide): stop reason `no_candidate`.
- Invalid options (rounds outside 1..8, negative margin, patience outside 1..3, negative budgets): `orch.iter.bad_request`, nothing runs.
- Locked material is never changed in any round (lock invariant per dry run).
- Rollback to a round that was not accepted or does not exist: `orch.iter.bad_round`.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The iteration MUST run on private copies only and never change the shared composition state.
- **FR-002**: Each round MUST critique the candidate, request a minimal revision for its findings, apply the best patch privately, re-critique, and accept only when the finding load drops by at least the margin.
- **FR-003**: Stop reasons MUST be: `max_rounds`, `stagnation`, `no_findings`, `no_candidate`, `budget`, `time`, `cancelled`; exactly one is reported.
- **FR-004**: Each round MUST record before/after measurements, the patch (finding, track, bars, seed, transaction), content revisions, change counts, decision and reason.
- **FR-005**: The iteration MUST produce a combined proposal for any accepted round (rollback point) that reproduces that round's recorded revision when staged and approved.
- **FR-006**: Provider calls across the whole iteration MUST be bounded by a call budget and an output-token budget; reaching either stops the loop.
- **FR-007**: The report MUST state the basis honestly (measured symbolic deltas, no audio, no quality claim).
- **FR-008**: Cancellation MUST be honoured before every round.

### Key Entities

- **Iteration options**: rounds, margin, patience, critic options, revision request, provider and budgets, time budget, seed.
- **Round record**: index, before/after measurements, patch, revisions, counts, decision, reason.
- **Iteration result**: rounds, accepted rounds, stop reason, final revision, basis statement, provenance.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: No iteration exceeds its round limit or its provider call budget (100% of test runs).
- **SC-002**: Every accepted round lowers the independently re-measured finding load by at least the margin.
- **SC-003**: Every rollback point reproduces its recorded revision exactly after approval.
- **SC-004**: Identical inputs produce identical reports.

## Assumptions

- Autonomous run: decisions are documented reversible defaults, not owner approvals.
- Measurements come from MG-216 (critic findings) and MG-217 (revision candidates and guarded objectives).
- Non-goals: the coordinator session (MG-218), context compression (MG-220), the studio panel (MG-221), any quality claim.
