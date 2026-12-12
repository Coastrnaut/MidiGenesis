# Feature Specification: Native parity coverage, second slice (permutation, McNemar power, known groups, half-widths)

**Feature Branch**: `round8/mg-1083k-stats-parity2` (slice k of MG-1083; spec folder `specs/1083k-mg-1083k-stats-native-parity-2`)

**Created**: 2026-12-10

**Status**: Draft

**Input**: MG-1083k (Round 8, slice k of MG-1083; id allotted by the lead under cycle-time rule 7, 2026-12-10,
reversible). MG-1083j raised the native three-way stats parity (product `studio stats`, stats.py through the
test_stats_parity builders, and the independent oracle `mg_oracle_stats_methods`) to 17 of the 64 stats.py functions
the tests/r6/stats tests call, and listed the remaining functions with reasons and estimates
(`specs/1083j-mg-1083j-stats-native-parity/evidence/findings.md`). This slice takes the next four items of that list,
in order: the exact part of `permutation_test`, `power_mcnemar`, the `known_groups` estimate and the three sizing
half-widths (`wilson_halfwidth`, `newcombe_halfwidth`, `spearman_halfwidth`). Same method as MG-1083j; stats.py stays
the oracle; nothing is removed; product statistics are not changed.

## Clarifications

### Session 2026-12-10

Autonomous run: each answer is a documented reversible default (no blocking questions).

- Q: Which repository files may the oracle author read? → A: As MG-1083j: the cited literature (from the author's
  knowledge), the MG-721 reference files' arguments and values, the `studio stats` contracts (specs/899, 901, 903), the
  product's JSON result shape seen by running the command, and `tests/r6/runner/test_stats_parity.py` for its call
  surface; never the bodies of scripts/experiments/stats.py or src/analysis. PROTOCOL.md records what was read.
- Q: Which definitions does each new method use? → A:
  - Permutation test, exact part: the paired sign-flip test (Fisher 1935 §21; Good 2005 ch. 3). With the m non-zero
    differences, every one of the 2^m sign vectors is enumerated; the two-sided p is the share of vectors whose signed
    sum S* has |S*| >= |S_obs|. Zero differences do not change any sum (enumerating them only multiplies both counts by
    a power of two). A sum counts as at least as extreme when |S*| >= |S_obs| - 1e-9 (sum of |d|) (floating sums of
    decimal inputs that are equal in exact arithmetic count as ties). Results: p_two_sided, n (all differences, zeros
    included), nonzero (m), mean (mean of all differences). The oracle refuses more than 20 non-zero differences; the product's
    exact branch is at most 16.
  - McNemar power (exact): n pairs, each discordant in the b direction with probability p_b, in the c direction with
    p_c, concordant otherwise; power = sum over all (B, C) with B + C <= n of the trinomial probability
    n! / (B! C! (n - B - C)!) p_b^B p_c^C (1 - p_b - p_c)^(n - B - C), restricted to the (B, C) where the oracle's own
    exact McNemar p for the alternative (two-sided, greater, less) is <= alpha (Miettinen 1968; Agresti 2013 §11.1).
    At b + c = 0 the exact p is 1 (never rejects at alpha < 1). Defaults alpha 0.05, alternative greater; results
    power and n.
  - Known groups estimate: high and low values pooled over all songs (a song with one empty side still contributes its
    other side); AUC and Cliff's delta of the pooled groups by the MG-1083j pair-count definitions; undefined with an
    empty pooled group. Fields: auc, cliffs_delta, n_units (pooled count of values), n_high, n_low.
  - Wilson half-width: half the width of the Wilson 1927 score interval at the planned proportion p and n:
    z sqrt(p (1 - p) n + z^2 / 4) / (n + z^2), z = 1.959963984540054 unless given.
  - Newcombe half-width: half the width (U - L) / 2 of the Newcombe 1998 method 10 unpaired interval with the Wilson
    limits of each arm evaluated at the planned proportions p1, p2 (not necessarily k / n) and n1, n2, at z (default
    1.959963984540054).
  - Spearman half-width: half the width of tanh(atanh(rho) -/+ z se) with the Bonett and Wright 2000 standard error
    se = sqrt((1 + rho^2 / 2) / (n - 3)), z = Phi^-1(1 - (1 - level) / 2) (level default 0.95, z = 1.959963984540054
    at 0.95); null with a reason for n <= 3 and for |rho| = 1 (infinite Fisher transform).
- Q: How are the new results compared? → A: Tolerance classes declared before the first run and never widened:
  `exact` for counts and for the dyadic permutation p values (count / 2^m), `rel:1e-12` for closed forms and the means,
  `rel:1e-12` for the McNemar power (finite sum of products). Null agrees only with null.
