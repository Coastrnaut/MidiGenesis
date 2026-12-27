# Data Model: MG-2445

No stored data changes. One error value is added.

| Entity | Fields | Rules |
|---|---|---|
| Too-large refusal | code `ws.import.too_large`; message (one sentence) | message names the limit in MiB (256 or 64) and says "nothing was imported"; holds no path |
| Project file limit | `kMaxProjectFileBytes` = 256 MiB | inclusive; unchanged |
| Per-song limit | `kMaxBlobBytes` = 64 MiB | applies to the stored score text of every format; unchanged |

State: the import either finishes (MG-333 behaviour) or is refused before the target is created; there is no partial state.
