# Implementation Plan: Landing report and one-candidate restore (MG-2448)

**Branch**: `feat/r7-g132-roles` | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/2448-mg-2448-extends-mg-339-durable-proposal-receipt/spec.md`

## Summary

Two read-only functions in a new Qt-free workspace unit: `editLanding(service, attempt, branch)` returns the landing
report (base assertion, pre/post score identity, first-parent search for a version whose score hash equals the
candidate's proposed score hash) and `restoreReceipt(service, attempt)` returns the stored candidate count (0/1), the
proposed envelope (decoded, hash verified) and the Original (the base version's snapshot by id, hash verified). Both
read through the store reader and `WorkspaceService::snapshotAt`; they write nothing. One check program with two planted
variants (state-only landing, head-as-Original).

## Technical Context

**Language/Version**: C++20 (MSVC of record; GCC/Clang CI)

**Primary Dependencies**: mg_core workspace (store reader, request journal records, envelope encode/decode, service snapshots)

**Storage**: none written

**Testing**: CTest; program `receipt_landing_check` (modes landing, landing-planted, restore, restore-planted) in `mg_core_tests`; registered in tests/candidate_decisions.cmake (tests/workspace/CMakeLists.txt is left to slot 7)

**Target Platform**: Windows x64 of record; Linux and macOS CI

**Project Type**: desktop application plus Qt-free core library

**Performance Goals**: each test under 30 s

**Constraints**: MG-339 behaviour and tests unchanged; no dispatch, resend or provider

**Scale/Scope**: 2 functions, 2 structs, 1 check program, 4 tests

## Constitution Check

- II Offline deterministic core: Qt-free, offline, read-only. PASS.
- Durable saving rules (no auto-resend of uncertain requests): nothing is sent or retried. PASS.
- Preserve historical outputs: new files only. PASS.

Post-design re-check: PASS.

## Project Structure

### Documentation (this feature)

```text
specs/2448-mg-2448-extends-mg-339-durable-proposal-receipt/
├── spec.md, plan.md, research.md, data-model.md, quickstart.md
├── contracts/receipt-landing.md
├── checklists/
└── tasks.md
```

### Source Code (repository root)

```text
include/midigenesis/workspace/receipt_landing.h    # new
src/workspace/receipt_landing.cpp                  # new (globbed into mg_core)
tests/core_standalone/receipt_landing_check.cpp    # new check
tests/candidate_decisions.cmake                    # registers four tests
tests/governance/gate_core_step/core-step-dropped-tests.tsv  # four rows
```

**Structure Decision**: a new unit beside request_journal; request_journal.h/.cpp untouched.

## Complexity Tracking

None.
