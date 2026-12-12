# Feature Specification: Chebyshev and sweep rankers respect weak dominance

**Feature Branch**: `feat/mg-1230-1257-ranking-auto`

**Created**: 2026-12-12

**Status**: Draft

**Input**: User description: "MG-1230: The chebyshev and sweep rankers never place a candidate above another candidate that weakly dominates it. Source group PG-06 (product, ranking); source key CX015-0512. Nearest: MG-647 (pass); E11 run MG-782."

## Clarifications

### Session 2026-12-12

Autonomous run: each question resolved with the recommended default as a reversible lead decision (CLAUDE.md "never stop a run to ask").

- Q: When do two Chebyshev scores count as tied? → A: Exact equality of the computed scores, as the MG-647 order already uses; no tolerance is added (a tolerance would reorder non-dominated near-ties and break AC-3).
- Q: Which values decide dominance under the pessimistic unknown policy? → A: The same policy-resolved values every ranker uses (an unknown is -1 under pessimistic, absent and incomparable under exclude), through the existing dominance relation.
- Q: Does the selection JSON report that dominance broke a tie? → A: No; the schema mg.selection.v1 stays unchanged (FR-004). The rule is stated in the ranking header and the contract.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Chebyshev ranker puts a dominating candidate first (Priority: P1)

A person (or an agent through the studio CLI) ranks a candidate pool with `--ranker chebyshev`. Two candidates have the
same weighted worst shortfall, but one is at least as good on every objective and better on one. The person expects the
better candidate to rank first, not the one whose id sorts first.

**Why this priority**: today the tie is broken by the number of resolved objectives and then by id, so a strictly worse
candidate can win the selection. That is the defect this feature removes.

**Independent Test**: CTest `core.r8_rank_weak_dominance` builds the planted pool A=(0.5,0.9), B=(0.5,0.5) with equal
weights and ids B<A and checks the Chebyshev order.

**Acceptance Scenarios**:

1. **Given** pool A=(0.5,0.9), B=(0.5,0.5), two "more" objectives with equal weights, **When** it is ranked with the
   Chebyshev ranker, **Then** A is rank 0 and B rank 1 (both have score 0.25).
2. **Given** the same pool and the planted old tie-break (resolved count, then id), **When** the check runs against it,
   **Then** the check reports B first and fails (planted failure).

---

### User Story 2 - Weight sweep agrees with dominance (Priority: P1)

A person ranks the same pool with `--ranker sweep --sweep-steps 4`. In every weight vector of the sweep A is ordered
ahead of B, and the sweep winner (most wins, then mean rank) is A.

**Why this priority**: the sweep reuses the per-vector Chebyshev order, so the same defect gives B wins on vectors that
ignore the objective where A is better (for example weight (1, 0)).

**Independent Test**: `core.r8_rank_weak_dominance` checks every one of the 5 weight vectors of the 2-objective grid with
4 steps, and the final sweep order.

**Acceptance Scenarios**:

1. **Given** the pool of story 1 and sweep steps 4, **When** each weight vector of the grid is ranked, **Then** A is
   ahead of B in all 5 vectors, B has 0 sweep wins, and the sweep order starts with A.
2. **Given** the planted old per-vector order, **When** the check runs, **Then** the vector (1, 0) puts B first and the
   check fails (planted failure).

---

### User Story 3 - Pools without dominance keep their order (Priority: P2)

A person who ranks a pool where no candidate dominates another sees exactly the same order, scores and JSON as before
the change.

**Why this priority**: the MG-647 results and the E11 run (MG-782) must stay reproducible.

**Independent Test**: the existing MG-647 checks `core.r6_chebyshev`, `core.r6_unknown_policy` and
`core.r6_objective_conflict` pass unchanged, and `core.r8_rank_weak_dominance` checks that a non-dominated tie pool
keeps the old order (a planted augmentation term large enough to reorder it fails the check).

**Acceptance Scenarios**:

1. **Given** pool C=(0.7,0.5), D=(0.5,0.9) with equal weights (both Chebyshev score 0.25, neither dominates), **When**
   ranked with chebyshev, **Then** the order is the old order (resolved count, then id: C before D).
2. **Given** a planted augmented score (score + rho times the sum of shortfalls with rho large), **When** the check runs
   on that pool (the augmented score prefers D, whose total shortfall 0.6 is below C's 0.8), **Then** the check fails.

### Edge Cases

- Scores tie only when exactly equal (no tolerance).
- Identical objective vectors: neither dominates; old tie-break (resolved count, id) applies.
- Unknown values: dominance uses the same policy-resolved values as every ranker (MG-647 single unknown policy). Under
  the default exclude policy a pair with an unresolved objective on either side is not comparable, so no reordering.
- Three or more tied candidates with a dominance chain (A over B over C) must come out A, B, C; ties mixing comparable
  and incomparable members keep the old relative order of incomparable members.
- Candidates with different scores are never reordered (a dominating candidate never has a worse Chebyshev score).
- Pareto and composite rankers are unchanged.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Under the Chebyshev ranker, when two candidates have equal Chebyshev scores and one weakly dominates the
  other (at least as good on every objective, strictly better on one, on policy-resolved values), the dominating
  candidate MUST be ordered ahead.
- **FR-002**: The weight sweep MUST use the same dominance-respecting order for every weight vector, so a dominated
  candidate never ranks ahead of its dominator in any vector, never wins a vector while its dominator is in the pool,
  and never ends ahead of it in the final sweep order.
- **FR-003**: Among tied candidates with no dominance relation between them, the existing tie-break (more resolved
  objectives first, then id ascending) MUST be kept, so pools without dominance give the same order as before.
- **FR-004**: Scores, sweep wins and mean ranks of pools without a dominance relation among tied candidates, and the
  selection JSON schema `mg.selection.v1`, MUST stay unchanged (no new keys).
- **FR-005**: The ranker description in the ranking header and contract MUST state the dominance tie-break.

### Key Entities

- **Candidate pool**: candidates with policy-resolved objective values on the common 0..1 scale.
- **Weak dominance**: the MG-274 `objectiveDominates` relation on resolved values.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: In the planted pool, A is first under Chebyshev and in 5 of 5 sweep vectors; B has 0 sweep wins.
- **SC-002**: The three MG-647 checks pass with no change to their expected values.
- **SC-003**: Each of the three planted failures (old tie-break, old per-vector order, large augmentation) is detected by
  the new check.

## Assumptions

- "Weakly dominates" means Pareto dominance as already defined by MG-274 (`>=` everywhere, `>` once), not mere equality.
- A dominance tie-break is chosen instead of an augmented Chebyshev term, because the augmented term changes scores and
  can reorder non-dominated candidates (AC-3).
- Offline, deterministic, Qt-free; no provider contact.
