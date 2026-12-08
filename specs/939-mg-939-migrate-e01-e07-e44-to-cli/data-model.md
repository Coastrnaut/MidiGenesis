# Data model: E01, E07 and E44 migration (MG-939)

## steps.json (mg.entry.steps/1)

- E01 steps: `catalog` (per configuration), `label`, `snapshot` (arm, unit, seed, perturbation), `diff` (pair,
  unit, seed), `metrics` (configuration, unit, seed); context {seeds, have (configurations with binaries), units
  [{unit, kind}]}.
- E07 steps: `catalog`, `export`, `reimport`, `diff` (unit, kind, seed, stratum census|recorded); context {units,
  recorded selection}.
- E44 steps: `catalog`, `matrix` (unit, seed, family or none for plans); context {songs, recorded selection}.

## Records (unchanged from the old scripts)

- E01: coverage {unit, seed, arm, status}; hash table rows {unit, kind, seed, sha256} with the two header lines;
  mismatch {unit, kind, seed, arms, sha256, engine, first_difference}; perturbation rows; metric rows; secondary
  {repeat_identity, fp_fast_identity, metric_identity, mismatches_by_engine, mismatches, rt_c20_1, build_labels,
  units, authorship}; result outcome/primary/coverage/reason.
- E07: unit row {unit, kind, seed, label, status, notes_a, notes_b, exact, lost, added, diffs, f1, tempo_identical,
  metre_identical, reported, unreported, drop_items}; units.json; roundtrip-paths.json {export, decompile, recorded,
  recorded_items}; secondary {tempo_metre, drop_report, paths, recorded, rt_c08_2, rt_c19_2, musicxml_f1,
  authorship}.
- E44: realisation row {unit, seed, family, status, piece_sha256, notes_sha256, counts, fallbacks, values, skipped,
  manifest}; realisations.json; matrix.json {metrics, rho, n}; secondary blocks (eigenvalues, kaiser, components,
  clusters, partners, excluded, control, null, stability, recorded_plans, product_skipped, bootstrap_estimate_fast,
  fast_minus_toolkit, families, dedup_sensitivity); primary.

## Constants (describe)

- E01: ENGINE_DIRS, SONGS, SONG_IDS, N_SEEDS, COMMANDS, ARMS, DECISIVE, PERTURBATIONS (overridable: ENGINE_DIRS,
  SONG_IDS, N_SEEDS).
- E07: ENGINE_DIRS, SONGS, SONG_IDS, SEED, COMMANDS, X8, DEVIATIONS, RT_C19_2_REASON (overridable: ENGINE_DIRS,
  SONG_IDS).
- E44: SONGS, SEEDS, FAMILIES, FAMILY_COUNTS, COLLAPSED, DEDUP_LABEL, SEED, RESAMPLES, NULL_SHUFFLES, PLAN_SEED,
  CONTROL, TIMEOUT, DEVIATIONS (overridable: SEEDS, RESAMPLES, NULL_SHUFFLES).
