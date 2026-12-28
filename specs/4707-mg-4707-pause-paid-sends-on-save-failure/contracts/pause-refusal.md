# Contract: paid send pause (MG-4707)

| Door | Check | Refusal |
|---|---|---|
| Composer session start (provider) | song save, song folder writable | `persistence.paused`, before the first send |
| Composer session run, workspace turned read-only | answer storable | run stops before the next request |
| Generate > Compose with Claude | song save | `persistence.paused`, before consent |
| AI panel / brief editor / AI song flow (API or Claude Code) | song save | `persistence.paused` |
| AI connection sends | song save | `persistence.paused` |
| Provider studio real test call and batch send (not the mock test call) | song save | `persistence.paused`, before payload approval and consent |
| Request journal intent (studio) | song save tracker | `ws.journal.persistence` (existing text) |
| Claude Code route | song save, last call record | `persistence.paused` |
| Song factory cell send | record.json (existing), start event (new) | run stops `factory.event_unsaved` |
| Workbench Approve / Audition candidate | preview saved as candidate | buttons disabled |

"Song save" in every row includes a song that is open read-only (FR-009), except Check status, the connection test and a request
that isn't paid over the AI connection; a paid one there is refused with MG-4650's `budget.song_read_only` (ruling 489). Draft texts (owner
wording): "Not sent: this song is open read-only in this window, so the answer could not be saved. If another window or program has the
song open, go on there; otherwise open the song from a folder you can write to, then try again." and "Not sent: saving the song is failing. Retry the save (File menu or the save status), then
try again." and "Not sent: the last Claude Code call record could not be saved; nothing more is sent until it can be."
