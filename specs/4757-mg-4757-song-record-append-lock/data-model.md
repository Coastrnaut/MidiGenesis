# Data model: MG-4757

No stored format changes.

| Item | Where | Note |
|---|---|---|
| Event line | `events.jsonl`, `decisions.jsonl` | same bytes: number, previous hash, own hash, line end |
| Header | `record.json` | same bytes; gets its name only when the name is free |
| Record lock | the system, not on disk (Windows); a file in the temporary folder while held (POSIX) | one per folder and user |

States of an entry: prepared, written (reported as added), or failed. After a failure the log has its earlier length.
