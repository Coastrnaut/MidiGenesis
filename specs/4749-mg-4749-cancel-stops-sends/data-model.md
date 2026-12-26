# Data model: MG-4749

No stored format changes, except one optional field of the resume record (below). A single request of a run that can be resumed is stored as a tool loop of one turn without tools.

## Send gate (in memory, one per run)

| Field | Meaning |
|---|---|
| paused | the person paused this run |
| stopped | the run was stopped; final |
| in flight | requests that passed and have not returned |
| refusal | the stored reason that ended the run, if any |

Transitions: going -> paused -> going; going or paused -> stopped. Stopped never changes back.

## Stored status, as the gate reads it

| Stored | Answer |
|---|---|
| active, no open pause | go |
| paused, or a pause request without settle or resume after it | wait |
| cancelled, completed, interrupted, or a cancel record exists | stop |
| not there or unreadable | stop |
| the run has no saved session | go (only the in-memory state counts) |

## Resume record (existing draft `composer.resume`)

One new optional field, `base_song`: the hash of the song with its locks when the run started. A record without it is offered only while the
version is the same, as before. The record lives on the run's own branch. Whether a run is offered again is read from the session status each time, so the record cannot disagree with it.
