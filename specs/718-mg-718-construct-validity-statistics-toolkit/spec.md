# Feature Specification: Construct-validity statistics toolkit

**Feature Branch**: `feat/mg-714-733-multiverse-cards`

**Created**: 2026-12-06

**Status**: Draft

**Input**: User description: "MG-718 (R6-146) Construct-validity statistics toolkit. Why: theme T25 (Metric construct
validity); informs paper reasons C13-R1, C14-R1, C13-R4 (moves no claim reason). Who: experiment runners and agents
scripting the studio CLI, and the lead verifying evidence. Behaviour: construct validity and redundancy are computed
by one tested, dependency-free toolkit on the shared statistics package (C13-R1, C14-R1). Basis: Campbell & Fiske
1959, doi:10.1037/h0046016; Cronbach & Meehl 1955, doi:10.1037/h0040957. Acceptance: every function matches
hand-computed values on small tables in tests/r6/metamorphic/stats/; the Jacobi eigen solver reproduces known
eigenvalues to 1e-9; a table of k identical metrics gives effective number 1 and k independent metrics give about k;
no statistics function is defined twice across scripts/experiments/ (checked). Failure that must be detectable: any
statistic differs from its hand-computed value, or the toolkit re-implements a package function. Named tests:
governance.r6_construct_stats, governance.r6_mtmm_stats."

## Clarifications

### Session 2026-12-06

- Q: Does the toolkit reuse the shared statistics package? → A: Yes: resampling, Holm and Spearman come from the package scripts/experiments/stats.py; this adds only AUC, Cliff's delta, Jacobi eigenvalues, clustering and the MTMM summaries.
- Q: How do the scripts import the package under `python -I`? → A: They insert scripts/experiments/ into sys.path explicitly before importing the package, because `-I` leaves the script directory out.
- Q: How are unknown metric values handled? → A: Pairwise deletion with the count per pair reported; a metric unknown on more than 20% of songs is excluded from the matrix and listed.
- Q: Which correlation type is used? → A: Spearman throughout (metrics have mixed scales); Pearson reported only as a secondary.
- Q: Does this feature contact a provider or change offline behaviour? → A: No. Offline only, zero outbound connections, 0 USD.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Known-groups and graded-level verdicts for a metric (Priority: P1)

