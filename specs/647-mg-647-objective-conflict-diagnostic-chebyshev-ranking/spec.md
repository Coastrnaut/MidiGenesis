# Feature Specification: Objective-conflict diagnostic, Chebyshev ranking and unknown policy

**Feature Branch**: `feat/mg-647-objective-conflict`

**Created**: 2026-12-04

**Status**: Draft

**Input**: User description: "MG-647 (R6-010), preamble S1. Objective-conflict diagnostic, Chebyshev ranking and unknown policy. Why: theme T12 (Selection and metric honesty); informs paper reasons C14-R1, C14-R2, C14-R4 (inventory.md; moves no claim reason). Who: people and agents using the MidiGenesis CLI and MCP tools, and experiment runners. What must be true when done: selection states whether its objectives conflict and how unknowns were handled (C14). Acceptance scenarios: known pools give expected tau and fronts; all rankers use one unknown policy; missingness rate printed. Failure that must be detectable: two rankers disagree on unknown handling, or the diagnostic is absent from the report."

## Context

MidiGenesis selects among candidate songs or parts by ranking them over several measured objectives (for example pitch range, syncopation, polyphony). Today it offers Pareto-front ranking with a weighted preference score inside a front. Two honesty gaps exist (theme T12, paper claim C14):

1. A selection never says whether its objectives actually pull against each other. When objectives agree, the Pareto front collapses to a few candidates and "multiobjective" selection is effectively single-objective; when they conflict, the front is large and the choice among trade-offs matters. People and experiment runners cannot tell which case they are in.
2. Unknown objective values (a metric that could not be computed for a candidate) are handled differently by different parts of the selection: Pareto comparison treats them as incomparable while the preference score silently averages only the known ones. Nothing reports how many values were unknown.

This feature adds, for every selection, a conflict diagnostic (pairwise rank agreement between objectives over the pool, front size, missingness), two further selectable rankers (Chebyshev scalarisation and a weight sweep), and one documented unknown policy that every ranker applies. It is a library capability of the Qt-free core; exposing it as a studio command is a later feature (R6-011, `studio lab rank`). The research question it serves is experiment E11; the default ranker stays unchanged until E11 reports.

## Clarifications

### Session 2026-12-04

- Q: Which unknown policy? → A: Exclude from the objective and count, never impute zero; ranking reports n per objective.
- Q: Default ranker? → A: Unchanged until E11 reports.
- Q: Does this feature contact a provider or change offline behaviour? → A: No. Offline only, zero outbound connections, 0 USD.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Selection reports whether its objectives conflict (Priority: P1)

An experiment runner or agent ranks a pool of candidates over two or more objectives and receives, alongside the ranking, a diagnostic: for every pair of objectives the Kendall rank correlation (tau) over the candidates where both are known, with the number of candidates used, whether the pair conflicts, and the size of the first Pareto front.

**Why this priority**: Without the diagnostic a reader cannot judge whether a multiobjective selection was meaningful (C14); it is the core of the feature.

**Independent Test**: Rank synthetic pools whose tau and front size are known by construction and compare the reported values (test `core.r6_objective_conflict`).

**Acceptance Scenarios**:

1. **Given** a pool of 10 candidates whose two objectives are identical orderings, **When** the pool is ranked, **Then** the diagnostic reports tau = 1 for the pair, the pair is not conflicting, and the first front has size 1.
2. **Given** a pool of 10 candidates whose second objective is the exact reverse order of the first, **When** the pool is ranked, **Then** the diagnostic reports tau = -1, the pair is conflicting, and the first front has size 10 (every candidate is a trade-off).
3. **Given** a pool with a hand-computed tau-b including ties (5 candidates with values x = (0.1,0.2,0.2,0.3,0.4) and y = (0.1,0.3,0.2,0.5,0.4): 8 concordant, 1 discordant, 1 pair tied in x only, tau-b = 7 / sqrt(90)), **When** the pool is ranked, **Then** the reported tau equals the hand-computed value within 1e-12 and n equals 5.
4. **Given** a pool where a pair of objectives has fewer than 2 candidates known on both, or one objective constant over the pool, **When** the pool is ranked, **Then** the pair's tau is reported as not estimable (absent value, with the reason) rather than as 0, and the pair is not marked conflicting.
5. **Given** three objectives, **When** the pool is ranked, **Then** the diagnostic lists exactly 3 pairs in a fixed order (objective index ascending) and the report always contains the diagnostic, whichever ranker was chosen.

