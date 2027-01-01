# Research: MG-4916

All points come from reading the code at 04e0bea34f. No outside source was needed.

## R1 How is a line lost today?

- **Finding**: `events.log`, `progress.tsv` and the journal of an older result folder are opened with the C++ library's append mode. On Windows that mode looks for the end of the file and then writes, in two steps. Two programs can find the same end.
- **Decision**: use the shared append step of MG-4774 (`appendRecordLine`): lock, start on a fresh line, one write at the current end, unlock.
- **Alternatives**: the plain atomic append alone. It loses no line, but it glues the next line to a cut-off one.

## R2 What if another program holds the lock of a log?

- **Decision**: wait 2 seconds, then add the line without the lock, on a line of its own. For the two logs only, through a new option of the shared step.
- **Why**: the progress list only tells. The event log also counts for paid requests (MG-4833): a song with a start line counts as sent. So its start line is never dropped: after the wait it is added without the turn, whole and on a line of its own, and when it can't be written at all, nothing is sent (FR-015). The write itself is atomic, so the other program's line can't be lost. For every other entry, an added line is better than a dropped one, and a missing one doesn't stop the batch.
- **Alternatives**: wait without a limit (a batch hangs), or drop the entry (the log has a gap).
- **Not for** records that decide something, such as confirmations or paid calls: they keep refusing.

## R3 One stall entry

- **Finding**: `watchOnce` reads `stall.json`, writes it and then adds the entry. Two watchers can both read the old file.
- **Decision**: look for a stall entry later than the last progress in the log itself, in the check of the shared step, so under the lock of the log. `stall.json` is written after the entry and decides nothing: a stop between the two then loses no entry. When the lock isn't free, the entry is left out this time (spec, FR-005).

## R4 Which lock for a rollback?

- **Finding**: folders with a revision store take a lease for the title. All studio windows use the same holder name, `studio-monitor`, so the lease doesn't keep two windows apart. Older folders take nothing.
- **Decision**: one lock per selection file, named after `pointers/<title>.json`, around the whole of `FolderMonitorSource::rollback`, for both kinds of folder. The lease stays, for the other writers of a store.
- **Order**: selection lock, then the lease lock or the journal's lock. No other place takes them the other way round.
- **Not re-entered**: the journal has a name of its own, so no lock is taken twice. On Linux and macOS a second take by the same program would wait.

## R5 The key file

- **Finding**: `saveKeyFileAccount` reads the file, adds the account and replaces the file. Two windows can both read the old file. This is the same kind of fault.
- **Decision**: a lock named after the key file around reading and replacing. After 2 seconds the save is refused (ruling 368: the window stands still meanwhile).
- **Not changed**: `loadKeyFile` only reads; the file is replaced in one step, so a reader sees the old or the new file.

## R6 Cost

- The shared step also flushes the line to the disk. A batch adds a few lines per song, each a few milliseconds, against minutes per song. A runner and its own threads keep one entry at a time through the same lock.
