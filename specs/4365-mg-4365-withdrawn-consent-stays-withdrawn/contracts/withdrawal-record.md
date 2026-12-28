# Contract: the record of withdrawals

## Place

The folder `consent-withdrawals` beside the shared consent file (`consent-store.json`), wherever that file is. It is made with the first withdrawal.
One file per withdrawal: `000001.json`, `000002.json` and so on; more than six digits are allowed.

## One entry, schema `mg.consent.withdrawal/1`

| Field | Values |
|---|---|
| `schema` | `mg.consent.withdrawal/1` |
| `covers` | `all`, `claude_code` or `provider` |
| `provider`, `destination`, `model` | only with `provider`; the same values as in the consent |
| `actor` | `studio`, `cli`, or `program` for a closed gap |
| `at` | time, UTC; for people only, never compared |

## Writing

1. The new number is the highest known plus one: of the files there, and of the notes in the consents of the shared file. That file is read once. When
   another program has it in use at this moment, it is not waited for and no note is known.
2. The file gets its name only if nothing has it. When the name is taken, the next number is tried.
3. On a disk that can't do this in one step, the file is created under its name only if it is new, and then filled.
4. It counts as stored when it is safely on the disk. An entry that is in place but not confirmed counts, and the person is told as if it had not been
   stored.
5. No entry is ever changed or removed. No lock is used.
6. Nothing that can wait for another program comes before the entry: neither what is counted for the answer, nor whether there was a consent. What can't
   be read at once is "not known", and that is told as a consent that was there. Only then the old entries leave the shared file, and that can wait: up to
   the lock's 5 seconds for its lock, for reading and for replacing the file. What stays is named.

## Reading

| Found | Meaning |
|---|---|
| no folder | no withdrawal |
| a plain file with the name of the folder | no withdrawal; a new one can't be stored: `ws.consent.withdrawal_not_stored`. The same limit as deleting the folder by hand |
| an entry that reads | as it says |
| an entry that does not read: empty, cut off, other schema, unknown `covers` | covers everything before it |
| a number missing below the highest | covers everything before it |
| a consent that notes a higher number than the highest there is | entries are gone: no consent in the same file counts |
| the folder can't be listed | no consent counts; `ws.consent.withdrawals_unreadable`, on the command line `studio.consent.withdrawals_unreadable`, exit 8 |
| other files in the folder | ignored |

## The note in a consent

`after` = the highest number there is when the person says yes, read before any wait for a lock and not again. Written only when it is above 0. Missing means 0. A
withdrawal with a higher number that covers the consent ends it.

Before a consent is stored while entries are gone (last but two rows above), an entry `covers: all`, `actor: program` is written with the highest
noted number plus one. The consent notes that number, unless a withdrawal came after the person's yes: then it keeps the number of its yes and does
not count.

## Lock of the shared consent file

As today, plus a random word of its owner in the lock file. The owner reads the lock directly before it puts its file in place and before it removes
the lock. Another word, or no lock: nothing is written or removed, `ws.consent.store_busy`. Between this look and the next step lies a very short
moment that can't be closed. In it a new yes can be lost, never a withdrawal.

A lock that is too old is taken away only by a program that holds the system's own lock with the name of this file, after a second look at the age. An
owner removes its lock in the same way. A program that ends or crashes gives this system lock back by itself.
