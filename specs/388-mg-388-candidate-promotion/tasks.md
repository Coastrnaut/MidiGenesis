# Tasks: MG-388 Candidate promotion

**Input**: [spec.md](spec.md), [plan.md](plan.md), [data-model.md](data-model.md), [contracts/candidate-promotion.md](contracts/candidate-promotion.md)
**Tests**: required (test-first; red-phase log in .autonomy/evidence/MG-388/red-phase.log)

## Phase 1: Foundational (tests first)

- [ ] T001 Declare PromotionRequest/PromotionResult and WorkspaceService::promoteCandidate in include/midigenesis/workspace/service.h; declare CandidateVersion, listCandidateVersions, StagedPromotion, stagePromotion, commitPromotion in include/midigenesis/workspace/candidate_promotion.h; DocumentBridge::promote in include/midigenesis/workspace/document_bridge.h
- [ ] T002 Write tests/core_standalone/workspace_candidate_promotion_check.cpp (fixture: main v1..v3, agent `bass` candidate via saveCandidate with provider local-qwen/qwen3, a lock on a main note, world capture) and register `core.workspace_candidate_promotion_standalone` in tests/workspace_alternatives.cmake
- [ ] T003 Stub implementations returning ws.promote.candidate; build and record the failing run in .autonomy/evidence/MG-388/

## Phase 2: User Story 1 - named alternative (P1)

- [ ] T004 [US1] Implement promoteCandidate in src/workspace/service.cpp: one transaction; checks (person, read-only, revision exists, author agent:*, hash equals, content verifies, optional record blob of kind candidate whose candidateRevision and candidateHash match, alternativeName "1..128 bytes, unique ignoring ASCII case", versionName MG-380 rules, rationale <= 2000 bytes); writes branch, branch.created, optional version.named, promote decision, candidate.promoted
- [ ] T005 [US1] Checks: alternative head = candidate (same version and hash), name and decision present, world unchanged for every other branch, no new blob, graph clean; reopen-equivalent re-open of the service on the same store keeps everything

## Phase 3: User Story 2 - staged patch (P1)

- [ ] T006 [US2] Implement listCandidateVersions, stagePromotion (candidate checks reading only, then stageMerge) and commitPromotion in src/workspace/candidate_promotion.cpp; DocumentBridge::promote in src/workspace/document_bridge.cpp (kind merge, candidate second parent, decision promote with the candidate hash in the rationale, origin guard)
- [ ] T007 [US2] Checks: staging writes nothing (world equal); accept adds one version with parents [old head, candidate] and a promote decision; candidate hash unchanged; stale target refused; locked conflict refused; already-contained candidate refused (ws.merge.nothing)

## Phase 4: User Story 3 - refusals (P2)

- [ ] T008 [US3] Checks with world unchanged after each: person's own version, wrong hash, unknown revision, record mismatch, duplicate branch name (case variant), duplicate version name, agent caller, read-only store

## Phase 5: Studio and docs

- [ ] T009 StudioDocument::candidateVersions/promoteCandidate/stagePromotion/acceptPromotion in src/gui/document.{h,cpp}; Edit > Promote candidate... (Alt+E, P) in src/gui/mainwindow.{h,cpp} with list, mode choice, names or staged summary and confirmation
- [ ] T010 tests/gui/test_studio_promotion.cpp (real SQLite workspace: promote to alternative and stage+accept; reopen; window command) marked RUN_SERIAL in tests/CMakeLists.txt
- [ ] T011 [P] Edit-path rows (promotion to alternative; accepted staged patch) in docs/round3/architecture/edit-paths.md
- [ ] T012 [P] Source S801, docs/round3/research/mg-388-candidate-promotion.md, research-review row; keyboard.md, capability map, UX inventory
- [ ] T013 Release build, targeted ctest, Qt-free core build and core ctest; evidence README

## Dependencies

T001-T003 -> US1 -> US2 -> US3 -> Studio -> docs/verification. T011/T012 parallel.

## Optional real validation

Owner walkthrough of promotion in the studio (not required, not claimed).
