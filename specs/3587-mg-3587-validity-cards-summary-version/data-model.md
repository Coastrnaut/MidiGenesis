# Data model: MG-3587

- **Fold index** (`results/validity/index.json`, `mg.r6.validity_index/1`): `entries[]` (entry, state, outcome,
  standing, file), `files[]` (entry, file, sha256, source_result, source_result_sha256, source_side, source_side_sha256),
  `not_run[]`, `refused[]`.
- **Card-results file** (`results/validity/E-41.json`): entry, entry_hash, schema, `metrics[]` {metric, relations{name: verdict}}.
- **Metric cards**: `index.md` plus one `<metric>.md` per registered metric (133).
- **Summary rows**: metric, field, verdict, card-results file, source result (failing and undetermined tables);
  cluster, metrics, card-results file, source result (redundancy table).
- **Kept version**: `previous-untested-1488/index.json`, `version.json` (`superseded_by` names the new version's counts).
