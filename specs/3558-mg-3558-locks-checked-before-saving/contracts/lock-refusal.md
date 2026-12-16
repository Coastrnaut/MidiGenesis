# Contract: the lock refusal

Function: `Status checkLocksBeforeSaving(const Composition& before, const Composition& after)`; ok, or the code `locks.refused`.

Text: `the change touches locked material, so nothing was saved. Unlock it first, or leave it out of the change: PART; PART.`
What to do stands before the list, because the MCP tools cut a text after 512 characters.

| Lock | Part |
|---|---|
| track | `track 'Bass' is locked (bars 3-4 would change)` or `(its settings would change)` |
| note | `note 17 of track 'Lead' in bar 5 is locked` |
| chord | `the chord G7 in bar 2 is locked` |
| section | `section 'Chorus' (bars 9-16) is locked (track 'Bass' would change in bars 9, 11-12)` |
| region lock | `region lock rl1 (bars 5-6, reason: approved melody) is set (track 'Lead' would change in bar 5)` |
| lost region lock | `region lock rl1 (bars 5-6, reason: approved melody) would be lost` |
| unreadable | `the region locks stored in the song cannot be read, so nothing in it may change` |

Bars count from 1. When only chords differ, the part says `its chords would change`. Another tempo, metre or key in the locked bars is added in the same way: `its tempo and key would change from bar 9`, where the bar is the first locked one in which it differs. A controller value, bend, pressure or program change set before the locked bars and still in force there reads `track 'Lead' would enter bar 9 with another sustain pedal`, and what to do is then `Unlock it first, leave it out of the change, or set the value back before the locked bars: `. When a compiled plan would lose controllers of locked bars it is `It has controllers, and compiling a plan keeps none but those that a PATCH in the plan writes. Unlock it, or change the song with a patch instead: `. Two locked sections with one name are two parts. At most eight parts, then `and N more`.

| Command | Where the text goes | Result |
|---|---|---|
| `beat-feel`, `pipeline --project --out` | stderr, `error: [locks.refused] ...` | exit 5, no file |
| `mgl compile --base`, `mgl patch` and its dry run | stderr, `error: [locks.refused] ...` | exit 5, no file |
| MCP tools that store a candidate | `mcp.workspace.transaction_refused` with `locks.refused: ...` | no candidate |
| `edit.preview` | `refusal.code` = `mcp.edit.refused`, as for every refused edit, with the message `locks.refused: ...` | `ok` false |
| `mgl.compile_candidate` | `mcp.compile.locked` with the same text | no candidate |
| `evolve.search` | an individual with `rejected` = `locks.refused` | not stored |

`beat-feel` prints, only when the number is above 0: `note: N notes would have moved into locked bars and stayed where they were`.
