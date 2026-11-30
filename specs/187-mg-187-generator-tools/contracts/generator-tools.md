# Contract: MG-187 generator tools

| tool | class | capabilities | purpose |
|---|---|---|---|
| `generator.describe` | read_only | catalog.read | `strategy` → catalog record with parameter specs |
| `generator.run` | read_only | catalog.read | any strategy over a context → notes + provenance |
| `generator.melody` | read_only | catalog.read | strategy enum = strategies with role lead; default `contour_arch` |
| `generator.bass` | read_only | catalog.read | role bass; default `bass_octave` |
| `generator.drums` | read_only | catalog.read | roles drums, percussion; default `drums_four_on_floor` |
| `generator.chords` | read_only | catalog.read | roles chords, piano, pad, strings; default first `hp_*` strategy serving chords, else first |
| `generator.arpeggio` | read_only | catalog.read | role arpeggio; default `arp_up` |
| `generator.apply` | candidate_write | candidate.write, score.read | region of a track regenerated with a strategy → workspace candidate |

Defaults fall back to the first strategy of the enum when the preferred id is not registered. A convenience tool passes the
first role of its role set that the chosen strategy serves.

## Errors

`registry.unknown`, `registry.disabled`, `registry.unknown_param` (`/params`), `registry.param_range` (`/params`),
`mcp.generator.duplicate_param`, `mcp.context.unknown_scale` (`/key/scale`), `mcp.context.bad_tonic` (`/key/tonic`),
`mcp.context.bad_chord` (`/chords/<i>`), `mcp.context.register` (`low >= high`), `mcp.generator.too_many_notes`,
`mcp.generator.region` (section xor bar range), `mcp.generator.section_override`, transaction refusals
`mcp.workspace.transaction_refused: <mgl.tx.*>`, workspace codes. Strategy failures are passed through with their code.
