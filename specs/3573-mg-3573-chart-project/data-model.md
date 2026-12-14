# Data model: MG-3573

- **Chart version metadata** (score metadata): `mgchart.source` (exact bytes), `mgchart.source_sha256`, `mgchart.dialect`, `mgchart.timing`, `mgchart.writer` (non-empty), plus MG-3571's `mgchart.credit`.
- **Note provenance**: motif id `chart:<event id>@<placement id>` or `chart:derived`; writer and source hash at song level.
- **PlacementEdit**: placement id, key (`up` | `vel`), integer value.
- **CopyResult**: new text and the copy's name `<pattern>_<n>`.
