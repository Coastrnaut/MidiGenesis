# Data model: MG-722

- **Metamorphic result** (`midigenesis.r6.validity_metamorphic.v1`): schema, component, outcome, seed (string),
  cases, metrics [ids], relations [keys], runs [Run row], skipped [{metric, relation, reason}], totals {pairs, passed_pairs,
  violation_pairs, not_checkable_pairs, unchecked_pairs}, manifest.
- **Run row**: the harness report `midigenesis.r6.property_run.v1` (MG-711 reportJson) plus `counterexample_files`
  ([relative names], empty without `--out`) and `outputs` ([{format, bytes, sha256, written}]).
- **Levels result** (`midigenesis.r6.validity_levels.v1`): schema, outcome, seed, song_id, input_sha256, columns
  [metric ids], pieces [{construct, level, status (ok|inapplicable|inconsistent), reason, label, piece_sha256, values
  [number|null]}], song {construct: {metric: [value per level]}}, skipped, manifest.
- **Matrix result** (`midigenesis.r6.validity_matrix.v1`): schema, outcome, columns, pieces [{piece: "head",
  piece_sha256, values}], song {values}, unknown (count of null cells), skipped, manifest.
- **Validity manifest** (`midigenesis.r6.validity_manifest.v1`): command, build {buildType, compiler, engineVersion,
  fpMode, qt, sourceCommit}, preset null, preset_source, binary_sha256 null, seed, cases (metamorphic), relation_declarations_sha256,
  metric_registry_size.
- Outcome rules: violations > incomplete > pass (spec Edge Cases).
