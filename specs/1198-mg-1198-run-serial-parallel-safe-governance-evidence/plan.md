# Implementation Plan: MG-1198 RUN_SERIAL parallel-safe part b (governance, evidence, r6 process, ledger_cpp, repo_check)

**Branch**: `feat/mg-1198` | **Date**: 2026-12-11 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/1198-mg-1198-run-serial-parallel-safe-governance-evidence/spec.md`

## Summary

Apply the spec's decision table: five registrations (eight tests counting the three multiplicity parts and
test_credentials_multikey) drop RUN_SERIAL; six take a named RESOURCE_LOCK (`mg709-multiplicity-evidence`,
`windows-credential-store`, `qt-offscreen`) and two need none. evidence.r6_fz01_freeze_tools and evidence.r7_run_entry
keep RUN_SERIAL with a written reason. A new cmake -P check, governance.r8_serial_locks_b, holds the table of converted
tests and expected locks and fails on a missing lock, including a planted listing. Proof: before/after property listing,
20 repetitions at `-j 24`, one neighbour run, `^(governance|docs)\.`.

## Technical Context

**Language/Version**: CMake 3.25+ test properties and one cmake -P script (no C++ change)
**Primary Dependencies**: CTest (RUN_SERIAL, RESOURCE_LOCK, `--show-only=json-v1`), cmake/build_token.cmake test pool
**Storage**: N/A (evidence text files under the spec folder)
**Testing**: before/after listing diff; `--repeat until-fail:20 -j 24`; neighbour run; `^(governance|docs)\.`
**Target Platform**: Windows x64 (record); Linux/macOS registrations get the same property change
**Project Type**: test-suite configuration
**Performance Goals**: default-tier serial count down by the converted tests; serial wall down by their cost-data sum
**Constraints**: names, commands, labels, timeouts, environments, fixtures unchanged; no product change; files owned by
slot-3 (MG-1199/1200: temp_leak, kill points, tests/r6/experiments.cmake, tests/cli) untouched
**Scale/Scope**: 4 CMake files changed, 1 new check script, 1 dispositions row

## Constitution Check

- I Native toolchains: CMake only, no new tool. PASS.
- II Qt-free core: no change to mg_core or its link. PASS.
- V Test-first, evidence-backed: the new check fails on a planted listing; proof logs summarised in evidence/. PASS.
- VI Honest measurement: serial wall is a cost-data sum, reported as such. PASS.
- Workflow: one scoped commit per step, no attribution. PASS.

Post-design re-check: unchanged, PASS.

## Project Structure

### Documentation (this feature)

```text
specs/1198-mg-1198-run-serial-parallel-safe-governance-evidence/
├── spec.md, plan.md, research.md, data-model.md, quickstart.md, tasks.md
├── contracts/test-properties.md
├── checklists/
└── evidence/ (serial-before.txt, serial-after.txt, props-diff.txt, proof.md)
```

### Source Code (repository root)

```text
tests/governance/CMakeLists.txt        multiplicity loop: RUN_SERIAL -> RESOURCE_LOCK; premerge_freshness RUN_SERIAL line
                                       removed with reason; new governance.r8_serial_locks_b registration
tests/ai/multikey/multikey.cmake       redaction + test_credentials_multikey: RUN_SERIAL -> RESOURCE_LOCK windows-credential-store
tests/evidence/CMakeLists.txt          endpoint_poller: RUN_SERIAL dropped; fz01 and run_entry: reason comments
tests/repo_check/batches/r6-282.cmake  offline_pre_acceptance: RUN_SERIAL -> RESOURCE_LOCK qt-offscreen
tests/governance/r8/serial_locks_b.cmake   new check (table + planted listing)
tests/governance/dispositions.json     one row for governance.r8_serial_locks_b
```

**Structure Decision**: edit each site in place (reason beside the registration); the check keeps its own table so the
expected locks are readable in one place.

## Complexity Tracking

None.
