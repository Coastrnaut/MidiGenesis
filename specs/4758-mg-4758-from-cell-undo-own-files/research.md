# Research: MG-4758

## R1. Which files are ours

**Decision**: created by an exclusive step in this call, and still with the bytes we wrote.
**Rationale**: a name alone is not enough: another program may have replaced or extended the file. The exclusive step proves that we did not replace a file of somebody else.
**Alternatives**: the names only (the draft handed over by MG-4747, commit ce1e01e8c9): it would still replace a foreign `request.txt`, and it would delete an event log that another program had extended or put there. Writing in
a neighbouring folder and renaming it at the end: the command accepts an existing empty folder, and a rename can't take its place on Windows.

## R2. The event log

**Decision**: when the log has other bytes than we wrote, everything stays, also the header. The person sees a record without a reply, which the record commands can still read.
**Rationale**: a listening note of a person can be in it. An event without its header can't be checked.

## R3. The lock

The comparison and the removal run under the lock of MG-4757, so no entry can be added in between. When the lock can't be had, nothing is removed and the message says so.

## R4. New wording for the owner

1. `<file> appeared in the song folder in the meantime and was not changed; the record was not made` (`factory.record_exists`)
2. added to a failure: `; nothing was removed from <folder>, because another program added to this record`, or `; nothing was removed from <folder>, because another program is writing this record`
3. added to a failure: `; these files of the unfinished record are still in <folder>: <names>`
4. added to a failure: `; nothing was removed from <folder>, because this program's own unfinished entry is still in its event log`
