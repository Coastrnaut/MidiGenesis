# Feature Specification: `studio lab check-set` and `studio validity levels --summary rho`

**Feature Branch**: `feat/mg-927-929-validity-sets` (spec directory `929-mg-929-studio-lab-check-set`)

**Created**: 2026-12-07

**Status**: Draft

**Input**: MG-929, Round 7 group G5b "Validity sets" (docs/lab/engineering/rounds/round7/round7-plan.md section G5b,
binding conditions (a) E43 pinned behaviour, (b), (e)). Move into the Qt-free core, behind studio commands, proven
equivalent to the Python on development, synthetic and planted inputs only: (1) the frozen-set checks that the
experiment scripts do in Python: E43's `level_manifest` and `freeze_check` (the MG-717 version 1 level-set manifest
and `level_set_mismatch`), and the E06 and E60 case-set checks (`cases.json` against `make_cases()`); (2) E43's
per-song and per-metric summaries (`control_value`, the raw table of `stratum_songs`, `signed_rho`, `song_rows`,
`verdict`, `cluster_rows`, `metric_rows`) with the statistics they use from `scripts/experiments/stats.py`.

## Clarifications

### Session 2026-12-07

- Q: Where do the level results for the level-set check come from: running the planting in process, or recorded files? → A: Both. `--recorded LIST` (the migrated E43 script records `validity levels` per song and seed and passes the list) and `--regenerate-from levels:DIR` (in process, every `.mgl` of DIR, seeds 20261203..20261205). Tests use recorded and in-process inputs on development and synthetic songs only.
- Q: Which comparison decides `matches` for a case set: file bytes or values? → A: Values, as the Python (`frozen != make_cases()`); the result still reports the sha256 of the frozen file bytes and of the canonical regenerated set, and the differing entries are identified by `case` id (added, removed or changed).
- Q: What does the level check return when the manifest itself is not the frozen one? → A: Outcome `manifest_not_frozen`, `matches` false, `differing` null, no comparison (E43 `freeze_check` returns before comparing); exit 0, as every verdict.
- Q: Is a mismatch an error exit? → A: No. Verdicts (`matches`, `differs`, `level_set_mismatch`, `manifest_not_frozen`) are `result.outcome` with exit 0; only usage (2), I/O (3), parse (4) and validation (5) are error exits.
- Q: Which stratum label and minimum cluster count does the summary use? → A: The list's `stratum` (default `main`, overridable with `--stratum`) and 12 clusters (E43 `MIN_CLUSTERS`), overridable with `--min-clusters N` (N >= 2) for the synthetic test with few songs.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Check a frozen set against its regeneration (Priority: P1)

The migrated E43, E06 and E60 scripts (and the research lead) check with one command that a frozen set still equals
what its generator produces now, and get the expected and actual sha256 and the entries that differ.

**Why this priority**: E43's main-set secondaries, E06 and E60 are not estimable when their frozen set differs; this
guard decides it.

**Independent Test**: Run `studio lab check-set` on the committed E06 and E60 `cases.json` and on the MG-717 level
manifest with recorded development level results, then on planted copies.

**Acceptance Scenarios**:

1. **Given** the committed `scripts/experiments/e06/cases.json` (or e60), **When** `lab check-set --manifest F
   --regenerate-from e06-cases` (or `e60-cases`) runs, **Then** the outcome is `matches`, `differing` is 0, and the
   result names the sha256 of the frozen file and of the regenerated set.
2. **Given** a planted copy with one changed case, **When** the check runs, **Then** the outcome is `differs`,
   `differing` is 1 and the differing entry names the case id.
3. **Given** the version 1 level manifest with its `frozen.json` and recorded level results that reproduce every
   entry, **When** `lab check-set --manifest M --recorded LIST` runs, **Then** the outcome is `matches`; **given**
   recorded results that differ in k entries (a planted or version 2 regeneration), **Then** the outcome is
   `level_set_mismatch` with `differing` = k (pinned test), as E43's `freeze_check`.
4. **Given** a level manifest whose sha256 is not the one in `frozen.json`, **When** the check runs, **Then** the
   outcome is `manifest_not_frozen` and nothing is compared.

---

### User Story 2 - Summarise planted levels by direction-signed rank correlation (Priority: P1)

The migrated E43 script turns recorded `validity levels` results (per song and seed) into the per-song values and the
per-metric verdict tables, exactly as E43 does in Python.

**Why this priority**: These summaries are E43's secondaries and decide the control-metric void rule.

**Independent Test**: Run `studio validity levels --summary rho --recorded LIST` on recorded results of synthetic
stand-in songs and compare the song rows, metric rows and control verdicts with E43's functions on the same files.

**Acceptance Scenarios**:

1. **Given** recorded results for several songs and the three E43 seeds, **When** the summary runs, **Then** each song
   row (status, signed rho per declared construct/metric pair, value = mean minus 0.8) equals E43's `song_rows`.
