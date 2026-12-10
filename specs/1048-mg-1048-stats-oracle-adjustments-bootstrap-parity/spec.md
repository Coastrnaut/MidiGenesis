# Feature Specification: Independent stats oracle, part b: adjustments, bootstrap and parity (MG-1048, F33-b)

**Feature Branch**: `round8/mg-1047-1050-oracles`
**Created**: 2026-12-09
**Status**: Draft
**Input**: Round 8 plan F33-b (plan group G11): extend MG-1047's native stats oracle `mg_oracle_stats_methods` with
multiplicity adjustments and bootstrap intervals, then prove three-way parity (product, the pinned Python `stats.py`,
native oracle). Acceptance R8F33-AC04, AC05, AC06.

## Background

MG-1047 builds the native oracle for paired, exact and proportion methods. This feature adds Holm and
Benjamini-Hochberg adjustments and the percentile and cluster bootstrap intervals, each written from its published
source (Holm 1979; Benjamini and Hochberg 1995; Efron and Tibshirani for the percentile interval; the cluster resampling
definition of the MG-721 contract), and a parity run that puts the product and the old Python reference beside the
native oracle on every committed development, synthetic and planted case of those methods. `stats.py` stays as the
parity oracle (owner rule "Round 8 all C++"); `governance.r6_stats_parity` gains a native mode beside its Python mode.
The bootstrap exact mode consumes the index matrix the product exports (format fixed by MG-1042, F46 schema seam), so
the oracle checks the product's quantile arithmetic on the product's own draws without reproducing its generator.

## Clarifications

### Session 2026-12-09

- Q: Which index-matrix format does exact mode read while MG-1042 is not yet merged? → A: Exactly the format MG-1042
  fixes; the exact-mode goldens are written only after MG-1042 is merged into this branch (implement waits); no
  provisional format is invented.
- Q: Which quantile rule do the bootstrap intervals use? → A: The rule stated in the MG-721 contract text for
  `percentile_bootstrap_ci` and `cluster_bootstrap_ci`; the oracle's protocol quotes it with its source line, and the
  goldens' working applies it by hand.
- Q: How are the product's values obtained for parity without changing the product? → A: Through the product's
  existing command surfaces (`midigenesis_studio_core stats ...` and `mg_core_tests r6_stats_parity`), the same ones
  `governance.r6_stats_parity` uses.
- Q: How is a "planted wrong product value" made without editing the product? → A: The parity driver alters one
  recorded product result per method group in its own working copy before comparison (test-only), and both oracle legs
  must flag it.
- Q: Is BCa in scope? → A: No: the MG-721 reference ids have no BCa case; BCa is listed in the parity report as "not in
  the oracle: no committed case; follow-up if the F31 consumer census needs it".

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Multiplicity adjustments (Priority: P1)

A reviewer needs an independent check of Holm and Benjamini-Hochberg adjusted p-values and rejection counts, including
unsorted input and tied p-values.

**Why this priority**: AC04; adjusted p decides which findings an experiment reports.

**Independent Test**: CTest `oracle.stats_methods_contract` adjustment goldens and planted rows.

**Acceptance Scenarios**:

1. **Given** Holm's own worked example and hand families (unsorted p, tied p, all equal, one p, p = 1), **When** the
   oracle adjusts them at the stated alpha, **Then** the adjusted p (in input order) and the rejection count match the
   hand values exactly to the printed digits.
2. **Given** the same for Benjamini-Hochberg (step-up, monotone from the largest p, capped at 1), **Then** the values
   match.
3. **Given** a planted step error (Holm multiplier m - i instead of m - i + 1, enabled by a test-only switch), **When**
   the goldens run, **Then** at least one adjustment golden fails.
4. **Given** an empty family, a p outside [0, 1] or a non-number, **Then** the oracle refuses with exit 5 naming the
   field.

---

### User Story 2 - Bootstrap intervals (Priority: P1)

A reviewer needs the bootstrap intervals checked two ways: exactly on the product's exported resample indices, and
statistically with the oracle's own generator.

**Why this priority**: AC05; bootstrap intervals carry most experiment estimates.

