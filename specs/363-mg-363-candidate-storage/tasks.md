# Tasks: MG-363 Candidate storage

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/candidate-store.md
**Tests**: required (test-first, red phase logged in `.autonomy/evidence/MG-363/`).

## Phase 1: Setup

- [X] T001 Declare the contract API with stubs in include/midigenesis/orchestration/candidate_store.h and src/orchestration/candidate_store.cpp
- [X] T002 Register `core.candidate_store` (tests/core_standalone/candidate_store_check.cpp) and the SQLite qtest `test_candidate_store_sqlite` (tests/workspace_qt/test_candidate_store_sqlite.cpp, links mg_workspace_qt) in tests/CMakeLists.txt

## Phase 2: User Story 1 - saved before shown (P1)

- [X] T003 [P] [US1] tests/unit/test_candidate_store.cpp: store an accepted result -> record fields (task, role, profile, model, mock, base revision/token, candidate revision on a draft branch, candidate hash, result hash, patch hash, evaluation counts 2/1/1 and footprint), main head unchanged; staged proposal path writes no new branch; quarantined result refused with nothing written (`cand.not_accepted`); null task refused (`cand.task`); idempotent second store
- [X] T004 [P] [US1] tests/core_standalone/candidate_store_check.cpp: store, list, load round trip in the Qt-free build
- [X] T005 [US1] Red phase: build and run, save .autonomy/evidence/MG-363/red-phase.log
- [X] T006 [US1] Implement evaluateCandidate (counts, footprint, 39 baseline metrics, null for unknown) and the record canonical JSON (schema `mg.candidate/1`) in src/orchestration/candidate_store.cpp
- [X] T007 [US1] Implement storeIngestedCandidate / storeStagedCandidate (MG-329 saveCandidate; one transaction for patch blob, record blob, `candidate.stored` event) in src/orchestration/candidate_store.cpp

## Phase 3: User Story 2 - available with transcript retention zero (P1)

- [X] T008 [P] [US2] Add reopen test (new WorkspaceService::open on the same store, transcript settings disabled, zero transcripts): list, load, approve (hash equality), stale approval refused, to tests/unit/test_candidate_store.cpp
- [X] T009 [P] [US2] tests/workspace_qt/test_candidate_store_sqlite.cpp: store in a real SQLite workspace, close, reopen, list, load and approve
- [X] T010 [US2] Implement listCandidates, loadCandidate and approveCandidate in src/orchestration/candidate_store.cpp

## Phase 4: User Story 3 - tampering detected (P2)

- [X] T011 [US3] Add corruption tests (patch blob, record blob) expecting `cand.integrity` or `ws.blob.corrupt` to tests/unit/test_candidate_store.cpp; implement verification

## Phase 5: Polish

- [X] T012 Research note docs/round3/research/mg-363-candidate-storage.md; source S372; research-review rows; research checks
- [X] T013 Release and core builds; targeted tests; logs under .autonomy/evidence/MG-363/; commit

## Dependencies

T001 -> T002 -> US1 -> US2 -> US3 -> polish. MVP = US1 + US2 (acceptance).

## Phase 6: Convergence

- [X] T014 Refuse a task id that has no durable task row once the store port exposes task rows (MG-359 merged), in src/orchestration/candidate_store.cpp checkCommon, with a test in tests/unit/test_candidate_store.cpp, per Clarifications (task rows) (partial)

## Phase 7: Convergence (after merging MG-357..361)

- [X] T015 Add CandidateStoreOptions{requireTaskRow} to storeIngestedCandidate/storeStagedCandidate (refuse tasks without a durable row with cand.task and a provenance role other than the row role with cand.provenance) in src/orchestration/candidate_store.cpp, with durableTaskRowsAreRequiredWhenAsked in tests/unit/test_candidate_store.cpp; completes T014 per Clarifications (task rows) (partial)
