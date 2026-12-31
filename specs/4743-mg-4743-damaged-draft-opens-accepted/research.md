# Research: A song with a damaged newest draft still opens at its accepted version

## Where the opening failed

- Finding: on main the studio builds its checkpoint scheduler from the newest draft; a failed read was the error of the opening and of the switch (`src/gui/document.cpp`, `attachImpl` and `switchBranch`). Since MG-4387 the scheduler reads through `storedDrafts`, which passes over a draft that can't be read.
- Decision: no second tolerant read. This feature adds only what is told.
- Alternatives: `newestCheckpoint` and `readDrafts` of the older line (rejected: two readers with the same task).

## Read-only or writable

- Finding: MG-4049's check verifies the bytes of every stored part, drafts included, before the song is opened. So a damaged draft always makes the song read-only once the opening no longer fails.
- Decision: keep it. The reasons are in the spec's table.
- Alternatives: leave drafts out of the check, so that the music can be edited (rejected here: MG-4049 is a finished feature, its rule is "nothing is stored into a song file known to be damaged", and a start record would be written at once). If the owner wants it, it is a feature of its own: it must first move the damaged bytes to a safe place.

## One reader at a time

- Finding: the older line's report held a reader and called a function that opens a second one. The memory store allows it, the song file answers `ws.store.busy`. Its window test was red for that reason (found by reading and from the log, not confirmed by a run).
- Decision: the new functions hold no reader; they call the service, which opens and closes one per call. The index of the damage report holds one and asks everything through it. The checks run on a real song file.

## A start mark on a damaged draft

- Finding: when a record without typed text lay on a damaged draft and no older text could be read, `storedDrafts` returned the start mark and dropped the damaged draft from its answer. Then nobody would be told, and `draftsToExtend` would not refuse.
- Decision: the answer keeps them.

## Which time and record

- Decision: the oldest record of the branch with the same content. A pause and a resume name the draft again (MG-4387); the first one saved the text.

## When all drafts are read

- Decision: only when the check has found damage, on the check's own thread. A song has one draft record about every ten seconds of typing, so reading them all belongs neither to a whole song's opening nor to the window's thread.
