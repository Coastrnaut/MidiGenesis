# Feature Specification: E44 effective number of metrics on untouched realisations (MG-801, pre-build)

**Feature Branch**: `feat/mg-797-806-exp-prebuild3`

**Created**: 2026-12-06

**Status**: Draft (pre-build; run of record pending MG-769)

**Input**: MG-801 (R6-149), preregistered entry E44 (docs/lab/round6/experiments-r6.md#e44, entry sha256
`e89739eec0c29c8833523dfaabb0cd588923fda22d122ae59562558c3571091e`), weight census, no claim family, moves no claim
reason. Pre-build under CLAUDE.md schedule rule 1: the only open predecessor is MG-769 (evidence build R6-230); the
per-realisation metric table command `studio validity matrix` (MG-722), the construct-validity toolkit (MG-718: the
Spearman matrix, Jacobi eigenvalues, participation ratio, average-linkage clusters) and the validated resampling
(MG-721) are in this branch. Question (E44): how many distinct dimensions do the registered metrics measure on
untouched realisations?

## Clarifications

### Session 2026-12-06

Answers recorded from the R6-149 Spec Kit prompt (Q1-Q5); nothing asked.

- Q: Is the matrix framed as multitrait-multimethod? -> A: No (lead decision D4: construct labels are self-declared);
  the analysis reports the plain Spearman matrix, its eigenvalues and clusters only (FR-002, FR-005).
- Q: Why does the entry name 480 realisations? -> A: 24 songs x 5 seeds x 4 engine families; the studio CLI has no
  engine-family control, so 120 realisations are run, still in 24 song clusters (Assumptions mismatch 1).
- Q: How does this relate to E09? -> A: Cluster stability across seeds is a secondary cross-referenced to E09 and never
  replaces it (FR-005).
- Q: What happens to metrics unknown on many realisations? -> A: A metric unknown on more than 20% of realisations is
  excluded and listed with its unknown share, never imputed (FR-002, US1-4).
- Q: Does this feature contact a provider or change offline behaviour? -> A: No. Offline only, zero outbound
  connections, 0 USD; LLM evidence only from recorded plans labelled with provider, model and date (FR-006, SC-003).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Effective number with a song-cluster interval (Priority: P1)

The research lead reads the primary: the effective number of metrics (participation ratio of the eigenvalues of the
Spearman matrix over untouched realisations of the 24 R6-004 songs) with its song-cluster bootstrap 95% interval, the
metric count it stands beside, the metrics left out of the matrix (unknown on more than 20% of realisations, or
constant) and the column-shuffle null beside it. The analysis is void when the duplicated-metric control does not
cluster.

**Why this priority**: it is E44's registered primary and its only falsifier.

**Independent Test**: `research.r6_e44` runs the analysis on a simulated studio CLI whose planted metric columns have a
known structure (identical, independent, unknown, constant columns) and checks the ratio, its interval, the exclusions
and the outcome.

**Acceptance Scenarios**:

1. **Given** planted realisations where k metric columns are independent noise, **When** the analysis runs, **Then**
   the effective number is close to k, the interval is reported and the outcome is `support` (descriptive estimate).
   The percentile interval of a ratio bounded above by the metric count can lie below the estimate (resampled
   duplicate realisations add chance correlation); it is reported as achieved, never shifted.
2. **Given** planted columns that are copies of one another, **When** the analysis runs, **Then** they form one
   cluster at |rho| >= 0.8, are named as redundancy partners, and the effective number drops accordingly.
3. **Given** a duplicated-metric control that does not reach |rho| = 1 with its source (planted by a defect in the
   control path), **When** the analysis runs, **Then** the outcome is `not_estimable` (the analysis is void).
4. **Given** a metric unknown on more than 20% of realisations, **When** the analysis runs, **Then** it is excluded and
   listed with its unknown share, never imputed.

---

### User Story 2 - Structure secondaries (Priority: P2)

