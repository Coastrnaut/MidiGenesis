# Data model: MG-1599

- RoleRangeRow {role (TrackRole), low, high (MIDI 0..127, low <= high), source: override | tuning | usual}
- RoleToolRow {role (built-in role id), toolsOn, tools (names, session binding)}
- Example: role -> text | "none"
- TaskGraphDiff {added: keys, removed: keys, changed: [{key, before: prerequisites, after: prerequisites}]}
