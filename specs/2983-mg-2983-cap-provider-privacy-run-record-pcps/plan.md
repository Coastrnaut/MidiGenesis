# Implementation Plan: MG-2983 Provider run record

**Branch**: `feat/r7-g008-privacy` | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

## Summary

A Qt-free function builds the provider run record: one row per session role in run order with the effective route
(`RoutingTable::select`, which already forces offline-only roles offline), its source and the profile's settings from the
registry (or `missing`), the MG-1141 fallback flag and code with one announcement line per fallback; and the repair turns
derived from each role's answer attempts, refused when a rejection lacks reason, path or message, with four separate outcome
counts. A synthetic-fixture check with two modes proves it and rejects one planted record per mode.

## Technical Context

**Language/Version**: C++20 | **Primary Dependencies**: mg_core (orchestration routing, coordinator role lists, ai provider
profiles), no Qt, no network | **Storage**: none | **Testing**: CTest `backlog.mg2983.ac01` (mode route) and
`backlog.mg2983.ac02` (mode repair) on mg_core_tests | **Target Platform**: Windows x64 (Linux/macOS CI)
**Project Type**: library | **Constraints**: no change to `requestPlan`, its repair prompt or any existing record (FR-006)
**Scale/Scope**: 1 header, 1 source, 1 test program

## Constitution Check

- Qt-free core: new files in src/orchestration (mg_core). PASS
- Offline, no provider: built from values only; no dispatcher, no provider object. PASS
- No silent fallback: every fallback gets one announcement line and a count. PASS
- No substitution: a missing profile shows `missing`, never another profile (MG-484 rule). PASS
- Privacy: only profile ids, kinds, origins, models and labels (secret-checked by the profile rules); messages clipped to 200
  bytes. PASS
- Historical outputs: nothing existing changes. PASS

Post-design re-check: unchanged, PASS.

## Project Structure

```text
include/midigenesis/orchestration/provider_run_record.h   AnswerAttempt, providerRunRecord()
src/orchestration/provider_run_record.cpp
tests/core_standalone/mg2983_provider_run_record_check.cpp  modes: route, repair
tests/privacy_provider_r7.cmake                            registers backlog.mg2983.ac01/ac02
tests/governance/gate_core_step/core-step-dropped-tests.tsv two sorted rows
```

Kept apart from routing.* (MG-484), role_run_report.* (MG-2826) and ai.cpp (MG-061/MG-2570) so no passed feature's file
changes.

## Complexity Tracking

None.
