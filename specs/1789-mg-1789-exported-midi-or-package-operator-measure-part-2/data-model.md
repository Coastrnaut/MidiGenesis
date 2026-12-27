# Data model: MG-1789

## notes[] entry
| Field | Rule |
|---|---|
| id | stable note id |
| kind | added, removed, modified, moved (VersionDiff kinds) |
| track | track id of the shown side (newer; older for removed) |
| bar, beat | 1-based, from the shown side's time map |
| fields | changed fields, sorted as VersionDiff gives them |
| before, after | {track, start, pitch, duration, velocity} or null |

## bars[] row
| Field | Rule |
|---|---|
| bar | 1..N, every bar (N = max of the newer song's bars and the last bar holding a note) |
| from_notes, to_notes | notes whose onset lies in the bar (newer time map) |
| matched | multiset intersection on (track, start tick, pitch) |
| f1 | 2*matched/(from+to), 1.0 when both 0, 6 decimals |
