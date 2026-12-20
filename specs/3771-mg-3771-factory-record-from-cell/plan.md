# Implementation Plan: Factory record from-cell (MG-3771)

**Branch**: `feat/g-factory-followups` | **Date**: 2026-12-20 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/3771-mg-3771-factory-record-from-cell/spec.md`

## Summary

A Qt-free `mg::factory::recordFromCell` (orchestration) reads a run folder (run.json, the cell's latest attempt
record, the cell's request/system text, the reply, the pool, optional run-id.json and envelope.json), checks every
refusal rule first, re-assembles the prompt with the existing MG-3654 `assemblePrompt`, builds the mg.factory.song/2
header (plus a `from_cell` block naming fallbacks) and then writes the song record through the existing MG-3659 /
MG-3689 functions: `writeHeader`, `appendEvent` with the attempt's original times (`EventInput::utc`) and
`resultFromAttempt`. `midigenesis factory record from-cell` is a thin CLI over it. The runner gains `run-id.json`
(written once by `planRun` for a new folder), a `run_id` and a `build` block in every attempt record, and
`--gate-ref TEXT` (RunOptions::gateRef) on run, rerun and interleave.

## Technical Context

**Language/Version**: C++20 (MSVC on Windows of record; GCC/Clang/Apple Clang development platforms)

**Primary Dependencies**: mg_core orchestration (factory_record, factory_prompt, factory_brief), mg_ai factory runner;
no new dependency

**Storage**: files only: the song folder (record.json, events.jsonl, request.txt, system.txt, reply.txt); the run
folder's new run-id.json; two new attempt record fields (`run_id`, `build`)

**Testing**: CTest; a CMake script test `cli.factory_from_cell` (tests/cli/factory_from_cell.cmake) on planted run
folders driving `midigenesis`; the runner fields checked in the existing `factory_run_check` (mg_core_tests)

**Target Platform**: Windows x64 (runs of record), Linux and macOS development builds

**Project Type**: CLI (`midigenesis factory record`, `midigenesis[_ws] factory run|rerun|interleave`)

**Performance Goals**: one cell per call, a few small files; well under a second

**Constraints**: Qt-free core; no program start, no network (AC-5); nothing written on refusal; record format unchanged
(the from_cell block is an extra header field the version 2 validator already allows)

**Scale/Scope**: Factory-200: about 200 calls per run

## Constitution Check

*GATE: Must pass before Phase 0 research. Re-check after Phase 1 design.*

- **I. Native toolchains**: C++ and CMake; replaces a hand-made bash/Python script with a product command. Pass.
- **II. Offline, Qt-free core**: recordFromCell lives in src/orchestration (mg_core, Qt-free) and starts no process; the
  runner change adds fields only. Pass.
- **III. Safe optional integrations**: no send, no consent change; run.json and the plan hash are untouched, so consent
  receipts stay valid; the gate ref is text the person gives. Pass.
- **IV. MIDI correctness**: not touched (post and deliver are unchanged). Pass.
- **V. Proportionate verification**: synthetic planted folders and the dev chart fixture; targeted tests. Pass.
- **VI. Honest claims**: fallbacks are listed in the header, gated is never assumed true. Pass.
- **VII. Privacy**: no secret is read or written; writeHeader/appendEvent keep their secret scans. Pass.

Post-design re-check: unchanged, pass.

## Project Structure

### Documentation (this feature)

```text
specs/3771-mg-3771-factory-record-from-cell/
├── spec.md
├── plan.md
├── research.md
├── data-model.md
├── quickstart.md
├── contracts/cli.md
├── checklists/
└── tasks.md
```

### Source Code (repository root)

```text
include/midigenesis/orchestration/factory_from_cell.h   # FromCellInput, FromCellResult, recordFromCell
src/orchestration/factory_from_cell.cpp                  # checks, header, write through factory_record
src/CMakeLists.txt                                       # adds the new source to the orchestration sources
src/cli/factory_cli.cpp                                  # `factory record from-cell`, usage text
include/midigenesis/ai/factory.h                         # RunOptions::gateRef; kRunIdSchema
src/ai/factory/factory_run.cpp                           # run-id.json at plan; run_id + build in attempt records
src/cli/factory_batch_cli.cpp                            # --gate-ref on run, rerun, interleave; usage text
tests/cli/factory_from_cell.cmake, tests/cli/CMakeLists.txt
tests/core_standalone/factory_run_check.cpp              # run-id.json, run_id, build block, gate ref
docs/cli/README.md                                       # from-cell and --gate-ref
```

**Structure Decision**: a new orchestration unit beside factory_record (which stays the only writer of records), so
the CLI stays thin and a future studio button can call the same function.

## Complexity Tracking

None.
