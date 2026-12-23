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
| note | note id changed on both sides |
| targetKind, targetFields | from base -> target head |
| candidateKind, candidateFields | from base -> candidate |

Lists ascending by note id. `targetCompared` = a target branch was given and its head read.
