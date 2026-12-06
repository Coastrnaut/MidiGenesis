# Feature Specification: Stop rules and anytime-quality curve

**Feature Branch**: `feat/mg-758-764-auto-loop`

**Created**: 2026-12-06

**Status**: Draft

**Input**: User description: "MG-761 (R6-092). Stop rules and anytime-quality curve. Why: theme T18; informs paper reasons C06-R3, C12-R4, C20-R4 (moves no claim reason). Who: people and agents using the MidiGenesis CLI and MCP tools, and experiment runners. Behaviour: the loop stops for a stated reason and records quality against compute at every step (anytime record), so the round bound can be measured rather than assumed (C06-R3) and completion is checked against state (C12-R4). Basis: Hansen and Zilberstein 1996, doi:10.1145/242587.242593; Horvitz and Zilberstein 2001, doi:10.1016/S0004-3702(01)00051-0; Prechelt 1998, doi:10.1007/3-540-49430-8_3. Acceptance: each rule stops a scripted run at the predicted iteration and records its name; the best-so-far curve is monotone non-decreasing and its last point equals the selected candidate; a completed run is checked against state (the selected revision re-checked), not only against a stop reason. Failure that must be detectable: a run stops without a named rule, the curve decreases, or the final point differs from the selected candidate."

**Ledger scope**: Explicit, recorded stop rules evaluated after every iteration in a fixed order (target reached, budget, no-improvement patience, maximum iterations, cancellation), each naming its rule; an anytime record per iteration (evaluations, provider calls, tokens, wall time, best-so-far satisfied-constraint count and per-family satisfaction). Tests: `core.r6_auto_stop_rules`, `core.r6_auto_anytime_curve`. Builds on the MG-758 loop (its stop-policy interface).

## Clarifications

### Session 2026-12-06

- Q: Defaults? → A: Target reached, or patience 2 with margin 0.01, or 8 iterations, or the budget; frozen before E29 (FR-002).
- Q: Objective for patience? → A: Lexicographic: satisfied hard constraints, then guard violations (fewer is better), then the R6-010 Chebyshev score; a tie is no improvement (FR-003).
- Q: Compute unit? → A: One evaluation = one full realise plus check; provider calls and tokens recorded separately; mock and replay cost 0 USD and are labelled (FR-004).
- Q: Where are curves stored? → A: In the loop's anytime records, later written to the decision log (MG-762) and printed by `midigenesis_ws studio auto curve --json` (MG-767); this feature keeps them in the run record (FR-005).
- Q: Does this feature contact a provider or change offline behaviour? → A: No. Offline only, zero outbound connections, 0 USD (FR-009).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - The loop stops for a named rule (Priority: P1)

An experiment runner or agent runs the autonomous loop with explicit stop rules. The loop checks the rules before every iteration in a fixed order and stops at the first rule that holds; the run's outcome is that rule's name, so every stop is attributable.

**Why this priority**: an unnamed stop makes the round bound an assumption instead of a measurement (C06-R3).

**Independent Test**: Scripted runs built so that each rule is the first to hold at a known iteration; check the stop iteration and the recorded name.

**Acceptance Scenarios**:

1. **Given** a run whose draft satisfies every hard constraint after iteration k, **When** the rules are checked before iteration k+1, **Then** the run stops with rule `satisfied` at that point.
2. **Given** an evaluation budget of n evaluations, **When** n evaluations have been used, **Then** the run stops with rule `budget_evaluations` before another evaluation.
3. **Given** a mock-provider run whose session request limit allows r requests, **When** r requests have been made, **Then** the run stops with rule `budget_requests`; likewise `budget_seconds` for elapsed time on the session clock and `budget_cost` for counted cost.
4. **Given** patience p and margin m, **When** p consecutive iterations pass without the objective improving (more satisfied hard checks, or fewer guard violations, or the worst-shortfall score lower by at least m), **Then** the run stops with rule `patience` at iteration p+(last improvement).
5. **Given** a maximum of N iterations and no earlier rule, **When** N iterations have run, **Then** the run stops with rule `max_iterations`.
6. **Given** a cancellation request set during iteration i, **When** the rules are checked next, **Then** the run stops with rule `cancelled`.
7. **Given** two rules that hold at the same check, **When** the run stops, **Then** the earlier rule in the fixed order (satisfied, budget, patience, max_iterations, cancelled) is the one named.

---

### User Story 2 - Quality against compute at every iteration (Priority: P1)

The runner reads an anytime record per iteration (iteration 0 included): evaluations used, provider calls, tokens (mock and replay counted and priced at 0 USD), wall time on the session clock, the best-so-far satisfied-constraint count with per-family satisfaction, and the best-so-far revision. Together they form a best-so-far curve against compute.

**Why this priority**: the curve is what E29 reads to compare arms at equal compute; a decreasing curve or a final point that is not the selected song means the record is wrong.

**Independent Test**: Run frozen-song and mock-script runs; check that the curve never decreases, that its last point equals the selected (final) revision, and that compute counters only grow.

