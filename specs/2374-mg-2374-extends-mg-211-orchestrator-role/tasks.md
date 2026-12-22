# Tasks: Orchestrator voiced-pair texture and ranking check (MG-2374)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/orchestrator-texture.md, quickstart.md
**Tests**: requested (FR-008): one Qt-free check program with an oracle and four planted behaviours.

## Phase 1: Setup

- [ ] T001 Add `kVoicedPairTexture`, `OrcRequest::texture` ("" = old route or "voiced_pair") and `isVoicedPair` to include/midigenesis/orchestration/orchestrator.h

## Phase 2: Foundational

- [ ] T002 Implement `isVoicedPair` ("every group has exactly 2 notes with |difference| in 3..12; at every group's tick at most 2 notes sound") in src/orchestration/orchestrator.cpp

## Phase 3: User Story 1 - voiced-pair request (P1)

- [ ] T003 [US1] In `proposeOrchestration` (src/orchestration/orchestrator.cpp): refuse an unknown style and a one-voice instrument (orch.orc.bad_request), use max(4 x candidates, 2 x strategies) attempts with a style, drop non-pairs with "<tag>: not a voiced pair (texture voiced_pair)", add ", voiced pair" to the rationale
- [ ] T004 [US1] Fixture and oracle for US1-1..7 (kept candidates are pairs; dropped reason; engine and notes after applying a candidate; refusals) in tests/core_standalone/orchestrator_texture_check.cpp

## Phase 4: User Story 2 - old route (P1)

- [ ] T005 [US2] Empty-style proposal compared field by field with the passed behaviour (texture ignored path equals the default request) in tests/core_standalone/orchestrator_texture_check.cpp

## Phase 5: User Story 3 - ranking asserted (P1)

- [ ] T006 [US3] Ranking oracle recomputing median, separation, centrality and score from candidate notes and checking descending order in tests/core_standalone/orchestrator_texture_check.cpp

## Phase 6: User Story 4 - planted behaviours (P1)

- [ ] T007 [US4] Planted texture_ignored, three_note_pairs, ranking_ascending, separation_only judged by the same oracles, in tests/core_standalone/orchestrator_texture_check.cpp

## Phase 7: Polish

- [ ] T008 Register `orchestration.orchestrator_texture` in tests/core/CMakeLists.txt and add the sorted row in tests/governance/gate_core_step/core-step-dropped-tests.tsv
- [ ] T009 Build mg_core_tests and the MG-211 unit test target; run `^orchestration\.orchestrator_texture$`, the MG-211 unit test and `^governance\.(interface_index|r6_test_honesty)$`

## Dependencies

T001 -> T002 -> T003; T004-T007 share one file (sequential); T008 -> T009.

## Implementation strategy

MVP = US1 + US3 (both ACs); US2 and US4 guard the old route and the oracle.