- Q: What if the 4-5 hour time box is reached? → A: Items are done in the order above; any not reached go to the
  remaining list in the evidence file with an estimate, and the SC counts are reported as reached.
- Q: Where do the findings live? → A: `specs/1083k-mg-1083k-stats-native-parity-2/evidence/findings.md` with the
  parity run's per-group logs, plus `parity/divergences.json` entries for any disagreement (PD-01 and PD-02 untouched).
- Q: Which alternative does `power_mcnemar` use when none is given? → A: `greater` (b direction more frequent), the
  default the `studio stats power` design call and test_stats_parity use; the oracle reads `alternative` with that
  default and refuses any other text.
- Q: Do the parity rows include an input where the oracle's definition gives null but the product may give a finite
  value (for example Spearman half-width at |rho| = 1)? → A: Yes, one such row is included on purpose; if the legs
  disagree the field is recorded as a new divergence (PD-03 onward) with a proposed class, never dropped from the cases
  or hidden by a tolerance.
- Q: What input shape does `known_groups_estimate` read? → A: The product's `songs` shape: a list with one
  `[high_values, low_values]` pair per song; non-number entries are refused (the product drops them; such inputs are
  not in the native rows); an empty song list is refused.

## User Scenarios & Testing *(mandatory)*

The users are the research reviewer, who rules on statistical disagreements and decides when stats.py can retire, and
the engineering lead, who needs the native parity to reach every method before the stats oracle tests can leave Python.

### User Story 1 - Independent oracle methods for the next statistics (Priority: P1)

The research reviewer finds, for each newly covered statistic, an oracle method written from the cited literature (not
from stats.py or the product sources), hand-worked golden cases with the working shown, one planted wrong golden that
the contract rejects, refusal cases for invalid input, and a tolerance class per field declared before the first run.

**Why this priority**: the parity comparison is only as good as the independent leg.

**Independent Test**: the oracle contract test lists the 32 method ids, passes every new golden, rejects every new
planted golden naming its case and field, and refuses every new invalid case naming its field.

**Acceptance Scenarios**:

1. **Given** a new method, **When** the contract runs, **Then** each of its goldens passes within its declared
   tolerance and its planted golden fails naming the planted case and field.
2. **Given** an invalid input (more than 20 non-zero differences, p_b + p_c above 1, alpha outside (0, 1), an empty
   song list, a planned proportion outside [0, 1], n below 1), **When** the oracle is called, **Then** it exits with the
   refusal code naming the field.
3. **Given** the PROTOCOL.md method table, **When** the reviewer reads it, **Then** each new method has its algorithm,
   citation and R2 case, and the "Not in the oracle" rows of the newly covered product functions name the method.

### User Story 2 - Three-way parity rows for the new methods (Priority: P1)

The lead runs governance.r6_stats_parity_native and sees the new methods compared product against oracle, stats.py
against oracle and product against stats.py, on the MG-721 reference inputs (the permutation exact-branch case) and
synthetic edge inputs, with one planted product value per new method family caught.

**Why this priority**: this is the coverage the CLAUDE.md retirement condition counts.

**Independent Test**: the parity run reports the new rows with 0 unexplained disagreements, every planted product value
caught, and the coverage check reports 23 of 64 covered.

**Acceptance Scenarios**:

1. **Given** the extended parity cases, **When** the native parity test runs on the pinned CPython, **Then** every new
   row agrees on every field within its tolerance or is listed as a known divergence with a proposed class.
2. **Given** a planted product value in a new row (permutation p, McNemar power, known-groups estimate, a half-width),
   **When** the run compares it, **Then** product-vs-native and product-vs-Python both flag it.
3. **Given** the coverage record, **When** governance.r8_stats_oracle_coverage runs, **Then** each newly covered
   function names a parity method present in the cases and the covered count is 23.

### User Story 3 - Findings and remaining work recorded for research (Priority: P2)

The research reviewer reads one evidence file listing every disagreement found (method, input, product, stats.py and
oracle values, tolerance, proposed class) and every function still uncovered with the reason and an effort estimate.

**Why this priority**: findings are research's to rule on; nothing is fixed silently.

**Independent Test**: the evidence file lists each divergence entry added by this feature and each "-" row of the
coverage record with an estimate.

**Acceptance Scenarios**:

1. **Given** a disagreement, **When** it is found, **Then** it is recorded with the proposed class (product defect,
   oracle defect, spec ambiguity) and no tolerance, golden or stats.py value is changed to hide it.
2. **Given** the remaining uncovered functions, **When** the reviewer reads the evidence, **Then** each has a reason and
   an hour estimate.

### Edge Cases

