# Data Model: MG-2436 (test only)

| Entity | Fields | Rules |
|---|---|---|
| RecordSnapshot | titleBytes, head, versionHashes (sequence to content hash) | equal before and after migration |
| Titles | "Cafe\u0301 夜曲 🎹" (e + U+0301), 64 x U+1F3B9 (256 bytes) | <= 256 bytes, no control characters |
