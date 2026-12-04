# Tasks: Objective-conflict diagnostic, Chebyshev ranking and unknown policy

**Input**: Design documents from `specs/647-mg-647-objective-conflict-diagnostic-chebyshev-ranking/`
**Prerequisites**: plan.md, spec.md, research.md, data-model.md, contracts/ranking-api.md, quickstart.md

**Tests**: Required (test-first). Named tests: `core.r6_objective_conflict`, `core.r6_chebyshev`, `core.r6_unknown_policy`. Each test task is written and seen failing (build error or FAIL lines) before the implementation task it guards. Existing suites `test_ranking`, `oracle.multiobjective_ranking`, `core.melody_guards`, `test_mcp_evolution` stay green.

## Format: `[ID] [P?] [Story] Description`

## Phase 1: Setup

- [X] T001 [P] Register the three Qt-free check programs in tests/CMakeLists.txt (after the MG-634 preset_aliases block): `mg_test_program(mg_core_tests r6_objective_conflict_check core_standalone/r6_objective_conflict_check.cpp)` / `r6_chebyshev_check` / `r6_unknown_policy_check`, each linked to mg_core, `mg_apply_flags`, `add_test(NAME core.r6_objective_conflict|core.r6_chebyshev|core.r6_unknown_policy COMMAND mg_core_tests <program>)` with PASS_REGULAR_EXPRESSION `<program>: OK`
- [X] T002 [P] Create the shared synthetic pool builders in tests/support/r6_ranking_pools.h (candidate from optional values over the three registered label metrics `pitch.range_semitones`, `rhythm.syncopation`, `texture.polyphony_mean`; identical-order, reversed-order, tie-example, 20-candidate 3+1-unknown pools)

## Phase 2: Foundational (blocks all stories)

- [X] T003 Declare the new API in include/midigenesis/analysis/ranking.h per contracts/ranking-api.md: `policyValue`, `unknownPolicyRule`, `unknownPolicyFromName`, `KendallTau`, `kendallTauB`, `ObjectivePairConflict`, `ObjectiveMissingness`, `ConflictDiagnostic` (and `RankingResult::diagnostic`), `RankerKind`, `rankerName`, `rankerFromName`, `chebyshevScore`, `simplexWeightGrid`, `SelectionOptions` (`sweepSteps` default 4), `SelectedCandidate`, `SelectionReport`, `selectCandidates`, `selectionJson`, `kSelectionSchemaVersion = "mg.selection.v1"` (declarations only; definitions follow per story)

## Phase 3: User Story 1 - Selection reports whether its objectives conflict (P1) MVP

**Goal**: every report carries the conflict diagnostic (tau-b per pair with n, conflicting, reason; first-front size; pool size).
**Independent Test**: `core.r6_objective_conflict`.

- [X] T004 [US1] Write tests/core_standalone/r6_objective_conflict_check.cpp first: US1-AS1 identical order (tau 1, not conflicting, front 1), AS2 reversed (tau -1, conflicting, front 10), AS3 tie example (tau-b = 7/sqrt(90) within 1e-12, n 5), AS4 too_few and constant pairs (tau absent, reason, not conflicting; never 0), AS5 three objectives give 3 pairs in order (0,1),(0,2),(1,2) and the diagnostic is present in `rankingJson` and in `selectionJson` for every ranker; edge cases empty pool (front 0, pairs n 0 too_few) and single objective (0 pairs); observe it failing before T005
- [X] T005 [US1] Implement `kendallTauB` (pairwise-resolved, `too_few` when n < 2, `constant` when either side has no variation, tau-b = (C - D) / sqrt((n0 - n1)(n0 - n2))) and the diagnostic in `rankCandidates` (computed after objective values are resolved and before dominance sorting; `frontSize` = size of front 0, 0 for an empty pool) in src/analysis/ranking.cpp
- [X] T006 [US1] Add the additive `diagnostic` object to `rankingJson` (existing keys unchanged) in src/analysis/ranking.cpp

**Checkpoint**: `core.r6_objective_conflict` passes; `test_ranking` and `oracle.multiobjective_ranking` stay green.

## Phase 4: User Story 2 - One unknown policy for every ranker (P1)

**Goal**: one decision point `policyValue`; missingness per objective and overall; pessimistic applied identically by every ranker.
**Independent Test**: `core.r6_unknown_policy`.

