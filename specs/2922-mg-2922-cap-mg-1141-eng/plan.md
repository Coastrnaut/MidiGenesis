# Implementation Plan: MG-2922 Recovery view of an AI song run

**Branch**: `feat/r7-g007-privacy` | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

## Summary

A Qt-free function builds the recovery view from the session's role list and the MG-1141 role outcomes: complete, the
optional roles skipped (always present), the first damaged part with its code and the damaged count, the requested roles
never attempted after it, and the recovery list. A synthetic-fixture check proves it and rejects two planted views.

## Technical Context

**Language/Version**: C++20 | **Primary Dependencies**: mg_core (orchestration), no Qt, no network
**Storage**: none | **Testing**: CTest `backlog.mg2922.ac01` on mg_core_tests | **Target Platform**: Windows x64 (Linux/macOS CI)
**Project Type**: library | **Constraints**: no change to existing records or outputs | **Scale/Scope**: 1 header, 1 source, 1 test

## Constitution Check

- Qt-free core: new file in src/orchestration (mg_core). PASS
- Offline, no provider: built from the record alone. PASS
- No silent fallback: the view names fallbacks; it changes no run behaviour. PASS
- Historical outputs: nothing existing changes. PASS

## Project Structure

```text
include/midigenesis/orchestration/role_recovery.h   roleRecoveryView()
src/orchestration/role_recovery.cpp                 implementation (uses coordinatorRoles, defaultSessionRoles, kReviewerRole)
tests/core_standalone/mg2922_role_recovery_check.cpp
tests/privacy_provider_r7.cmake                     registers backlog.mg2922.ac01
tests/governance/gate_core_step/core-step-dropped-tests.tsv   sorted row
```

New source files are picked up by the src/ glob after a re-configure. Kept apart from role_run_report.* (MG-2826) so no
passed feature's file changes.

## Complexity Tracking

None.
