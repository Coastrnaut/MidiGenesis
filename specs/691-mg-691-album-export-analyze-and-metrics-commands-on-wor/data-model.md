# Data model: MG-691

## Export manifest (`mg.studio.export_manifest/1`, file `song.<format>.manifest.json` or `album.export.manifest.json`)
| Field | Type | Rule |
|---|---|---|
| schema | string | `mg.studio.export_manifest/1` |
| format | string | mid, musicxml, mgproj, archive, package, album |
| revision | object | `{token, branch, content_hash, score_hash}` (song) |
| album | object | album only: `{token, tracks:[{id, branch, song_revision}]}` |
| engine_version | string | `midigenesis <version>` (ws::kEngineVersion) |
| files | array | `{name, bytes, sha256}` sorted by name; names relative to `--out` |
| reproducible | bool | false for archive only |
No time stamp, no absolute path. Serialised with sorted keys and a trailing newline.

## Analyze result (`mg.studio.analyze/1`)
`{schema, interpretation: "diagnostic, not quality", scope: all|baseline, source, report}` where `source` is
`{revision: {token, branch, content_hash, score_hash}}` and `report` is `mg.registry_report.v1` (restricted to the
baseline ids for scope baseline), or with seeds `{..., seeds: mg.analyze_seeds.v1}`.

## Metrics result (`mg.studio.metrics/1`)
`{schema, interpretation, source, registry_size, known, values: {id: number|null}, unknown: [ids sorted]}`; with seeds
values are the per-metric means (null when no known value) plus `seeds` and `realisations`.

## Album check result
`{outcome: pass|fail, revision: {token, number}, order: mg arc report JSON, palette: {status, palette_programs,
tracks: [{id, outcome, programs, off_palette}], unused_parts}}`.

## State transitions
Album: none -> revision 1 (create) -> revision n+1 (add-track, order --apply). Song revisions: add-track creates a
branch `album-<id>` with its first version. Exports, analyze, metrics, check: no state change.
