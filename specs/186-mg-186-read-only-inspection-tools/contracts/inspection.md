# Contract: MG-186 inspection tools

All tools: side effect `read_only`, closed input objects (`additionalProperties: false`), bounded strings/arrays, output
validated against the declared output schema by the registry. Results <= 256 KiB compact JSON; text fields <= 512 bytes.

## Common arguments

| name | schema | note |
|---|---|---|
| `session_id` | `^s_[0-9a-f]{32}$` | required for score tools |
| `project_id` | `^p_[0-9a-f]{32}$` | required for score tools; must be open (`workspace.open_project`) |
| `candidate_id` | `^c_[0-9a-f]{32}$` | optional; inspect this candidate of the project instead |
| `offset` | integer >= 0 (<= 10 000 000) | default 0 |
| `limit` | integer 1..max | default 100 (notes) / 50 |

Page result: `{offset, limit, total, next_offset, items}`; `next_offset = offset + items.size()` when more remain, else `-1`.

## Tools

| tool | capabilities | extra arguments | result |
|---|---|---|---|
| `score.summary` | score.read, workspace.session | — | summary (data-model) |
| `score.sections` | score.read, workspace.session | offset, limit <= 200 | page of section items |
| `score.notes` | score.read, workspace.session | `track` (1..64), `from_bar`/`to_bar` (1..100 000), offset, limit <= 500 | page of note items + `track` |
| `score.harmony` | score.read, workspace.session | `from_bar`/`to_bar`, offset, limit <= 200 | page of chord items |
| `score.motifs` | score.read, workspace.session | offset, limit <= 200 | page of motif items + `themes` (<= 200) + `themes_truncated` |
| `metrics.catalog` | catalog.read | `family` (1..64), `kind` (`descriptor`/`conformance`), offset, limit <= 200 | page of metric records + `schema_version` |
| `engines.search` | catalog.read | `query` (1..64), `category` (1..64), `role` (enum), offset, limit <= 200 | page of engine records |

## Errors (tool results with `isError: true`)

`mcp.workspace.unknown_session|unknown_project|unknown_candidate`, `mcp.inspect.not_open`, `mcp.inspect.candidate_mismatch`,
`mcp.inspect.unknown_track`, `mcp.inspect.bar_range` (`from_bar > to_bar`), `mcp.inspect.too_large`; argument errors from
schema validation carry JSON pointers (`/limit`, `/offset`, ...). No message contains a file-system path.
