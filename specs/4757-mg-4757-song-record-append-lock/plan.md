# Implementation Plan: Two writers never break a song record

**Branch**: `feat/mg-4757-4760-record-safety` | **Date**: 2026-12-25 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/4757-mg-4757-song-record-append-lock/spec.md`

## Summary

`appendEvent` and `appendDecision` hold one named process lock from the read of the log to the end of the write, and cut a line that could not be written completely.
`writeHeader` gives the header its name only when nothing has that name. All callers go through these three functions, so no caller changes.

## Technical Context

**Language/Version**: C++20 (MSVC, GCC, Clang)

**Primary Dependencies**: `mg_core` and the platform seam (`NamedProcessLock`, `appendDurable`, `placeNewFile`); no Qt

**Storage**: `record.json`, `events.jsonl` in a song folder, `decisions.jsonl` in a run folder; format unchanged

**Testing**: CTest `core.record_append` (one test program that also starts itself as a second program); existing record tests

**Target Platform**: Windows x64 (record), Linux x64 and macOS arm64

**Project Type**: desktop app and command line

**Performance Goals**: no visible change; an entry now goes to the disk before the call returns (a few milliseconds)

**Constraints**: offline; no new option; line bytes unchanged; only synthetic records in the test's own folder

**Scale/Scope**: about 90 lines of product code in 4 files

## Constitution Check

- I Native toolchains: the platform seam only, no new platform switch outside it. Pass.
- II Local-first, Qt-free core: standard library and seam. No connection. Pass.
- III Modular: reuses the lock and the durable append of the budget journal. Pass.
- IV MIDI: not touched. Pass.
- V Verification: each requirement has a test; today's code is planted and must go red. Pass.
- VI, VII: no quality claim; messages name only the folder or file that the person gave. Pass.

Checked again after the design: no change.

## Design by requirement

- **FR-001, FR-002, FR-003** `RecordLock` in `src/orchestration/factory_record.cpp` around the body of `appendEvent` and `appendDecision`. It tries `NamedProcessLock::acquire(false)` every 10 ms
  until 5 seconds have passed. The name is a hash of the canonical path of the log file, in lower case: the same name as the shared append step of MG-4774, so that one file never has two locks. The system releases the lock when its holder ends.
- **FR-004, FR-005, FR-006** `appendLine(file, line, lengthRead, options)`: compares the length, calls `platform::appendDurable`, and on a failure cuts the file to `lengthRead`, or removes it when it
  did not exist. It cuts only when the bytes after `lengthRead` are a beginning of the own line.
- **FR-007** the line is built by the same code; only the write call changes.
- **FR-008** the check of the log stays before the write and runs under the lock.
- **FR-009** `platform::saveNew(target, bytes)`: a complete temporary file, then `placeNewFile`; nothing of the call stays on a failure. On a disk that can neither rename without replacing nor
  link, it looks whether the name is free and then renames. `writeHeader` keeps the check of `writeFileAtomic` that a read-only tool call writes nothing.
- **FR-010** callers: `src/cli/factory_cli.cpp` (record event, decision add, rebuild, from-cell), `src/cli/factory_post_cli.cpp` through `factory_post.cpp`, `src/gui/factory_panel.cpp` (note, decision,
  rebuild), `nollm_records.cpp`, `factory_parity.cpp`. None writes a log itself.
- **Test points**: `RecordAppendOptions` (wait limit, a call before the write, a failing write, a failing cut). No product caller sets them.

## Project Structure

### Documentation (this feature)

```text
specs/4757-mg-4757-song-record-append-lock/
├── spec.md, plan.md, research.md, data-model.md, quickstart.md, tasks.md
├── contracts/record-append.md
└── checklists/requirements.md, record-safety.md
```

### Source Code (repository root)

```text
include/midigenesis/orchestration/factory_record.h   RecordAppendOptions, factory.record_busy
src/orchestration/factory_record.cpp                 lock, append, cut, header
include/midigenesis/core/platform.h, src/platform/platform.cpp   saveNew
tests/core_standalone/record_append_check.cpp        new, registered in tests/core/CMakeLists.txt
```

**Structure Decision**: the lock stays private to the record code; `saveNew` goes to the platform seam because the record from a cell (MG-4758) and the provenance record (MG-4760) need it too.

## Plants

Patches outside the repository in `C:/GIT/MidiGenesis-tmp/w-4757/plants/`, each applied once to a build and taken back:

- P1: no lock (today's code). The second-entry and two-program cases go red.
- P2: no cut after a failed write (today's code). The halfway cases go red.

## Complexity Tracking

No violations.
