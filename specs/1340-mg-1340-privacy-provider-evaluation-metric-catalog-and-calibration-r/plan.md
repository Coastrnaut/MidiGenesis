# Implementation Plan: Arm D registration check before a paid run (MG-1340)

**Branch**: `feat/spec-ahead-1` (spec ahead; a build agent implements later) | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

## Summary

A new read-only `mg_evidence arm-registration check --registration FILE --dry-run FILE [--out FILE]` command compares
a researcher's arm D registration (`mg.evidence.arm_registration/1`, new, data-model.md) with the paid tool's existing
no-send dry-run record (`mg.real.dry_run/1`, written by `real_validation bench --dry-run yes` in
tests/tools/real_validation.cpp:2199 `finishDryRun`, cells built at :6557-6587). It accepts only when every registered
brief has exactly k cells with k distinct seeds of the registered arm, repairs 0, matching model and effort, a non-mock
dry run with `sent` 0, a clean transport spy and verdict `accepted`, and a run total that equals the cell sum and the
registered worst (whole micro-dollars, at most one micro-dollar per cell apart) and fits the cap. The paid tool is not
changed.

**Operator/researcher-only (never an agent)**: writing the registration, running the frozen tool's dry run on the frozen
build, and every paid arm D call. **Agent-doable (this plan)**: the check command and planted-record tests.

## Technical Context

**Language/Version**: C++20 (MSVC primary; GCC/Clang dev builds)
**Primary Dependencies**: mg_evidence_lib (tools/evidence/CMakeLists.txt:7), `mg::Json` (include/midigenesis/core/json.h),
`readInput`/`EvidenceError`/`Command` (tools/evidence/cli.h, files.h), `dumps` (tools/evidence/canonjson.h)
**Storage**: none (two input files read; optional report file written atomically with `atomicWrite`)
**Testing**: CMake script test `backlog.cap_0054.ac01_check_paid_arm_d_registration` (tests/evidence/arm_registration/
check.cmake with planted fixtures), registered in tests/evidence/CMakeLists.txt (the evidence area has its own
CMakeLists, so not tests/privacy_provider.cmake), PASS_REGULAR_EXPRESSION "arm registration: OK", LABELS evidence
**Target Platform**: Windows x64 of record; Linux/macOS dev builds
**Project Type**: research tool (Qt-free CLI) in a desktop app repository
**Performance Goals**: a 60-cell dry run checked in well under 1 s
**Constraints**: Qt-free, network-free, no program start, no environment or credential read; zero outbound connections
in tests (planted files only, no real dry run)
**Scale/Scope**: about 250 lines in one new source file, one command row, one test script with about 14 fixtures

## Constitution Check

- I/II Qt-free, offline: mg_evidence_lib links no Qt; the command reads two files only. PASS
- III Safe optional integrations: nothing sends; the check runs before any paid call and can only refuse. PASS
- V Proportionate verification: one focused CMake script test with planted faults. PASS
- VII Privacy: the records hold ids, counts and USD only; the report echoes nothing else. PASS
- Paid-run rules: the check never starts the paid tool and never relaxes a cap; the paid run stays operator-run. PASS

Post-design re-check: PASS (no new dependency, no product change, no golden rewritten).

## Project Structure

### Documentation (this feature)

```text
specs/1340-mg-1340-privacy-provider-evaluation-metric-catalog-and-calibration-r/
├── spec.md  plan.md  research.md  data-model.md  quickstart.md  tasks.md
├── contracts/arm-registration-check.md
└── checklists/requirements.md, checklists/registration-guard.md
```

### Source Code (repository root)

```text
tools/evidence/arm_registration.cpp        # armRegistrationCommand(): parse, rules R1..R13, report
tools/evidence/commands.cpp                # all.push_back(armRegistrationCommand()) beside the MG-2092 rows
tools/evidence/CMakeLists.txt              # add arm_registration.cpp to mg_evidence_lib
tests/evidence/arm_registration/check.cmake             # backlog.cap_0054.ac01 (cmake_minimum_required first line)
tests/evidence/arm_registration/fixtures/*.json         # planted registration + dry-run pairs
tests/evidence/CMakeLists.txt                            # add_test + properties
tests/governance/gate_core_step/core-step-dropped-tests.tsv   # row for the new test (sorted)
tests/r6/end_user_paths/honesty-reasons.json             # reviewed entry: PASS_REGULAR_EXPRESSION on a cmake -P driver
```

**Structure Decision**: one new source file in mg_evidence_lib with its command; no header (the command function is
declared in commands.cpp like `compositeRankCommand`). Shared with: none of the mg_evidence runner ids
(MG-1322/1323/1324/1326/1341/1350/1351/1352) touch this file; commands.cpp, tools/evidence/CMakeLists.txt,
tests/evidence/CMakeLists.txt, core-step-dropped-tests.tsv and honesty-reasons.json are shared append-only files
(each id appends its own rows).

## Splits

None (no GUI part; the paid run itself is operator-run, not a feature).

## Results

Gate 4c (0851a01dcd, .autonomy/evidence/MG-1807/20261225T034316Z/test-product.log, Windows Release):
backlog.cap_0054.ac01_check_paid_arm_d_registration, governance.interface_index and governance.r6_test_honesty Passed.
governance.cmake_script_policy is outside the gate tier; it Passed in windows-ci run 51726190600 on main 462811aa3e (same code).
Open: T013 and T014 of tasks.md (the effort-only and the two-fault plants).

## Complexity Tracking

None.
