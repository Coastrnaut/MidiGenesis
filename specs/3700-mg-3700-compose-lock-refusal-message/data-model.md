# Data model: MG-3700

No stored data changes. The refusal is an error value:

| Field | Value |
|---|---|
| code | `ws.service.locked` |
| message | "compose writes a new song, which would change locked material: ITEM[; and N more locked items]; nothing was written. Unlock it in the studio, or compose into a new song folder." |

ITEM forms (from the lock key):

| Lock key | ITEM |
|---|---|
| `chord:I` | `the locked chord SYMBOL of bar B (the new song puts NEW there)` or `(the new song has no chord there)` |
| `track:NAME` or `track:NAME#n` | `the locked track NAME` |
| `note:ID` | `a locked note of track T in bar B` |
| `section:L` | `the locked section L (bars A-B)` |
| `region:ID` | `the region lock ID` |
| a lock the new song keeps | ITEM + ` (compose would remove its lock)` |
