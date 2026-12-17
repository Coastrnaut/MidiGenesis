# Data Model: MG-3663

## listen event (mg.factory.event/1, new kind)
- `author.kind`: `person` (required)
- `data.text`: string, 1-2000 characters (required)
- `data.where`: string, up to 200 characters (optional)
- `files`: must be empty

## scores step data (read only)
- `data.facts`: object; keys used: `bars`, `seconds`, `bpm`, `metre`, `feel`, `lanes_used`, `lanes_total`
- `data.listen_for`: list of `{what, where}` strings
- `data.remarks`, `data.likeness`, `data.readback`: lists of strings

## notes.txt (mg.factory.notes/1)
Lines, in this order:
1. `HELD BACK: <reasons joined by "; ">` (held only)
2. `Song <cell> of run <run_id>: <brief.title or (untitled)>`
3. `Made by: <arm.label> (<route>, model <model>, effort <effort or default>) on <created EST date>`
4. `Purpose: <purpose>` plus `, mock` when mock is true
5. `Listening: not listened to yet.`, or `Listening notes:` followed by `  - <EST> <author>: <text>` (and ` (at <where>)`)
6. `Facts: ...`, or `Facts: none recorded yet.`
7. `Listen for:` with `  - <what>: <where>` (when any)
8. `Twist: <id> (rule <rule>)` or `Twist: none`
9. `Check remarks:`, `Likeness remarks:`, `Read-back of the brief:`, each with `  - ` lines (when any)
10. `Overrides:` with `  - <rule>: <reason> (<author>, <EST>)` (when any)
11. `Record head: <sha256>`

Notes are a generated view; there is no stored state.
