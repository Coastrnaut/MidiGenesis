# Contract: MG-191 arrangement tools

| tool | class | capabilities |
|---|---|---|
| `arrangement.roles` | read_only | score.read |
| `arrangement.density` | read_only | score.read |
| `arrangement.orchestrate` | read_only | score.read |
| `arrangement.templates` | read_only | catalog.read |
| `arrangement.sections` | read_only | catalog.read |
| `arrangement.transition` | read_only | catalog.read |
| `arrangement.apply` | candidate_write | candidate.write, score.read |

## Guarantees

1. Read-only tools never change a session (project and candidate revisions unchanged); figures are measurements of the score.
2. The orchestration preview never changes locked parts or locked notes and stores nothing.
3. Transition events lie inside `window` (ending at the boundary).
4. `arrangement.apply`: candidate only through `mgl::applyTransaction` (locks, base revision); `scope.changed` ⊆ `scope.declared`;
   every other part, the sections, chords and meters are identical to the base, otherwise the candidate is discarded.
5. Deterministic; results <= 256 KiB.

## Errors

`mcp.workspace.*`, `mcp.inspect.not_open|candidate_mismatch`, `mcp.arrangement.source` (template and spec both/neither),
`gen.unknown_form`, `gen.bad_template`, `gen.bad_window`, `gen.unknown_transition`, `mcp.context.*`,
`mcp.arrangement.empty_change`, `mcp.arrangement.duplicate_track`, `mcp.arrangement.scope`, transaction refusals
(`mgl.tx.locked_track|unknown_track|stale_revision|range`).
