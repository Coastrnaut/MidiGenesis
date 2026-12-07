# Research: E01, E07 and E44 migration (MG-939)

The shared M1 design D1-D9 (specs/930-mg-930-migrate-e02-to-cli/research.md on feat/mg-930-934-migration-wave1) applies
unchanged, and MG-938 research J7 (M3 tests in tests/evidence/entries/m3/, one-line registrations in shared files).
Items below are E01/E07/E44-specific reversible lead decisions of 2026-12-07.

## K1. E01 hashes and pair identities

- Decision: each realisation's sha256 is the recorded `snapshot` result's `output.sha256`; a pinned test checks it
  equals sha256 of the written file on development plans. Every compared pair (release with release-repeat,
  core-release and fp-fast-probe; release with each of the five RT-C20-1 perturbations) gets one declared `smf diff
  --a <release>.mid --b <other>.mid --what events` call made right after the second realisation of the pair; the
  analysis takes identity from `identical` and the mismatch row's `first_difference` (with its `track_name`, the old
  `engine`) from the recorded diff.
- Rationale: section 5.5 (analysis reads recorded results only); the step list must not compare bytes (no heavy logic
  in Python); a fixed per-pair call keeps the call plan data-independent for the call-log check.
- Alternatives: diff only when hashes differ (rejected: the step list would compare hashes, and the call plan would
  depend on outcomes); a `smf dump` per realisation (rejected: more data, same information).

## K2. E01 environment, working directory and spaced-path perturbations

- Decision: the step list keeps the old perturbation table (env, cwd, spaced copy) and the old `ctx.studio(...,
  env=, cwd=, label=)` options; the copy of the plan into the spaced folder stays a step-list file operation
  (shutil.copyfile), not analysis logic. PERTURBATIONS stays in `describe` as the single source; the step list reads
  it from there.
- Rationale: the runner owns process options; MG-909 records the result whatever the options.

## K3. E01 build labels and metric identity

- Decision: the `reproduce --mgl <first unit> --seed <first seed>` call per configuration stays (old argv); the
  analysis reads `result.build` (compiler, fpMode, buildType, engineVersion) for the hash-table header and
  build_labels. Metric identity compares the recorded `result.values` of release and core-release `metrics` calls as
  canonical JSON values (the old Python `==` on parsed JSON: same keys, equal numbers, equal order of lists).
- Rationale: identical record; JSON value equality in C++ uses the parsed values, so 1.0 and 1 compare equal as in
  Python.

## K4. E07 comparison from `smf diff --what notes --drop-report`

- Decision: per observed unit one declared `smf diff --a <pkg>/song/full_composition.mid --b <reimport.mid> --what
  notes [--drop-report <pkg>/song/export_report.json]` (option omitted when the report file is absent, as the old
  `items = []`). The analysis copies notes_a, notes_b, exact, lost, added, diffs, f1, tempo_identical,
  metre_identical, reported, unreported and drop_items from the recorded result into the unit row.
- Rationale: MG-917's `smf diff` ports E07's compare (multiset with ppq scaling, maps, F1, FR-005 coverage) for this
  purpose; the equivalence run checks every field old vs new.

## K5. Recorded-plan selection for E07 and E44

- Decision: no C++ corpus loader exists on main (G6 MG-913 not merged). The step list keeps its one loader call
  (corpus.missing_local_sources, corpus.load(...).iter_records("cell")) to choose the plans and writes the selection
  into steps.json `context.recorded` (E07: accepted plans in X8-first order with provider, label, x8 flag, failures by
  arm, excluded list or missing sources; E44: plans in id order with arm, provider, label, or the not_estimable
  reason). The analysis reads the selection from steps.json and the realisation results from recorded files. If MG-913
  lands before implementation, its selection command replaces the loader call (divergence note in the report).
- Rationale: the selection is input choice, not analysis; moving the loader is G6's scope.

## K6. E44 numerics

- Decision: correlationMatrix (max unknown share 0.2), effectiveNumber, clustersAt (|rho| >= 0.8), clusterBootstrapCi
  over songs with the fast ratio statistic (10,000 resamples, seed 20261203, level 0.95), quantile7 and ranks come from
  mg_core experiment_stats; the column-shuffle null uses `mg::RandomStream(20261203).below(i + 1)` Fisher-Yates (the
  stats.RandomStream port, include/midigenesis/core/random.h); fast_ratio and rand_index are ported in e44.cpp with
  the same summation order (`sum(map(operator.mul, ...))` as a plain left-to-right loop, `ss` accumulation order kept).
- Rationale: D4; the T3 assertion "fast ratio equals the toolkit" stays a test of the new code.
- Tolerance: fields that are sums in a different order would be within Track B tolerance, but the port keeps the order
  so byte identity is expected.

## K7. Inputs and bounds

- Decision: E01 and E07 D = engine fixtures under tests/fixtures/mgl (corpus songs, exercises, genres; non-registered)
  with SONG_IDS overridden to 2 dev songs planted under main-NN names and ENGINE_DIRS reduced to one directory, seeds
  overridden to 1-2 non-registered seeds (E01 N_SEEDS 1); E01 core-release and fp-fast-probe arms use the slot's
  Release binaries of midigenesis_studio_core and midigenesis_ws (dry run; the arms' identities are then expected
  equal, and P plants a differing core realisation). E44 D = development songs (tests/fixtures/album, as
  research.r6_e44's dry run) under the 24 R6-004 names for the pinned 480-row test, RESAMPLES (200) and NULL_SHUFFLES
  (50) reduced in test mode on both sides. Class I: R6-004 realised-note and realisation hashes only (E01 snapshot hashes, E44
  piece/notes sha256), compared old vs new with no rate, matrix or outcome computed on them.
- Same overrides on both sides: new `--test-overrides`, old the planted copy of the exported oracle bounded by line
  replacement (research.r6_e64/e44 practice).
