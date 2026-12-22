# Tasks: Consent records the rights confirmation for imported material (MG-2530)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/consent-rights.md

## Phase 1: Setup

- [X] T001 Write RESUME.md in specs/2530-mg-2530-extends-mg-486-consent-gate-privacy-provider-consent-or-spen/RESUME.md

## Phase 2: Foundational

- [ ] T002 Add `ConsentGrant::rights` ("" = none; JSON key `rights` "written only when non-empty"), `kConsentRightsStatement` = "send-rights-v1", a trailing `rights` parameter of `recordProvider` and `consentCoversMaterial(grant, imported)` in include/midigenesis/workspace/consent_store.h and src/workspace/consent_store.cpp

## Phase 3: User Story 1 - the grant records the confirmation (P1)

**Independent test**: backlog.r8_257.ac01

- [ ] T003 [US1] Core check: round trip of a grant with rights, byte identity of a plain grant's file (same bytes as before the field), the covers-material rule (own / imported / unknown statement), equality with `ai::sendrights::kStatementVersion`, and the planted MG-486 rule refused, in tests/core_standalone/mg2530_consent_rights_check.cpp
- [ ] T004 [US1] Register backlog.r8_257.ac01 in tests/privacy_provider.cmake; add its row to tests/governance/gate_core_step/core-step-dropped-tests.tsv if the core filter drops it

## Phase 4: User Story 2 - the gate refuses imported material under a plain grant (P1)

**Independent test**: test_consent_gate

- [ ] T005 [US2] `ConsentRequest::importedOrigin` and `rightsConfirmed` (not in the consent key); session rights in memory; persistent grant records the statement; `grantFor` returns None for imported material not covered; `ConsentGatedProvider` refuses with code `consent.rights_required` (kind ConsentRequired), in include/midigenesis/qt/consent.h and src/qt/consent.cpp
- [ ] T006 [US2] Gate test with the loopback fake: imported + plain grant 0 requests and `consent.rights_required`; imported + confirmed grant (session and persistent) reaches it; own material + plain grant reaches it, in tests/qt/test_consent_gate.cpp

## Phase 5: Polish

- [ ] T007 Governance: interface index (no new schema literal, CLI command, MCP tool or studio action expected; run -DMODE=check), test honesty for the new driver program if needed (tests/r6/end_user_paths/honesty-reasons.json)
- [ ] T008 Build, run the quickstart regex plus `^governance\.(interface_index|r6_test_honesty)$`, fill plan Results in specs/2530-mg-2530-extends-mg-486-consent-gate-privacy-provider-consent-or-spen/plan.md, delete RESUME.md

## Dependencies

T002 -> T003, T005; T003 -> T004; T005 -> T006; all -> T007 -> T008. T003 and T005 touch different files ([P] after T002).

## Strategy

MVP is US1 (the record). US2 makes the record matter at the gate.
