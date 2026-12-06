# Feature Specification: E43 known-groups and graded sensitivity of metrics to their constructs

**Feature Branch**: `feat/mg-800-824-paper-pipeline`

**Created**: 2026-12-06

**Status**: Draft (pre-built before MG-769 and MG-776)

**Input**: MG-800 (R6-148); kind experiment; cost offline. Runs the preregistered entry E43
(docs/lab/round6/experiments-r6.md#e43, frozen entry sha256
`d6e6958e9c4b0340c00969a105bfa196ef1aa85649ab03a8ef1b147c917307a5` in scripts/experiments/frozen.json) unchanged:
graded construct levels 0..5 of the planting library (R6-145, MG-717) on two strata never pooled: H, the 12 songs of
the sealed holdout set (primary), unsealed by MG-776 after the evidence build; M, the 24 main-set songs with the level
set frozen by its manifest hash (secondaries). Evidence weight contrast, claim family C13-R1; the result records the raw
p of the one primary only (Holm runs once in the evidence pack).

## Divergence note

Pre-built before MG-769 and MG-776 (schedule rule 1). E43 reads the sealed holdout, which enters the repository only
after the evidence build: until then every test uses a synthetic stand-in holdout (the MG-776 stand-in layout) and the
analysis takes the holdout song folder as a parameter. The real holdout is never opened, listed or hashed by this
feature. Specify..implement run now; the named test passes on development fixtures (a simulated studio CLI and a
planted root with synthetic stand-in holdout songs, run with the slot's Release binaries; dry runs, never of record).
The registered run on the R6-230 evidence build after the MG-776 unseal and its result
docs/lab/engineering/rounds/round6/results/E-43/result.md remain the only open task.

## Clarifications

### Session 2026-12-06

Answered by the feature agent as reversible lead decisions (autonomous run; recommended option taken each time).

- Q: How does the analysis receive the holdout song folder before and after the unseal? → A: As a parameter of the analysis function (default none): with none it uses tests/fixtures/r6/holdout/songs only after `corpus.py holdout verify` reports `verified`; tests pass a synthetic stand-in folder; the runner gets no new option.
- Q: How many metrics does each construct declare, and do the control metrics enter the primary? → A: Two to four declared metrics per construct, fixed in the analysis before any run; the two control metrics are scored like declared metrics in the secondaries only and never enter the song value.
- Q: How are the three seeds combined before the rank correlation? → A: The metric value per level is the mean over the seeds that produced a value; rho is taken over the 6 level means of one song.
- Q: What value does a declared metric get in the song value when its rho is undefined (constant over the levels)? → A: 0 (no response), counted, never dropped; a metric unknown at a level is left out for that song and construct.
- Q: What happens to the red-team secondaries RT-C15-2 and RT-C16-1 when no studio command measures them? → A: They are recorded as `not_estimable` secondaries with that reason; they never change the outcome.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Aggregate sensitivity on holdout songs (Priority: P1)

The research lead runs E43 through the preregistered runner after the holdout is unsealed. For each of the 12 holdout
songs, every construct is planted at levels 0..5 with three seeds of the 20261203 family by the evidence build's
planting library (`studio validity levels`), every metric is read on every piece, and for each construct-declared
metric the direction-signed Spearman rho between level and metric value (seed mean per level) is taken. The song value
is the mean signed rho over the declared metrics minus the frozen threshold 0.8. The lead reads one one-sided exact
Wilcoxon signed-rank p over the 12 song values, the Hodges-Lehmann shift with its bootstrap interval, n, the MDE and
the generated level set's manifest hash.

**Why this priority**: the one primary of the entry.

**Independent Test**: `research.r6_e43`.

**Acceptance Scenarios**:

1. **Given** levels whose declared metrics rise with the level as declared, **When** the analysis runs, **Then** the
   song values, the Wilcoxon one-sided raw p, the Hodges-Lehmann shift with its interval and the outcome are reported,
   and the outcome is `support` when the raw p is below 0.05 and the shift above 0.
2. **Given** declared metrics that do not respond to their levels, **When** the analysis runs, **Then** the shift is
   below 0 and the outcome is `null` or `contrary` (contrary when the opposite one-sided p is below 0.05).
3. **Given** the holdout is still sealed (no verified unseal record), **When** E43 runs, **Then** no studio command
   reads a holdout song and the outcome is `not_estimable` naming the holdout state.
4. **Given** a control metric (constant, or seeded random) meets the monotonicity rule, **When** the analysis runs,
   **Then** the test is void and the outcome is `not_estimable` with that reason.

### User Story 2 - Per-metric verdicts and known groups (Priority: P2)

The research lead reads, for the main-set stratum M (and the same rows for H), each declared metric's monotonicity
verdict (`holds`, `fails`, `undetermined`), its permutation p against shuffled level labels with Benjamini-Hochberg
within the entry, its known-groups AUC and Cliff's delta (level 5 vs level 0; loop vs form for loop_form), isotonic
violations, dead zones, leakage onto other constructs, the control metrics' verdicts and the agreement of H and M
verdicts. Stratum M runs only on the frozen level set: if the regenerated levels differ from the MG-717 manifest, M is
refused and marked not estimable.

**Independent Test**: `research.r6_e43`.

**Acceptance Scenarios**:

1. **Given** the M levels regenerate to the frozen manifest, **When** the analysis runs, **Then** every declared metric
   has a verdict row with rho, interval, permutation p, BH-adjusted p, AUC, Cliff's delta, violations and dead zones.
2. **Given** a regenerated M level set whose output hashes differ from the frozen manifest, **When** the analysis runs,
   **Then** M is reported `not_estimable: level_set_mismatch` with the number of differing (song, construct) entries,
   and the primary on H is unaffected.
3. **Given** the H and M verdicts, **When** the analysis runs, **Then** their agreement (same verdict count and share)
   is reported.

### Edge Cases

- A crash or timeout of a studio call is a pre-declared technical failure: the song is excluded and listed; the primary
  runs on the remaining songs with their n; fewer than 2 songs left gives `not_estimable`.
- A metric value that is unknown (null) at a level leaves that metric out of the song value for that construct; a
  metric constant over the levels has rho undefined and counts as 0 (no response) in the song value.
- A piece the planting library marks `inapplicable` (no eligible unit) leaves that construct out for that song.
- A holdout song whose hash differs from the sealed list makes the holdout `not_estimable` (MG-776), never repaired.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: E43 MUST run through the R6-002 runner with the frozen entry hash and reach the product only through
  `studio validity levels --input SONG --seed S --json` (release configuration); no metric is computed in the script
  except the two control metrics.
- **FR-002**: Strata: H = the songs of the verified holdout folder (tests/fixtures/r6/holdout/songs after MG-776; the
  folder is a parameter of the analysis, and the default is used only when `corpus.py holdout verify` reports
  `verified`); M = the 24 songs of tests/fixtures/r6/main/songs. Seeds 20261203, 20261204, 20261205. Levels 0..5,
  every construct of the planting library. H and M are never pooled.
- **FR-003**: The construct-to-metric map with expected directions is written in the analysis before any run and
  recorded in the result (agent-written from the metric definitions, as the entry's limits state).
- **FR-004**: Primary (H): per song, the mean over declared (construct, metric) pairs of direction x Spearman rho of
  (level, seed-mean value), minus 0.8; one-sided exact Wilcoxon signed-rank p (values above 0) over the songs; the
  Hodges-Lehmann shift with its percentile bootstrap 95% interval (10,000 resamples, seed 20261203); fallback the exact
  sign test when the runner refuses the Wilcoxon test; MDE stated for n.
- **FR-005**: Outcome: `support` when raw p < 0.05 and shift > 0; `contrary` when the opposite one-sided p < 0.05 and
  shift < 0; `null` otherwise; `not_estimable` when the holdout is not verified, fewer than 2 songs remain, or a
  control metric holds (void). `not_run` is a blocker, never a result.
- **FR-006**: Level-set freeze (M): per (song, construct), the sha256 of the 18 output hashes (levels 0..5, each with
  the three seeds, one per line) is compared with the entry of tests/r6/metamorphic/levels/manifest.json, whose own
  sha256 must equal tests/r6/metamorphic/levels/frozen.json; any difference refuses M (`level_set_mismatch`). The H
  level set's manifest (same structure) and its sha256 are recorded.
- **FR-007**: Secondaries (exploratory, never a claim family): per declared metric and stratum, monotonicity verdict
  (median per-song signed rho >= 0.8 with song-bootstrap lower bound > 0 -> `holds`; interval spanning 0.8 ->
  `undetermined`; else `fails`), sign-flip permutation p of the per-song signed rhos with Benjamini-Hochberg q 0.05,
  known-groups AUC and Cliff's delta with song-cluster intervals, isotonic violations, dead zones, leakage, the control
  metrics' verdicts and H-M agreement. RT-C15-2 and RT-C16-1 are recorded as `not_estimable` secondaries with their
  reason when the evidence build exposes no command for them.
- **FR-008**: Evidence under docs/lab/engineering/rounds/round6/results/E-43/: result.md, songs.json (per song and
  stratum: song values, per pair rho), metrics.json (per-metric rows), levels-manifest-h.json; excluded units in
  attempts.jsonl through the runner.
- **FR-009**: Exit codes follow the R6-061 table only; the verdict is in result.outcome. Offline only: zero provider
  calls, zero outbound connections, 0 USD; no holdout content (song text) and no home-directory path in the evidence.

### Key Entities

- **Construct map**: construct -> [(metric id, direction +1 | -1)].
- **Song row**: stratum, song, status, per construct the per-metric signed rho, the song value.
- **Metric row**: stratum, construct, metric, direction, verdict, rho with interval, permutation p, BH p, AUC, Cliff's
  delta, violations, dead zones, leakage.
- **Level-set manifest**: per (song, construct) the planted counts and outputs_sha256; its own sha256.

## Success Criteria *(mandatory)*

- **SC-001**: On planted levels with known responses, the song values, p and shift equal the hand-computed values.
- **SC-002**: A sealed holdout gives `not_estimable` with zero studio calls on holdout songs.
- **SC-003**: A control metric that holds voids the test in 100% of planted cases.
- **SC-004**: 0 provider or network contacts in every run; `research.r6_e43` passes.

## Assumptions

- The planting library's level set is per seed; the CLI's `--seed` selects it (the entry's 3 seeds).
- Synthetic stand-in holdout songs for tests are copies of development main-set songs under stand-in names; they are
  never the real holdout.
- No product change: mg_core stays Qt-free.
