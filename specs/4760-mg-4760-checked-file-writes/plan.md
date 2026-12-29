# Implementation Plan: A file is reported as written only when it is

**Branch**: `feat/mg-4757-4760-record-safety` | **Date**: 2026-12-25 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/4760-mg-4760-checked-file-writes/spec.md`

## Summary

The five writers use `platform::saveAtomic`, which writes a temporary file, flushes it and only then gives it the wanted name. The provenance record uses `platform::saveNew` (MG-4757), which never replaces a file.
`studio audibility plan` reads each mix file, saves it the same way, checks each removal and compares the hash of the copied folder with the cell.

## Technical Context

**Language/Version**: C++20 (MSVC, GCC, Clang)

**Primary Dependencies**: `mg_core`, platform seam, `mg_studio_cli`; no Qt

**Storage**: plain files in folders that the person names; formats unchanged

**Testing**: CTest `core.checked_writes` (new program, runs the real command functions in process), `cli.audibility` (one more case), existing tests of the commands

**Target Platform**: Windows x64 (record), Linux x64 and macOS arm64

**Project Type**: command line

**Performance Goals**: one flush for each file; the largest case, `studio metrics card --all --markdown`, writes a few hundred pages and stays below 30 seconds

**Constraints**: offline; no new option, code or environment variable; bytes unchanged

**Scale/Scope**: about 60 lines in 7 files

## Constitution Check

- I Native toolchains: only the platform seam touches the system. Pass.
- II Local-first, Qt-free core: Qt-free, no connection. Pass.
- III Modular: the shared writer replaces five own ones. Pass.
- IV MIDI: bytes unchanged (FR-006). Pass.
- V Verification: each place has a test with an injected failure and a plant. Pass.
- VI, VII: no quality claim; an error names only a file or a path that the person gave. Pass.

Checked again after the design: no change.

## Design by requirement

- **FR-001 to FR-003** `writeBytes` in `seam_preview_cli.cpp`, `writePages` in `studio_metric_cards.cpp`, `writeText` in `factory_picks.cpp`, `writeFiles` and the manifest in `studio_theory_fixtures.cpp` call `saveAtomic`. Codes and exit
  codes stay. Where the message did not name the file, it does now.
- **FR-004** `writeOut` in `factory_post_cli.cpp` calls `saveNew`; `io.exists` gives the refusal of today, exit 2.
- **FR-005** `studio_audibility.cpp`: read the mix and compare its hash, `saveNew` for each file, then `folderSha` of the job folder against the cell's mix hash.
- **FR-006** the writers get the same text; the existing tests compare it.
- **Injection** `platform::setSaveFaultForTest(step, file name)`, a process-wide test switch next to `setPlainFlushOnlyForTest`: `saveAtomic` and `saveNew` fail at that step for the file with that name. No product caller sets it, and
  no command or environment variable can.

## Project Structure

### Documentation (this feature)

```text
specs/4760-mg-4760-checked-file-writes/
├── spec.md, plan.md, research.md, data-model.md, quickstart.md, tasks.md
├── contracts/checked-writes.md
└── checklists/requirements.md, write-errors.md
```

### Source Code (repository root)

```text
include/midigenesis/core/platform.h, src/platform/platform.cpp     the test switch
src/cli/seam_preview_cli.cpp, src/cli/factory_post_cli.cpp
src/cli/studio/studio_metric_cards.cpp, studio_theory_fixtures.cpp, studio_audibility.cpp
src/orchestration/factory_picks.cpp
tests/core_standalone/checked_writes_check.cpp                     new, registered in tests/core/CMakeLists.txt
tests/cli/audibility.cmake                                         one more case
```

**Structure Decision**: the test program compiles `seam_preview_cli.cpp` and `factory_post_cli.cpp` itself, because they belong to the `midigenesis` program and to no library.

## Plants

`C:/GIT/MidiGenesis-tmp/w-4757/plants/`: P4, today's six writers. Each case of `core.checked_writes` and the new case of `cli.audibility` goes red. The switch acts on the shared writer, so with today's code it proves that the command does
not use it; the lost last part itself is explained in [research.md](research.md), R1.

## Complexity Tracking

No violations.
