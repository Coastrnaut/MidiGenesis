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

## The text can't be checked at all

- Finding: a destroyed record on the branch makes every look at its drafts fail. The opening, the switch and the recovery check gave that error back.
- Decision: these three go on without the text (lead, 31 December). The reason stands in the warning.

## What the window records over a damaged text

- Finding: the periodic checkpoint started from the newest text that can be read. Over a damaged one its start record made the older text the newest, and nobody was told at the next look.
- Decision: such a record holds no draft. A record without a draft hides nothing (MG-4387, FR-012) and needs no read of the damaged one. Typed text is stored alone: refusing it would lose it.
- Alternatives: name the damaged draft again, as a pause does (needs a read of the records, which can be what fails); refuse to store typed text (loses it).
- Where it matters: a damaged song opens read-only, so this is for damage that comes while the song is open, and for the lead or owner who may later open such songs for writing.

## The clean-up of old versions

- Finding: it only offers branches without any record, so it never takes away a text. It read rejections of older programs from the newest record only.
- Decision: a check holds the first; the second reads the newest typed text.
