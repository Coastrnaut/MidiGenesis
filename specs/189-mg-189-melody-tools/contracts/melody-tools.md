# Contract: MG-189 melody tools

| tool | class | capabilities |
|---|---|---|
| `melody.motif` | read_only | catalog.read |
| `melody.phrase` | read_only | catalog.read |
| `melody.constrained` | read_only | catalog.read |
| `melody.vary` | read_only | catalog.read |
| `melody.counterpoint` | read_only | catalog.read |
| `melody.apply_motif` | candidate_write | candidate.write, score.read |

## Guarantees (read-only tools)

1. Every returned note satisfies `span.start_tick <= start`, `end <= span.end_tick`, `low <= pitch <= high`.
2. Adjustments made to generator output are reported in `adjustments` (`shortened`, `folded`, `dropped`).
3. Identical requests give identical results; all randomness comes from `seed`.
4. Results <= 3 000 notes and <= 256 KiB.

## Errors

`mcp.context.*` (key, chords, register), `mcp.melody.span` (`/notes/<i>`), `mcp.melody.register` (`/notes/<i>`),
`mcp.melody.length_mismatch` (motif vs rhythm), `mcp.melody.bad_pitch` (`/motif/<i>`), `mcp.melody.bad_duration`
(`/rhythm/<i>`), `mcp.melody.bad_pitch_class`, generator codes (`search.*`, `counterpoint.*`, `phrase.*`), workspace and
transaction refusals (`mgl.tx.unknown_theme|locked_track|locked_section|stale_revision`).
