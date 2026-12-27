# Implementation Plan: The gate's one-at-a-time tests take less time, with every check kept

**Branch**: `fix/mg-4181` | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/4181-mg-4181-gate-serial-tests-shorter/spec.md`

## Summary

15 of the gate's 70 serial tests lose their serial setting: three whose written reason was fixed later, twelve that never had
one and share nothing. Only test registration and its comments change; no test source changes. The other 55 stay serial, each
with a reason in [evidence/serial-tests.tsv](evidence/serial-tests.tsv). Expected: 329 s of the 937 s serial part (35%)
in the gate of 2026-12-22 18:10 EST.

## Technical Context

**Language/Version**: CMake 3.25 or newer (test registration); no C++ or Python change

**Primary Dependencies**: CTest (RUN_SERIAL, RESOURCE_LOCK)

**Storage**: N/A

**Testing**: the changed tests themselves, five runs beside their neighbours, reruns off, with two more test runs as load (3 x 8 places)

**Target Platform**: Windows x64 gate; the same registration serves Linux and macOS CI

**Project Type**: desktop app; this feature touches its test registration only

**Performance Goals**: serial part of the gate at least 30% shorter, measured inside one gate (SC-004)

**Constraints**: no test, assertion, size or limit changes (FR-007); no file in `cmake/`; no build by the author, runs in a slot the lead names

**Scale/Scope**: 15 registrations in 6 files

## Constitution Check

*GATE: checked before Phase 0 and again after Phase 1: pass both times.*

- **I, II, III, IV, VII**: not touched; no product code, no network, no new dependency.
- **V Proportionate, honest verification**: the changed tests run five times beside their neighbours; two gates follow. What ran is stated.
- **VI No unsupported claims**: times come from gate logs. Expected and measured savings are kept apart.

## Project Structure

### Documentation (this feature)

```text
specs/4181-mg-4181-gate-serial-tests-shorter/
├── spec.md
├── plan.md
├── research.md
├── quickstart.md          # the proof runs, for the slot
├── tasks.md
├── checklists/
└── evidence/
    ├── serial-tests.tsv   # all 70 serial tests: time, reason, decision
    └── proof.md           # settings before and after, results of the proof runs
```

No data-model.md or contracts/: the feature has no data and no outside interface.

### Source Code (repository root)

```text
tests/cli/CMakeLists.txt         core.experiment_receipts: RUN_SERIAL off, lock kept, comment rewritten
tests/evidence/CMakeLists.txt    evidence.r6_fz01_freeze_tools, evidence.r7_run_entry: RUN_SERIAL off, comments rewritten
tests/fault_injection.cmake      five crash tests: RUN_SERIAL off, one comment
tests/fault_storage.cmake        test_fault_disk_access, test_fault_edit_race: RUN_SERIAL off, comments
tests/workspace_saving.cmake     test_workspace_powerloss, _migration, _persistence_e2e: RUN_SERIAL off, comments
tests/qt/CMakeLists.txt          backlog.r8_172.ac01, backlog.r8_173.ac01: RUN_SERIAL off, comments
```

**Structure Decision**: edit each registration where it is; no new helper and no new file outside the spec folder.

## Complexity Tracking

No violations.
