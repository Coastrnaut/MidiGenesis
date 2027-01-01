# Data model

**Batch record**: unchanged, `specs/3802-mg-3802-batch-resume-after-restart/data-model.md`.

**Unsaved record** (memory only)

| Field | Meaning |
|---|---|
| key | the record's name, 32 hex digits |
| record | its newest state: submitted, refused, uncertain, finished or cancelled |

| Event | Change |
|---|---|
| a write of the record fails | it is unsaved, with this state |
| a newer state of the same record fails | the newer state replaces the older |
| a write succeeds | it is no longer unsaved |
| the program ends | it is forgotten; the file holds "saved" (uncertain at the next start) or "submitted" (open at the next start) |
