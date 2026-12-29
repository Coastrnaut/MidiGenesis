# Implementation Plan: A failed record from a cell removes only its own files

**Branch**: `feat/mg-4757-4760-record-safety` | **Date**: 2026-12-25 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/4758-mg-4758-from-cell-undo-own-files/spec.md`

## Summary

`recordFromCell` keeps a list of the files it created with their bytes' hashes. Every file is created with `platform::saveNew` (MG-4757), which never replaces one. The clean-up goes through the list under the record
lock and removes the folder only when this call made it, with a call that fails when anything is in it.

## Technical Context

**Language/Version**: C++20 (MSVC, GCC, Clang)

**Primary Dependencies**: `mg_core`, platform seam; `RecordLock` and `saveNew` of MG-4757; no Qt

**Storage**: song folder of a factory record; format unchanged

**Testing**: CTest `core.from_cell_undo` (new program), existing `cli.factory_from_cell`

**Target Platform**: Windows x64 (record), Linux x64 and macOS arm64

**Project Type**: desktop app and command line

**Performance Goals**: no change that can be measured

**Constraints**: offline; no new option or code; synthetic run folders in the test's own folder only

**Scale/Scope**: about 60 lines in 4 files

## Constitution Check

- I Native toolchains: standard library and the seam. Pass.
- II Local-first, Qt-free core: Qt-free, no connection. Pass.
- III Modular: the removal sits beside the record's lock, the only place that may take it. Pass.
- IV MIDI: not touched. Pass.
- V Verification: each requirement has a test; today's code is planted and must go red. Pass.
- VI, VII: no quality claim; messages name only the folder that the person gave and file names. Pass.

Checked again after the design: no change.

## Design by requirement

- **FR-001, FR-002** `writeHeader` refuses with `factory.record_exists` when a header is there; at that point the list is empty, so nothing is removed. The folder is made with `create_directory`, whose answer says
  whether this call made it.
- **FR-003** the copied texts go through `saveNew`; `io.exists` becomes `factory.record_exists` with the file's name.
- **FR-004, FR-005** `removeOwnRecordFiles(dir, files)` in `factory_record.cpp`: takes the record lock, compares `events.jsonl` first and removes nothing when it has other bytes than the list says or when it is there and
  not in the list with the header; then removes each file whose bytes are still ours. It returns the names that stay.
- **FR-006** `fs::remove` on the folder, which never removes a folder with something in it.
- **FR-007** the clean-up adds one clause to the message when something stays.
- **FR-008** the bytes and the order of the files do not change.
- **Test point**: `FromCellInput::stepForTest(step)`, called at `folder_checked`, `header_written` and `send_recorded`. No product caller sets it.

## Project Structure

### Documentation (this feature)

```text
specs/4758-mg-4758-from-cell-undo-own-files/
├── spec.md, plan.md, research.md, data-model.md, quickstart.md, tasks.md
├── contracts/from-cell-undo.md
└── checklists/requirements.md, own-files.md
```

### Source Code (repository root)

```text
include/midigenesis/orchestration/factory_from_cell.h, src/orchestration/factory_from_cell.cpp
include/midigenesis/orchestration/factory_record.h, src/orchestration/factory_record.cpp   removeOwnRecordFiles
tests/core_standalone/from_cell_undo_check.cpp   new, registered in tests/core/CMakeLists.txt
```

**Structure Decision**: no shared class with MG-4747, whose folder class needs Qt and a song store.

## Plants

`C:/GIT/MidiGenesis-tmp/w-4757/plants/`: P3, today's `undo`, with the test point at the same places. The foreign-record and foreign-file cases go red.

## Complexity Tracking

No violations.
