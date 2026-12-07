# Contract: E01, E07 and E44 entries (MG-939)

## Commands (each entry)

- `mg_evidence entry describe --entry E01|E07|E44` -> `mg.entry.describe/1` (constants of data-model.md and the
  overridable list).
- `mg_evidence entry analyze --entry E01|E07|E44 --run DIR [--test-overrides FILE]` -> writes the run files (E01
  hashes-<config>.tsv, mismatches.json; E07 units.json, roundtrip-paths.json; E44 realisations.json, matrix.json) and
  prints the result; exit 7 `entry.refused.overrides_registered` in a registered run; recorded-input refusals give the
  technical-failure record.

## Expected call plans

- E01 old: `--help` per present configuration; `reproduce --mgl <unit0> --seed <seed0>` per configuration; per unit
  and seed: four arms' `snapshot --input <plan> --seed S --out <f>.mid --overwrite`, five perturbations, `metrics
  --mgl <plan> --seeds S` in release and core-release. Declared: one `smf diff --what events` per compared pair.
- E07 old: `--help`; per unit `export --input <plan> --seed S --format package --out <pkg>` and `snapshot --input
  <a.mid> --out <b.mid> --overwrite`; recorded plans the same. Declared: one `smf diff --what notes [--drop-report]`
  per observed unit.
- E44 old: `--help`; per song, seed, family `validity matrix --input <song> --seed S --engine-family F` (timeout
  300); per recorded plan `validity matrix --input <plan> --seed 20261203`. Declared: none.

## Studio keys read (condition 9)

- E01: `result.commands[].id`; snapshot `result.output.sha256`; smf diff `result.identical`,
  `result.first_difference` (`track_name` and the whole object); reproduce `result.build.compiler|fpMode|buildType|
  engineVersion`; metrics `result.values`.
- E07: `result.commands[].id|summary`; smf diff `notes_a, notes_b, exact, lost, added, diffs, f1, tempo_identical,
  metre_identical, reported, unreported, drop_items`.
- E44: `result.commands[].id`; validity matrix `result.pieces[0].piece_sha256|values`, `result.columns`,
  `result.skipped`, `result.manifest.metric_registry_size`, `result.engine_family.engine_cells|substituted|
  kept_declared|fallback|authored_cells|own_engine|fallbacks[].refusing_engine|diagnostic|notes_sha256`.

## Optional keys (FR-018, FR-019)

- smf diff `result.first_difference` is required and null when identical. E44 `result.engine_family` is present
  only with `--engine-family` (absent for recorded plans run without a family, per the MG-897 schema). The E44
  census and label keys follow the C29-fixed reading once C29 is on main. Every other key above is required.
