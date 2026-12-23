# Tasks: MG-2596 Record whether the local runtime accepted the reasoning setting

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/reasoning-verdict.md

## Phase 1: Setup

- [X] T001 Add `effortAccepted` to AuditRecord ("" | "honoured" | "ignored" | "unknown"; JSON `effort_accepted`, written only when non-empty), append "effort_accepted" to kAuditRecordOptionalFields and declare `reasoningVerdict` in include/midigenesis/ai/audit.h

## Phase 2: User Story 1 - verdict in the call record (P1)

**Independent test**: planted local calls carry the expected verdict; other calls carry none.

- [X] T002 [US1] Implement `reasoningVerdict` (research.md rules) in src/ai/consent/audit.cpp
- [X] T003 [US1] Set `rec.effortAccepted` in RecordingProvider only when providerKind is local-compatible, the record is not mock and effortSent is non-empty, in src/ai/consent/audit.cpp
- [X] T004 [US1] Write `effort_accepted` only when non-empty and read it back (absent = ""), in src/ai/consent/audit.cpp
- [X] T005 [US1] Add `effort_accepted` to the kAuditRecordOptionalFields row and its description in docs/guides/privacy-security.md ("Recorded fields")

## Phase 3: Tests and registration

- [X] T006 Write tests/ai/audit/r8_323_reasoning_verdict_check.cpp: an in-memory local provider (capabilities kind LocalCompatible, sentEffort and usage planted per call) behind RecordingProvider; 6 verdict calls, no-setting, Claude-kind and mock calls without the field; JSON round trip; planted fault (verdict dropped from a record) caught
- [X] T007 Register `backlog.r8_323.ac01` in tests/privacy_provider_r7.cmake and add its sorted row to tests/governance/gate_core_step/core-step-dropped-tests.tsv
- [X] T008 Re-configure, build mg_core_tests and mg_repo_check through the token, run `^backlog\.r8_323\.ac01$`, `^core\.provider_ops$`, `^docs\.audit_fields` and the r6 audit-field check

## Dependencies

T001 -> T002 -> T003 -> T004 (same file); T005 independent; T006 after T004; T007, T008 last. MVP: all of US1.

## Phase 4: Convergence

- [X] T009 Add a call to tests/ai/audit/r8_323_reasoning_verdict_check.cpp whose request asks for "off" but whose transport hands no setting over (refused before sending): the record carries no effort_accepted, per Edge Cases (partial)