---

### User Story 2 - One unknown policy for every ranker, with missingness reported (Priority: P1)

Whichever ranker a person or agent picks (Pareto, composite score, Chebyshev or weight sweep), unknown objective values are handled by the same documented policy: an unknown value is excluded from that objective and counted, never imputed as zero. The report states the policy, the number of known values per objective and the missingness rate per objective and overall.

**Why this priority**: The detectable failure of this feature is two rankers disagreeing on unknowns; equal priority with Story 1.

**Independent Test**: Rank synthetic pools with a known count of unknown values under every ranker and check the counts, the rates and that no ranker treated an unknown as zero (test `core.r6_unknown_policy`).

**Acceptance Scenarios**:

1. **Given** a pool of 20 candidates over 2 objectives with exactly 3 unknown values in the first objective and 1 in the second, **When** the pool is ranked with each of the four rankers, **Then** every report states the same policy name (`incomparable`, rule `exclude`), n known = 17 and 19, missingness rates 0.15 and 0.05, and overall rate 0.1.
2. **Given** a candidate whose only known objective is high and whose other objective is unknown, **When** it is ranked by each ranker, **Then** no ranker scores the unknown as 0 (its composite score equals its known value, its Chebyshev score uses only the known objective) and the candidate lists the unknown objective.
3. **Given** the same pool, **When** the per-objective resolved values used by each ranker are compared, **Then** they are identical across all four rankers (one policy function decides them).
4. **Given** a candidate with every objective unknown, **When** it is ranked by a scalarising ranker (composite, Chebyshev, sweep), **Then** it has no score and is ordered after every scored candidate.
5. **Given** the explicitly selected legacy pessimistic variant, **When** the pool is ranked with each ranker, **Then** every ranker applies that same variant (an unknown sits below every known value) and the report names it; it is never the default.

---

### User Story 3 - Chebyshev and weight-sweep rankers are selectable (Priority: P2)

An experiment runner chooses the ranker by name: `pareto` (the existing default order), `composite` (weighted mean of resolved objective values), `chebyshev` (weighted worst shortfall from the ideal point, lower is better) or `sweep` (Chebyshev repeated over an evenly spaced grid of weight vectors, ordered by how often a candidate is best and then by mean rank).

**Why this priority**: Needed by E11 to compare rankers, but only useful once Stories 1 and 2 make the comparison honest.

**Independent Test**: Rank hand-checkable pools and compare scores and orders (test `core.r6_chebyshev`).

**Acceptance Scenarios**:

1. **Given** candidates A = (0.9, 0.2), B = (0.6, 0.6) and C = (0.2, 0.9) with equal weights, **When** ranked by `chebyshev`, **Then** the scores are 0.4, 0.2 and 0.4 (weights normalised to sum 1: max of 0.5 x shortfall), B ranks first, and A precedes C by the documented tie-break (id ascending).
2. **Given** weights (3, 1) on the same pool, **When** ranked by `chebyshev`, **Then** A's score is max(0.75 x 0.1, 0.25 x 0.8) = 0.2 and the order follows the scores.
3. **Given** 3 objectives and a sweep grid of 4 steps, **When** ranked by `sweep`, **Then** exactly 15 weight vectors are evaluated, each summing to 1, the report lists the count, and a candidate strictly better than every other on every objective wins all 15.
4. **Given** an unknown ranker name or a Chebyshev request where every weight is 0, **When** ranking is requested, **Then** it is refused with the error `ranking.bad_options` naming the problem and no ranking is returned.
5. **Given** no ranker named, **When** ranking is requested, **Then** the existing default Pareto order is produced unchanged (same order as before this feature for the same input).

