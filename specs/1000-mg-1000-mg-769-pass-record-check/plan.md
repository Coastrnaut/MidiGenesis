# Implementation Plan: MG-769 pass record check and owner authority matrix

**Branch**: `round8/mg-1000-1004-governance` | **Date**: 2026-12-09 | **Spec**: [spec.md](spec.md)
**Input**: Feature specification from `specs/1000-mg-1000-mg-769-pass-record-check/spec.md`

## Summary

Two read-only `mg_repo_check` subcommands. `freeze-pass` reads MG-769's ledger record, its tasks list and the two
committed freeze records and accepts a `pass` only on the original contract (T015-T023 ticked, gated revision,
evidence list, evidence-build.json and freeze-env.json tracked); it reports eligibility for pending/blocked and checks
the successor named in the authority matrix. `authority-matrix` validates the typed owner-rule table
`tests/governance/r8/authority.json` and prints which rules apply before and after X06. Each check has a planted
self-test. Registration in a new globbed batch file, so no shared list is edited.

## Technical Context

**Language/Version**: C++20 (MSVC on Windows of record; GCC/Clang/AppleClang dev platforms)
**Primary Dependencies**: mg_repo_check helpers, mg_core Qt-free JSON reader (`include/midigenesis/core/json.h`)
**Storage**: repository files only (ledger JSON, tasks.md, authority.json); no writes outside the self-test temp tree
**Testing**: CTest through `mg_add_repo_check` (cmake/RepoCheckDriver.cmake passes the `git ls-files` list)
**Target Platform**: Windows x64 (record), Linux and macOS (dev)
**Project Type**: repository governance tool (subcommands of an existing CLI)
**Performance Goals**: each check finishes in well under the 300 s CTest timeout (reads three files plus the ledger)
**Constraints**: no process start, no network, never reads out/ or the holdout; no Qt; no tools/ledger edit (S2 order)
**Scale/Scope**: ledger of 1095 records; 9 tasks; about 40 matrix rows

## Constitution Check

*GATE: Must pass before Phase 0 research. Re-check after Phase 1 design.*

- I Native toolchains: C++20 in the existing CMake target; portable (no Windows-only call). PASS
- II Local-first, offline: no process, no network, no provider. PASS
- III Modular: new check files register themselves; no shared list edited. PASS
- IV MIDI correctness: not touched. N/A
- V Test-first, evidence: planted self-tests written before the run logic (tasks order); CTest names in FR-010. PASS
- VI Honest quality: the check never manufactures a pass; pending stays pending (FR-003). PASS
- VII Provenance: the matrix cites a source per rule; unknown codes stay not mapped (FR-007). PASS
- Scope constraints: mg_core untouched; Qt-free; no ledger write; no gated spec edited (MG-769's specs are read only).
  PASS

## Project Structure

### Documentation (this feature)

```text
specs/1000-mg-1000-mg-769-pass-record-check/
├── plan.md, research.md, data-model.md, quickstart.md
├── contracts/cli.md
├── checklists/requirements.md
└── tasks.md (from /speckit-tasks)
```

### Source Code (repository root)

```text
tools/repo_check/checks/freeze_pass.cpp        # new: freeze-pass check + self-test
tools/repo_check/checks/authority_matrix.cpp   # new: authority-matrix check + self-test
tests/governance/r8/authority.json             # new: typed owner authority matrix (creates tests/governance/r8/)
tests/repo_check/batches/r8-g1.cmake           # new: CTest registrations of the G1 group (globbed)
```

**Structure Decision**: The plan entry names `tests/governance/r8/` (S1: MG-1000 creates it). Registration goes in a
new globbed batch file instead of `tests/governance/CMakeLists.txt` (S11 belongs to MG-1004 first), so MG-1000 edits no
shared file. The `CMAKE_SUPPRESS_REGENERATION` preset rule means a configure is needed after adding the files.

## Complexity Tracking

No violations.
