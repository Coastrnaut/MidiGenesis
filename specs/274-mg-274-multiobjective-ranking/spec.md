# Feature Specification: MG-274 Multiobjective ranking

**Feature Branch**: `worktree-agent-ace89066549200fa2` (spec directory `274-mg-274-multiobjective-ranking`)

**Created**: 2026-11-30

**Status**: Draft

**Input**: User description: "MG-274 Multiobjective ranking: Implement Pareto front, diversity archive, normalized metrics and preference-aware scoring. Define prioritized user stories, non-goals, constraints, error paths, and measurable acceptance: Synthetic dominance oracle and unknown metric handling. Use existing MidiGenesis code and preserve historical gates."

## Clarifications

### Session 2026-11-30

Autonomous run: documented reversible defaults, not owner approvals. No genuine blocker (read-only, offline, Qt-free; no human data).

- Q: How is each objective put on the common scale? → A: From the metric's normalized value v (0..1): more -> v; less -> 1 - v; target band [low, high] -> 1 inside, else max(0, 1 - d / max(0.1, high - low)) with d the distance to the nearest edge (same fit as MG-273). Unknown values (or a candidate without the metric) stay unknown. Higher always means closer to the stated preference, never "better music".
- Q: What exactly is dominance and how are fronts built? → A: a dominates b when, on every objective, a's value >= b's value and on at least one objective a's value > b's value (Pareto dominance as in Deb et al. 2002, register S111). Default policy `incomparable`: if either candidate has any unknown objective, neither dominates the other. Policy `pessimistic`: an unknown value counts as -1 (below every known value; two unknowns are equal). Front 0 = candidates dominated by no one; front k+1 = candidates dominated only by candidates of fronts <= k (repeated non-dominated sorting).
- Q: How are crowding, preference score and order defined? → A: Crowding per front (Deb et al. 2002): for each objective, members with a known value are sorted by it; the first and last get infinity, inner members add (next - previous) on the 0..1 scale; members with no known objective get 0. Preference score = sum(w x value) / sum(w) over known objectives with w > 0 (none when no weighted objective is known); known-weight share = sum(w known) / sum(w). Order: front ascending, preference score descending (none last), crowding descending, id ascending. Default weight 1.
- Q: How does the diversity archive select? → A: Walk the ranked list; skip candidates without any known objective; accept a candidate when its distance to every archived candidate is >= minimum distance, distance = root-mean-square difference over objectives known for both (pairs with no common known objective count as distance 1); stop at archive size. Defaults: size 5, minimum distance 0.05.
- Q: Which errors exist and how is the oracle shown? → A: `ranking.no_objectives`, `ranking.unknown_metric` (objective metric not registered), `ranking.bad_options` (duplicate objective metric, duplicate candidate id, weight negative or not finite, band outside 0 <= low <= high <= 1, archive size 0, minimum distance negative). Oracle: a deterministic generator of 240 synthetic candidates over 3 objectives (values on a 0.1 grid so ties occur, about 10% unknown) is ranked under both policies; an independent stdlib script recomputes dominance by brute force and the fronts by definition and must report 0 mismatches; a hand-built fixture with known fronts is also tested.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Pareto front of candidates (Priority: P1)

A producer comparing generated candidates wants to see which candidates are not beaten on every chosen
objective by another candidate, instead of a single weighted number that hides trade-offs. Objectives are chosen
metrics, each with a stated direction (more, less, or inside a target band), all on a common 0..1 scale.

**Why this priority**: A single score rewards whatever the weights favour and silently trades one property for
another. Non-dominated fronts show the trade-offs and never drop a candidate that is best at something.

**Independent Test**: on synthetic objective vectors with a known dominance structure, the reported fronts equal
the fronts computed by an independent brute-force oracle from the definition of dominance.

**Acceptance Scenarios**:

1. **Given** candidates and objectives, **When** ranked, **Then** every candidate is assigned to exactly one front, front 0 holds exactly the non-dominated candidates, and every candidate of front k+1 is dominated by at least one candidate of front k.
2. **Given** a "less is preferred" objective or a target band, **When** ranked, **Then** the objective values are mapped to the common scale so that higher always means "closer to the stated preference".
3. **Given** identical inputs, **Then** the ranking is identical.

