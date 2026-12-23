# Implementation Plan: Two stated refusals of the change walk get a test, and a table no longer names a retired check

**Branch**: `fix/change-walk-tests` | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/4203-mg-4203-refusals-and-tables-without-a-test/spec.md`

## Summary

New cases in the existing test of the change walk reach the two refusals. The table's note and its two rows about its own check say that the check was
retired. The differences between the table and the registered tests are counted once and listed in the evidence. The program is not changed.

## Technical Context

**Language/Version**: C++20 (test), JSON (table)

**Primary Dependencies**: none

**Storage**: the in-memory song store of the tests

**Testing**: CTest `backlog.r8_225.ac01` (program `change_walk_check`)

**Target Platform**: Windows x64, Linux x64, macOS arm64

**Project Type**: desktop application with command line

**Performance Goals**: none

**Constraints**: no rule of the program and no text of MG-2498 is changed; its amendment 001 is written beside it

**Scale/Scope**: one test program, one table, one comment

## Constitution Check

*GATE: Must pass before Phase 0 research. Re-check after Phase 1 design.*

- I. Native toolchains: PASS
- II. Offline, deterministic core: PASS
- III. Modular engines: no engine is touched. PASS
- IV. MIDI correctness: nothing is changed. PASS
- V. Proportionate verification: each refusal once with a planted fault. PASS
- VI. No unsupported claims: a table stops claiming a check that is not run. PASS
- VII. Provenance, privacy: nothing is sent or logged. PASS

Post-design re-check: PASS.

## Project Structure

### Documentation (this feature)

```text
specs/4203-mg-4203-refusals-and-tables-without-a-test/
├── plan.md, research.md, data-model.md, quickstart.md
├── contracts/refusals.md
├── evidence/dispositions-comparison.md
└── tasks.md
```

### Source Code (repository root)

```text
tests/core_standalone/change_walk_check.cpp   # the new cases
tests/governance/dispositions.json            # note and the two rows about its own check
tools/repo_check/checks/dispositions.cpp      # first comment: not registered since 2026-12-15
```

**Structure Decision**: existing files; no new target and no new test name.

## Complexity Tracking

None.
