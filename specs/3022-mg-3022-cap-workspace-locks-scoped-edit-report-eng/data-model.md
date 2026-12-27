# Data Model: MG-3022 (returned, never stored)

## ScopedEditReport
| Field | Rule |
|---|---|
| committed | bool |
| revision | the new head when committed |
| refusal | {code, message} on refusal |
| intended | {added, removed, altered}: sorted note ids inside the declared scope |
| outside | sorted note ids outside the scope that the edit would change |
| actual | sorted note ids that differ between head before and head after; empty on refusal |
| agree | intended (all three lists together) == actual as sets, committed only |
| before, after | {revision id, content hash} |
| prior_kept | true / false on refusal when both reads succeeded; absent (unknown) when a read failed; absent on success |

Lists in text are cut at 20 ids (`describeNoteIds`); the struct keeps all.
