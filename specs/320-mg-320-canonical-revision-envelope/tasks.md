# Tasks: MG-320 Canonical revision envelope

**Input**: specs/320-mg-320-canonical-revision-envelope/ (plan, spec, data-model, contracts/envelope-api.md)
**Tests**: required, written first.

## Phase 1: Setup

- [X] T001 Confirm the `workspace` core module (MG-318) builds in both presets

## Phase 2: Foundational (tests first)

- [X] T002 Write tests/core_standalone/workspace_envelope_check.cpp (hashing basics incl. FIPS "abc" vector and kind separation; deterministic encode; golden fingerprint; decode fixpoint; corrupt/missing/non-canonical refusals; per-component sensitivity; constraint order insensitivity; invariant violations; tokens; manual edit -> detached without recompilation; locked edit refused; explicit re-attach)
- [X] T003 [P] Write tests/scripts/test_workspace_envelope.py (hashlib oracle over dumped components; envelope names them; sorted-key whitespace-free form)
- [X] T004 Register CTest `core.workspace_envelope_standalone` and `governance.workspace_envelope_oracle`; red phase log .autonomy/evidence/MG-320/red-phase-build.log

## Phase 3: User Story 1 - one version, one fingerprint (P1)

- [X] T005 [US1] Expose `lockSummaryOf`, `lockSummaryToJson`, `validateConstraints`, `constraintFromJson` in include/midigenesis/orchestration/state.h; refactor buildSnapshot/snapshotToJson in src/orchestration/state.cpp to use them (no behaviour change)
- [X] T006 [US1] Implement include/midigenesis/workspace/content_hash.h + src/workspace/content_hash.cpp (kinds = MG-319 blobs.kind list; header "mgblob1 <kind> <size>\0")
- [X] T007 [US1] Implement RevisionEnvelope, validateEnvelope (ws.envelope.plan_state|detach_reason|constraints|locks|score|ids), encodeEnvelope, envelopeHash, decodeEnvelope (ws.envelope.format|missing|corrupt|plan|noncanonical) in include/midigenesis/workspace/envelope.h and src/workspace/envelope.cpp

## Phase 4: User Story 2 - no silent recompilation (P1)

- [X] T008 [US2] Implement applyManualEdit (orch::lockViolations -> ws.envelope.locked; attached -> detached with reason; exact score), attachPlan (explicit compiled project), withConstraints

## Phase 5: User Story 3 - tokens (P2)

- [X] T009 [US3] Implement RevisionToken str/parse (`w1-<seq>-<hash>`, seq >= 1, no leading zeros) and tokenFor

## Phase 6: Polish

- [X] T010 Pin the golden fingerprint in the test after the first green run (recorded in evidence)
- [X] T011 Build Release (Debug skipped per lead speed rule 2026-11-30), targeted ctest incl. existing orchestration state tests, core-only build/ctest; logs to .autonomy/evidence/MG-320/
- [X] T012 Commit MG-320 scoped

## Dependencies

T001 -> T002..T004 (red) -> T005 -> T006 -> T007 -> T008 -> T009 -> T010 -> T011 -> T012.
