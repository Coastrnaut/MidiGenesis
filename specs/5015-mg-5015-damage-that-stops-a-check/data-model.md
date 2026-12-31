# Data model: MG-5015

No stored data changes. What a check can answer for a song of the current format:

| State of the song | Telling check (`health`, `validate`, studio) | Strict check (backup, restore, before a write) |
|---|---|---|
| whole | no finding | no finding |
| damaged, all checks end | findings | findings |
| damaged, a check stops | findings, one of them names the check that stopped | error `ws.store.corrupt` or `ws.store.sql` |
| busy, drive fault, no permission | error; "could not be checked" | error |
| stopped change | `ws.open.stopped_change` | taken back by the writing open, then checked |