2. **Given** the same input, **Then** every metric row (verdict, median song rho and interval, monotonicity rho and
   interval, violations, dead zones, AUC, Cliff's delta, permutation p, leakage, BH-adjusted p and rejection) equals
   E43's `metric_rows`, controls included.
3. **Given** a control metric that meets the monotonicity rule (planted), **When** the summary runs, **Then** it is
   listed among the controls with verdict `holds` and the result's `void` names it, as E43 reports it.
4. **Given** a song whose recorded result is excluded or refused for a seed, **Then** its row carries that status and
   it enters no metric row.

### Edge Cases

- A recorded file that is missing or unreadable: `studio.io.check_set` / `studio.io.levels_summary` (exit 3); not JSON:
  parse (exit 4).
- `--regenerate-from` with an unknown source: `studio.usage.check_set` (exit 2).
- A list entry without song, seed or file, or an `.mgl` song of the `levels:DIR` folder that does not parse or compile:
  `studio.validation.check_set` / `studio.validation.levels_summary` (exit 5).
- Both or neither of `--regenerate-from` and `--recorded`, or `--recorded` with a case kind: `studio.usage.check_set`.
- `validity levels --summary` with a value other than `rho`, or without `--recorded`: `studio.usage.levels_summary`
  (exit 2); `validity levels` without `--summary` keeps its song requirement and output unchanged.
- Fewer songs than the validated minimum number of clusters (12 by default): point values with the E43 reason, no
  interval (as `cluster_rows`).
- A metric that is constant over the levels: signed rho 0 (as `signed_rho`); a metric with fewer than two levels known:
  no pair.
- Non-finite numbers in results are written as null.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: `studio lab check-set` MUST compare a frozen set with its regeneration and return the kind (`levels`,
  `e06-cases`, `e60-cases`), outcome, `matches`, the expected sha256 (frozen record) and actual sha256, the regenerated
  set's sha256, the compared and differing counts and up to 20 differing entries.
- **FR-002**: For `levels`, the expected sha256 MUST be `frozen.json`'s `manifest_sha256` (beside the manifest or
  `--frozen F`) and the actual sha256 the manifest file's; the regenerated entries MUST follow E43's `level_manifest`
  (per song and construct, `outputs_sha256` of the output hashes over levels 0..5, then the seeds); entries compare by
  (song id, construct) as `freeze_check`; a difference gives the outcome `level_set_mismatch` with its count.
- **FR-003**: The level results MUST come from `--recorded LIST` (recorded `validity levels` results per song and
  seed) or, with `--regenerate-from levels:DIR`, from `validity levels` run in process on every `.mgl` song of DIR
  for the three E43 seeds.
- **FR-004**: For `e06-cases` and `e60-cases` the regeneration MUST reproduce `make_cases()` of the E06 and E60
  scripts exactly (Python `random.Random` seeded by the same strings, `shuffle` and `randrange`); the comparison is by
  value with entries identified by their `case` id.
- **FR-005**: `studio validity levels --summary rho --recorded LIST` MUST compute E43's raw table, `song_rows` and
  `metric_rows` (the declared construct-to-metric map with directions, the two controls `control.constant` and
  `control.random`, threshold 0.8, 10,000 resamples with seed 20261203, the validated minimum of 12 clusters unless
  `--min-clusters N`) and return song rows, metric rows, the control rows, verdict counts per stratum and `void` (the
  controls that hold).
- **FR-006**: The statistics MUST reproduce stats.py for the methods used: mean, median (type 7), Spearman with
  mid-ranks, percentile and two-stage cluster bootstrap (the RandomStream draws), sign-flip permutation p (exact up to
  16 non-zero values, otherwise 9,999 Python `random.Random(20261203)` flips), Benjamini-Hochberg, Mann-Whitney AUC,
  Cliff's delta, monotonicity and known-groups rows; Python 3.12 `sum` (compensated) where stats.py uses `sum`.
- **FR-007**: Both commands MUST be registered in the studio command table (both hosts) with the mg.studio.cli/1
  envelope, exit-code table, closed parameter schema, output schema, catalog examples, the regenerated catalog page and
  the generated client wrapper; side effect `read`; no song needed.
- **FR-008**: Results MUST be canonical JSON (sorted keys, LF, shortest round-trip floats) with no clock, host or
  absolute path.
- **FR-009**: Tests MUST use only committed development fixtures, synthetic stand-in songs and planted copies; never
  registered evaluation inputs, out/r6-holdout or its backup. The 24 main-set songs of the MG-717 level set enter only
  as class I (intermediate artifacts): their planted-piece hashes are compared with the frozen manifest and no
  statistic, interval or verdict is computed on them (research equivalence checklist 1.3).
- **FR-010**: The equivalence evidence MUST be committed in the feature's `equivalence.md`: inputs and classes (D, S,
  P), the old (Python) and new (C++) results per case and the verdict identical or within tolerance.

### Key Entities

- **Recorded list**: `{"stratum", "results": [{"song", "seed", "file" (a validity levels envelope or result),
  "status"?: ok|excluded|refused}]}`, files relative to the list.
- **Level manifest**: `midigenesis.r6.construct_levels.v1` entries (song_id, construct, eligible, planted,
  outputs_sha256).
- **Song row**: stratum, song, status, pairs {construct/metric: signed rho}, value.
- **Metric row**: the E43 metric row fields.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: The committed E06 and E60 case sets check as `matches` (2 of 2); a planted change is found (1 of 1 each).
- **SC-002**: The version 1 level manifest checks as `matches` on reproducing recorded results and as
  `level_set_mismatch` with the exact count on a planted regeneration.
- **SC-003**: Song rows, metric rows and control verdicts equal E43's functions on the synthetic stand-in input
  (every field identical, or within 1e-12 where only summation order could differ).
- **SC-004**: `ctest -R "^(core\.r7_check_set|cli\.r7_check_set|core\.r7_check_set_level_mismatch|core\.r7_levels_summary|cli\.r7_levels_summary)$"`
  passes.

## Assumptions

- The MG-717 manifest, `frozen.json` and the E06/E60 `cases.json` stay byte-unchanged.
- Recording the level results (running `validity levels` per song and seed) stays the entry script's step; the
  summary reads recorded files (input-file contract, plan section 3 (h) 6.4).
- The H/M stratum logic, the primary test and the E39 raw table stay in E43's script; only the summaries move.
- The stats port here is private to this feature and is re-bound to the G7 stats module when MG-935 migrates E43.
- The Python remains until the removal group (MG-963..965); this feature does not edit it.
