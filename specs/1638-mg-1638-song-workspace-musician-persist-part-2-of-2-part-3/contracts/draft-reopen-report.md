# Contract: draft reopen report (core, Qt-free, read-only)

| Checkpoint draft | state | line | song heard |
|------------------|-------|------|------------|
| none / no checkpoint | none | - | head |
| `mgl.source` blank, or the same plan as the version's | none | - | head |
| `mgl.source` compiles | compiles | - | head |
| `mgl.source` with an error | broken | first error line | head |
| blob not a DraftBundle | unreadable | - | head |

Guarantees: no version is added; no stored record changes; no network; the head's `score()` is what the studio opens.
