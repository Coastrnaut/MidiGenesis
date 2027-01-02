# Implementation Plan: Shared run files keep every line when two programs write

**Branch**: `feat/mg-4916-second-writers` | **Date**: 2026-12-25 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/4916-mg-4916-second-writers/spec.md`

## Summary

The two logs of a batch use the shared append step of MG-4774. After a short wait they add their line even without the lock, because an entry must not be dropped; without a start line nothing is sent (FR-015, MG-4707). Going back in the experiment monitor and saving an account become one locked step each: read, check, write.

## Technical Context

**Language/Version**: C++20 (MSVC, GCC, Clang)

**Primary Dependencies**: `mg_core` (`appendRecordLine`, `recordLockName`, `waitForLock`, `NamedProcessLock`); Qt Core for the key file

**Storage**: the files of [data-model.md](data-model.md); formats unchanged

**Testing**: CTest `core.second_writers` and `test_mg4916_key_file_two_writers` with real second programs; the existing tests of the four places

**Target Platform**: Windows x64 (record), Linux x64 and macOS arm64

**Project Type**: desktop app with a command line

**Performance Goals**: an entry in a free log takes milliseconds; a held file delays an entry by at most 2 seconds

**Constraints**: offline; no key text in messages, logs or test output; tests write only in their own folder

**Scale/Scope**: seven source files, two new tests

## Constitution Check

- I Native toolchains: the lock and the append exist on all three platforms. Pass.
- II Local-first, Qt-free core: three places are in the core without Qt. No connection. Pass.
- III Uncertain requests, spending: MG-4833 counts a song as sent by its start line in `events.log`. The line is written through to the disk before the send; without it nothing is sent (FR-015). No other entry decides about a paid request. Pass.
- IV MIDI: not touched. Pass.
- V Verification: each requirement has a test; today's behaviour is planted and must go red. Pass.
- VI, VII: no quality claim. Pass.

Checked again after the design: no change.

## Design by requirement

- **FR-001, FR-003, FR-004, FR-006** `appendEvent` in `src/ai/factory/factory_watch.cpp` builds the same line and gives it to `appendRecordLine` with a wait of 2 seconds and `addWithoutLock`. The mutex of the runner's files is no longer held meanwhile, so the heartbeat never waits for a log.
- **FR-002, FR-014** the progress line in `src/ai/factory/factory_interleave.cpp` goes the same way; a failed write is told through the batch's `print`.
- **FR-005** `watchOnce` looks for the stall entry in the log inside the check of the append and writes `stall.json` after it.
- **FR-007, FR-008, FR-009** `FolderMonitorSource::rollback` in `src/workspace/experiment_monitor.cpp` holds the lock of the selection file from the first read to the last. The journal line goes through `appendRecordLine`. A revision store gets the same last moment to wait (`StoreOptions::journalUntil`), 2 seconds after the start (ruling 368); `RevisionStore::rollback` answers `journal_incomplete` when only the closing line is missing (also in the JSON of `midigenesis revisions rollback`), and `PointerState::note` carries the sentence to the panel. After an error the selection is read again before "nothing changed" is said.
- **FR-010, FR-011** `saveKeyFileAccount` in `src/qt/keyfile.cpp` holds the lock of the key file from the read to the replacement.
- **FR-015** MG-4707 on main: the worker in `src/ai/factory/factory_run.cpp` sends only after `appendEvent` returned true for the start line. This feature doesn't change that file.
- **FR-012** the new texts hold no key text and no path.
- **FR-013** nothing reads or rewrites older text.

## Project Structure

```text
include/midigenesis/core/record_append.h  src/core/record_append.cpp     # option addWithoutLock
src/ai/factory/factory_watch.cpp  src/ai/factory/factory_interleave.cpp
src/workspace/experiment_monitor.cpp  src/workspace/revision_store.cpp  src/gui/experiment_monitor_panel.cpp  src/qt/keyfile.cpp
tests/core_standalone/second_writers_check.cpp                           # new
tests/core_standalone/factory_interleave_check.cpp
tests/qt/test_mg4916_key_file_two_writers.cpp                            # new
```

**Structure Decision**: existing places call the shared step; no new module.

## Plants

| Plant | Change back to today's behaviour | Must turn red |
|---|---|---|
| P1 | the event entry is written plainly | `core.second_writers` (events) |
| P2 | the progress line is written plainly | `core.second_writers` (progress) |
| P3 | the log is looked through outside the lock | `core.second_writers` (stall) |
| P4 | no lock around going back | `core.second_writers` (rollback) |
| P5 | no lock around the key file | `test_mg4916_key_file_two_writers` |
| P6 | a held log drops the entry | `core.second_writers` (held) |
| P8 | every store error says that nothing changed, as today | `core.second_writers` (held) |
| P9 | `stall.json` decides, as today | `core.second_writers` (held) |

## Complexity Tracking

No violations.