**Acceptance Scenarios**:

1. **Given** any completed run, **When** its anytime records are read, **Then** there is one record per iteration (0..last), the best-so-far satisfied count never decreases, and evaluations, provider calls and wall time never decrease.
2. **Given** any completed run, **When** the last record is read, **Then** its best-so-far revision equals the run's final (selected) revision and its satisfied count equals the final evaluation's.
3. **Given** a mock-provider run, **When** its records are read, **Then** provider calls equal the requests made, tokens are counted as the mock reports them, and the cost is 0 with the label `mock`.

---

### User Story 3 - Completion is checked against state (Priority: P1)

When a run ends, the loop re-reads the draft head and re-evaluates it: the record states whether the stored revision equals the selected one and whether its re-checked satisfied count equals the recorded one, so completion is a checked state, not only a stop reason (C12-R4).

**Why this priority**: a stop reason alone cannot show that the selected song is what the draft holds.

**Independent Test**: For every run, the final state check matches; a planted mismatch (the person edits the draft after the run, and the check is repeated) is reported as `mismatch`.

**Acceptance Scenarios**:

1. **Given** a completed run, **When** the final state check runs, **Then** the draft head's revision equals the selected revision and the re-checked satisfied count equals the recorded one (`state_check` = `ok`).
2. **Given** a draft changed after the run, **When** the state check is repeated, **Then** it reports `mismatch` with both revisions.

### Edge Cases

- A run that ends before any iteration (plan refused, plan malformed, not admitted) has exactly one anytime record (iteration 0) or none when nothing was realised; the state check is `not_applicable` when nothing was staged.
- Evaluation budget smaller than 1 is refused as an invalid option.
- Patience counts only iterations that ran (a lock-refused iteration counts as an iteration without improvement).
- Cancellation is read only between iterations; an iteration in progress finishes its checks and is recorded.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The stop rules MUST be checked before every repair iteration in the fixed order satisfied, budget (requests, seconds, cost, evaluations), patience, max_iterations, cancelled; the first rule that holds ends the run and its name is the run outcome. `budget_requests` applies only to runs that still ask the provider for repairs (an offline run is never stopped by the request limit); `budget_cost` holds when the counted cost exceeds the limit.
- **FR-002**: Defaults MUST be: target reached, patience 2 with margin 0.01, 8 iterations, the session's request, time and cost limits, no evaluation budget; they are frozen before E29.
- **FR-003**: The patience objective MUST be lexicographic: satisfied hard checks (more is better), then guard violations (fewer is better), then the R6-010 Chebyshev (worst-shortfall) score of the hard checks (lower is better, an improvement needs at least margin m); a tie is no improvement.
- **FR-004**: One evaluation MUST be one full realise-and-check of a song; provider calls and tokens are counted separately; mock and replay calls cost 0 USD and are labelled.
- **FR-005**: Every iteration (0 included) MUST append one anytime record: iteration, evaluations, provider calls, input and output tokens, cost (0 for mock), elapsed seconds on the session clock, best-so-far satisfied count, hard total, per-family satisfied/total, best-so-far revision and the objective values.
- **FR-006**: The best-so-far curve MUST be monotone non-decreasing in satisfied count and its last point MUST equal the selected revision.
- **FR-007**: A completed run MUST re-read the draft head and re-check it, recording `state_check` (`ok`, `mismatch`, `not_applicable`) with the revisions and satisfied counts.
- **FR-008**: Invalid rule settings (patience < 1, margin < 0 or not finite, iterations outside 1..64, evaluation budget < 1) MUST be refused before the run with `orch.auto.loop.options`.
- **FR-009**: The rules and records MUST be offline and deterministic (the only clock is the session clock), part of the Qt-free core, and hold no credentials or transcripts.

### Key Entities

- **Stop rules**: order, patience, margin, max iterations, evaluation budget, session limits, cancellation flag.
- **Anytime record**: iteration, compute counters, best-so-far quality, per-family satisfaction, objective, revision.
- **State check**: status, selected revision, stored revision, recorded and re-checked satisfied counts.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: Each of the 8 rules (satisfied, budget_requests, budget_seconds, budget_cost, budget_evaluations, patience, max_iterations, cancelled) stops a scripted run at the predicted iteration with its name (8/8).
- **SC-002**: In 100% of test runs the best-so-far curve is non-decreasing and its last point equals the selected revision.
- **SC-003**: In 100% of completed test runs the state check is `ok`; the planted change is reported `mismatch` (1/1).
- **SC-004**: Two runs with the same inputs give identical anytime records.

## Assumptions

- The rules plug into the MG-758 stop-policy interface; the loop's own fallback ("nothing fails" -> `satisfied`) stays for other policies.
- Wall time comes from the autonomous session's injected clock (elapsed seconds since the person's start), so tests are deterministic.
- Cost for the mock is 0; real providers are out of scope (no provider call in Round 6).
