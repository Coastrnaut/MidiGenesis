# Research: held files

## R1: What does an open handle block on this Windows?

Measured on 2026-12-27 (Windows 11 Pro 10.0.26300, NTFS) with a small program: another handle on the target, then `MoveFileExW` with replace and write-through, then a plain read.

| The other program shares | Replacing | Reading |
|---|---|---|
| read, write and delete | fails, error 5 | works |
| read and write | fails, error 5 | works |
| read | fails, error 5 | works |
| nothing | fails, error 5 | fails |

A folder can't be renamed while a file in it is open, in any of these modes (error 5).

- **Decision**: wait; don't rely on sharing.
- **Rationale**: error 5 is also the answer for a missing right. So after a failed try the file is opened once with the right to delete, sharing everything: "in use" or success means a hold, "denied" means a missing right and isn't waited for.
- **Alternatives**: a rename with POSIX semantics would replace a file whose holder shares deleting. It doesn't help against holders that don't, and it has no write-through; not taken. Deleting the old file first would lose it when the program ends in between; never.

## R2: How long?

- **Decision**: 2.5 seconds, steps of 1, 2, 4, ... at most 50 ms. The window's thread: 0.25 seconds.
- **Rationale**: the lead's range is 2 to 3 seconds. A hold of 2 seconds must pass on a loaded computer. A window feels frozen from about a second.
- **Alternatives**: a limit as an argument of every save: about 100 callers, most of which don't know their thread. The studio already registers its window thread for another reason (MG-547).

## R3: When may another runner take the folder?

Read in `factory_watch.cpp`: only when the lock's last renewal is more than 120 seconds old, or when it is this computer's and its program is gone. So a living runner whose last renewal is recent can't be replaced by the rules. Two things break that: a person deletes the lock, or two computers' clocks differ.

- **Decision**: a song starts only when the lock has just been read with the own name in it and the last renewal is less than 90 seconds old. 30 seconds are left for a slow first record (2.5 seconds at most) and the program's start.
- **Alternatives**: going on with an unreadable lock as long as the renewal is recent: right by the rules, wrong with differing clocks.

## R4: Both at the same moment

A late renewal reads its own name, the other runner writes its own, the late renewal writes over it: both believe they own the folder. Today's code can do this after standby, across two processes; inside one process a mutex prevents it, so a test can't race for it but must plant the claim.

- **Decision**: a renewal that is 90 seconds late or more takes the claim folder of the takeover first. Making a folder succeeds for exactly one of two programs.
- **Alternatives**: the claim for every renewal: a folder made and removed every 30 seconds in a possibly synced place, for no gain.

## R5: Which other readers hold files on purpose?

Searched all `CreateFileW` in `src`: only new temporary files are opened without sharing, and nobody reads those. The workspace lock and Qt's lock files share reading. So waiting in `readLimited` delays no intended refusal.
