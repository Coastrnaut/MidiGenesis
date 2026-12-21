# Implementation Plan: Sealed entries are refused by equiv run and by a prereg that points at them (MG-3810)

**Branch**: `feat/g-lab-4` | **Date**: 2026-12-21 | **Spec**: [spec.md](spec.md)
**Input**: Feature specification from `specs/3810-mg-3810-sealed-entries-equiv-prereg/spec.md`

## Summary

Two callers more for the guard of MG-2084. `equiv run` passes its entry id and its extra runner arguments, `run` with a
prereg file passes what the three frozen files name. The guard module gets one function that refuses sealed ids only, and
two that find a sealed id in text. No option is added and nothing is written.

## Technical Context

**Language/Version**: C++20 (MSVC, GCC, Clang)
**Primary Dependencies**: mg_core (JSON reader, file helpers); no Qt
**Storage**: reads the sealed list, the status records and the three prereg files; writes nothing
**Testing**: CTest, CMake scripts that call `mg_evidence` on planted roots with a stand-in runner or program
**Target Platform**: Windows x64 (of record), Linux, macOS
**Project Type**: CLI tool (tools/evidence)
**Performance Goals**: negligible
**Constraints**: offline; opens nothing under a holdout folder; output unchanged when nothing is refused
**Scale/Scope**: about 120 lines of C++ and two test scripts

## Constitution Check

- I Native toolchains: standard C++ only, no new script language. PASS
- II Offline, deterministic core: no network, mg_core untouched. PASS
- III Safe optional integrations: no provider path. PASS
- V Proportionate verification: planted refusals, planted controls that run, existing tests kept. PASS
- VI No unsupported claims: the limits of reading text are in the spec's Assumptions. PASS
- VII Provenance and privacy: the messages name ids and the kind of file only. PASS

Post-design re-check: unchanged, PASS.

## Project Structure

### Documentation (this feature)

```text
specs/3810-mg-3810-sealed-entries-equiv-prereg/
├── spec.md  plan.md  research.md  data-model.md  quickstart.md  tasks.md
├── contracts/cli.md
└── checklists/
```

### Source Code (repository root)

```text
tools/evidence/status_guard.h, .cpp      # refuseSealed, and the ids a text names or points to
tools/evidence/equiv_run.cpp             # guard after the argument checks
tools/evidence/run_prereg.cpp            # guard after the path check
tests/evidence/equiv/refuses.cmake       # planted sealed list; mode "sealed"
tests/evidence/sealed_prereg/sealed_prereg.cmake   # modes entry, script
tests/evidence/CMakeLists.txt            # the three tests
tests/governance/gate_core_step/core-step-dropped-tests.tsv
tests/r6/operator/**, tests/r6/r7/*harness.cpp     # planted sealed list where a planted prereg is run
```

**Structure Decision**: the rules live in the guard module, so there is one place that says what sealed means.

## Complexity Tracking

None.
