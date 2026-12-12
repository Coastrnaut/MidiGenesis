# Implementation Plan: MG-1079 amendment 003, one durable budget journal

**Branch**: `feat/mg-1079a3-1134-s2b` | **Date**: 2026-12-11 | **Spec**: [spec.md](spec.md)
**Input**: Feature specification from `specs/1079-mg-1079-share-cap-durable-reserve/amendments/003/spec.md`

## Summary

Add one Qt-free, offline budget journal to the core (`src/ai/budget_journal.cpp`, header
`include/midigenesis/ai/budget_journal.h`): an append-only JSON-lines file per canonical path, a cross-process lock held
across replay, check, append and durable flush, exact micro-USD arithmetic, four-point crash recovery, quarantine of
corrupt lines, and block reservations for the NE6 driver. A new platform call appends and flushes a line to the device.
The paid validation tool reserves each Claude request through the journal in addition to its existing checks (minimal
edit, records unchanged), and the NE6 driver's journal seam returns the applied journal. CTest
`core.budget_journal_faults` covers every planted fault with 0 sends.

## Technical Context

**Language/Version**: C++20 (MSVC 19.4x on Windows of record; GCC/Clang on Linux and macOS dev platforms)
**Primary Dependencies**: mg_core only (core/json.h, core/project.h sha256Hex, core/platform.h); no Qt, no network
**Storage**: one append-only JSON-lines journal file per pot set; `<journal>.quarantine` for corrupt lines
**Testing**: CTest `core.budget_journal_faults` (one test program `mg_budget_journal_check` with child modes)
**Target Platform**: Windows x64 of record; Linux and macOS build and pass the same test
**Project Type**: library in the Qt-free core plus two callers (validation tool, mg_evidence ne6)
**Performance Goals**: a reservation (lock, replay, append, flush) under 50 ms for a journal of 10,000 lines on SSD
**Constraints**: lock wait at most 30 s; zero sends; no key file; outputs of the validation tool byte-identical without
a profile; minimal edits to tests/tools/real_validation.cpp (shared with the S1 group)
**Scale/Scope**: thousands of lines per journal (one paid lane is at most a few thousand requests)

## Constitution Check

- I Native toolchains: CMake target in the existing tests/ai tree; no new toolchain. PASS
- II Local-first, offline, deterministic core: the journal is in mg_core, Qt-free and network-free; `governance.qt_free_core`
  and the configure-time link check stay green. PASS
- III Safe optional integrations: no provider call; the validation tool's dispatch path keeps its consent and caps. PASS
- V Test-first: the fault test is written before the journal code (tasks order). PASS
- VI Honest quality: every fault is planted and checked by exit code and state; no claim without a test. PASS
- VII Privacy: journal lines carry amounts, ids, pot names and price-table hashes only, never prompts, keys or quotes. PASS

## Project Structure

### Documentation (this feature)

```text
specs/1079-mg-1079-share-cap-durable-reserve/amendments/003/
├── plan.md
├── research.md
├── data-model.md
├── quickstart.md
├── contracts/journal.md
├── checklists/
└── tasks.md
```

### Source Code (repository root)

```text
include/midigenesis/ai/budget_journal.h      # API (new)
src/ai/budget_journal.cpp                    # journal (new)
include/midigenesis/core/platform.h          # appendDurable declaration (new function)
src/platform/platform_windows.cpp            # appendDurable (FlushFileBuffers)
src/platform/platform_posix.cpp              # appendDurable (fsync)
tests/ai/budget/budget_journal_check.cpp     # test program mg_budget_journal_check (new)
tests/core/CMakeLists.txt                    # registers the program and core.budget_journal_faults
tests/tools/real_validation.cpp              # minimal: reserve/dispatch/settle through the journal
tools/evidence/ne6/driver.cpp                # openBlockJournal returns the applied journal
tests/evidence/ne6/ne6_test.cpp              # MG-1150 T026: journal header in the include allowlist
```

**Structure Decision**: core library plus callers; the test program lives under tests/ai/budget beside the other
budget checks and is registered in tests/core/CMakeLists.txt as its own executable, because it starts copies of itself
as child processes for the race and crash cases, which the shared mg_core_tests runner cannot do safely.

## Complexity Tracking

No constitution violations.
