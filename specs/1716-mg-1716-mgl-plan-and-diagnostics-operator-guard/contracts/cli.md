# Contract: MG-1716 CLI behaviour

| Command | Exit | Output |
|---|---|---|
| `mgl format P --out P` (or `./P`, absolute P) | 2 | `error: --out names the input file '<P>'; format never overwrites the plan it reads`; P unchanged |
| `mgl format P --out NEW` | 0 | NEW written (unchanged) |
| `mgl validate` 4-bar plan with `PATCH TRACK LEAD BAR 9` | 5 | `error mgl.patch.beyond_song: patch bars 9..9 start after the last bar of the song (bar 4)` |
| `mgl validate` plan with `PATCH TRACK NOSUCH BAR 1` | 5 | `error mgl.patch.unknown_track` (unchanged) |
| MCP `mgl.validate` same plan | - | `ok: false`, code `mgl.patch.unknown_track` (unchanged) |
