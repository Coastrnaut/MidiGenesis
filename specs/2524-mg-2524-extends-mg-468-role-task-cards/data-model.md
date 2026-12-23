# Data Model: MG-2524

## TaskLastResult (addition)
- `unreadable` (optional): `{code, record, text}`; `code` is the read error code (e.g. `cand.*`, `ws.store.*`), `record` the candidate record hash or version id when known, else "".
- When set: `present = true`, `provenance = "result unreadable"`, `mock = false`, `model = ""` (an unreadable record never supplies a model).

## TaskCardGroup
- `heading`: "Whole song" | "<label>, bars <a>-<b>" | "Other regions"
- `startBar` (0 for whole song, max for other regions), `cards` (pointers into the set, queue order), `count`, `done` (cards in `TaskState::Succeeded`)

## TaskCardGroups
- `groups` (song order, empty groups omitted), `text()`; empty set → "No tasks in this session".
