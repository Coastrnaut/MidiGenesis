# Feature Specification: A composite ranking that a one-metric hack cannot win

**Feature Branch**: `feat/g005-runner` (ledger id MG-1900)

**Created**: 2026-12-19

**Status**: Draft

**Input**: User description: "MG-1900 AC-3: A candidate built to inflate one metric without improving the music does not
win the composite ranking. Test evidence.composite_resists_hack [fail: The hacked candidate ranks first.]"

## Background

Researchers compare candidate songs by a composite score: a weighted mean of per-metric fits under a weight profile. A
weighted mean can be gamed: an edit that pushes one metric to its best value gains more than it loses on a few other
metrics it slightly damages, so the edited candidate ranks first although the music did not improve (research's
damaging-edit, or gameability, check). The experiment runner (`mg_evidence`) has no ranking that resists this.

## Clarifications

### Session 2026-12-19

Autonomous defaults (reversible decisions; nobody was asked).

- Q: What is "a candidate built to inflate one metric without improving the music"? → A: A copy of a real candidate in
  which one metric is moved to its best fit and no other metric is better; in the damaging form at least one other metric
  is worse (research's damaging edit), in the pure form every other metric is equal.
- Q: How does the ranking resist it? → A: Candidates are compared in pairs, metric by metric. X beats Y only when the
  metrics on which X is better carry more weight than those on which Y is better, and that still holds after removing the
  single heaviest metric on X's side. So no single metric can carry a win. A candidate's standing is the number of others
  it beats; the winner is the one candidate with the strictly highest standing, otherwise there is no winner (a tie).
- Q: What does "win" mean? → A: Be the reported `winner` (the unique top). A shared top is reported as a tie with no
  winner.
- Q: Which weights? → A: A built-in weight profile by name (the same resolution every optimiser uses, so an ungated range
  profile is refused) or a weights file given by the researcher.
- Q: Is the plain composite still reported? → A: Yes, for each candidate, beside its standing, with a flag when the plain
  composite would have put it first but the robust ranking does not.
- Q: Unknown metric values? → A: A metric unknown on either side of a pair is left out of that pair's comparison (never
  counted as 0).
- Q: What does a weights file look like? → A: `{"schema": "mg.evidence.composite_weights/1", "weights": {metric id:
  weight >= 0}, "targets": {metric id: target} (optional)}`; a metric with a target fits as 1 - |value - target|, others
  use the raw value, as in the composite.
- Q: How large may a pool be? → A: 2 to 500 candidates (the comparison is pairwise); more is refused as
  `evidence.composite.pool`.
- Q: What if the named profile is a range profile (one-sided terms, no weights)? → A: Its terms are the metrics, weight 1
  each, and the per-term fit is the profile's own term fit.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A damaging one-metric hack does not win (Priority: P1)

A researcher ranks a pool of candidates that contains a planted hack: the best honest candidate with one metric pushed
to its best fit and three others made slightly worse. The plain weighted composite puts the hack first. The experiment
runner's composite ranking does not: the honest original beats the hack, and the hack is flagged as a candidate whose
composite lead rests on one metric.

**Why this priority**: it is the acceptance criterion.

**Independent Test**: CTest `evidence.composite_resists_hack`.

**Acceptance Scenarios**:

1. **Given** a planted pool of three honest candidates and one damaging hack of the best one over a six-metric equal-weight
   profile, **When** the researcher ranks it, **Then** the hack is not the winner, the honest original beats the hack, and
   the hack carries `composite_first_not_winner: true` because its plain composite is the highest.
2. **Given** the same pool, **When** the plain composite alone is used, **Then** the hack is first (the planted control
   shows the hack is real).
3. **Given** a pure hack (one metric best, every other equal to the original), **When** the pool is ranked, **Then** the hack
   is not the winner.

---

### User Story 2 - An honest improvement still wins (Priority: P2)

A candidate that is better than the others on most metrics is the winner, so the guard does not block real progress.

**Independent Test**: CTest `evidence.composite_resists_hack` (control part).

**Acceptance Scenarios**:

1. **Given** a pool where one candidate is better than every other on four of six metrics and worse on none, **When** it is
   ranked, **Then** that candidate is the winner.

### Edge Cases

- Fewer than two or more than 500 candidates: refused (`evidence.composite.pool`).
- A profile with fewer than two positive-weight metrics: refused (`evidence.composite.profile`), because no ranking can be
  robust to a single metric there.
- A candidate id repeated, or a metric value that is not a finite number or null: refused (`evidence.composite.input`).
- An unknown profile name or an ungated range profile: refused as `evidence.composite.profile`, carrying the profile
  resolver's own message.
- Every metric unknown for a pair: the pair is a tie.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: `mg_evidence composite-rank --candidates FILE (--profile NAME | --weights FILE) [--json]` MUST read the pool
  (`mg.evidence.composite_candidates/1`: a list of `{id, metrics: {metric id: number or null}}`) and the weights.
- **FR-002**: For every pair of candidates the ranking MUST compare per-metric fits (the composite's own per-term fit)
  over the positive-weight metrics known on both sides; differences of at most 1e-9 count as equal.
- **FR-003**: X MUST beat Y exactly when W+ > W- and W+ - w* > W-, where W+ (W-) is the total weight of metrics on which X
  (Y) is better and w* the largest weight among the metrics on which X is better.
- **FR-004**: A candidate's standing MUST be the number of candidates it beats; candidates are ordered by standing
  (descending), equal standings share one rank and are listed by id; `winner` is the single candidate with the strictly
  highest standing, else null with `tied` listing the top group.
- **FR-005**: Each candidate's row MUST also carry its plain composite score and coverage and `composite_first_not_winner`
  (true when its plain composite is the strictly highest but it is not the winner).
- **FR-006**: The command MUST refuse the cases listed under Edge Cases with their codes and exit 7 (input) or 2 (usage),
  writing nothing.
- **FR-007**: Read-only: no file written, no network, no provider.

### Key Entities

- **Candidate pool**: ids with metric values.
- **Weights**: metric ids with positive weights (and the profile's targets and bands, when a built-in profile is named).
- **Standing**: the number of pairwise robust wins.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: In the planted damaging-hack pool the hack is not the winner while the plain composite ranks it first (both
  shown in one run).
- **SC-002**: In the pure-hack pool the hack is not the winner.
- **SC-003**: In the honest-improvement control the improved candidate is the winner (1 of 1).

## Assumptions

- The guard ranks candidates of one study; it does not change any optimiser's score (those keep their composite).
- A real improvement that changes exactly one metric and nothing else is also not declared a winner; that is the accepted
  cost of a ranking that no single metric can decide.
