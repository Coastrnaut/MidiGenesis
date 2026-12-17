# Contract: lane replace entry in `mg.experiment/1`

A `morph_batches[].edits` item may be `{"replace": {"path": "lanes.json", "sha256": "<hex>"}}` beside
`{"bundle": [...]}` and `{"morph": {"changes": [...]}}` items. The path is relative to the plan folder, at most 8 MiB,
and its SHA-256 is checked when the plan is read and when the entry is applied. Each entry is one choice (one row,
one credit). Its row carries `replaced_lanes`, `notes_added`, `notes_removed` and `acceptance`
(`{verdict, causes}`); it is eligible only when the acceptance verdict is "strict pass". Cap unchanged: 4 batches of
at most 50 entries.
