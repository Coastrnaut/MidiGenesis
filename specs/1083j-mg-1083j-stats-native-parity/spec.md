# Feature Specification: Native parity coverage for more stats methods

**Feature Branch**: `round8/mg-1083j-stats-parity` (slice j of MG-1083; spec folder `specs/1083j-mg-1083j-stats-native-parity`)

**Created**: 2026-12-10

**Status**: Draft

**Input**: MG-1083j (Round 8, slice j of MG-1083; id allotted by the lead under cycle-time rule 7, 2026-12-10,
reversible). MG-1083e found that governance.r6_stats_parity_native covers 10 of the 64 stats.py functions the
tests/r6/stats tests call (record: `tests/governance/r8/stats_oracle_coverage.tsv`). Goal: extend the native three-way
parity (product `studio stats`, stats.py through the test_stats_parity builders, and the independent oracle
`mg_oracle_stats_methods`) so more of the 54 uncovered functions are compared, ordered by use: the research rulings in
the oracle PROTOCOL.md (spearman, mann_whitney_auc, cluster_mean_t "oracle now"; cohen_kappa "before first primary
use") and the effect rows the paper and the RC1 entries report (McNemar odds ratio, unpaired risk difference, design
effect, effective n). stats.py stays the oracle; nothing is removed; product statistics are not changed.

## Clarifications

### Session 2026-12-10

Autonomous run: each answer is a documented reversible default (no blocking questions).

