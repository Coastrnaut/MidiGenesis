# Contract: the tuning under a lock (MG-4818)

Default wording for the owner; A and B are tuning names, "12 equal semitones" stands for no tuning.

| Place | Text |
|---|---|
| Refusal of a command, window or MCP (`locks.refused`) | the shared refusal of MG-3558, with the part: `the song's tuning would change from A to B, and track 'Lead' is locked` |
| ... when the key changes with it | `the key would change from D major to E major and with it the pitches of the song's tuning A, and track 'Lead' is locked` |
| ... when key and tuning change | `the key would change from D major to E major and the song's tuning from A to B, and track 'Lead' is locked` |
| ... same name, other shifts, same key | `the song's tuning A would get other pitches, and track 'Lead' is locked` |
| Refusal by a song folder (`ws.service.locked`) | `change alters locked material: tuning; ` and the text above |
| Merge | the setting `mgl.tuning` is left out with the reason `locked` |
| Hint of the note | `for the usual semitones write TUNING EQUAL 0 100 200 300 400 500 600 700 800 900 1000 1100` |
| Note `mgl.compile.tuning_kept` | `the plan has no TUNING, so the song keeps its tuning A` |

The note appears: `mgl compile --base` on stderr; plan editor and composer workbench in the status line; `studio plan apply` in
`warnings`; MCP compile in `heard`.

A kept tuning that needs more channels than a MIDI file has is refused with `mgl.compile.tuning_channels`.
