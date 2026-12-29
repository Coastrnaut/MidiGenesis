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
| Any request that may cost money, song without a folder (FR-010; not Compose, not the new-song window) | song folder | `persistence.paused`, W1 |
| New-song window (ruling 488) | saving works, place of the answer can be written | W8 (Claude API), W9 (Claude Code) |
| Workbench Approve / Audition candidate | preview saved as candidate | buttons disabled |

"Song save" in every row includes a song that is open read-only (FR-009), except Check status, the connection test and a request
that isn't paid over the AI connection; a paid one there is refused with MG-4650's `budget.song_read_only` (ruling 489). Draft texts (owner
wording): "Not sent: this song is open read-only in this window, so the answer could not be saved. If another window or program has the
song open, go on there; otherwise open the song from a folder you can write to, then try again." and "Not sent: saving the song is failing. Retry the save (Edit > Retry save, or the save status), then
try again." and "Not sent: the last Claude Code call record could not be saved in FOLDER. Every new try saves it first, so Claude Code goes on
as soon as that folder can be written to again; no restart is needed."

- W1, no folder: "Not sent: this song has no folder, so the answer could not be saved. Choose File > Save to keep the song in a project
  file, make a song folder with File > New song..., and open the project file there (File > Open...)."
- W8, the new-song window by way of the Claude API: "the folder for this song's answers (FOLDER) can't be made or written, so an answer couldn't
  be kept; nothing was sent"
- W9, the same by way of Claude Code: "Not sent: Claude Code's answer could not be kept on this computer (FOLDER)."
