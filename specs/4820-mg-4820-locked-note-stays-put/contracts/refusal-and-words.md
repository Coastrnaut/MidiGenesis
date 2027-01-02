# Contract: the refusal and the named words

Visible wording is a default for the owner.

| Where | Text |
|---|---|
| Files (`locks.refused`) and the end of a song folder's refusal (`ws.service.locked`) | `note 12 of track 'LEAD' in bar 1 is locked (it would move to track 'LOW')` |
| Going back to a version where the note is in another track | `going back would change locked material: note:12; note 12 of track 'LEAD' in bar 1 is locked (it would move to track 'LOW'); unlock it first, then go back; nothing was stored` |
| `mgl compile --base`, standard error, exit 0 | `note: The words fitted to the melody were dropped (LEAD: "'la-la"); the base song keeps them.` |
| the same, when `--project` writes over the base | `note: The words fitted to the melody were dropped (LEAD: "'la-la").` |
| MCP `mgl.compile_candidate`, song, in `heard` | `... were dropped (...); the version it was made from keeps them.` |
| MCP `mgl.compile_candidate`, opened project, in `heard` | `... were dropped (...); the opened project keeps them.` |

A song folder's refusal names at most eight such notes, then "and N more".
