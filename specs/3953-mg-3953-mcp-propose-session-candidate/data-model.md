# Data model: MG-3953

All in session memory; nothing new is stored.

| Item | Field | Meaning |
|---|---|---|
| Opened project | song token | revision token of the song when it was opened; empty for files and session-only projects |
| Session | discarded | ids of discarded and undone candidates, at most 256, oldest dropped first |
| Project entry | root id `song` | the song of the workspace; name `song/<title>`, printable characters only, at most 64 |

States of an offered song: offered → opened at token A (its content is kept with it). An entry that was never opened follows the song under
its id. When the song moves to B after the opening, the next listing offers an entry for B; the opened one stays. Opening counts against the limit of 16 open projects of a
session, as for every project; offering does not.
