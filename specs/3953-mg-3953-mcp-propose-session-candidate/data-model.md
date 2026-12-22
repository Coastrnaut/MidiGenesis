# Data model: MG-3953

All in session memory; nothing new is stored.

| Item | Field | Meaning |
|---|---|---|
| Opened project | song token | revision token of the song when it was offered; empty for files and session-only projects |
| Session | discarded | ids of discarded and undone candidates, at most 256, oldest dropped first |
| Project entry | root id `song` | the song of the workspace; name `song/<title>`, printable characters only, at most 64 |

States of an offered song: offered and opened at token A → the song moves to B → the next listing offers an entry for B; entry A stays.
An offered song counts against the limit of 16 open projects of a session. When the limit is reached, the listing leaves the song out only
if no entry for the current token exists, and the call is refused with `mcp.workspace.too_many_projects`.