The lead reads the PCA eigenvalue profile and the number of components reaching 80% and 90% of variance, the Kaiser
count, the clusters at |rho| >= 0.8 with membership, the redundancy partners per metric, the cluster stability across
seeds (each seed's clusters against the pooled clusters) and the column-shuffle null distribution.

**Independent Test**: the planted structure gives known cluster memberships, component counts and a null centred near
the column count.

---

### User Story 3 - Recorded-plan stratum (Priority: P3)

The lead reads the effective number of the recorded LLM-written plans from the R6-220 corpus (accepted cells through
the corpus loader, each re-realised once), analysed separately and never pooled with the primary, labelled as plans X8
already analysed. When the corpus sources are absent from the checkout the stratum is `not_estimable` with the missing
sources listed; the primary is unaffected.

**Independent Test**: a simulated corpus with planted plans gives a stratum block beside the primary; a missing source
gives `not_estimable` for the stratum only.

---

### User Story 4 - Registered run of record (Priority: P1, open)

After MG-769 passes, the lead runs `python -I scripts/experiments/run_experiment.py E44` on the evidence build from a
clean tree; the result is recorded under docs/lab/engineering/rounds/round6/results/E-44/ (result.md, manifest.json,
realisations.json, matrix.json). This task stays open here.

### Edge Cases

- A realisation call that crashes or times out is a technical exclusion (counted and listed in attempts.jsonl); it is
  never resent and never excluded because of a metric value. The matrix uses the realisations that completed.
- A song whose every realisation was excluded leaves the cluster list; fewer than 2 songs make the interval not
  estimable.
- A bootstrap resample in which the matrix has no metric yields an undefined ratio; such resamples are counted
  (`undefined`) and left out of the percentiles.
- The product's matrix covers the metrics it can tabulate per realisation (117 of the 124 registered metrics on this
  build); the column count and the registry size are both reported.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The analysis MUST call the product only through `midigenesis_ws studio validity matrix` (runner
  `ctx.studio`, release configuration), after checking the catalog lists it: one call per song and run seed
  (`--input <song> --seed <seed> --json`) over the 24 R6-004 songs (tests/fixtures/r6/main/songs) and the five run
  seeds 20261203..20261207: 120 untouched realisations (no planted levels). Fixed corpus, no interim looks (the
  entry's stopping rule).
- **FR-002**: Primary: the participation ratio (sum of eigenvalues squared over the sum of squared eigenvalues) of the
  Spearman matrix over realisations, with pairwise deletion and the 20% unknown / constant exclusion of the toolkit,
  and its two-stage song-cluster percentile bootstrap 95% interval (songs with replacement, then realisations within
  each drawn song; 10,000 resamples, seed 20261203). The point estimate comes from the toolkit's eigenvalues; the
  bootstrap may use an exact faster computation of the same ratio, which the test MUST show equal to the toolkit's value
  to 1e-9 on planted tables with unknown, constant and tied values.
- **FR-003**: Duplicated-metric control: one kept metric (the first by name) is entered twice; the control holds when
  the copy has |rho| = 1 with its source (to 1e-12) and both fall in one cluster at |rho| >= 0.8. Otherwise the outcome
  is `not_estimable` (void). The control column never enters the primary.
- **FR-004**: Column-shuffle null: each kept column permuted independently across realisations (1,000 shuffles, seed
  20261203), the ratio recomputed; the null's median and 2.5/97.5 percentiles are reported beside the primary (no
  test).
- **FR-005**: Secondaries: the eigenvalue profile, the components reaching 80% and 90% of the eigenvalue sum, the Kaiser
  count, the clusters at |rho| >= 0.8 with membership, the redundancy partners per metric (other metrics with
  |rho| >= 0.8), and the cluster stability across seeds: per seed the matrix over that seed's 24 realisations, its
  cluster count and its Rand index against the pooled clusters (the share of metric pairs that are together in both
  clusterings or apart in both; cross-referenced to E09, never replacing it).
- **FR-006**: Recorded-plan stratum: accepted (bindable) cells of the LLM arms through the R6-220 loader, each plan
  realised once at seed 20261203 through the same command; its own matrix, ratio, Kaiser count and clusters, never
  pooled; `not_estimable` with the missing sources listed when a corpus source is absent, which leaves the primary
  unaffected.
- **FR-007**: Outcome: `support` (descriptive estimate reported) when the matrix has at least two metrics, the control
  holds and at least 2 songs completed; `not_estimable` with a reason when the command is missing, the control does not
  hold, or fewer than 2 songs or 2 metrics remain. The primary's mde is `not_applicable` (descriptive census). E44 never
  moves a claim.
- **FR-008**: The analysis declares its method notes (DEVIATIONS) for every preregistration mismatch (Assumptions).
- **FR-009**: `research.r6_e44` MUST test the analysis on a simulated studio CLI (stories 1-3, exclusions, missing
  command, void control, missing corpus source), check the fast ratio against the toolkit, refuse network and process
  modules, and dry-run the real entry with the slot binaries bounded to a few songs and resamples when `midigenesis_ws`
  is present (never of record), printing `skip: ...` otherwise.
- **FR-010**: The run-of-record task stays open with a divergence note: pass needs the frozen-build run after MG-769.

### Key Entities

- **Realisation**: song, seed, piece sha256, values per column (null when unknown), status (observed or excluded).
- **Matrix block**: metrics kept, excluded metrics with reason and unknown share, rho, pair counts, eigenvalues,
  participation ratio, Kaiser count, clusters.
- **Stratum**: label, n plans, missing sources, matrix block.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: On planted independent columns the effective number is within 25% of the column count; on planted
  copies the copies form one cluster and the ratio drops below the column count.
- **SC-002**: Each planted fault (void control, missing command, all songs excluded) yields `not_estimable` with its
  reason; a missing corpus source voids only the stratum.
- **SC-003**: Offline only: 0 USD, no provider; the recorded-plan stratum uses recorded plans labelled with their
  provider and model, never a new model call.
- **SC-004**: `ctest --preset windows-msvc-release -R "^(research\.r6_e44)$"` passes.

## Assumptions

- Preregistration mismatches (stated here; the frozen entry is not edited): (1) no engine-family control exists on the
  studio CLI (realisation of an MGL song takes a seed, not an engine family), so the design is 24 songs x 5 seeds = 120
  realisations instead of 24 x 5 x 4 = 480; the song-cluster bootstrap still has 24 clusters, so the stated precision
  bound is unchanged; (2) the realisation table comes from `studio validity matrix`, which tabulates 117 of the 124
  registered metrics (the rest are not single numbers per realisation); both counts are reported; (3) the column-shuffle
  null count (1,000) and the control metric choice (first kept metric by name) are not fixed by the entry and are lead
  decisions; (4) the recorded-plan stratum is a point estimate without an interval (the entry asks only for its
  effective number beside the primary); (5) the bootstrap computes the participation ratio as k^2 over the sum of
  squared matrix entries (equal to the eigenvalue form because the matrix trace is k), shown equal to the toolkit by
  test.
- Seeds 20261203..20261207 belong to the 20261203 family; the fixture set is pinned by the R6-004 manifest hash the
  runner records.