### Edge Cases

- Empty pool: the ranking is empty, the diagnostic lists every pair as not estimable (n = 0), front size 0, missingness rates 0 with n = 0 stated.
- Single objective: no pairs; the diagnostic states 0 pairs and still reports front size and missingness.
- All values tied in one objective: tau for its pairs is not estimable (reason `constant`).
- Pair known on fewer than 2 common candidates: not estimable (reason `too_few`).
- Weight 0 on an objective: excluded from the composite and Chebyshev scores, but still counted in missingness and conflict; the sweep ignores the objective weights (its grid weights replace them, FR-009), so a grid component of 0 is what excludes an objective there.
- Sweep grid too large (more than 10000 weight vectors): refused with `ranking.bad_options`.
- Sweep steps of 0: refused with `ranking.bad_options`.

## Terms

- **Resolved value**: the value a ranker uses for one objective of one candidate after the unknown policy is applied (absent under the exclude rule when the metric is unknown).
- **Exclude rule**: the default unknown policy: an unknown value is left out of its objective and counted, never imputed.
- **Pareto front / first front**: the candidates not dominated by any other (dominance: at least as good on every objective and better on one, comparing resolved values; a pair with an unresolved value on either side is incomparable).
- **Scalarising ranker**: a ranker that turns resolved values into one score per candidate (`composite`, `chebyshev`, `sweep`).
- **Report**: every ranking output, both the existing ranking report and the new selection report; each carries the diagnostic.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Every ranking report MUST contain a conflict diagnostic, whichever ranker produced the order: per objective pair (lower index first, pairs in ascending order) the Kendall tau-b over the candidates where both objectives have a resolved value (under the default exclude rule: both known), the number n of those candidates, a `conflicting` flag (true exactly when tau is estimable and below 0), and a not-estimable reason (`too_few` when n < 2, `constant` when either objective has no variation over those n candidates) when tau cannot be computed.
- **FR-002**: The diagnostic MUST report the size of the first Pareto front (non-dominated candidates under the active unknown policy) and the pool size.
- **FR-003**: The diagnostic MUST report, per objective, the number of known values, the number of unknown values and the missingness rate (unknown / pool size, 0 for an empty pool), and the overall missingness rate (all unknown values / (pool size x objective count)).
- **FR-004**: There MUST be exactly one unknown policy decision point that maps a candidate's objective value to the value a ranker uses. The default policy follows the exclude rule: an unknown value is left out of that objective (for Pareto comparison a candidate pair with an unknown on either side is incomparable; for scalarising rankers the objective is dropped from that candidate's score; for the conflict diagnostic the candidate is left out of that pair) and is counted, never replaced by 0. Reports name this policy `incomparable` (its existing name, kept for compatibility of existing reports) and state the rule text `exclude`; the name `exclude` is accepted as an alias when a policy is chosen by name.
- **FR-005**: Pareto, composite, Chebyshev and sweep rankers MUST all obtain their per-objective values from that one decision point, so that for the same pool and policy the resolved values are identical across rankers.
- **FR-006**: The legacy `pessimistic` variant (an unknown sits below every known value) MUST remain selectable only explicitly, MUST be applied identically by every ranker when selected, and MUST be named in the report.
- **FR-007**: The ranker MUST be selectable by name: `pareto` (default, existing order), `composite`, `chebyshev`, `sweep`. Any other name is refused with `ranking.bad_options`.
- **FR-008**: The `chebyshev` ranker MUST score each candidate as the maximum over objectives with positive weight and a resolved value of (normalised weight x (1 - value)), where weights are normalised to sum 1 over objectives with positive weight; lower is better; ties break by more resolved objectives first, then id ascending; a candidate with no resolved weighted objective has no score and is ordered last. All weights 0 is refused with `ranking.bad_options`.
- **FR-009**: The `sweep` ranker MUST evaluate the Chebyshev ranking (grid weights replace the objective weights) for every weight vector on the evenly spaced simplex grid with the given number of steps (default 4; vectors whose components are multiples of 1/steps and sum to 1), and order candidates by number of vectors where they rank first (descending), then mean rank (ascending), then id; a candidate's sweep score is its mean rank over all vectors and is absent when it has a Chebyshev score in no vector. Steps of 0 or more than 10000 vectors is refused with `ranking.bad_options`. The report states the number of vectors.
- **FR-010**: The `composite` ranker MUST order by the weighted mean of resolved values (descending; no score last; then id), the same score the Pareto ranker already uses inside a front.
- **FR-011**: The default behaviour MUST be unchanged (the default ranker stays `pareto` until E11 reports): with no ranker named and the default policy, the order, fronts, crowding, preference score and archive equal the pre-feature output for the same input.
- **FR-012**: The report MUST be deterministic: the same input and options produce byte-identical output.
- **FR-013**: All of this MUST live in the Qt-free core, make zero outbound connections, contact no provider (0 USD), read no file input, handle no personal data or credentials (synthetic pools only in tests and evidence), and add no CLI, MCP or Qt change in this feature.

