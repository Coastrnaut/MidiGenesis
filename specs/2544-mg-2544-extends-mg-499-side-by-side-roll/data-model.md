# Data model: MG-2544

## SectionVersion (view only, never stored)
| Field | Source |
|---|---|
| branch | `BranchRecord::id` (draft) |
| revision | `BranchRecord::head` |
| baseRevision | `BranchRecord::forkedFrom` |
| reason | head `RevisionRecord::reason` (for passage versions "<part> bars <a>-<b>, seed <n>") |
| olderBase | head of the base revision's branch != baseRevision |

Rules: kind Draft; not archived; head and forkedFrom set and different; head author starts with `agent:`; non-empty note diff; every change starts inside the section's bars of the base song; order by head `sequence`.
