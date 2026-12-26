# Data model: MG-4749

No stored format changes, except optional fields of the resume record (below). A single request of a run that can be resumed is stored as a tool loop of one turn without tools.
Its record is named `<run>_<role>-<n>`; a loop with tools keeps `<run>-<role>-<n>`, so tool loops can still be counted alone. Resume looks for both.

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

Two more optional fields: `base_music`, the hash of the song without its locks, and `base_locks`, the names of its locks. If the music is the
same and the locks differ, the difference is named. A record without them gives the general reason.

## Which song a version belongs to (in memory, per window)

Each version shown gets the number of its song, by content. An edit keeps the number, a loaded song gets a new one. A version that is read
from the history and was not shown in this session gets a number of its own that is marked as unsure.

## Tasks that hold answers

A role without a task in the run's session gets the task `answers@<role>` (kind review, whole song, no prerequisites, queued). A run of the
Session tab uses the newest active session on its branch with the brief "AI answers of the Session tab", or a new one. Each answer is a tool
loop on the task, as before.