**Independent Test**: CTest `oracle.stats_methods_contract` bootstrap goldens; `oracle.stats_bootstrap_mc`.

**Acceptance Scenarios**:

1. **Given** a hand index matrix (few resamples, small units list) in the exported index format, **When** the oracle
   computes the percentile interval in exact mode, **Then** the bounds equal the hand values exactly (quantile rule of
   the MG-721 contract).
2. **Given** a hand cluster case (clusters of unequal size, an empty-cluster refusal), **Then** the cluster interval
   matches the hand values in exact mode.
3. **Given** the MG-721 reference cases with an exact distribution (small n, all resamples enumerable), **When** the
   oracle runs in Monte Carlo mode with its own generator (PCG32, written from the published paper and checked against
   the paper's test vector) and 200,000 resamples, **Then** each bound lies within the predeclared tolerance of the
   exact-distribution quantile.
4. **Given** a planted off-by-one index (indices read 1-based, test-only switch), **When** the exact-mode goldens run,
   **Then** at least one fails.
5. **Given** an index matrix with an out-of-range index, a wrong row length or a malformed header, **Then** the oracle
   refuses with exit 5.

---

### User Story 3 - Three-way parity and the native mode (Priority: P2)

The owner wants the product, the old Python reference and the native oracle compared on every committed case of the
oracle's methods before research can rule on retiring `stats.py`.

**Why this priority**: AC06; the evidence research needs for the retirement ruling.

**Independent Test**: CTest `governance.r6_stats_parity_native`.

**Acceptance Scenarios**:

1. **Given** every MG-721 reference case and every committed development, synthetic and planted case (the MG-721
   D/S/P sets and the runtime pins) of the 13 oracle methods (MG-1047's 9 and this feature's 4; 12 of them have MG-721 reference cases,
   `clopper_pearson_ci` has none and is compared on its D/S/P and pin cases only), **When** the three
   programs compute them, **Then** all three agree within the per-method tolerance declared in this spec: exact for
   counts, decisions and discrete p; at most 4 ULP or relative 1e-12 (whichever is larger) for continuous values;
   exact on fixed indices for bootstrap.
2. **Given** a planted wrong product value per method group, **When** the parity runs, **Then** both the Python and
   the native comparison flag it.
3. **Given** a CPython other than the pinned one, **When** the native mode runs, **Then** the product-versus-native
   comparison still runs and the Python leg is reported Not Run (the existing rule), never passed.
4. **Given** the MG-721 ids the oracle does not implement (8 ids: `cluster_mean_t`, `cohen_kappa`, `icc_oneway`,
   `kendall_tau_b`, `mann_whitney_auc`, `permutation_test`, `spearman`, `tost`), **Then**
   the parity report lists them as "not in the oracle" with a reason, so no method is silently uncovered.

### Edge Cases

- Ties in p: Holm and BH keep input order for equal p (stable by original index); adjusted values for tied inputs are
  equal.
- BH monotonicity: adjusted p never decreases with rank and never exceeds 1.
- Bootstrap with one unit, or all units equal: interval collapses to the value.
- The index export format not yet merged from MG-1042: implement waits (stated in Assumptions); exact mode goldens use
  the format as MG-1042 fixes it, written after MG-1042 is merged.
- Monte Carlo failure: a bound outside the tolerance is a finding, never a tolerance change.

## Requirements *(mandatory)*

### Acceptance-to-test map

| Acceptance | Test (CTest) |
|---|---|
| R8F33-AC04 Holm/BH, unsorted and tied p, planted step error | `oracle.stats_methods_contract` |
| R8F33-AC05 bootstrap exact on exported indices, off-by-one mutant | `oracle.stats_methods_contract` |
| R8F33-AC05 Monte Carlo with own generator, predeclared tolerance | `oracle.stats_bootstrap_mc` |
| R8F33-AC06 three-way parity, native mode | `governance.r6_stats_parity_native` |
| Independence (R1, R5) | `governance.oracle_independence` |

### Functional Requirements

- **FR-001**: The oracle adds `holm` and `bh_fdr` with the MG-721 argument and result names, adjusted p in input order,
  rejection count at the given alpha; ties are ordered by original index.
- **FR-002**: The oracle adds `percentile_bootstrap_ci` and `cluster_bootstrap_ci` in two modes: exact (reads an index
  matrix in the MG-1042 export format) and Monte Carlo (own generator, given seed and resample count).
- **FR-003**: The Monte Carlo generator is PCG32 written from the published paper, verified against the paper's
  published output for its stated seed; it shares no code or constant with the product generator.
- **FR-004**: Tolerances, declared here before any run: exact-mode bounds exact; Monte Carlo bounds within
  max(0.02 x interval width, 3 x the Monte Carlo standard error of the quantile) of the exact-distribution quantile at
  200,000 resamples with seed 20261209 and stream 54; parity as in US3 #1.
- **FR-005**: Hand goldens (at least 6 adjustment, 6 bootstrap exact) written before the code, with working, pinned by
  the contract manifest; planted wrong expectations per group.
- **FR-006**: Test-only mutation switches `holm-step` and `index-off-by-one` exist and each breaks at least one golden.
- **FR-007**: A three-way parity driver compares product, `stats.py` on the pinned CPython and the native oracle on all
  committed cases of the 13 oracle methods, with one parity log and one mutation log per method group in the feature's
  evidence folder.
- **FR-008**: `governance.r6_stats_parity_native` is registered beside `governance.r6_stats_parity` (which stays
  unchanged); it reports Not Run for the Python leg on an unpinned CPython and still fails on a product-versus-native
  difference.
- **FR-009**: The parity report lists every MG-721 id not implemented by the oracle, and BCa, with a reason.
- **FR-013**: The product's values come only from its existing command surfaces (`midigenesis_studio_core stats`,
  `mg_core_tests r6_stats_parity`); planted wrong product values are made in the driver's working copy of the product
  results, never in the product.
