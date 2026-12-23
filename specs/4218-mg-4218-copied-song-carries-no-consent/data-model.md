# Data model: MG-4218

## Song place (not stored as text)

| Field | Meaning |
|-------|---------|
| pathKey | SHA-256 hex of the song folder's comparable full path; empty for a song held in memory |
| fileKey | SHA-256 hex of the identity of the folder's `workspace.sqlite`; empty for a song held in memory |

## Song grant (consent store, `mg.consent.store/1`)

Existing fields: kind `song`, project, anchor, scope, actor, recorded_at, source. New, written only when set:

| Field | Meaning |
|-------|---------|
| place | the pathKey of the song when the consent was recorded or first used |
| file | the fileKey of the song then |

Rules: one grant per (project, anchor, scope, place); a grant with a place covers only that place; a grant without a
place (older build, or a song held in memory) covers any place of its song and gets the place at its first writing use.
A check without a place is for a song held in memory only and matches as before the change: any grant of the same project,
anchor and scope. A check of a song in a folder needs the folder: without it, or with a folder that holds no database, it is
refused (`ws.consent.place_required`). The command line always gives the place of `--project`. A place that cannot be read
(any file system error other than "not there") is never "no place": it is refused (`ws.consent.place`).
