# Contract: MG-188 harmony tools

| tool | class | capabilities |
|---|---|---|
| `harmony.progression` | read_only | catalog.read |
| `harmony.voicing` | read_only | catalog.read |
| `harmony.modulation` | read_only | catalog.read |
| `harmony.substitute` | read_only | catalog.read |
| `harmony.cadence` | read_only | catalog.read |
| `harmony.apply` | candidate_write | candidate.write, score.read |

Inputs and outputs: data-model.md. All results <= 256 KiB; deterministic for identical inputs (seeded where random).

## Errors

`grammar.bad_request|duration|no_cadence` (theory), `mcp.context.bad_tonic|unknown_scale|bad_chord` (with pointer),
`mcp.harmony.bad_roman` (`/romans/<i>`), `mcp.harmony.locked_index` (`/locked/<i>`, index out of range), `mcp.harmony.same_key`,
`voicelead.*` / `theory.*` voicing failures, `mcp.harmony.locked_bar` (plan lock range), `mcp.harmony.unknown_harmony`,
`mcp.workspace.transaction_refused: mgl.tx.locked_chord|stale_revision|bar_range|...`, workspace codes.

## Lock rules (harmony.apply)

1. A revision whose `bar` lies in any `locks` range of the named plan harmony is refused before any change.
2. The transaction (one `revise_chord` per revision, in order) is all-or-nothing; locked chord events in the score are refused
   by the engine; the base revision must match.
3. Nothing is written to disk; the project in the session is unchanged; on refusal no candidate is stored.
