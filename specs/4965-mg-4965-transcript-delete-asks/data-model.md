# Data model: MG-4965

No stored data changes. The question is built from the counts of `TranscriptExpiry` (entries, files deleted, files shortened, oldest and newest date).

| State | Event | Result |
|-------|-------|--------|
| nothing would go | press | no question; the note as before |
| something would go | press | question open; nothing deleted; hourly check waits |
| question open | Enter, Escape, close, No | files and settings unchanged; note "Nothing was deleted." |
| question open | Yes, same counts | deletion as before this feature |
| question open | Yes, other counts | question open again with the new counts |

A no to this question is not the stored "no" of MG-4173: that one, with its date, stays as it was.
