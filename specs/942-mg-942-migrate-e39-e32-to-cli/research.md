# Research: E39 and E32 migration (MG-942)

Base: M1's shared decisions D1-D9 (specs/930-mg-930-migrate-e02-to-cli/research.md on feat/mg-930-934-migration-wave1)
and their implementation in tools/evidence/entries/ (entry.h: EntryDef, EntryInput, EntryOutput, need*/writeRunJson;
runner: `EVIDENCE_ENTRY`, `ctx.evidence`, describe-sourced DEVIATIONS and RAW_TABLE_NOT_REPRESENTABLE, envelope
exclusions/technical_failures/cluster_bootstraps, exit 5 `entry.validation.missing_key`). Followed as written. The
decisions below are this group's additions; each is a reversible lead decision of 2026-12-07. R1 is shared by
MG-942..944.

## R1. Two optional arguments of the shared `entry analyze` (group M5)

- Decision: `--root DIR` (repository root, read-only; EntryInput gains `root`; entries that read repository files
  refuse exit 2 `entry.usage.root_required` without it) and `--stage NAME` (an entry-defined stage, default `full`;
  an unknown stage is exit 2). The runner's `ctx.evidence` passes `--root ctx.root` for every entry analysis.
- Rationale: E39, E32, E50 (taxonomy, repairer pin), E04 (seed fixture, genre list, MG-286 corpus) and E56/E58
  (corpus files) read repository files that are not studio outputs; E32's route refusal must happen before any other
  call. If M1 has added an equivalent by implementation time, that one is used and R1 is dropped.
- Alternatives: recording repository files as pseudo studio calls (rejected: breaks O10); keeping the route check in
  Python (rejected: logic in the step list).

## R2. E39 inputs and condition 10 on files

