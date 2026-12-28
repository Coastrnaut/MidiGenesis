# Implementation Plan: A short hold on a run file by another program doesn't end a batch

**Branch**: `feat/mg-5245-run-file-short-hold-kept` | **Date**: 2026-12-27 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/5245-mg-5245-run-file-short-hold-kept/spec.md`

## Summary

One function in the platform layer repeats a step while another program has the file open. The atomic save, the bounded read, the check before a save, the run's log line, the removal of the lock and the three folder renames use it. The limit belongs to the thread: 2.5 seconds, and 0.25 seconds on the thread that the studio registers as its window thread. The song runner no longer takes a failed renewal for a takeover: it asks who is named in the lock, starts songs only with a recent renewal, and excludes a takeover when it renews late.

## Technical Context

**Language/Version**: C++20
**Primary Dependencies**: none new; Win32 file functions in the platform layer
**Storage**: the run folder's files; names and content unchanged
**Testing**: CTest. Two new Qt-free programs, one new Qt test, one user path through the real `midigenesis_ws`
**Target Platform**: Windows x64; on Linux and macOS a step is done once, the lock's rules hold too
**Project Type**: command line and desktop program
**Performance Goals**: no wait and no extra system call when the first try succeeds
**Constraints**: no song sent twice; the window's thread waits at most 0.5 seconds per file; the old file is never removed first
**Scale/Scope**: about 10 source files, no new dependency, no change of a file format

## Constitution Check

- Offline and consent: pass. No connection, no change of what is sent; tests use planted routes and the stand-in.
- Qt-free core: pass. The helper is in the platform layer, the lock in the factory library.
- Uncertain requests are never sent again: pass. FR-006 to FR-009 make the start rule stricter than today.
- Atomic saves: pass. The same rename is repeated; nothing is deleted first.
- Verification: the tests are red first; a planted fault with the old wait turns SC-001's tests red.

After the design: unchanged, no violation to justify.

## The change

1. **Platform** (`platform.h`, `platform.cpp`, `platform_windows.cpp`, `platform_posix.cpp`), contract in [contracts/held-files.md](contracts/held-files.md):
   - `tryWhileHeld(paths, step)`: does `step` until it says "finished". Between two tries it looks at the paths. While one is held it waits up to the thread's limit; when none is held but the files exist it waits up to 31 ms as today (a hold can end between the try and the look); when nothing explains the failure it ends at once.
   - `heldFile(path)`: the file that is held, for a folder the first one in it.
   - `setHeldFileWait(ms)`: this thread's limit; returns the earlier one.
   - `replaceDurably` and `checkReplaceable` use it for the new and the old file (a scanner likes the new one). `readLimited` uses it for the opening. `renameFolder` is the small step that the folder renames need.
   - The text for a held file is "another program has it open" in the place of the system's text.
2. **Window thread**: `jobs::registerUiThread()` sets 250 ms for the calling thread. The studio's main calls it already.
3. **Lock** (`factory_watch.cpp`): `checkRunnerLock(run, owner)` answers ok, `runner_superseded`, `runner_lost`, `lock_held` or `lock_unreadable`, without the process-wide file lock, so that a renewal that waits holds up nobody. `heartbeatRunnerLock` gets the age that the runner knows: a renewal of a lock that is 90 seconds old or older first takes `runner.lock.claim`, the same step as a takeover, and looks again. Its replacing is one try; a hold starts the whole renewal again (FR-016). The claim becomes one small struct for both and holds its maker's token. The lock's files get a mutex of their own, so that a waiting renewal doesn't hold up the log. `releaseRunnerLock` reads the name before every try. `ownsRunnerLock` goes; its callers use the new answer.
4. **Runner** (`factory_run.cpp`; MG-5240 doesn't touch this file):
   - Booking (first of all, ruling 464): `expected` per song; `create_directory` for the attempt's folder, which fails when it is there on all three systems; else `song_taken` and the next song (FR-015). Before the booking the gate asks `attemptsSeen`; "can't tell" is a wait of its own with its own 120 seconds.
   - `renew()`: one renewal at a time; keeps the moment of the last success on both clocks. The heartbeat thread calls it, every 30 seconds and after a failure every 5 seconds at most.
   - `lockLook()`: Stop (another runner; the lock is gone; given up), Wait or Ready. The gate (`look`), the last look and the wait for a usage reset use it. Under the start lock the reading's limit is 100 ms.
   - At the gate Wait is the existing `kWait`: outside the start lock the job renews, waits a second and looks again. The line of FR-013 is given out there, to the command line and to the window. The last look itself never waits: when only the lock isn't ready, the route gives the song back unstarted, and the runner waits with it in its place (ruling 465). Then it takes the usage reading and the cost cap again under the start lock and hands the same attempt to the route once more, so that the route repeats the program check, Offline, the usage hold and the command line, and the last look comes at the very end again (FR-017).
   - Before the final status the runner looks once more, so that it never writes over a new owner's status.
   - The last record's failure keeps its text and says that the answer is safe when its receipt was saved. An approval that is held pauses with its own text (FR-020).
   - `factory_run_page.cpp` shows `onWaiting` in its state line and the usual text again when it is empty (FR-019).
5. **Log line** (`appendEvent`): the opening is repeated while the log is held.
6. **Folder renames**: `sqlite_store.cpp` (upgrade copy), `backup.cpp`, `restore.cpp` call `renameFolder`; its text gives the held file's name.

## Tests

- `core.held_file` (new, `tests/core_standalone/held_file_check.cpp`): save, read, check and folder rename with holds of 0.5 and 2 seconds, sharing everything and nothing; longer than the limit; read-only, folder, missing; the window thread's limit; two holders one after the other; nothing left behind.
- `core.factory_held` (new, `tests/core_standalone/factory_held_check.cpp`), with a planted route and a planted clock:
  - H1 record held 0.5 and 2 seconds; H2 lock held so during renewals; H3 lock unreadable when the next song is due; H4 log held.
  - L1 record held longer: text, reply kept, second Start without a new send; L2 lock held for more than 120 seconds of the planted clock: text, no song started after 90.
  - T1 takeover between two songs; T2 the same under a hold that hides it for a moment; both runners together send each song once. T3 a late renewal against a claim, and a fresh renewal that needs none. T4 the lock is gone. T5 a hold ends and both runners want the folder at once (four rounds; whoever wins, each song is sent once). T7 Stop while a song waits. T6 the clock jumped (standby): the runner renews and goes on.
  - E1 the lock is held when the run ends: removed afterwards.
  - From the outside reading: M0 a second runner has made the attempt already; M1 the first runner's old lock comes back after the second one has booked the next song; M2 a takeover between the booking and the program's start; M3 Offline, Stop and another song's stop while a booked song finds the lock unreadable; M4 two runners alive and both sending; M6 the clock goes back, a claim left over; M7 the removal at the end leaves another runner's lock and status; C1 the approval is held. M2, M4 and M7 are guards: green today, too.
  - From the second reading: B1 a booked song whose wait is too long (refused, nothing kept back, the rerun sends it); G1 the log is held when a song is due, longer than one look; G2 the log is gone; F1 the next try after a failed renewal (FR-010).
  - From the finished code's reading: B2 with two jobs the run ends itself while a booked song waits, and that song isn't sent; N1 the log is held when the songs of a run are chosen, so that none is left out without a word; C2 the approval is held at the last look before a send; M3 checks the count of sends and the cost after a refusal, too.
- `test_held_folder` (new, `tests/workspace_qt/test_held_folder.cpp`): backup, upgrade copy and restore with a file held in the unfinished folder.
- `cli.factory_held_files` (new, gate tier): the part's user path, the real `midigenesis_ws factory run` with the stand-in while a second process holds the lock and the records in turn; then a hold beyond the limit, a restart, one send per song. M5: two processes, one renewing late and one taking, 40 rounds: never both, and each side wins at least once. Also the runner is ended while a booked song waits.

Not tested: a real standby between reading and replacing, or with the reservation held; M0 and M1 plant what it leaves behind. One consequence stays, by design: the first computer books a song and goes into standby in the middle of a renewal; a second runner takes the folder and shows that song as uncertain; a person reruns it there before the first computer wakes. The booked attempt isn't compared again after the waking, so this song can be sent twice. It needs the standby at that very moment and a person's rerun.
- `test_factory_run_page` or its neighbour: the waiting line and the reason of the end stand in the window.
- Existing tests whose planted clock runs far ahead at every look are adapted, because the lock's age counts now: `core.factory_reset_wait`, `core.factory_model_alias`.

Holds need Windows; on Linux and macOS those cases check that the step is done once and passes.

Planted faults worth running, only on the lead's order: the limit back to 31 ms (H1, H2, workspace red), one failed renewal as a takeover (H2 red), Unreadable as Mine at the gate (T2 red), no claim for a late renewal (T3 red), the 90 seconds dropped (L2 red), the expected attempt not compared (M0, M1 red), the system's text in the place of ours (SC-003: L1 red), the window's thread with 2.5 seconds (SC-004: `core.held_file` red), a wait of 100 ms before every save (SC-006: the comparison red).

## Project Structure

```text
include/midigenesis/core/platform.h            the helper's contract
src/platform/platform.cpp                      saveAtomic's text, readLimited, the limit per thread
src/platform/platform_windows.cpp              tryWhileHeld, heldFile, replaceDurably, checkReplaceable
src/platform/platform_posix.cpp                one try
src/core/jobs.cpp                              the window thread's limit
include/midigenesis/ai/factory.h               checkRunnerLock, attemptsSeen, kLockStartSeconds
src/ai/factory/factory_watch.cpp               the lock, the log line
src/ai/factory/factory_run.cpp                 renew, lockLook, texts
src/workspace_qt/sqlite_store.cpp              rename of the upgrade copy
src/workspace/backup.cpp, restore.cpp          renames
tests/core_standalone/held_file_check.cpp, factory_held_check.cpp
tests/workspace_qt/test_held_folder.cpp
tests/cli/factory/test_factory_held_files.cpp
docs                                           the guide's lines about a stopped batch
```

## Wording for the owner (not approved yet)

1. In every save that fails so: "another program has it open" (instead of Windows' "Access is denied").
2. While a batch waits, once after 5 seconds, in the command line and in the window: "Another program has <path>\runner.lock open. No song starts until it is free." When no hold was seen, for example after standby: "<path>\runner.lock can't be used at the moment. No song starts until it is free." Damaged: "<path>\runner.lock is damaged and can't be read. No song starts until it can." Reserved: "Another runner may be taking this folder. No song starts until that is clear." Another reason: "<path>\runner.lock can't be written. No song starts until it can."
3. "The batch stopped: <path>\runner.lock could not be renewed for N seconds, because another program has it open. No further song was started; the songs so far are saved. Start the run again when the file is free."
   - Damaged: "The batch stopped: <path>\runner.lock is damaged and could not be read for N seconds. No further song was started; the songs so far are saved. Check that no other batch runs in this folder, delete the file, then start the run again."
   - Reserved: "The batch stopped: for N seconds another runner seemed to be taking this folder (<path>\runner.lock.claim). No further song was started; the songs so far are saved. Start the run again in two minutes."
   - Another reason: "The batch stopped: <path>\runner.lock could not be written for N seconds (<reason>). No further song was started; the songs so far are saved. Start the run again when that is solved."
4. "<path>\runner.lock is gone; no further song was started. Start the run again."
5. "the record could not be rewritten: cannot replace '<path>\record.json': another program has it open. Claude's answer is saved and won't be sent for again. Start the run again when the file is free." (the last two sentences only when that is so)
6. Backup and restore: "... could not be finished: another program has <file name> open". Upgrade copy: the same, and "your song is unchanged" as today's sentence around it says.
7. "cell N: this song has already been started, by another runner or by an earlier run; it isn't sent a second time. Don't rerun it until that run has ended."
8. "<path>\consent.json can't be opened now, because another program has it open; nothing was sent. Start the run again when the file is free."
9. In a song's own record: "the runner's lock could not be checked before this song started; nothing was sent". At the end of the run then also: "Song N was not sent. Make it with Rerun, or with factory rerun --cell N."
10. The log, while waiting: "It can't be told whether the next song was started before: <path>\events.log can't be read. No song starts until it can." At the end: "The batch stopped: for N seconds it could not be told whether the next song was started before, because <path>\events.log can't be read. No further song was started; the songs so far are saved. Start the run again when the file is free."
11. At a Start: "<path>\runner.lock can't be opened now, because another program has it open; nothing was sent. Start the run again when the file is free."

## Risks

- A song waits up to 120 seconds where it was sent at once before: only while the lock is held or couldn't be renewed for 90 seconds.
- A backup made by the window itself waits up to 1 second for a held file (ruling 463). Longer would freeze the window; a worker thread for it is a feature of its own.
- Two computers with clocks more than 30 seconds apart: a takeover can come before the 90 seconds are over, and the first runner can wipe out the other name once. FR-015 keeps the songs apart; at worst one of the two runs stops.

## Complexity Tracking

No violation.
