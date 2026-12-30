# Contract: the library's answers for a healthy song of an older format

| Command | Before | Now |
|---|---|---|
| `library rebuild` | under "unreadable" | an entry with the state "ok" |
| `library list` | the entry as it was last known, or none | title, versions, branches, position and last change as in the file |
| `library resolve`, no copy | "missing", exit 7 | "found" with the remembered place, exit 0 |
| `library resolve`, one readable copy | "moved" to the copy, and the library points there | "found" with the remembered place; the copy among `candidates` |
| `library resolve`, another older song at that place | "missing", `oldPathRejected` false | "missing", `oldPathRejected` true, exit 7 |

The field names don't change.
