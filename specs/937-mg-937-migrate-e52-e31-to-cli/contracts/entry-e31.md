# Contract: `mg_evidence entry` for E31 (MG-937)

| command | arguments | exits |
|---|---|---|
| `entry describe --entry E31 [--json] [--test-overrides FILE]` | constants census | 0, 2, 7 |
| `entry step --entry E31 --step briefs --run DIR --root DIR [--test-overrides FILE]` | writes steps/briefs.json, ID-A/B/C.json, base.mgl | 0, 2, 3, 5, 7 |
| `entry analyze --entry E31 --run DIR [--root DIR] [--test-overrides FILE]` | writes albums.json, conformance.json, orders.json, raw.json, result.json | 0, 2, 3, 5, 7 |

Studio calls per brief and seed (unchanged argv, order, count, early stops): arm A `ctx.workspace_import` of the first
song, `auto album --project WS --album-brief ID-A.json --provider offline --seed S`, `auto log --project WS --run R`,
per track branch `export --project WS --branch B --format mid --out DIR --overwrite`, `album links --project WS`; arms
B and C `ctx.workspace_import` of base.mgl, `album create --project WS --file ID-B|C.json`, six `album add-track
--project WS --mgl SONG --id tK`, `album arc --project WS --order-profile classic-v1`, `album relations`, `album
duplicates`, `album links`, per track `export`. No provider other than offline.

Optional keys (strict-reader rule, condition 10): filled at implementation from the emitter source, one row per key read: key | emitter src file:line | omission condition | old default kept. Every key not listed here is required (missing = exit 5, technical-failure record naming key and file).

## Implementation revision (2026-12-07)

No `entry step` and no `--root`: the step list derives the briefs and writes the album files to the old temp names;
steps.json lists `context{no_release, fallback_active}`, `briefs[{id, songs, related}]` and per cell and arm the
call numbers and import exits. Overridable: ALBUMS, SEEDS_USED; others `entry.validation.override_fixed` (exit 5).

| key read | required/optional | emitter | omission condition | old default kept |
|---|---|---|---|---|
| auto album `result.checks`, `outcome`, `evaluations` | required | src/composer/autonomous_album.cpp:144-167 | never on exit 0 | - |
| auto album last check `items` | optional | src/composer/autonomous_album.cpp:257 | a run with no loop check | {} |
| auto log `result.records` | required | src/cli/studio_auto.cpp:502 | never on exit 0 | - |
| auto log record `step`, `kind`, `evaluation.sequence_percentile` | optional | src/cli/studio_auto.cpp:502 | per record kind | percentile unchanged |
| album arc `result.arc.percentile` | required | src/cli/studio_album_arc.cpp:53 | null = unknown | - |
| album relations `result.pairs` | required | src/analysis/album_relations.cpp:416 | never on exit 0 | - |
| relations pair `key`/`tempo` `.outcome` | optional | src/analysis/album_relations.cpp:416 | per declared relation | {} |
| album duplicates `result.report.pairs` | required | src/analysis/album_duplicates.cpp:401 | never on exit 0 | - |
| duplicates pair `verdict` | optional | src/analysis/album_duplicates.cpp:361 | - | not flagged |
| album links `rate_over_chance`, `contour_over_chance`, `error.code` | optional | none (no `album links` in this build) | always | None / "exit N" |
