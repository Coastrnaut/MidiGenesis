# Research: E43 migration (MG-935)

Shared design: specs/930-mg-930-migrate-e02-to-cli/research.md D1-D9 (group M1) applies unchanged. Each decision below
is a reversible lead decision of 2026-12-07.

## R1. Summary and level-set check in process

- Decision: `entry analyze --entry E43` calls `levels::addResult`, `songRows`, `metricRows`, `levelManifest` and
  `freezeCheck` (MG-929) in process; the step list does not spawn `validity levels --summary rho` or `lab check-set`.
- Rationale: D4 already puts statistics in process for the same reason (same functions the studio commands wrap, a
  pure function of recorded files); row O10 keeps exactly the old calls; overrides reach the summary from one table.
- Alternatives: spawn the two studio commands and record them (rejected: needs `--seeds/--resamples/--levels` flags on
  two catalogued commands and the recorded summary would be a second copy of constants).
- Proof obligation: a test runs `studio validity levels --summary rho --recorded LIST` and `studio lab check-set
  --recorded LIST` on the same planted recorded files and checks that the E43 analysis's song rows, metric rows and
  level-set fields equal them.

## R2. Options value in the level summary module

- Decision: `struct Options { std::vector<std::uint64_t> seeds; std::vector<int> levels; int resamples; int
  minClusters; }` with `Options::registered()` = the current constants; every function that used kSeeds, kLevels,
  kResamples or kMinClusters takes `const Options& = Options::registered()`.
- Rationale: the old script's bounded runs change SEEDS and RESAMPLES; `level_manifest` iterates SEEDS, so a fixed
  three-seed manifest would differ from the old bounded run's.
- Check: MG-929 goldens (`core.r7_levels_summary`, `cli.r7_levels_summary`, `core.r7_check_set*`) unchanged.

## R3. Re-binding the private stats copy

- Decision: replace a private function by the G7a equivalent (spearman, mean, median, bh, aucMannWhitney, cliffsDelta)
  only when the MG-929 goldens and the E43 equivalence stay byte-identical; a function whose G7a counterpart differs in
  summation or draw order stays private with a one-line note naming the difference.
- Rationale: the MG-929 header names MG-935 as the hand-over; byte identity outranks de-duplication.

## R4. Primary and MDE

- Decision: `wilcoxonSignedRank(d)` (or `signTest(d)` with `fallback_active`), `hodgesLehmann(d, RESAMPLES)`,
  `mde([n](e){ return powerWilcoxon(n, e)["power"]; }, 0.8, 0.0, 5.0)` with the note "power 0.8 not reached for d <= 5
  at n = N; the value is the bound" when none.
- Rationale: these are the MG-899/MG-901 parity-validated ports of the same stats.py functions.

## R5. Holdout lookup and the not_estimable-before-call case

- Decision: the step list finds the holdout (caller folder or `corpus.holdout_verify` plus the unseal exclusions), calls
  `ctx.check("holdout", ...)` as today, and on a problem writes steps.json with `context.holdout_problem` and no calls;
  the analysis then returns `{outcome: not_estimable, reason, coverage: [{stratum: H, status}]}` and writes no other file.
- Rationale: the custody logic stays where it is until G6 ports corpus.py; the result still comes from the one source.

## R6. Exclusions, statuses and order

- Decision: the step list calls `ctx.exclude(f"{stratum}:{song}:{seed}", reason)` exactly as today and records each
  (song, seed) status (`ok`, `excluded`, `refused`) in steps.json `calls[]`; the analysis rebuilds `excluded` for the
  secondary from steps.json in call order.
- Rationale: runner exclusions are a runner API; the analysis needs the same list for the secondary block.

## R7. Root files read by the analysis

- Decision: `--root DIR` names the repository root; the analysis reads tests/r6/metamorphic/levels/manifest.json,
  frozen.json and scripts/experiments/validated_methods.json there (12 clusters when unreadable, as today).
- Rationale: the old script read them from `ctx.root`; these are frozen repository files, not studio outputs.

## R8. Bounded runs on both sides

- Decision: the new side bounds through `--test-overrides` (CONSTRUCTS, MAX_SONGS, SEEDS, RESAMPLES); the oracle side
  uses the exported old script with the same line replacements the old bounded test applies (class P planted copy).
- Rationale: the old script has no overrides mode; the old test already plants exactly these edits.

## R9. JSON and hashes

- Decision: run files through canonjson's Python writer (D8); `h_manifest_sha256` = sha256 of
  `json.dumps(manifest, indent=1, sort_keys=True)` bytes produced by the same writer (no `clean` applied, as today).

## R10. C13 raw table

- Decision: written only when steps.json context `mode` is `registered`, with the stats.py `raw_row`/`write_raw_table`
  port (MG-904 if on main at implementation, else the M1 entry.cpp port per D4): reference `threshold_0.8`, skipped
  `[aggregation]`, ok when the song status is `ok` or `inapplicable`.

## R11. Equivalence inputs

- D: tests/fixtures/mgl/genres/*.mgl (non-registered) on a planted root as the stand-in holdout folder and at
  tests/fixtures/r6/main/songs, planted manifest/frozen built from those songs (match) and with one changed entry
  (mismatch); dev seeds not on a registered list where the run is bounded, else the entry's own seeds on dev songs.
- P: the old test's Sim cases re-expressed as planted recorded files (respond, contrary, null, crash, mismatch,
  control holds, fallback, sealed and missing holdout).
- S: synthetic stand-in songs (tests/r6 standin.py) only; estimates not written into the report.
- Never out/r6-holdout, its backup, sealed briefs, or a registered run.
