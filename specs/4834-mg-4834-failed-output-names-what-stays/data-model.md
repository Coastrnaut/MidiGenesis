# Data Model: A failed output names what stays

No stored data changes. The error result of `studio song create` holds, after a finished song:

| Field | Meaning | Rule |
|---|---|---|
| `draft` | name of the draft that holds the song | as in a successful result |
| `revision` | branch, id and content hash of the version | as in a successful result |

For a song on a copy that isn't kept, both fields are missing.
