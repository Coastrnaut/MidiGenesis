# Data model: MG-3557

| Thing | Meaning |
|---|---|
| whole-track conflict | a conflict of kind `track` whose track is in the base and missing in exactly one of current and incoming |
| its reason | `locked` when the track, one of its notes or its place is locked in the current version, else `delete_modify` |
| its answer | covers the track and all notes of it |
| moved note | a note of the track that the version without the track has in another track |

States of a track: in the base, changed on one side, removed on the other side -> one question -> whole track or no track.
