# Data Model: MG-2445

No stored data changes. Diagnostic `ws.import.too_large` with one of two sentences:

| Limit | Value | Sentence |
|-------|-------|----------|
| Project file | 256 MiB (`kMaxProjectFileBytes`) | The project file is larger than 256 MiB, the most a project file may hold; nothing was imported. |
| Stored song | 64 MiB (`kMaxBlobBytes`) | The song is larger than 64 MiB once stored, the most one song may hold; nothing was imported. |
