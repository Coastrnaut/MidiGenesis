# Contract: no-op and overlap (MG-3752)

| Call | Written file | stdout result | stderr |
|---|---|---|---|
| chart-write/morph, no note added or removed | parent bytes | `unchanged: true`, `source_sha256` = parent | empty |
| edit with new register overlaps | the edit | `register_overlaps: [{lane, with, bars}]` | one `note:` line per other lane |
| edit without new overlaps | the edit | as before | empty |