- **FR-014**: The bootstrap intervals use the quantile rule of the MG-721 contract text, quoted in the oracle protocol.
- **FR-010**: The independence guard covers the new sources (no product headers, no shared 8+ digit constants with the
  product stats files, protocol updated); guard edits follow MG-1047's (S18).
- **FR-011**: No change under `src/`, `include/`, `scripts/experiments/` (stats.py kept) or the MG-721 reference files.
- **FR-012**: The author does not read the product's stats sources or `stats.py` bodies while writing the methods
  (MG-1047 FR-016 rule), only cited sources and the MG-721 contract text. The parity driver calls `stats.py` and the
  product only through the command lines the existing `governance.r6_stats_parity` test uses (reading that test file
  for its call surface is allowed; it is not a method body).

### Key Entities

- **Index matrix**: the product's exported resample indices (MG-1042 format): resample count, row length, indices.
- **Parity case**: method, case source (MG-721 / D / S / P / pin), three results, tolerance class, verdict.
- **Mutation switch**: name, the golden(s) it must break.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 100% of at least 12 hand goldens match; 100% of planted expectations rejected.
- **SC-002**: 2 of 2 mutation switches caught; every Monte Carlo bound within its declared tolerance.
- **SC-003**: 100% of committed cases of the 13 methods agree three-way within tolerance; non-implemented MG-721 ids
  listed with reasons.
- **SC-004**: Planted wrong product values caught by both oracles, one per method group.
- **SC-005**: No diff under FR-011 folders (the parity driver's logs go to the feature evidence folder only); contract within 300 s, Monte Carlo within 600 s, parity within 900 s (no
  timing measured while experiment runs use the machine).

## Assumptions

- Implement waits for MG-1042 (index export format) and MG-1047 (oracle target and guard) in this branch.
- The pinned CPython (`tests/r6/stats/r7/pins/crt.json`) is installed for the Python leg; otherwise the leg is Not Run.
- Research's R7 review of the protocol happens before implement (shared with MG-1047).
- tests/governance/CMakeLists.txt is edited after MG-1048's predecessors there (S11) and before MG-1050 (which expects no
  edit).
- Builds and tests only through the token wrappers, below normal priority.