- Q: Which repository files may the oracle author read so the new methods stay independent? → A: The cited
  literature (from the author's knowledge, as for MG-1047/1048), the MG-721 reference files' argument names and
  values, the `studio stats` command contracts (specs/900, 901, 903) and the product's JSON result shape seen by running
  the command; never the bodies of scripts/experiments/stats.py or src/analysis; PROTOCOL.md records what was read.
- Q: How are undefined or infinite results compared? → A: The product and stats.py write them as JSON null; the oracle
  returns a null field with a reason; null agrees only with null, and no planted value is placed on a null field.
- Q: Which definitions does each new method use? → A: Spearman: Pearson correlation of mid-ranks (pairs of equal
  length; constant side undefined). Mann-Whitney AUC: share of (high, low) pairs with high > low, ties one half. Cliff's
  delta: (#high > low - #high < low) / (n m). Cluster mean t: one-sample t on the cluster means against mu, df k - 1,
  Student t tails through the regularized incomplete beta. Cohen's kappa: (po - pe) / (1 - pe) over the joint category
  set. McNemar odds ratio: b / c with the Clopper-Pearson interval of b of b + c mapped by p / (1 - p) (conditional
  exact). Unpaired risk difference: Newcombe 1998 (Stat Med 17:873-890) method 10, Wilson score limits of each arm.
  Design effect: 1 + (m - 1) icc (Kish 1965); effective n: units / design effect.
- Q: What if the 4-5 hour time box is reached before every method is done? → A: Methods are done in FR-001 order; any
  not reached move to the remaining list in the evidence file with an estimate, and the SC counts are reported as
  reached.
- Q: Where do the findings and the remaining list live? → A: `specs/1083j-mg-1083j-stats-native-parity/evidence/findings.md`
  (with the parity run's per-group logs), plus `parity/divergences.json` entries for any disagreement.

## User Scenarios & Testing *(mandatory)*

The users are the research reviewer, who rules on statistical disagreements and decides when stats.py can retire, and
the engineering lead, who needs the native parity to reach every method before the stats oracle tests can leave Python.

### User Story 1 - Independent oracle methods for the most-used statistics (Priority: P1)

The research reviewer finds, for each newly covered statistic, an oracle method written from the cited literature (not
from stats.py or the product sources), its hand-worked golden cases with the working shown, one planted wrong golden
that the contract rejects, refusal cases for invalid input, and a tolerance class per field declared before the first
run.

**Why this priority**: the parity comparison is only as good as the independent leg; a method without goldens would
compare the product with itself.

**Independent Test**: the oracle contract test lists the new method ids, passes every new golden, rejects every new
planted golden naming its case and field, and refuses every new invalid case naming its field.

**Acceptance Scenarios**:

1. **Given** a new method, **When** the contract runs, **Then** each of its goldens passes within its declared
   tolerance and its planted golden fails naming the planted case and field.
2. **Given** an invalid input (empty sample, mismatched lengths, negative count), **When** the oracle is called,
   **Then** it exits with the refusal code naming the field.
3. **Given** the PROTOCOL.md method table, **When** the reviewer reads it, **Then** each new method has its algorithm,
   citation and R2 case, and the "Not in the oracle" rows of the newly covered product functions name the method.

### User Story 2 - Three-way parity rows for the new methods (Priority: P1)

The lead runs governance.r6_stats_parity_native and sees the new methods compared product against oracle, stats.py
against oracle and product against stats.py, on the MG-721 reference inputs and synthetic edge inputs, with one planted
product value per new group or method family caught.

**Why this priority**: this is the coverage the CLAUDE.md retirement condition counts.

**Independent Test**: the parity run reports the new rows and values with 0 unexplained disagreements, every planted
product value caught, and the coverage check reports the higher covered count.

**Acceptance Scenarios**:

1. **Given** the extended parity cases, **When** the native parity test runs on the pinned CPython, **Then** every new
   row agrees on every field within its tolerance or is listed as a known divergence with a proposed class.
2. **Given** a planted product value in a new row, **When** the run compares it, **Then** product-vs-native and
   product-vs-Python both flag it.
3. **Given** the coverage record, **When** governance.r8_stats_oracle_coverage runs, **Then** each newly covered
   function names a parity method present in the cases and the covered count rises from 10.

### User Story 3 - Findings and remaining work recorded for research (Priority: P2)

The research reviewer reads one evidence file listing every disagreement found (method, input, product, stats.py and
oracle values, tolerance, proposed class) and every function still uncovered with the reason and an effort estimate.

**Why this priority**: findings are research's to rule on; nothing is fixed silently.

**Independent Test**: the evidence file lists each divergence entry of parity/divergences.json added by this feature and
each "-" row of the coverage record with an estimate.

**Acceptance Scenarios**:

1. **Given** a disagreement, **When** it is found, **Then** it is recorded with the proposed class (product defect,
   oracle defect, spec ambiguity) and no tolerance, golden or stats.py value is changed to hide it.
2. **Given** the remaining uncovered functions, **When** the reviewer reads the evidence, **Then** each has a reason
   (no product command, research ruling "no oracle", planning helper, plumbing) and an hour estimate.

### Edge Cases

- Spearman or Kendall input with a constant side: the correlation is undefined; oracle and product must both report
  null (not 0).
- AUC and Cliff's delta with ties between the groups: ties count one half; an empty group is undefined.
- McNemar odds ratio with c = 0 (infinite estimate and upper bound) or b = c = 0 (undefined): the JSON form is null on
  both sides.
- Unpaired risk difference with an empty arm: undefined; with k = 0 or k = n the Wilson limits are exact 0 or 1.
- Cluster mean t with one cluster or zero spread: undefined t and p.
- Cohen's kappa with one category in both raters (expected agreement 1): undefined.
- Python leg Not Run (unpinned CPython): reported Not Run, never passed.
- Undefined or infinite values: JSON null on the product and stats.py legs, a null field with a reason on the oracle
  leg; null agrees only with null.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The independent oracle MUST gain the methods `spearman`, `mann_whitney_auc`, `cliffs_delta`,
  `cluster_mean_t`, `cohen_kappa`, `mcnemar_odds_ratio`, `newcombe_unpaired_score`, `design_effect` and `effective_n`,
  each written from its cited source without reading stats.py or the product statistics sources, sharing no code with
  the product.
- **FR-002**: Each new method MUST have hand-worked golden cases (at least one ordinary and one edge case), one planted
  golden with exactly one changed field, and at least one refusal case; the contract's method count and manifest MUST be
  updated.
- **FR-003**: Each golden and parity field MUST carry a tolerance class declared before the method's first run:
  `exact` for counts, `rel:1e-12` for closed forms, `rel:1e-10` for p values from the regularized incomplete beta
  (Student t); no tolerance is widened after a failure.
- **FR-004**: The parity cases MUST gain rows for each new method on every MG-721 reference case of `spearman`,
  `mann_whitney_auc`, `cluster_mean_t` and `cohen_kappa` and on synthetic edge inputs, mapping product result paths to
  oracle fields, through the existing `studio stats association`, `proportion` and `power` calls.
- **FR-005**: Each new parity group (`power`) MUST have one planted product value, and the existing planted rows MUST
  still be caught; the parity driver's evidence logs MUST include the new group.
- **FR-006**: Every disagreement MUST be recorded in `parity/divergences.json` with id, row, field, observed values and
  proposed class, and in the feature's evidence file; stats.py, its reference files, its expected values and the product
  statistics MUST NOT change.
- **FR-007**: The coverage record MUST name the covering parity method for each newly covered stats.py function, with a
  note where only part of the function is compared (for example the estimate only). Newly covered rows:
  `auc_mann_whitney` (mann_whitney_auc), `cliffs_delta` (cliffs_delta), `spearman_row` (spearman, estimate only),
  `mcnemar_odds_ratio` (mcnemar_odds_ratio), `risk_difference` (newcombe_unpaired_score), `design_effect` and
  `effective_n` (same names). `cluster_mean_t` and `cohen_kappa` are not called by the slice-e tests, so they count in
  PROTOCOL.md and the parity run but not in the coverage record.
- **FR-008**: PROTOCOL.md MUST list each new method (algorithm, citation, R2 case) and update the "Not in the oracle"
  rows of the newly covered product functions and the MG-721 ids ruled "oracle now".
- **FR-009**: The evidence file MUST list each still-uncovered function with its reason and an hour estimate.

### Key Entities

- **Oracle method**: id, algorithm, citation, result fields, refusals, tolerance per field.
- **Parity row**: group, method, name, oracle arguments, product path and tolerance per field.
- **Divergence**: id, row, field, observed values, proposed class, status.
- **Coverage row**: stats.py function, calling tests, covering parity method, note.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: The coverage record reports at least 17 of 64 functions covered (from 10).
- **SC-002**: The oracle contract passes with 26 methods, every new golden passing and every new planted golden and
  refusal caught.
- **SC-003**: The native parity run passes with 0 unexplained disagreements and every planted product value caught,
  including at least one per new method family.
- **SC-004**: 100% of the still-uncovered functions have a reason and an estimate in the evidence file.

## Assumptions

- The product already exposes the new statistics through `studio stats association` (spearman, auc, cliff,
  cluster_mean_t, kappa), `proportion` (odds_ratio, independent risk_difference) and `power` (design_effect,
  effective_n); no product command is added.
- Bootstrap intervals (spearman row interval, known groups) are compared on the estimate only, as for the existing
  bootstrap rows (research R10: the product exports no resample indices).
- Kendall tau-b stays uncovered (research ruling "no oracle"); the sizing half-width helpers, TOST and the permutation
  test are left as remaining work with estimates if the time box (about 4-5 hours) is reached.
- Ids and bindings are the lead's (round8/integ); this branch does not touch main's ledger.
