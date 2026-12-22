# Data Model: MG-2491

| Field (ViewSession) | Type | Rules |
|---|---|---|
| selectedNotes (new) | sorted unique StableId list | <= 256, ids non-zero; JSON key "selected" only when non-empty |
| others | as MG-404 | unchanged |

| Value | Fields |
|---|---|
| OpeningViewport | Saved, FitSong |
| RestoredView | view (optional), code ("" restored, "missing", or the decode error code) |
