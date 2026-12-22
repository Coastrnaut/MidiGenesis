# Tasks: Sent effort and served identity in the audit export (MG-2646)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/audit-export-identity.md

## Phase 1: Setup

- [ ] T001 Write RESUME.md in specs/2646-mg-2646-extends-mg-677-audit-export-sent-effort-served-identity/RESUME.md

## Phase 2: Foundational

- [ ] T002 Extend the export contract comment for the new call and summary keys in include/midigenesis/ai/audit.h

## Phase 3: User Story 1 - each call says what it sent and who answered (P1)

**Independent test**: backlog.r8_373.ac01, backlog.r8_373.ac03

- [ ] T003 [US1] Per call write `effort_sent` ("string (redacted, at most 16 printable characters from MG-2620) or null"), `requested_model` (requestedModel else model, redacted) and `served_matches_requested` in src/ai/consent/audit.cpp
- [ ] T004 [US1] Planted audit (effort sent, none, served equal, served differs, planted secret, private path) and planted faults (effort dropped, match flag forced true) in tests/ai/audit/audit_export_identity_check.cpp

## Phase 4: User Story 2 - summary keeps reported and unknown apart (P2)

**Independent test**: backlog.r8_373.ac01 (summary part)

- [ ] T005 [US2] Per configuration write `effort_sent` counts (calls without effort under `none`) and `served_mismatch_calls`, grouping unchanged, in src/ai/consent/audit.cpp
- [ ] T006 [US2] Summary assertions in tests/ai/audit/audit_export_identity_check.cpp

## Phase 5: Polish

- [ ] T007 Register backlog.r8_373.ac01/ac03 in tests/privacy_provider.cmake and rows in tests/governance/gate_core_step/core-step-dropped-tests.tsv
- [ ] T008 Update the MG-677 exact key sets in tests/ai/audit/r6_audit_fields_check.cpp
- [ ] T009 Regenerate tests/ai/audit/export.golden.jsonl once together with MG-2647 part 1 and name old and new sha256 in plan Results
- [ ] T010 Build, run the quickstart regex, fill plan Results in specs/2646-mg-2646-extends-mg-677-audit-export-sent-effort-served-identity/plan.md, delete RESUME.md

## Dependencies

T002 -> T003 -> T004; T005 -> T006; T007..T010 after both stories; T009 waits for MG-2647 part 1's code.

## Strategy

MVP is US1 (AC-1, AC-3); US2 adds the per-configuration part of AC-2.
