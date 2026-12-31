# Research: MG-4922

## Limits today (read in the code of 6dc1706504)

| Text | Written up to | Read up to | Gap |
|---|---|---|---|
| version, plan, wishes in a song folder | 64 MiB (`ws.blob.too_large`) and 2,000,000 events (`score.too_many_events`) | 64 MiB and 10,000,000 values | only the top: 2,000,000 controller points (10,000,000 values and the rest of the song), or 1,000,000 notes with release speeds |
| project file, recovery copy | no limit | 256 MiB and 12,000,000 values | from about 1.3 million notes |
| kept edit | no limit | 256 MiB and 12,000,000 values | the same |
| recovery journal, one state | no limit | 64 MiB and 10,000,000 values | the same as a version |
| recovery journal, whole file | grows with each autosave | 256 MiB | after 64 autosaves of a 4 MiB song, or 7 of a 40 MiB song, nothing can be recovered |
| readable copies in an archive | 16 MiB (MG-4921) | 16 MiB | none |

A note `[id,start,duration,pitch,velocity,articulation,locked,motif]` is 9 values with its list and about 40 bytes; a controller point `[tick,type,a,b]` is 5 values and about 15 bytes.

## Decisions

- **Decision**: read everything that fits into the size. **Rationale**: one limit cannot contradict itself, and songs that are already saved open again. **Alternatives considered**: refuse at the save (keeps the
  saved songs unreadable, and takes away a size that people can save today); a higher fixed number of values (the same fault, later).
- **Decision**: a project file keeps a number of values, 256 MiB / 7. **Rationale**: it can come from others in any form; this keeps the memory for a hostile file below what 256 MiB of `[0,0,...]` would need, and no
  file in the written form reaches it. **Alternatives considered**: no number (up to 5 GB of memory for one hostile file).
- **Decision**: refuse a project file that cannot be read back. **Rationale**: a copy that nobody can open is worse than a message. **Alternatives considered**: write it and warn.
- **Decision**: the size of the journal, one journal for each window and reading from the end stay with MG-4496 and MG-4877; this branch is built on them. **Rationale**: a second solution in the same function would undo parts of the first. **Alternatives considered**: read the last 256 MiB here (first draft; with two windows in one file it could lose the other song).
- **Decision**: a window that is not modal tells a song too large for the journal. **Rationale**: the line in the status bar is replaced by the next message, and its advice, File > Save, fails for the same song. **Alternatives considered**: a question that waits (the autosave runs in the middle of work).
- **Decision**: `ws.blob.too_large` stays a failed save, not a refused edit. **Rationale**: a refused edit can be taken back by the autosave; a failed one stays in the window and is offered as a recovery copy.
