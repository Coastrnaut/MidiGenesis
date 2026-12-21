# Data model: MG-2177

## Track (song part)

| Field | Type | Rule |
|---|---|---|
| sourceTrack | int | 0-based SMF track index the part was imported from; -1 when not imported. Saved as `"source_track"` only when >= 0; on load must be an integer in 0..65535 or `schema.range`. |

## ImportReport.sourceTracks (import run only)

One entry per created part, in creation order:

| Field | Type | Rule |
|---|---|---|
| part | StableId | the created track's id |
| smfTrack | int | 0-based SMF track index |
| name | string | the SMF track's name (may be empty) |

No state transitions; the value is plain data after import (edits keep it as is).
