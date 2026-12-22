# Implementation Plan: Keep intentional exception bars in the critique loop (MG-2301)

**Branch**: `feat/r7-g131-roles` | **Date**: 2026-12-21 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/2301-mg-2301-extends-mg-067-ai-critic/spec.md`

## Summary

The durable critique loop (MG-374), which acts on the AI critic's findings (MG-067/MG-216), gains a list of the
person's intentional exception bars. A round whose measured revision changes a note starting in one of those bars is
rolled back with a reason naming the exception; round records list the exceptions (only when there are any); invalid or
changed exceptions are refused with `orch.critique.options`. One Qt-free check program proves it with a planted fault.

## Technical Context

**Language/Version**: C++20 (MSVC of record; GCC/Clang CI)

**Primary Dependencies**: mg_core only (orchestration, MGL transactions, workspace)

**Storage**: the existing append-only `critique.round` events (mg.critique.round/1); no schema id change

**Testing**: CTest; program `critique_exception_check` (modes keep, refusals, planted) in `mg_core_tests`

**Target Platform**: Windows x64 of record; Linux and macOS CI

**Project Type**: desktop application plus Qt-free core library

**Performance Goals**: each test under 60 s (the offline loop fixture of MG-374)

**Constraints**: records without exceptions byte-identical; mg_core Qt-free; no provider

**Scale/Scope**: 2 structs extended, 1 struct added, 1 check program, 3 tests

## Constitution Check

- II Offline deterministic core: offline, deterministic, Qt-free. PASS.
- Studio 2.0 locks and approvals: exceptions only narrow what the loop may keep; candidates stay on draft branches. PASS.
- Preserve historical fixture hashes: records without exceptions unchanged (checked). PASS.

Post-design re-check: PASS.

## Project Structure

### Documentation (this feature)

```text
specs/2301-mg-2301-extends-mg-067-ai-critic/
├── spec.md, plan.md, research.md, data-model.md, quickstart.md
├── contracts/critique-exceptions.md
├── checklists/
└── tasks.md
```

### Source Code (repository root)

```text
include/midigenesis/orchestration/durable_critique.h  # CritiqueException; config and record fields
src/orchestration/durable_critique.cpp                # validation, bar check, rollback, JSON, resume refusal
tests/core_standalone/critique_exception_check.cpp    # new check (keep, refusals, planted)
tests/workspace/CMakeLists.txt                        # registers backlog.r8_028.ac01{,_refusals,_planted}
tests/governance/gate_core_step/core-step-dropped-tests.tsv  # three rows
```

**Structure Decision**: the change sits where rounds are kept and recorded (the critique round record).

## Complexity Tracking

None.
