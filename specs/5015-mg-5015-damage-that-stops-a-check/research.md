# Research: MG-5015

## R1. One check or two
- **Decision**: two. The strict one gives an error when damage stops it; the telling one makes a finding of it.
- **Rationale**: backup, restore and the check before a write must not go on after a check that wasn't finished.
- **Alternatives considered**: a finding in both. They would refuse too, but with other codes, and every caller would have to be looked at again.

## R2. How a stopped change is recognised
- **Decision**: by the database's own answer to a reading open, "read-only, rollback needed" (extended code 776).
- **Rationale**: it is given only in this case. Research tried it with a small program of its own; the tests here use a real song file.
- **Alternatives considered**: looking for the journal file. A journal can also lie there while another program is writing.

## R3. Who takes it back
- **Decision**: the studio, when it opens a song for editing, and every writing command. Reading commands never do.
- **Rationale**: "nothing was changed" stays true for reading commands. The studio's open is a writing one, and it holds the lock.
- **Alternatives considered**: a question in the studio. The person can't judge it, and the unfinished change can't be kept in any case.
