# Data Model: MG-3025 (returned, never stored)

## NoteTiming (one per PromotionPreview::notes entry, same index)
| Field | Rule |
|---|---|
| note | the note id (equals notes[i].note) |
| before | optional {MusicalPosition, length ticks}; absent when the note was added |
| after | optional {MusicalPosition, length ticks}; absent when the note was removed |

## ConflictingEdit
| Field | Rule |
|---|---|
| kind, identity, reason | those of staging (MergeConflict) |
| target, candidate | notes only: the change of each side since the common version; no fields when only the lock differs |

`targetCompared`: staging answered (also "nothing to take"). `conflictsUnknown`: the error code of a staging that failed; the list is then empty
and says nothing.