---

### User Story 2 - Unknown metric handling (Priority: P1)

A reviewer must be sure that a metric the product could not compute (too little material) is never treated as
the worst or best possible value by accident. Candidates with unknown objective values are compared only where it
is honest to do so, and every unknown is listed.

**Acceptance Scenarios**:

1. **Given** a candidate with an unknown objective, **When** ranked with the default policy, **Then** it neither dominates nor is dominated by any other candidate, and its unknown objectives are listed.
2. **Given** the alternative pessimistic policy chosen explicitly, **Then** unknown values rank below every known value, and this choice is visible in the result.
3. **Given** an objective naming a metric that is not registered, **Then** ranking is refused with an explicit error.

---

### User Story 3 - Preference-aware score (Priority: P1)

A producer who cares more about some objectives wants an ordering inside each front that reflects their weights,
without a weight ever lifting a dominated candidate above one that dominates it.

**Acceptance Scenarios**:

1. **Given** weights, **Then** each candidate has a preference score (weighted mean of its known objective values) and the share of weight that was actually known.
2. **Given** any weights, **Then** no candidate is ranked above a candidate that dominates it.
3. **Given** negative or non-finite weights, **Then** ranking is refused with an explicit error.

---

### User Story 4 - Diversity archive (Priority: P2)

A producer auditioning a short list wants a few candidates that are good and different from each other, not the
five nearly identical best ones.

**Acceptance Scenarios**:

1. **Given** an archive size and a minimum distance, **Then** the archive holds at most that many candidates, taken in rank order, each at least the minimum distance (on the common objective scale) from every other archived candidate.
2. **Given** two candidates with identical objective values, **Then** at most one of them enters the archive.

### Edge Cases

- No candidates: empty result, no error.
- A single candidate: front 0, no dominance.
- All objectives unknown for a candidate: it has no preference score and is not archived.
- Duplicate candidate ids or duplicate objectives are refused.
- Target bands must satisfy 0 <= low <= high <= 1.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Rank candidates by non-dominated fronts over chosen objectives on the common 0..1 scale (more, less, target band).
- **FR-002**: Default unknown policy: a pair with an unknown objective on either side is incomparable; optional pessimistic policy places unknowns below all known values; unknown objectives are listed per candidate.
- **FR-003**: Provide a crowding measure inside each front and a preference score with known-weight share; order = front, then preference score, then crowding, then id.
- **FR-004**: Provide a diversity archive with a size limit and a minimum distance.
- **FR-005**: Objective bands can be taken from the MG-273 calibrated targets of a style.
- **FR-006**: Refuse no objectives, unregistered metrics, duplicate objectives or candidate ids, invalid weights, invalid bands and a zero archive size with explicit errors.
- **FR-007**: An independent oracle recomputes dominance and fronts on synthetic vectors with 0 mismatches.
- **FR-009**: Scale mapping, dominance, policies, crowding, preference score, order, archive, defaults and error codes exactly as in Clarifications.
- **FR-008**: Existing scoring (composite score, weight profiles, MG-115 dashboard ranking), metric values and the registry are unchanged.

### Key Entities

- **Objective**: metric, direction (more, less, target band), weight.
- **Ranked candidate**: id, front, objective values, unknown objectives, crowding, preference score, known-weight share, rank.
- **Ranking result**: ranked candidates, fronts, archive, policy used.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: Fronts equal the brute-force oracle on at least 200 synthetic candidates with unknowns (0 mismatches) under both policies.
- **SC-002**: 0 cases where a candidate is ranked above a candidate that dominates it, for any tested weights.
- **SC-003**: 100% of unknown objective values are listed; none is silently scored as 0.
- **SC-004**: Archive size and minimum distance constraints hold on all fixtures.
- **SC-005**: Baseline, registry count and existing tests unchanged.

## Assumptions

- Objective values are estimates of measurable properties; a front is a set of trade-offs, not a quality verdict.
- Non-goals: no automatic selection or modification of candidates, no learned preference model, no human ratings.
- Read-only, deterministic, offline; no new dependency.
