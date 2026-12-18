# Data model: MG-3586

- Manifest (`mg.entry.capture/1`): `files.validity_levels.json` (sha256 of the current file);
  `superseded.validity_levels.json[]` of `{sha256, until, reason}`.
- Fixture (`midigenesis.r6.validity_levels.v1` under `result`): `columns[]` (metric ids), `pieces[].values[]` (one value
  per column), `song.repetition.<metric>[]` (per level), `manifest.metric_registry_size`,
  `manifest.relation_declarations_sha256`.
