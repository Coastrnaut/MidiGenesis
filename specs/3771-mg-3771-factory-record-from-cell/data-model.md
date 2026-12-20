# Data Model: Factory record from-cell (MG-3771)

## run-id.json (run folder, new)

| Field | Type | Rule |
|-------|------|------|
| schema | text | `mg.factory.run_id/1` |
| run_id | text | `run-YYYYMMDDTHHMMSSZ-<arm label first 12 hex>`, written once at planning |
| created_utc | text | `YYYY-MM-DDTHH:MM:SSZ` |

## Attempt record (mg.factory.attempt/1) additions

| Field | Type | Rule |
|-------|------|------|
| run_id | text | present when the run folder has run-id.json |
| build.version | text | the running build's version (engine version without the `midigenesis ` prefix) |
| build.commit | text | the build's source commit |
| build.binary_sha256 | text | the running program's sha256 (RunOptions::programSha256) |
| build.gated | bool | true only with `--gate-ref` |
| build.gate_ref | text | present only when gated |

## Song header (mg.factory.song/2) built by from-cell

Fields and sources as spec FR-002. Extra block:

| Field | Type | Rule |
|-------|------|------|
| from_cell.schema | text | `mg.factory.from_cell/1` |
| from_cell.attempt | int | the attempt used |
| from_cell.fallbacks | list of {field, source} | one per fallback; empty for a new run |

Fallback field names: `run_id`, `build.version`, `build.commit`, `build.binary_sha256`, `build.gate_ref` (source
`--gate-ref`), `build.gated` (source `not recorded`), `time.send`, `time.result` (sources `started_at`/`ended_at` or
`now`).

## Song folder after from-cell

record.json, events.jsonl (seq 1 send, seq 2 result), request.txt, system.txt (when the cell has one), reply.txt.
State replied.
