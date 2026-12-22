# Tasks: MG-2216 Claims in the role result (RS-015 residual)

**Input**: Design documents from `specs/2216-mg-2216-rs-015-residual-role-result-schema-in-src-orchestration-resu/`
**Tests**: requested (SC-001..SC-004, core.mg2216_role_result_claims).

## Phase 1: Setup

- [X] T001 Record the /1 schema hash before any change: sha256 of `roleResultSchema().dump()` (computed by the new check against the committed value) and confirm 0 hits for "claim" in src/orchestration/result_ingestion.cpp; note both in specs/2216-mg-2216-rs-015-residual-role-result-schema-in-src-orchestration-resu/research.md R3

## Phase 2: Foundational

- [X] T002 Add `kRoleResultSchemaIdV2 = "mg.role.result/2"`, `kMaxClaims = 64`, `struct Claim {text, evidence, optional bar, track}`, `IngestResult::claims` and `Json roleResultSchemaV2()` to include/midigenesis/orchestration/result_ingestion.h

## Phase 3: User Story 1 - claims with evidence (P1)

**Independent Test**: core.mg2216_role_result_claims (valid and invalid /2 cases).

- [X] T003 [US1] Implement `roleResultSchemaV2()` in src/orchestration/result_ingestion.cpp: the /1 properties plus `claims` = array of closed objects {text: string, evidence: string, bar: integer, track: string}, required ["text", "evidence"]; schema const enum ["mg.role.result/2"]; /1 builder untouched
- [X] T004 [US1] In ingestRoleResultJson pick the schema by `value["schema"]` ("mg.role.result/2" -> V2, else /1 as before); for /2 check claims: more than 64 -> `ingest.oversized` at /claims; "text and evidence 1..500 bytes", "track at most 64 bytes", bar/track inside the scope -> `ingest.claim` at /claims/<i>/<field>; clean text, evidence and track with cleanText; return claims in order with accepted and summarized results (src/orchestration/result_ingestion.cpp)
- [X] T005 [P] [US1] Write tests/core_standalone/mg2216_claims_check.cpp: accepted /2 with two claims (text cleaned, order kept), /2 without claims equals /1 outcome and resultHash, claim without bar/track, empty claims array, five invalid cases (bar out of scope, track out of scope, empty text, 501-byte evidence, 65 claims) with codes and paths, /2 schema passes ai::checkProviderSchema
- [X] T006 [US1] Register core.mg2216_role_result_claims in tests/orchestration/CMakeLists.txt (mg_test_program mg_core_tests mg2216_claims_check, PASS_REGULAR_EXPRESSION "mg2216_claims_check: OK")

## Phase 4: User Story 2 - /1 unchanged (P1)

- [X] T007 [US2] In the same check: sha256 of `roleResultSchema().dump()` equals the value recorded in T001, and a /1 result with `claims` is quarantined with ingest.schema (tests/core_standalone/mg2216_claims_check.cpp)

## Phase 5: Polish

- [X] T008 Planted fault: claims not copied into the accepted result; record that the check fails in specs/2216-mg-2216-rs-015-residual-role-result-schema-in-src-orchestration-resu/evidence/planted-fault.md
- [X] T009 Regenerate tests/resources/generated/reference/interfaces/interface-index.json (new schema literal) with MODE=write, then MODE=check prints 0 defects
- [X] T010 Build mg_core_tests and run `ctest -R "^core\.(mg2216_role_result_claims|result_ingestion)$|^governance\.(interface_index|r6_test_honesty)$"`; record in evidence/tests.md

## Dependencies

T001 → T002 → T003 → T004 → T005/T007 → T006 → T008 → T009 → T010.

## Parallel examples

T005 beside T003/T004 (different files).

## Implementation strategy

MVP = US1; US2 is the regression guard in the same check.