- [X] T007 [US2] Write tests/core_standalone/r6_unknown_policy_check.cpp first: US2-AS1 20-candidate pool, all four rankers report policy `incomparable`, rule starting `exclude`, known 17 and 19, rates 0.15 and 0.05, overall 0.1; AS2 a candidate with one known high value is never scored as 0 (composite = known value, Chebyshev uses only the known objective), unknown objective listed; AS3 resolved values identical across the four rankers; AS4 all-unknown candidate has no score and is last under composite, chebyshev and sweep; AS5 pessimistic named and applied by every ranker (resolved -1 everywhere, composite includes -1); `unknownPolicyFromName` accepts incomparable/exclude/pessimistic and refuses others with `ranking.bad_options`; observe it failing before T008
- [X] T008 [US2] Implement `policyValue`, `unknownPolicyRule`, `unknownPolicyFromName` and the missingness counts ("known + unknown = pool size; rate = unknown / pool size, 0 for empty pool; counts raw unknowns (independent of policy)"; overall = sum unknown / (n x m), 0 when n x m = 0) in src/analysis/ranking.cpp
- [X] T009 [US2] Route `objectiveDominates`, the composite preference score, the diagnostic and (later) Chebyshev/sweep through `policyValue` in src/analysis/ranking.cpp; keep default-policy outputs identical (FR-011)

**Checkpoint**: `core.r6_unknown_policy` passes for the composite and pareto parts; existing suites green.

## Phase 5: User Story 3 - Chebyshev and weight-sweep rankers (P2)

**Goal**: rankers `pareto` (default), `composite`, `chebyshev`, `sweep` selectable by name.
**Independent Test**: `core.r6_chebyshev`.

- [X] T010 [US3] Write tests/core_standalone/r6_chebyshev_check.cpp first: US3-AS1 A/B/C scores 0.4, 0.2, 0.4 and order B, A, C; AS2 weights (3,1) score of A 0.2 and order by score; AS3 3 objectives, 4 steps: 15 vectors each summing to 1, `sweepVectors` 15, strict-best candidate wins 15; AS4 unknown ranker name, all-zero chebyshev weights, sweep steps 0 and a grid over 10000 vectors refused with `ranking.bad_options` and no report; AS5 no ranker named gives exactly the `rankCandidates` order; `simplexWeightGrid` count equals C(steps + m - 1, m - 1) for several (m, steps); `selectionJson` deterministic (two runs byte-identical) and parseable with schema `mg.selection.v1`; observe it failing before T011
- [X] T011 [US3] Implement `rankerName`, `rankerFromName`, `chebyshevScore`, `simplexWeightGrid` and `selectCandidates` (pareto = rankCandidates order; composite: score desc, none last, id; chebyshev: score asc, none last, more resolved first, id; sweep: wins desc, mean rank asc, id; refusals per FR-007..FR-009) in src/analysis/ranking.cpp
- [X] T012 [US3] Implement `selectionJson` (schema, ranker, policy, rule, objectives, diagnostic, sweep_vectors, order) in src/analysis/ranking.cpp

**Checkpoint**: all three named tests pass.

## Phase 6: Polish and cross-cutting

- [X] T013 [P] Document the one unknown policy, the diagnostic and the rankers in a new section of docs/metrics/ranking.md ("Unknown policy, conflict diagnostic and rankers (MG-647)")
- [X] T014 Reconfigure (`cmake --preset windows-msvc`), build windows-msvc-release (below normal, -j 8); test-count check `ctest --preset windows-msvc-release -N -R "^(core\.r6_objective_conflict|core\.r6_chebyshev|core\.r6_unknown_policy)"` gives Total Tests: 3
- [X] T015 Run the named tests with `R6RX='^^(core\.r6_objective_conflict^|core\.r6_chebyshev^|core\.r6_unknown_policy)'` and the existing suites `test_ranking|multiobjective_ranking|melody_guards|mcp_evolution|mcp_evaluation`; core-release build and tests: skipped in the slot (B6, the lead's gate covers)
- [X] T016 Merge main (commit at once), rebuild Release, run the full Release ctest (`-j 8`, below normal), rerun load-related timeouts alone
- [X] T017 Write evidence under .autonomy/evidence/MG-647/ (tests-release.log, full-release.log, evidence.md with command, exit code, log sha256 and revision per step)
- [X] T018 Confirm `grep -c "\- \[ \]" specs/647-mg-647-objective-conflict-diagnostic-chebyshev-ranking/checklists/*.md` prints 0 for every file and send the P9 final report

## Dependencies

- Phase 1 -> Phase 2 -> US1 -> US2 -> US3 -> Polish. US2 depends on US1's diagnostic (missingness lives in it); US3 depends on US2's `policyValue`.
- All code tasks touch src/analysis/ranking.cpp, so they are sequential; T004, T007, T010 (different test files) could be written in parallel but are kept in story order for test-first.

## Parallel examples

- T001 and T002 touch different files and may run together.
- T013 (docs) may run in parallel with T011/T012.

## Implementation strategy

MVP = US1 (diagnostic in every report). Then US2 (one policy), then US3 (new rankers). Commit WIP after each phase.
