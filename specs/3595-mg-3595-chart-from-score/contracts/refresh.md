# Contract: chart refresh (mg.chart.refresh/1)

## Core (Qt-free, mg_core)

`Result<RefreshResult> mg::ws::chartproj::refreshFromScore(const Composition& score, std::string revision = {})`
returns the result. Every verdict, refusals included, is a successful result. An error is returned only for an
internal fault. `Json toJson(const RefreshResult&)` serialises it with sorted keys.

## CLI

`studio chart from-score --project DIR [--branch B | --revision R] [--json]`

| Exit | When |
|---|---|
| 0 | unchanged, delta or refused (`result` holds the object) |
| 2 | usage: `studio.usage.snapshot` (both given), `studio.usage.revision` |
| 3, 4, 5, 7 | workspace errors through the shared studio mapping (no project, unknown revision, damaged or busy store) |

It is read only (`sideEffect` read) and the base revision is the one addressed.

## MCP

Tool `chart.from_score`, read only, permission `mgl.read`.
- Input: `{project_id}` (required), the song workspace id the server is bound to.
- Output: the same object.
- Errors:
  - `chart.from_score.input` (schema);
  - `chart.from_score.unknown_project` (another id);
  - `mcp.song.unavailable` (no bound song).

## Codes

| Code | Meaning |
|---|---|
| `chart.project.no_source` | MG-3573: the score keeps no chart source or dialect. |
| `chart.refresh.source_mismatch` | The kept SHA-256 is not the text's. |
| `chart.refresh.timing_version` | The kept timing rules are not `mgchart-timing/1`. |
| F1 error codes | chart_check blocks the source; `diagnostics` holds F1 findings. |
| the build's own code | The source does not expand (for example `chart.expand.*`). |
| `chart.refresh.unrepresentable` | A difference other than notes and controls of existing lanes; `mismatch` names the first. |
| `chart.refresh.untraced` | A note of the rebuilt chart has no trace (an internal fault); refused, never a delta without traces. |
| `chart.refresh.not_reproduced` | The delta does not reproduce the score (duplicate note ids, internal fault). |
