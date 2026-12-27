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
   - `replaceDurably` and `checkReplaceable` use it for the new and the old file (a scanner likes the new one). `readLimited` uses it for the opening. `removeHeld` and `renameFolder` are the two small steps that the lock and the folder renames need.
   - The text for a held file is "another program has it open" in the place of the system's text.
2. **Window thread**: `jobs::registerUiThread()` sets 250 ms for the calling thread. The studio's main calls it already.
3. **Lock** (`factory_watch.cpp`): `runnerLockOwner(run, owner)` answers Mine, Other, Gone or Unreadable, without the process-wide file lock, so that a renewal that waits holds up nobody. `heartbeatRunnerLock` keeps its signature: a renewal of a lock that is 90 seconds old or older first takes `runner.lock.claim`, the same step as a takeover, and looks again. The claim becomes one small struct for both. `ownsRunnerLock` goes; its callers use the new answer.
4. **Runner** (`factory_run.cpp`; MG-5240 doesn't touch this file):
   - `renew()`: one renewal at a time; keeps the time of the last success and of the first failure since. The heartbeat thread calls it, every 30 seconds and after a failure every 5 seconds at most.
   - `lockLook()`: Stop (another runner; the lock is gone; failing for more than 120 seconds), Wait or Ready. The gate (`look`), the last look and the wait for a usage reset use it. Under the start lock the reading's limit is 100 ms.
   - At the gate Wait is the existing `kWait`: outside the start lock the job renews, waits a second and looks again. The line of FR-013 is printed there. The last look waits by itself, without the start lock.
   - Before the final status the runner looks once more, so that it never writes over a new owner's status.
   - The last record's failure keeps its text: "the record could not be rewritten: cannot replace '...': another program has it open".
5. **Log line** (`appendEvent`): the opening is repeated while the log is held.
6. **Folder renames**: `sqlite_store.cpp` (upgrade copy), `backup.cpp`, `restore.cpp` call `renameFolder`; its text gives the held file's name.

## Tests

- `core.held_file` (new, `tests/core_standalone/held_file_check.cpp`): save, read, check and folder rename with holds of 0.5 and 2 seconds, sharing everything and nothing; longer than the limit; read-only, folder, missing; the window thread's limit; two holders one after the other; nothing left behind.
- `core.factory_held` (new, `tests/core_standalone/factory_held_check.cpp`), with a planted route and a planted clock:
  - H1 record held 0.5 and 2 seconds; H2 lock held so during renewals; H3 lock unreadable when the next song is due; H4 log held.
  - L1 record held longer: text, reply kept, second Start without a new send; L2 lock held for more than 120 seconds of the planted clock: text, no song started after 90.
  - T1 takeover between two songs; T2 the same under a hold that hides it for a moment; both runners together send each song once. T3 a late renewal against a claim, and a fresh renewal that needs none. T4 the lock is gone. T5 a hold ends and both runners want the folder at once (four rounds; whoever wins, each song is sent once). T7 Stop while a song waits. T6 the clock jumped (standby): the runner renews and goes on.
  - E1 the lock is held when the run ends: removed afterwards.
- `test_held_folder` (new, `tests/workspace_qt/test_held_folder.cpp`): backup, upgrade copy and restore with a file held in the unfinished folder.
- `cli.factory_held_files` (new, gate tier): the part's user path, the real `midigenesis_ws factory run` with the stand-in while a second process holds the lock and the records in turn; then a hold beyond the limit, a restart, one send per song.
- Existing tests that expect the old text or `ownsRunnerLock` are adapted: `core.factory_drills`, `core.factory_watch`, `core.factory_run`, `core.factory_reset_wait`.

Holds need Windows; on Linux and macOS those cases check that the step is done once and passes.

Planted faults worth running, only on the lead's order: the limit back to 31 ms (H1, H2, workspace red), one failed renewal as a takeover (H2 red), Unreadable as Mine at the gate (T2 red), no claim for a late renewal (T3 red), the 90 seconds dropped (L2 red).

## Project Structure

```text
include/midigenesis/core/platform.h            the helper's contract
src/platform/platform.cpp                      saveAtomic's text, readLimited, the limit per thread
src/platform/platform_windows.cpp              tryWhileHeld, heldFile, replaceDurably, checkReplaceable
src/platform/platform_posix.cpp                one try
src/core/jobs.cpp                              the window thread's limit
include/midigenesis/ai/factory.h               runnerLockOwner, kLockStartSeconds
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
2. "another program holds <path>\runner.lock; no song starts until it is free." (once, after 5 seconds)
3. "<path>\runner.lock could not be renewed for N seconds, because another program has it open; no further song was started. Start the run again when the file is free."
   With a damaged lock file, in 2 and 3: "<path>\runner.lock can't be read" in the place of the other program.
4. "<path>\runner.lock is gone; no further song was started. Start the run again."
5. "the record could not be rewritten: cannot replace '<path>\record.json': another program has it open"
6. Backup, restore, upgrade copy: "... could not be published: another program has <file name> open"

## Risks

- A song waits up to 120 seconds where it was sent at once before: only while the lock is held or couldn't be renewed for 90 seconds.
- A backup made by the window itself waits up to 1 second for a held file (ruling 463). Longer would freeze the window; a worker thread for it is a feature of its own.
- Two computers with clocks more than 30 seconds apart: a takeover can come before the 90 seconds are over. The runner still sees the other name before the next song, as today.

## Complexity Tracking

No violation.
