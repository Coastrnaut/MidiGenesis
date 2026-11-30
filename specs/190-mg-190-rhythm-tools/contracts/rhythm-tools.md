# Contract: MG-190 rhythm tools

| tool | class | capabilities |
|---|---|---|
| `rhythm.drums` | read_only | catalog.read |
| `rhythm.groove` | read_only | catalog.read |
| `rhythm.accent` | read_only | catalog.read |
| `rhythm.polyrhythm` | read_only | catalog.read |
| `rhythm.fill` | read_only | catalog.read |
| `rhythm.apply` | candidate_write | candidate.write, score.read |

## Guarantees (read-only tools)

1. `passage.meter` equals the requested meter; `passage.end_tick - passage.start_tick == passage.bars × passage.ticks_per_bar`
   and `passage.bars` equals the requested bars.
2. Every returned note satisfies `passage.start_tick <= start` and `end <= passage.end_tick`.
3. `rhythm.accent` changes velocities only. `rhythm.groove` with `template` keeps count, pitch and bar of every note; with
   `feel` keeps pitch and duration of every input note; differences are counted in `preservation`.
4. Identical requests give identical results; all randomness comes from `seed`. Results <= 3 000 notes and <= 256 KiB.

## Guarantees (rhythm.apply)

Candidate through `mgl::applyTransaction` only (locks, base revision); its plan meters, sections and total bars equal the base
(`preservation`), otherwise the candidate is discarded. Nothing is written to disk.

## Errors

`mcp.context.*`, `mcp.rhythm.span` (`/notes/<i>`), `mcp.rhythm.groove_choice`, `mcp.rhythm.cycle`, `mcp.rhythm.window`,
`mcp.rhythm.grid`, `mcp.rhythm.pitches`, `mcp.rhythm.too_many_notes`, `mcp.rhythm.meter_changed`, library codes
(`gen.inexact_poly`, `gen.bad_window`, `groove.infeasible`), `mcp.generator.region`, `mcp.generator.section_override`,
workspace and transaction refusals (`mgl.tx.locked_track|locked_section|stale_revision|unknown_track`).
