# Contract: files with a second writer

## The shared append step (addition to MG-4774's contract)

- Option `addWithoutLock` (off unless asked for): when the lock isn't free within the wait, the line is added in one write at the current end, after an extra line end. It applies only to a plain line, never to a step with a check.
- `waitForLock(lock, limit)`: true when the lock was taken within the limit.

## Texts (new wording, for the owner)

Going back in the experiment monitor, code `monitor.rollback.busy`:

> another program is using this selection; nothing changed, so try again

Saving an account, code `keyfile.busy`; the window puts "Not saved: " before it:

> another program is using the key file; the file is unchanged. Enter the key again and save

One line of an interleaved batch, when its progress line can't be written:

> position 12 (run A, cell 3) is missing in progress.tsv: the line could not be written

## Results that stay

- `appendEvent` returns false when the entry isn't in the log. For a `start` entry the runner then sends nothing; after a failed write a part of the line can be in the log, as a line of its own.
- Two rollbacks from one selection: one succeeds, the other gets `monitor.rollback.stale` with today's sentence.

A lock that can't be made on this computer:

> the selection could not be locked on this computer; nothing changed

> the key file could not be locked on this computer; the file is unchanged

Going back in a folder with a revision store, when only the closing journal line is missing (counts as done):

> The selection went back to VERSION, but its journal could not be completed. Don't go back again for this step.

An error after the selection changed ends in "; the selection is now VERSION, so don't go back again for this step". When the selection can't be read, it ends in "; the selection can't be read now, so look at it before you try again".
