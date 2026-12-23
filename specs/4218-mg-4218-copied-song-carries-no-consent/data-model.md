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
A check that gives no place (a song held in memory, or a caller that does not know the folder) matches as before
the change: any grant of the same project, anchor and scope. The command line always gives the place of `--project`.