- Decision: E39 reads only repository files and the run folder; the step list makes no studio call and the O10
  call-log check expects zero calls. Each key E39 reads is classed against the frozen writer of its file:
  - source result.json (runner `finish`, scripts/experiments/run_experiment.py): `outcome` required by the runner's
    validate; `primary.estimate`, `primary.p_raw` optional (the old code treats absence as "no numeric primary
    estimate" / null p, kept);
  - source manifest.json `raw_tables` optional (written only when present, run_experiment.py raw_tables(), cited at
    implementation with its line), `raw_tables.raw.json` and `.not_representable` optional;
  - raw.json (stats.py write_raw_table, scripts/experiments/stats.py:1454): `schema`, `preregistered`, `skipped`,
    `reference`, `rows` written on every path (required by the writer, but the old code falls back with fixed reason
    texts; those fallbacks are kept verbatim because they are the old frozen outcomes for absent fields, and each is
    listed as optional-with-old-default in the report); rows `unit`, `status`, `values` (stats.py:1421 raw_row,
    every path), `seed`, `cluster` optional; `failure_value` optional;
  - controls robust.json/fragile.json, registry `families.*.members`, validated_methods.json
    `methods.cluster_bootstrap_ci.status|min_clusters`, family-table.json `families[].members[].id|adjusted_p`:
    old `.get` defaults kept and listed.
- Rationale: condition 10 targets studio output; E39 has none, but the no-silent-default principle applies to its file
  reads, and the frozen behaviour for each absence is a registered outcome text that must not change.

## R3. E39 curve in process

- Decision: e39.cpp calls `mg::xstats::validateMultiverse`, `specificationCurve(decl, rows, frozen, "result.json")`
  and `curveSvg` (MG-904); curves/<entry>.json is written as `json.dumps(curve, indent=1, sort_keys=True,
  allow_nan=False) + "\n"` with pyjson, the SVG as the returned text. The old control hash
  `sha256(json.dumps(raw, sort_keys=True))` (default separators ", " and ": ", ensure_ascii) is reproduced with the
  pyjson writer's compact-default mode.
- Rationale: D4; MG-904 reproduces curve_svg byte for byte on the MG-714 fixtures.

## R4. zero_differences and C29

- Decision: the C20 computation (units whose preregistered value, seed mean or first seed of the ok known rows, is
  exactly zero; counted before the sign-zero branch) is ported unchanged. The new test asserts the exact count on a
  planted table with a known number of zero units (including the sign-zero E63-like case), which is what chore C29
  asks of the old test. If C29 is on main at implementation, the oracle revision for the equivalence is taken at or
  after the C29 merge; if not, a divergence note says so and the new test still asserts the count.

## R5. E32 recorded calls and steps.json units

- Decision: calls recorded in the old order: `--help`; then per song `lab plant` x 10 (5 types x 2 seeds),
  `album create`, `album add-track` per kept copy (orig first), `album duplicates`; then per fixture pair (not
  related, inside the 24 songs) `album create`, two `add-track`, `album duplicates`; then per brief x guard x seed
  `auto album` and, when it succeeded, `album duplicates`. steps.json `calls[]` carries `{call, unit, step}` with
  unit = the old ctx.exclude unit string (`song|type|seed`, `song|album`, `<pair id>|album`, `brief|guard|seed`,
  `brief|guard|seed|duplicates`) and step in {catalog, plant, album_create, add_track, duplicates, auto_album}; the
  pair fixture contents and the brief list are read by e32.cpp from `--root` (route items).
- Rationale: the analysis needs the same unit strings for exclusions; D2.

## R6. E32 exclusion rule in C++

- Decision: the old `call()` rule (exit None or outside 0..10: "timeout"/"crash exit N"; nonzero: "refused exit N
  <error.code>") is applied by e32.cpp to each recorded call's exit code and envelope, in call order, producing the
  same exclusions list the runner applies.
- Rationale: identical coverage and exclusion records.

## R7. Keys read from studio output (condition 9/10)

- Decision: classification from the emitter (citations below verified on main ca2413767; re-checked at implementation):
  - `album duplicates` envelope `result.report` required (src/cli/studio_album_duplicates.cpp:55);
  - report `pairs`, `thresholds`, `not_measured` required (src/analysis/album_duplicates.cpp:311, :338, pairs array
    built in albumDuplicatesJson); pair `a`, `b`, `verdict`, `whole`, `span_max`, `reference.a_vs_b.outcome`,
    `reference.b_vs_a.outcome` required (:359-361, :364, :371, :396-397); threshold `representation`, `whole`
    required (:301, :304), `span` required but may be null (:305, null kept: old code skips a null threshold);
  - whole comparison `representation` required, `resemblance` optional: omitted when the comparison is not known
    (src/analysis/similarity_representations.cpp:175-176), old default "skip" kept;
  - pair `fingerprint` optional: the emitter never writes it on this build (no line emits it), old default None
    kept, so the fingerprint detector stays not_estimable;
  - catalog `result.commands[].id`, `params_schema.properties`, `lab plant` `transform.enum` required (studio help
    envelope; cited at implementation);
  - error envelope `error.code` optional on refusal (old default None in the reason text, kept).
- A missing required key gives exit 5 `entry.validation.missing_key` naming the key path and recorded file; in a run of
  record that is a fix-and-rerun.

## R8. Exceptions and condition 5

- Decision: any std::overflow_error or other exception escaping a statistic (McNemar overflow: stats.py raises; the C++
  port throws; `studio stats` exits 1 with studio.stats.oracle_error) makes the analysis exit with
  `entry.analysis_error` carrying the Python exception type name (OverflowError for overflow_error, ValueError,
  ZeroDivisionError as mapped by the oracle); the runner records not_run with reason "analysis_error: <type>" and the
  same deviation line shape, as the old runner did when the analysis raised. Planted case: an E32 P recording with a
  discordant count large enough to overflow (or a planted throw hook in test mode only) gives the same record old and
  new.

## R9. E32 t interval and AUC

- Decision: `t_interval` is ported as written (200-step bisection on `xstats::tSf(mid, n-1)` against (1-level)/2, then
  m +/- h); `auc_mann_whitney` and `wilcoxon_signed_rank`, `hodges_lehmann(diffs, resamples=RESAMPLES)`,
  `sign_test`, `mcnemar_exact`, `wilson`, `cluster_mean_t` come from the stats port. NaN AUC gives `upheld` null.
- Rationale: FR-008.

## R10. Oracle, old tests and inputs (D6, D7)

- Decision: oracle = merge-base before each script rewrite; tests/r6/e39/test_e39.py and tests/r6/e32/test_e32.py
  change only their `ANALYSIS =` path to the export folder (E32's test also loads e04's analysis for the folds; that
  path is unchanged because E04 migrates in MG-943 with its own export). E39 equivalence inputs: S = the old test's
  planted root (planted registry members, planted source folders, the two controls, planted family table) plus
  generated planted tables from non-registered seeds; E32: D = real recordings on dev songs (tests/fixtures/mgl/genres)
  placed under a planted root as main-NN with a planted pair fixture and briefs, P = the old test's simulated studio
  cases as recordings. `--bin-root` never used.

## R11. E32 raw_tables

- Decision: unchanged. The old E32 script declares no RAW_TABLE_NOT_REPRESENTABLE and writes no raw.json; the C++
  describe table does not add one (adding it would change the E32 manifest and E39's coverage text). Observation for
  the lead (finding, not fixed here): E39 lists E32 through NOT_REPRESENTABLE_PENDING only while E32 has no recorded
  run (`res is None or man is None`). Once E32 has run without declaring raw_tables {"not_representable": ...}, E39
  would report E32 as not_run "no raw table" instead of not covered/mixed, breaking the 8-of-17 coverage that the C13
  contract expects ("a declaration in E32's own manifest takes precedence once it runs"). The fix (E32 declaring
  RAW_TABLE_NOT_REPRESENTABLE with the pending reason text) changes E32's manifest and needs its own id (a reserved
  freeze-critical MG-994..999 or a chore) before E32's run of record; this migration keeps old behaviour exactly.

## R12. Registered seeds in the equivalence run

- Decision: E39's stratified-sample seed 20261203 (MG-714) and E32's FOLD_SEED, PLANT_SEEDS and ALBUM_SEEDS are method
  constants of the frozen entries. They stay unchanged on both sides of the comparison; if `mg_evidence equiv` refuses
  a run for `registered_seed`, only input seeds are overridden on both sides (as M1's H7 does for E59) and the report
  lists the case; a method constant is never overridden to satisfy the comparator.
- Source: /speckit-analyze finding F2 (MG-942).
