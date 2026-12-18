# Implementation Plan: Factory song record v2 (mg.factory.song/2)

**Branch**: `feat/mg-3689-song-record-v2` | **Date**: 2026-12-17 | **Spec**: [spec.md](spec.md)

## Summary

Add a second song record schema beside MG-3659's version 1. The record validator branches on the header schema: version
1 is untouched; version 2 adds the binary sha256, gated flag (with gate reference), protocol hash, optional MG-3690 order
stamp, purpose conformance and route none. Version 2 result events may carry the served model and the route that
reported it; a new import (`factory record event --kind result --attempt FILE`) builds them from a runner attempt record.
The post-step writes a trace state (none, pending, recorded) on its chart event for version 2 records, and accepts a
trace file. The study check gains four refusals (no served model, no protocol, trace pending, study edit); hand edits and
overrides are refused at append for version 2 study records and flagged otherwise.

## Technical Context

**Language/Version**: C++20 (MSVC, GCC, Clang), CMake presets
**Primary Dependencies**: mg_core only (core/json, core/result, sha256); no Qt in the record or post code
**Storage**: song folder files (record.json, events.jsonl), unchanged layout
**Testing**: CTest: core.factory_record_v2 (new, Qt-free, planted routes through runFactory), cli.factory_record
(version 2 cases appended), cli.factory_cli_route (fake claude with the model_swap fixture), existing factory tests
**Target Platform**: Windows x64 (record), Linux and macOS dev
**Project Type**: CLI plus core library
**Performance Goals**: no measurable change (one extra pass over events in check)
**Constraints**: version 1 behaviour byte-identical; no send, no network; no secret written; std::stable_sort only
**Scale/Scope**: about 400 lines of code and 300 lines of tests

## Constitution Check

- I. Native toolchains: C++ and CMake only; no new `_WIN32`. PASS
- II. Local-first, offline, deterministic core: record code stays in mg_core, Qt-free, makes no connection. PASS
- III. Safe optional integrations: no provider is called; the import only reads a file the runner wrote. PASS
- IV. MIDI correctness: MIDI bytes unchanged. PASS
- V. Proportionate verification: targeted tests per the cycle-time rule; planted refusal for every new code. PASS
- VI. No unsupported claims: the served model is recorded only as the route reported it; the gated flag carries a
  reference, never a verification claim; a pending trace is stated as pending. PASS
- VII. Provenance and privacy: the secret scan covers the new fields; dev fixtures only. PASS

## Project Structure

### Documentation (this feature)

```text
specs/3689-mg-3689-factory-song-record-v2/
├── plan.md, research.md, data-model.md, quickstart.md
├── contracts/cli.md
├── checklists/
└── tasks.md
```

### Source Code (repository root)

```text
include/midigenesis/orchestration/factory_record.h   kSongSchemaV2, RecordCheck::flags, resultFromAttempt
src/orchestration/factory_record.cpp                 v2 header and event rules, study rules, flags, import
include/midigenesis/orchestration/factory_post.h     PostOptions::trace
src/orchestration/factory_post.cpp                   trace state on the chart event (v2 only)
src/cli/factory_cli.cpp                              record event --attempt, flag lines, post --trace
tests/core_standalone/factory_record_v2_check.cpp    new core test (planted routes)
tests/core/CMakeLists.txt                            core.factory_record_v2
tests/cli/factory_record.cmake                       version 2 CLI cases
tests/cli/factory/test_factory_cli_route.cpp         fake claude model_swap import case
docs/cli/README.md                                   section update
```

**Structure Decision**: extend the existing MG-3659 record module; no new library or target besides the test program.

## Complexity Tracking

None.