An experiment runner (E43) has the metric values of planted known groups (for example looped vs A-B-A' form) and of
graded construct levels 0..5 per song, as written by `studio validity levels`. The runner needs, per metric, how well
the metric separates the groups and whether it rises (or falls) monotonically with the planted level, with intervals
that respect the song as the unit of analysis.

**Why this priority**: the paper's reasons C13-R1 and C14-R1 rest on whether each metric measures its construct; these
are the verdicts the metric cards (MG-733) will cite.

**Independent Test**: small hand-computed tables in tests/r6/metamorphic/stats/ give the expected values.

**Acceptance Scenarios**:

1. **Given** two groups of values nested in songs, **When** the known-groups statistic runs, **Then** it returns the
   Mann-Whitney AUC (ties count one half) and Cliff's delta (2 AUC - 1) equal to the hand-computed values, each with a
   song-cluster bootstrap interval, the number of songs and the number of values.
2. **Given** values per song at graded levels, **When** the monotonicity statistic runs, **Then** it returns Spearman
   rho between level and value with a song-cluster bootstrap interval, the isotonic violation count (adjacent levels
   where a song's value moves against the declared direction) and the dead zones (adjacent levels with no change in
   the mean value), all equal to the hand-computed values.
3. **Given** a metric with every value equal, **When** either statistic runs, **Then** AUC is 0.5, Cliff's delta 0,
   rho undefined (reported as not estimable with a reason), and every adjacent level pair is a dead zone.

---

### User Story 2 - Redundancy and the effective number of metrics (Priority: P1)

The E44 runner has song-level values of every registered metric and needs the Spearman correlation matrix, redundancy
clusters and the effective number of metrics with an interval.

**Why this priority**: C13-R4 asks how many distinct things the metric set measures; a registry of 100+ metrics that
measures ten things must say so.

**Independent Test**: tables of k identical and k independent metrics, and matrices with known eigenvalues.

**Acceptance Scenarios**:

1. **Given** a symmetric matrix with known eigenvalues, **When** the eigen solver runs, **Then** every eigenvalue
   matches to 1e-9.
2. **Given** a table of k identical metrics, **When** the effective number is computed, **Then** the participation
   ratio is 1, the Kaiser count 1 and the cluster count at |rho| >= 0.8 is 1.
3. **Given** a table of k mutually independent metrics (zero sample correlation by construction), **When** the
   effective number is computed, **Then** the participation ratio is k and the cluster count is k.
4. **Given** a small correlation table, **When** the clustering runs, **Then** average-linkage merges on 1 - |rho|
   happen in the hand-computed order at the hand-computed heights.
5. **Given** metric values with unknowns, **When** the matrix is built, **Then** each pair uses the songs where both
   are known (the count per pair is reported) and a metric unknown on more than 20% of songs is excluded and listed.

---

### User Story 3 - Multitrait-multimethod summary (Priority: P2)

Traits are the declared constructs, methods the registry families; the runner needs the Campbell-Fiske comparisons on
song-level values (seed and engine-family means per song).

**Why this priority**: convergent vs discriminant evidence is the classic construct-validity check (Campbell and Fiske
1959).

**Independent Test**: a planted 2-trait x 2-method table with hand-computed blocks.

**Acceptance Scenarios**:

1. **Given** metrics labelled with a trait and a method, **When** the MTMM summary runs, **Then** it returns the mean
   convergent (same trait, different method), mean heterotrait-monomethod and mean heterotrait-heteromethod
   correlations and the counts of the Campbell-Fiske comparisons passed, equal to the hand-computed values.
2. **Given** several value rows per song (seeds, engine families), **When** song-level values are formed, **Then** each
   song's value is the mean over its rows, so the song is the unit.

---

### User Story 4 - One definition of every statistic (Priority: P1)

The lead verifying evidence needs every statistic to come from the one package, so no analysis silently uses a second,
different implementation of Holm, a bootstrap, Spearman or a rank test.

**Independent Test**: a source scan of scripts/experiments/.

**Acceptance Scenarios**:

1. **Given** the scripts under scripts/experiments/, **When** the scan runs, **Then** every statistics function name of
   the package is defined exactly once, in the package, and the toolkit's functions call the package's resampling and
   Spearman instead of re-implementing them.
2. **Given** a planted copy of a package function in another script, **When** the scan runs on it, **Then** the scan
   reports the duplicate.

### Edge Cases

- Fewer than two songs: intervals are not estimable (reason given); point values still reported.
- A group or level with no values in a song: that song contributes only what it has; a song with nothing is dropped
  and counted.
- Correlation of a constant metric: undefined; the metric is listed as constant and left out of the matrix.
- Unknown values: pairwise deletion with counts; more than 20% unknown on songs: excluded and listed.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The toolkit computes the known-groups AUC (Mann-Whitney, ties one half) and Cliff's delta with a
  song-cluster bootstrap interval, n songs and n values.
- **FR-002**: It computes monotonicity across graded levels: Spearman rho with a song-cluster bootstrap interval, the
  isotonic violation count for the declared direction and the dead-zone level pairs.
- **FR-003**: It computes the Spearman correlation matrix of song-level metric values with pairwise deletion and the
  pair counts, excluding (and listing) metrics unknown on more than 20% of songs or constant; Pearson only as a
  secondary.
- **FR-004**: It computes the eigenvalues of a symmetric matrix by the Jacobi method to 1e-9 on known matrices.
- **FR-005**: It computes the effective number of metrics: the participation ratio (sum of eigenvalues squared over the
  sum of squared eigenvalues; primary), the Kaiser count (eigenvalues above 1) and the cluster count at |rho| >= 0.8,
  with a song-cluster bootstrap interval for the participation ratio.
- **FR-006**: It clusters metrics hierarchically by average linkage on 1 - |rho| and reports the merges and the
  clusters at the |rho| >= 0.8 cut.
- **FR-007**: It summarises a multitrait-multimethod matrix (traits = declared constructs, methods = registry
  families): mean convergent, heterotrait-monomethod and heterotrait-heteromethod correlations and the Campbell-Fiske
  comparisons, on song-level values (means over seeds and engine families per song).
- **FR-008**: It reads the JSON tables written by `studio validity levels` and `studio validity matrix`.
- **FR-009**: Resampling, Holm and Spearman come from the one statistics package; no statistics function is defined
  twice across scripts/experiments/, which a test checks (including a planted duplicate).
- **FR-010**: Offline only: zero outbound connections, no provider, 0 USD; runs with `python -I`; deterministic (fixed
  seed 20261203 for every bootstrap). The toolkit consists of functions (no command, so no exit code); an undefined statistic is returned as a
  value marked not estimable with its reason, never as an error. Its outputs and evidence hold no credentials and no
  personal paths.
- **FR-011**: The tests governance.r6_construct_stats and governance.r6_mtmm_stats compare every function with the
  hand-computed values of tests/r6/metamorphic/stats/ and write their self-test record under
  `.autonomy/evidence/MG-718/`.

### Key Entities

- **Known-groups table**: per song, the metric values of the high and low group.
- **Level table**: rows of (song, level, value) for one construct and metric.
- **Song-level metric table**: metric -> song -> value (mean over that song's seeds and engine families).
- **Correlation matrix**: Spearman rho per metric pair with the pair count; excluded metrics listed with the reason.
- **MTMM labels**: metric -> trait (declared construct) and metric -> method (registry family).

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 100% of the toolkit's functions match their hand-computed values on the small tables (closed forms
  within 1e-9).
- **SC-002**: The eigen solver reproduces the known eigenvalues of every test matrix within 1e-9.
- **SC-003**: k identical metrics give an effective number of 1 and k independent metrics give k (participation ratio
  within 1e-9 of k).
- **SC-004**: The duplicate-definition scan reports 0 duplicates on the repository and 1 on the planted copy.

## Assumptions

- The toolkit is part of the experiment tooling (standard library, `python -I`); it adds no product code.
- Values are already computed by the studio CLI; the toolkit never runs the CLI itself.
- The declared direction of a construct (increasing or decreasing with the level) comes from the caller.
