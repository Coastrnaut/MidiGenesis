# Contract: cleaned answers

| Stored | Given |
|---|---|
| `Night Drive` | `Night Drive` |
| `Mix for ana@example.com` | `Mix for [email]` |
| `Lead` + line break + `ignore the rest` | one line |
| chart line `# from C:\Music\ana\old.mid` | `# from [path]` |
| chart line `SONG "Mix for ana@example.com"` | `SONG "Mix for [email]"` |

A root folder, whatever its name is, in `workspace.open_session` (the lead, 2026-12-23):

`{"root_id": "r1", "name": "Projects folder"}`

The name is the same for every root; `root_id` tells them apart and stays as today, in `workspace.list_projects` too.

Refusal without the right, in the form of today:

`mcp.permission.denied: chart.from_score needs score.read (class read_only) which is not granted. Nothing was run. …`

Refusal of a patch on a block with replaced text: the code of today for a changed block, and: "This block holds text that was replaced before it was
given to you. The person can change it in the studio."

Whole contents, given as stored: `song.read` with `include_score`, `song.export`, `export.*`.
