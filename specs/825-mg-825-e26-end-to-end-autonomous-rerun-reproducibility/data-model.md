# Data model (MG-825)

- **Arm**: `{name: "A"|"A_repeat"|"B", steps: [{name, exit_code}], bundle: path or null, content_root, not_run: [entry]}`.
- **Pair comparison** (from `compare_bundles`): `{outcome: identical|content_differs|invalid_bundle,
  content_differences: [{path, kind, offset?}], environment_differences: [{path, fields}]}`.
- **Mismatch**: `{pair: "A-B"|"A-A_repeat", path, kind, offset, entry, stage, lineage}`.
- **Census** `census.json` (`mg.r6.e26.census/1`): per pair `{content_files, identical, identity_rate, mismatches}`,
  the three content roots, `not_run` per arm, environment differences by field, control record.
- **Control**: `{token_path: "control/e26-token.txt", detected: bool, differences: [paths]}`.
- **Result** `result.json`: `outcome` (support | contrary | not_estimable), `primary: {metric: "file identity rate A vs
  B", estimate, mde: "not_applicable (census)", content_roots}` with no p, `secondary: {repeat_identity_rate,
  environment_fields, stage_seconds (per arm and entry stage, from the raw run manifests), not_run_counts, control}`, `coverage` (one row per arm), `family: null`, `moves: []`.
