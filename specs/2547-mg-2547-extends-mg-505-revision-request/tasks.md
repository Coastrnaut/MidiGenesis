# Tasks: MG-2547 Keep the model credit when a candidate is promoted by merge

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/promotion-credit.md, quickstart.md
**Tests**: required. Qt-free, in-memory, no provider call (labels are given by the test).

Feature regex: `^backlog\.r8_274\.ac01$`
Regression regex: `^core\.workspace_candidate_promotion_standalone$|^core\.workspace_revision_metadata_standalone$|^backlog\.mg_3048\.`
Planted: `planted-passed-promotion`.

## Phase 1: Foundational

- [X] T001 (built at 9e3de6746d, logs/g7-build7.log rc 0) In include/midigenesis/workspace/document_bridge.h:82 add the last parameter `const std::optional<ProviderRef>& provider = std::nullopt` to `promote` and say in its comment that the promoted version keeps the candidate's provider label (MG-2547); in src/workspace/document_bridge.cpp:210 set `req.provider = provider`
- [X] T002 (built, g7-build7.log; refusal case passes in backlog.r8_274.ac01, g7-final-2.log) In src/workspace/service.cpp:558-561 allow `req.provider` also when `req.kind == ChangeKind::Merge && req.decision && req.decision->kind == DecisionKind::Promote`; keep the message and code `ws.service.provider` for every other kind; `validateProviderRef` still runs (labels only, no key-like text)

## Phase 2: User Story 1 - a promoted candidate still says which model wrote it (P1)

- [X] T003 [US1] (built, g7-build7.log; credit kept in backlog.r8_274.ac01, g7-final-2.log) In src/workspace/candidate_promotion.cpp:71 pass `staged.provider` as the new argument of `person.promote(...)`; update the file comment in include/midigenesis/workspace/candidate_promotion.h (line 6) to say the commit keeps the candidate's provider label
- [X] T004 [US1] (backlog.r8_274.ac01 passed, g7-final-2.log; the candidate hash is read from the promote decision, 0fa0657fbb) Write tests/core_standalone/promotion_credit_check.cpp: a `MemoryWorkspaceStore` song; an agent candidate version on branch `cand` committed as `Actor::agent("melody_specialist")` with `ChangeKind::AgentPatch` and `provider = {"local.test", "test-model-1"}`; `stagePromotion(svc, "main", cand, hash)` then `commitPromotion(bridge, staged, "take it")`; require `revisionMetadata(promoted).provider == ProviderRef{"local.test","test-model-1"}`, author the person, operation merge, `parents == {old main head, cand}`, decision promote; `phraseLineage` over the changed bars has a step for the promoted revision whose `model == "test-model-1"`; `svc.verifyGraph(true)` reports no findings
  (the F6-9 commit-record cross-check at service.cpp:1132-1140 reads the new label without a `ws.graph.commit_record`
  finding)
- [X] T005 [US1] (backlog.r8_274.ac01 passed, g7-final-2.log) In the same file: a second candidate committed without a provider gives a promoted version with `!provider` (FR-003); a direct `ChangeRequest` of kind merge with a provider and a `DecisionKind::Merge` decision is refused with `ws.service.provider` and stores nothing (FR-002a)
- [X] T006 [US1] (backlog.r8_274.ac01 passed with the in-test plant, g7-final-2.log) Planted `planted-passed-promotion` in the same file: on a fresh copy of the song, call `bridge.promote(...)` without the provider (the passed route); the same credit check function must report the missing model; print `promotion_credit_check: OK` at the end
- [X] T007 [US1] (registered; ctest ran it as #4539, g7-final-2.log) Register in tests/workspace_alternatives.cmake after the MG-388 block (line 77-81): `mg_test_program(mg_core_tests promotion_credit_check core_standalone/promotion_credit_check.cpp)`, link mg_core, `mg_apply_flags`, `add_test(NAME backlog.r8_274.ac01 COMMAND mg_core_tests promotion_credit_check)`, PASS_REGULAR_EXPRESSION "promotion_credit_check: OK", TIMEOUT 300

## Phase 3: Polish

- [X] T008 (feature test passed, g7-final-2.log; core.workspace_candidate_promotion_standalone, core.workspace_revision_metadata_standalone and the four backlog.mg_3048 tests passed, g7-regress.log; the passed-promotion plant turned the feature test red, g7-plants.tsv) Run the feature and regression regexes through the test pool (quickstart.md); the interface index needs no regeneration (no new schema literal)

## Dependencies

T001 -> T002 -> T003 -> T004 -> T005 -> T006 -> T007 -> T008.

## Parallel

T004 can be drafted beside T001-T003 (different file).

## Strategy

About 1.5 h, one story, no split. Old promote versions are never rewritten (FR-005): the change is write-side only.
