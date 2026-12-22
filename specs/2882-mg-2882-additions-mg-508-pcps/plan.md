# Implementation Plan: Propose a track/bar subset of a candidate (MG-2882)

**Branch**: `feat/r7-g131-roles` | **Date**: 2026-12-21 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/2882-mg-2882-additions-mg-508-pcps/spec.md`

## Summary

Add `orch::proposeSelection` next to MG-508's `previewSelection`/`acceptSelection`: an assistant stores a safe selection
preview as one candidate version on a new `partial-<n>` draft branch (the existing `ws::saveCandidate`), after checking
safety, staleness and the preview hash. The person approves it with the existing `ws::acceptStoredCandidate` on the
target branch. One Qt-free check program proves the identities, the version counts, the oracle notes, the refusals and
two planted faults.

## Technical Context

**Language/Version**: C++20 (MSVC of record; GCC/Clang CI)

**Primary Dependencies**: mg_core only (orchestration + workspace)

**Storage**: the workspace store (one candidate version per proposal; the in-memory store in tests)

**Testing**: CTest; program `propose_selection_check` (modes propose, refusals, planted) in `mg_core_tests`

**Target Platform**: Windows x64 of record; Linux and macOS CI

**Project Type**: desktop application plus Qt-free core library

**Performance Goals**: each test under 30 s

**Constraints**: mg_core stays Qt-free; MG-508's functions and tests are unchanged; no MCP, CLI or GUI change; slot 7
works in src/orchestration/roles, this feature touches only selective_acceptance.{h,cpp}

**Scale/Scope**: 1 function, 1 check program, 3 tests

## Constitution Check

- II Offline deterministic core: Qt-free, offline, deterministic. PASS.
- Studio 2.0 rules (locks, transactional changes, approvals; autonomous work on a draft branch, explicit promotion):
  the proposal is a draft-branch candidate; only the person approves; locks stay enforced by the service. PASS.
- V Proportionate verification: one program, planted faults. PASS.

Post-design re-check: PASS.

## Project Structure

### Documentation (this feature)

```text
specs/2882-mg-2882-additions-mg-508-pcps/
├── spec.md, plan.md, research.md, data-model.md, quickstart.md
├── contracts/propose-selection.md
├── checklists/
└── tasks.md
```

### Source Code (repository root)

```text
include/midigenesis/orchestration/selective_acceptance.h   # declares proposeSelection
src/orchestration/selective_acceptance.cpp                 # implements it
tests/core_standalone/propose_selection_check.cpp          # new check (propose, refusals, planted)
tests/candidate_decisions.cmake                            # registers backlog.mg_2882.ac01_{propose_selection,refusals,planted}
tests/governance/gate_core_step/core-step-dropped-tests.tsv # three rows
```

**Structure Decision**: the function sits with MG-508 in orchestration; the check beside MG-508's Qt-free check.

## Complexity Tracking

None.
