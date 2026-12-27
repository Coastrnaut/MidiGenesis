# Research: MG-5236

## R1. The cause, seen while it happened

- Record: `C:/GIT/MidiGenesis-tmp/slot4-next/hang/caught-100230-59808-45.txt` (27 December 2026, 10:02:30 EST), taken by a watcher that only reads.
- The lock file `midigenesis-claude-usage.lock` had 0 bytes, written 10:01:44.831. The restarted run began at 10:01:44.845. No stand-in was alive; the count file held two starts of three.
- Rate: 1 hang in the lead's 50 runs (40 alone, 10 under load) and 1 in 81 repeats alone.
- Why this test hits it: it ends the runner within about 10 ms of the `reply_unsaved` line, and right after that line the runner takes the turn for the reading after the send.
- Not from MG-4848: the changes between 609765cd20 and 219de4ee7d do not touch the lock (read, not repeated with the older programs).

## R2. What Qt does

Read in Qt's source for 6.11 and 6.8.3 (`qlockfile.cpp`, `qlockfile_win.cpp`, `qlockfile_unix.cpp`; through a page reader that describes the code, not from a local copy).

- Making the lock: the file is made so that making fails if it exists; then the process id, program name and computer name are written into it.
- Abandoned means: a readable owner that is no longer alive, or an age (without its sign) above the stale time. With a stale time of 0 the age never counts. An empty file has no readable owner. An owner from before a restart of the computer counts as gone; one from another computer never does.
- Before Qt removes an abandoned file it takes a helper lock (`.rmlock`, with Qt's usual stale time of 30 seconds) and looks again.

## R3. Can a slow living program lose its lock? (story 2)

| System | What protects the holder | From when | Guaranteed? |
|---|---|---|---|
| Windows | the open handle: others may read the file, but not delete it | from the making of the file, in one step | yes, in 6.8.3 and 6.11 |
| Linux, macOS, Qt 6.8.3 | `flock` | after the making, in a second step | no: a program stopped between the two steps loses its file and does not notice |
| Linux, macOS, Qt 6.11 | `flock`, then a look whether the path still leads to the own file | the same | only if both programs were built with such a Qt, and not on a file system without `flock` |

**Decision**: take the leftover file away on Windows only. **Rationale**: the lead's rule, the safe side where it is not guaranteed; CI builds with 6.8.3, and an older program may be the slow one. **Cost**: on Linux and macOS a leftover file still stops the readings; the waiting line names the file, so a person can delete it.

## R4. Alternatives

- A stale time of 10 seconds for every lock: simpler, and on Windows the handle would still protect a reading of several minutes. Rejected: it gives up the check of the owner on the other systems.
- Writing the owner aside and moving the file into place: no empty file could arise. Rejected: today's program makes the file in place, and moving over an existing file would break its exclusion.
- An own removal of the empty file: rejected; Qt's removal already has the helper lock and the second look.
- 390 seconds of waiting, then taking the file: rejected; it keeps the silent wait.

## R5. Left out: the open start of a dead runner

When a runner dies during a reading, the shared record keeps "reading n started" with a process id. The next run waits until the read limit plus 30 seconds (330 seconds) have passed. Ending that wait earlier needs the process's start time in the record or a comparison with it, a rule for who counts the failure, and the 60 seconds of hold after it. That is a change of the record's rules, not of a lock. It belongs to MG-5242 (lead, ruling 460).
