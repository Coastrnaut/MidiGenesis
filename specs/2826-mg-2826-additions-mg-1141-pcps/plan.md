# Implementation Plan: role run summary, requested and optional work, paired output limits (MG-2826)

**Branch**: `feat/g-album-runs` | **Date**: 2026-12-21 | **Spec**: [spec.md](spec.md)

## Summary

A new Qt-free unit in the orchestration module, `include/midigenesis/orchestration/role_run_report.h` and
`src/orchestration/role_run_report.cpp`, builds three records from what a session already keeps (role outcomes, the session's roles, the
songs before and after): the role run summary (AC-1), the work record (AC-2) and the paired output-limit comparison (AC-3). The developer
tool's AI song command adds the summary and the work record to its `generation` result. No coordinator, outcome or fallback code changes.

## Technical Context

**Language/Version**: C++20, mg_core (orchestration), no Qt in the new unit

**Primary Dependencies**: `orch::RoleOutcome`, `orch::coordinatorRoles`, `orch::coordinatorStage`, `orch::defaultSessionRoles`, `Composition`

**Testing**: `core.role_run_report` (new check program `tests/core_standalone/role_run_report_check.cpp`, registered in
tests/ai_song_flow.cmake): real Coordinator sessions with a scripted mock (the AI song role list) that cuts `bass_specialist`; the work
record for a listed and an unlisted role; two sessions at two output limits joined with independently counted note changes; planted pairs
refused. `test_real_validation_role_outcomes` (existing Qt test) gains the summary and work fields in its new-key list and one check.

**Constraints**: nothing sent (scripted mocks); MG-1141 outcome JSON unchanged; earlier generation keys unchanged

**Scale/Scope**: 1 header, 1 source, 1 check program, 4 lines in tests/tools/real_validation.cpp, small edits to the Qt test

## Constitution Check

| Rule | Result |
|---|---|
| II Qt-free core | Pass: new unit uses only mg_core types |
| Offline default / mocks never count | Pass: scripted mocks only, labelled mock; the aggregate is the existing rule |
| V Honest verification | Pass: note counts compared with an independent count in the test |

Re-checked after design: no change.

## Design

- `shortRoleName(role)`: drops a trailing `_specialist`.
- `roleOutcomeLine(o)`: fallback -> `<short>: <code>, fallback used` (code = `fallbackReasonCode`, else `fallback`); else by source:
  `model` -> `model-written`, `mock` -> `mock`, else `offline`.
- `roleRunSummary(outcomes, allModelWritten)` -> `{lines, all_roles_model_written, text}`.
- `roleWorkRecord(sessionRoles, outcomes)`: requested = sessionRoles (empty -> defaultSessionRoles) plus the review step; every
  coordinator role gets `{role, stage, class, ran}`; `optional_skipped`, `requested_not_run`.
- `pairedLimitComparison(before, a, b)` -> `Result<Json>`; arm = `{outputLimit, requestHash, outcomes, after}`; refuses
  `orch.compare.request_differs`, `orch.compare.same_limit`.