- Permutation test with no non-zero difference: the only sign vector gives S* = 0 = S_obs, p = 1.
- Permutation test with exact ties in floating sums (for example 0.5 + 1.2 against 1.7): counted as at least as extreme.
- Permutation test above 16 non-zero differences: the product samples; not in the native rows (research R10).
- McNemar power with p_b = p_c = 0: every pair concordant, b + c = 0, power 0 at alpha < 1.
- McNemar power with p_b + p_c = 1: no concordant pairs; the trinomial reduces to a binomial.
- Known groups with an empty pooled group: AUC and Cliff's delta undefined (null on both sides).
- Wilson half-width at p = 0 or 1: z^2 / (2 (n + z^2)).
- Newcombe half-width at p1 = 1, p2 = 0 with z given.
- Spearman half-width at n <= 3 or |rho| = 1: null with a reason on the oracle; a product finite value there is a
  disagreement recorded for research, never hidden.
- Python leg Not Run (unpinned CPython): reported Not Run, never passed.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The independent oracle MUST gain the methods `permutation_test_exact`, `power_mcnemar`,
  `known_groups_estimate`, `wilson_halfwidth`, `newcombe_halfwidth` and `spearman_halfwidth`, each written from its
  cited source (Clarifications) without reading stats.py or the product statistics sources, sharing no code with the
  product.
- **FR-002**: Each new method MUST have hand-worked golden cases (at least one ordinary and one edge case), one planted
  golden with exactly one changed field, and at least one refusal case; the contract's method count (32) and manifest
  MUST be updated.
- **FR-003**: Each golden and parity field MUST carry a tolerance class declared before the method's first run (the
  classes of the Clarifications); no tolerance is widened after a failure.
- **FR-004**: The parity cases MUST gain rows for each new method: the MG-721 `permutation_test` exact-branch case and
  synthetic exact-branch inputs (zeros, floating ties, all zeros, 16 non-zero) through `studio stats paired`; McNemar
  power designs (the test_stats_parity designs of all three alternatives and an edge case) and the three half-width
  designs (test_stats_parity designs plus edge cases) through `studio stats power`; known-groups songs inputs through
  `studio stats association`.
- **FR-005**: Each new method family (permutation in group `paired`, McNemar power and half-widths in group `power`,
  known groups in group `association`) MUST have one planted product value caught, and the existing planted rows MUST
  still be caught.
- **FR-006**: Every disagreement MUST be recorded in `parity/divergences.json` with id, row, field, observed values and
  proposed class, and in the feature's evidence file; stats.py, its reference files, its expected values, the product
  statistics and the entries PD-01 and PD-02 MUST NOT change.
- **FR-007**: The coverage record MUST name the covering parity method for each newly covered stats.py function, with a
  note where only part is compared: `permutation_test` (permutation_test_exact, exact branch only), `power_mcnemar`
  (power_mcnemar), `known_groups` (known_groups_estimate, estimate only), `wilson_halfwidth`, `newcombe_halfwidth`,
  `spearman_halfwidth` (same names).
- **FR-008**: PROTOCOL.md MUST list each new method (algorithm, citation, R2 case), the reading list of this slice, and
  update the "Not in the oracle" rows of permutationTest, powerMcnemar, knownGroups, wilsonHalfwidth,
  newcombeHalfwidth and spearmanHalfwidth; the parity driver's "not in the oracle" message for MG-721
  `permutation_test` MUST state the exact-branch coverage.
- **FR-009**: The evidence file MUST list each still-uncovered function with its reason and an hour estimate.
- **FR-010**: If the pins manifest counts change, it MUST be regenerated through `goldens_update CLASS=pins`.

### Key Entities

- **Oracle method**: id, algorithm, citation, result fields, refusals, tolerance per field.
- **Parity row**: group, method, name, oracle arguments, product path and tolerance per field.
- **Divergence**: id, row, field, observed values, proposed class, status.
- **Coverage row**: stats.py function, calling tests, covering parity method, note.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: The coverage record reports 23 of 64 functions covered (from 17).
- **SC-002**: The oracle contract passes with 32 methods, every new golden passing and every new planted golden and
  refusal caught.
- **SC-003**: The native parity run passes with 0 unexplained disagreements and every planted product value caught,
  including one per new method family (4 new).
- **SC-004**: 100% of the still-uncovered functions have a reason and an estimate in the evidence file.

## Assumptions

- The product already exposes the statistics: `studio stats paired` with `test: permutation` (test_result p_two_sided,
  mean, n), `studio stats power` designs `mcnemar`, `wilson_halfwidth`, `newcombe_halfwidth`, `spearman_halfwidth`
  (row power or value) and `studio stats association` with `songs` (known_groups auc/cliffs_delta estimate, n_units);
  no product command is added.
- The sampled permutation branch, the known-groups interval and the other power functions stay uncovered (no exported
  draws, research R10).
- Ids and bindings are the lead's (round8/integ); this branch does not touch main's ledger.
