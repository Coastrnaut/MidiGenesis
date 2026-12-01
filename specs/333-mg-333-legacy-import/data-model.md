# Data model: MG-333 Legacy import

No schema change. Imported content is stored as ordinary versions.

| Entity | Fields | Rules |
|---|---|---|
| LegacyRead | format, fileName, sourceSha256, title, envelope, scoreHash, dropped[], warnings[] | fileName is the last path component only; sourceSha256 of the exact source bytes |
| DroppedItem | where (JSON Pointer or importer code), what | one entry per dropped key or importer counter > 0 |
| Imported version | revision on main, author "user", reason "import <format> <file name>", scope = importScope (<= 2000 bytes) | first version after the initial empty one |
| Recovery branch | draft branch "recovered-journal" forked from the initial version | only when a journal is imported with a primary source |
