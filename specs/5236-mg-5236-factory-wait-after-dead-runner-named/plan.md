# Implementation Plan: A dead runner's empty lock file blocks no usage reading

**Branch**: `fix/5236-restart-wait` | **Date**: 2026-12-27 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/5236-mg-5236-factory-wait-after-dead-runner-named/spec.md`

## Summary

Qt's lock file is made first and gets its owner's name in a second step. A program that ends between the two leaves an empty file, and with a stale time of 0 Qt never takes it for abandoned. One small class, `UsageLock`, wraps Qt's lock for both usage locks. Before each try it looks whether the file has a readable owner. Without one it lets Qt use its own rule by age (10 seconds) for this one try. Qt's removal fails while a living program holds the file open, which Windows guarantees. On Linux and macOS nothing changes.

## Technical Context

**Language/Version**: C++20
**Primary Dependencies**: Qt 6 Core (`QLockFile`; 6.11.1 on this computer, 6.8.3 in CI). No new dependency.
**Storage**: the two lock files in the folder of the shared usage record. Names and content unchanged.
**Testing**: CTest with the stand-in for Claude Code. The user path runs the real `midigenesis_ws`.
**Target Platform**: Windows x64; Linux x64 and macOS arm64 keep today's behaviour.
**Project Type**: command line and desktop program
**Performance Goals**: an old leftover file costs one failed try (under 1 second).
**Constraints**: two programs never hold a lock at once, also when one of them is from before this change; the longest wait stays as it is.
**Scale/Scope**: one new header, eight places in one file, one line of text, one new test program and one new test function.

## Constitution Check

- Offline by default: pass. No new connection; every test uses the stand-in.
- Qt-free core: pass. The class lives in `src/qt`.
- No silent sending or resending: pass. A leftover file is only taken when nobody holds it, so no second reading runs beside a first one.
- Evidence: pass. The cause was recorded while it happened (research.md); the test is red before the repair.
- Simplicity: pass. Qt's own removal is used, not a second one.

After the design: unchanged, no violation to justify.

## The change

1. `src/qt/usage_lock.h`: `UsageLock(path)`, `tryLock(ms)`, `unlock()`. `tryLock` tries in steps of at most 250 ms and sets the stale time anew before each step:
   - a readable owner, or no file: 0, as today;
   - no readable owner, file time not in the future: 10 seconds;
   - no readable owner, file time in the future: 0 until this object has watched it for 5 seconds, then 1 ms (Qt compares the age without its sign);
   - Linux and macOS: always 0.
   An error other than "somebody else has it" ends the wait at once, as today.
2. `src/qt/cli_studio_route.cpp`: all eight places use `UsageLock`: the turn, and the seven places that take the write lock (taking over the older record, clearing a stop, a reply's reading, counting a dead start, writing back shortened times, the start record, the end of a reading). These are all uses of `setStaleLockTime` in `src`; none is left.
3. The waiting line: `CliStudioRoute::setUsageWaitNote`, called once per reading after 5 seconds, when the route waits for the turn or for an open start in the shared record. `src/cli_ws/factory_host.cpp` prints it to the error output, as `note: ...`. It comes as a commit of its own, so it can be left out.

## Tests

- `cli.factory_usage_lock_leftover` (new, gate tier, `tests/cli/factory/test_factory_usage_lock_leftover.cpp`): the real `midigenesis_ws factory run` with one song and the stand-in. A second program, the test program itself in another role, holds the lock file where a living holder is needed.
  - A: empty file, 60 seconds old, held by nobody. The run ends by itself within 30 seconds. Red before the repair.
  - B: empty file, just made. The first reading starts no earlier than 9.9 seconds after the file was made, and the run ends by itself.
  - C: a second program made the file, holds it open, has written nothing, and the file's time is 60 seconds back. No reading starts while it lives (14 seconds). Then it is ended, its empty file stays, and the run goes on.
  - D: empty file with a time one hour ahead. The first reading starts after 5 seconds or more, and the run ends by itself.
  - E: a second program holds Qt's lock as today's program does, with its name in it and the file's time 60 seconds back. No reading starts while it lives.
  - F: two runs wait at the same young file. One of them takes it and its reading is held; the other one says that it waits and starts no reading beside it. Both end by themselves.
  - The waiting line: once in C and E, naming the file; never in A.
  - Linux and macOS: A and B are replaced by one check: no reading starts within 12 seconds, the file is still there and the line names it. The test then ends the run that it started.
- `qt` usage reader tests: the write lock, through `clearSuspectedStop`: an old empty file is taken and gone afterwards; an empty file held open is still there afterwards.
- Existing tests of the reader, the factory and Stop stay as they are.
- After the build: `cli.factory_unsaved_two_jobs` alone, 150 times.

Planted faults worth running, only after the owner's yes for the package: the age limit dropped (B turns red), the owner check dropped (E stays green, because Windows holds the file; so it is no fault of its own), the future rule dropped (D turns red), one write place back on plain `QLockFile` (no test sees each single place; the search in quickstart.md does).

## Project Structure

```text
src/qt/usage_lock.h                                     new
src/qt/cli_studio_route.cpp                             eight places, the waiting line
include/midigenesis/qt/cli_studio_route.h               setUsageWaitNote
src/cli_ws/factory_host.cpp                             prints the line
tests/cli/factory/test_factory_usage_lock_leftover.cpp  new
tests/cli/CMakeLists.txt                                its registration
tests/qt/test_claude_cli_usage_reader.cpp               the write lock
docs/cli/README.md                                      two sentences
```

## Wording for the owner (not approved yet)

- "note: Waiting for another Claude Code usage reading on this computer to end. No further song is sent meanwhile. Lock file: PATH"
