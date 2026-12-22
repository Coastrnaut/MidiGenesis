# Tasks: Owner preference loop: takes bound to order positions and a learned taste model (MG-2601)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/taste-loop.md, quickstart.md
**Tests**: requested (FR-008): one Qt-free check program with an oracle and five planted behaviours.

## Phase 1: Setup

- [ ] T001 Declare the types and functions of contracts/taste-loop.md in include/midigenesis/analysis/taste_loop.h (schemas `mg.listening.bound_rank/1`, `mg.taste.predictions/1`)

## Phase 2: Foundational

- [ ] T002 Parse order positions ("position (int >= 1, unique), run (non-empty string), cell (int >= 0)", schema `mg.factory.order/1`; pref.bind.order) and bindings ({take, position}; pref.bind.take) in src/analysis/listening/taste_loop.cpp

## Phase 3: User Story 1 - bind takes (P1)

- [ ] T003 [US1] bindRanking and boundRankingJson in src/analysis/listening/taste_loop.cpp: match by declared position, refusals pref.bind.take / pref.bind.position, unbound positions, low/high = strength -/+ 1.96 SE (absent when not compared)
- [ ] T004 [US1] Binding fixture and oracle (US1-1..7, bindings listed out of order, MG-632 JSON unchanged without bindings) in tests/core_standalone/taste_loop_check.cpp

## Phase 4: User Story 2 - taste model (P1)

- [ ] T005 [US2] learnTaste in src/analysis/listening/taste_loop.cpp: standardize ("spreads (> 0)"), ridge penalty 1.0 with unpenalized intercept, residual spread with the perfect-fit fallback, refusals pref.taste.features / pref.taste.insufficient ("takes used >= features + 2", fit sufficient)
- [ ] T006 [US2] predictTaste, tastePredictionsJson and tastePredictionsText in src/analysis/listening/taste_loop.cpp: interval pred +/- 1.96 sqrt(s^2 + x'Cx), sorted by strength desc then id, provenance label, owner_listening false
- [ ] T007 [US2] Planted-taste fixture (synthetic-test sheet, two features), Spearman >= 0.8 and coverage >= 70% oracle, refusal fixtures in tests/core_standalone/taste_loop_check.cpp

## Phase 5: User Story 3 - uncertainty (P2)

- [ ] T008 [US3] Interval oracle (low <= value <= high, low < high; not compared has none) over bound rankings and predictions in tests/core_standalone/taste_loop_check.cpp

## Phase 6: User Story 4 - planted behaviours (P1)

- [ ] T009 [US4] Planted by_list_order, reused_position, ignores_features, sign_flipped, zero_width judged by the same oracles in tests/core_standalone/taste_loop_check.cpp

## Phase 7: Polish

- [ ] T010 Register `orchestration.taste_loop` in tests/core/CMakeLists.txt, add the sorted row to tests/governance/gate_core_step/core-step-dropped-tests.tsv, re-run the configure preset
- [ ] T011 Build mg_core_tests and mg_repo_check, regenerate tests/resources/generated/reference/interfaces/interface-index.json, run `^(orchestration\.taste_loop|governance\.(interface_index|r6_test_honesty))$`

## Dependencies

T001 -> T002 -> T003 -> T005 -> T006; tests T004, T007-T009 share one file (sequential); T010 -> T011.

## Implementation strategy

MVP = US1 + US2; US3 and US4 guard the data the chooser will show and the oracles.
