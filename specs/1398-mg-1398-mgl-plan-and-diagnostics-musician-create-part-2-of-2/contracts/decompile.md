# Contract: `midigenesis mgl decompile` (MG-1398)

`midigenesis mgl decompile SONG.mgproj|SONG.mid [--out FILE] [--json] [--notes]`

| Input | Result |
|---|---|
| project with a plan that gives this song | the plan in canonical form |
| project with a plan that gives another song or an error | exact notes, warning `mgl.decompile.plan_not_used` |
| project without a plan, MIDI file, or `--notes` | exact notes, as before |

Project header field: `"mglPlan"`, a string with the canonical plan text, written only by `mgl compile --project` and
`mgl import --project`.
