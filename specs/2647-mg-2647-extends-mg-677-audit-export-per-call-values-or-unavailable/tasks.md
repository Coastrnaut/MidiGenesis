# Tasks: Per-call values or explicit unavailability in the audit export (MG-2647 part 1)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/audit-export-unavailable.md

## Phase 1: Setup

- [ ] T001 Write RESUME.md in specs/2647-mg-2647-extends-mg-677-audit-export-per-call-values-or-unavailable/RESUME.md

## Phase 2: Foundational

- [ ] T002 Extend the export contract comment for `capability_fingerprint`, `app_version`, `selection`, `pin_held`, `unavailable` in include/midigenesis/ai/audit.h

## Phase 3: User Story 1 - every exported call: value or unavailable (P1)

**Independent test**: backlog.r8_374.ac07

- [ ] T003 [US1] Write `capability_fingerprint` ("mg.capfp/1:<hex>" | "none" | "unknown"; malformed exports "unknown"), `app_version` (redacted or "unknown"), `selection`, `pin_held` per call in src/ai/consent/audit.cpp
- [ ] T004 [US1] Write `unavailable` in the fixed order model, millis, usd, tokens, stop_reason_raw, effort_sent, runtime, weight_format, quantisation, capability_fingerprint, app_version in src/ai/consent/audit.cpp
- [ ] T005 [US1] Planted known, all-unknown and format-1 calls, a malformed fingerprint, a planted secret and path in app_version, and the planted fault (an unknown left out of `unavailable`) in tests/ai/audit/audit_export_identity_check.cpp
- [ ] T006 [US1] Register backlog.r8_374.ac07 in tests/privacy_provider.cmake and its row in tests/governance/gate_core_step/core-step-dropped-tests.tsv

## Phase 4: Polish

- [ ] T007 The shared golden regeneration and MG-677 key-set update (MG-2646 T008/T009); name old and new sha256 in plan Results
- [ ] T008 Build, run the quickstart regex, fill plan Results in specs/2647-mg-2647-extends-mg-677-audit-export-per-call-values-or-unavailable/plan.md, delete RESUME.md

## Dependencies

T002 -> T003 -> T004 -> T005 -> T006 -> T007 -> T008; shares src/ai/consent/audit.cpp with MG-2646 (sequential).

## Strategy

Single story; MG-2646 and this part land in one code change and one golden regeneration.
