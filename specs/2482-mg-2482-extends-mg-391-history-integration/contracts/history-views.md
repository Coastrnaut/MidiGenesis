# Contract: history views compared by backlog.r8_209

| View | Form compared | Equal across |
|------|---------------|--------------|
| History description | `historyManifestToJson(buildHistoryManifest(reader)).dump()` | reopen; export+import |
| Branch heads | name -> snapshot token | reopen |
| Names | `name=revision` list | reopen; import |
| Comparison | every listed change of `diffVersions(a, b)` | reopen; import (alternate vs its base) |
| Search | ordered sequences of `HistoryIndex::query` for: branch=main, instrument=trk:<id>, author type user | reopen; extended vs rebuilt |
| Rejected mark | `candidateDisposition(...).rejected` and latest rationale | reopen; later edits; undo/redo; import |

Pass lines: `mg2482_history_alternate ac01: OK ...`, `mg2482_history_alternate ac02: OK ...`.