### Key Entities

- **Candidate pool**: the candidates to rank, each with an id and measured metric values (some unknown).
- **Objective**: a metric with a sense (more, less, target band) and a weight.
- **Unknown policy**: the single rule that decides what a ranker sees for an unknown value (`incomparable` default with the exclude rule, `pessimistic` legacy opt-in).
- **Conflict diagnostic**: per-pair tau with n, conflicting flag and not-estimable reason; first-front size; per-objective and overall missingness.
- **Ranker**: `pareto`, `composite`, `chebyshev` or `sweep`, producing an order with per-candidate scores.
- **Selection report**: ranker name, policy name, order, per-candidate resolved values and unknown objectives, diagnostic, and sweep vector count when applicable.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: For every synthetic pool with known structure in the tests (identical order, reversed order, hand-computed ties), the reported tau matches the known value within 1e-12 and the first-front size matches exactly; 100% of the scenarios of Story 1 pass in `core.r6_objective_conflict`.
- **SC-002**: For every pool and each of the four rankers, the resolved per-objective values are identical and no unknown is treated as 0; the reported known counts and missingness rates match the constructed counts exactly; all scenarios of Story 2 pass in `core.r6_unknown_policy`.
- **SC-003**: Chebyshev scores match the hand-computed values within 1e-12, the sweep evaluates exactly C(steps + m - 1, m - 1) vectors, and every refused request returns `ranking.bad_options`; all scenarios of Story 3 pass in `core.r6_chebyshev`.
- **SC-004**: 100% of existing ranking tests and the multiobjective ranking oracle stay green unchanged (default behaviour preserved).
- **SC-005**: A report without the diagnostic, or two rankers that resolve an unknown differently, makes at least one of the three named tests fail.

## Assumptions

- Kendall tau-b (ties corrected) is the rank correlation; pairs are computed over pairwise-complete candidates (both objectives known), which is the same exclude policy as the rankers.
- "Conflicting" means tau below 0 (objectives rank the pool in opposite directions more often than the same); no further threshold is applied, and the raw tau is always reported for readers who want one.
- The diagnostic and rankers are library functions consumed later by the studio lab command (R6-011) and experiment E11; no command-line surface is added here, so no exit codes are added. When R6-011 exposes them, its exit codes come from the one R6-061 table (0 ok, 2 usage, 3 io, 5 validation) with verdicts in result.outcome; library refusals here use only existing error codes.
- Objective values are on the existing common 0..1 scale (more, less, target band), unchanged.
- Offline only, zero outbound connections, 0 USD.

## Out of Scope

- CLI, MCP or GUI exposure (R6-011), changing the default ranker (after E11), Debug builds, paid or local model calls, edits to docs/lab/paper/.
