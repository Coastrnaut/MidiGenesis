# Tasks: Factory judge hold rules and rule sets (MG-3670)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/factory-cli.md

## Phase 1: Foundational

- [x] T001 Add `RuleSet` (judge-400, judge-strict), `ChartFindings` (error and warning texts) and facts to include/midigenesis/analysis/factory_judge.h; `ruleSetFromName`, `ruleSetName`

## Phase 2: User Story 1 - judge under a named rule set (P1)

- [x] T002 [US1] Guards `factory.judge.unreadable` and `factory.judge.warnings` per FR-002, rule id `<set>/<code>` on every guard, `rule_set` and constants over the set in src/analysis/factory_judge.cpp
- [x] T003 [US1] `PostOptions::rules`; under judge-400 compile charts with 1-4 errors, record `rule_set` and `built_with_errors` in src/orchestration/factory_post.cpp
- [x] T004 [US1] `--rules judge-400|judge-strict` (unknown: factory.usage) in src/cli/factory_post_cli.cpp
- [x] T005 [US1] CLI test: a funk reply with two planted unreadable lines is held under judge-strict and not held for unreadable under judge-400 in tests/cli/factory_post.cmake

## Phase 3: User Story 2 - planted rules (P1)

- [x] T006 [US2] Unit case `rulesets` (unreadable 0/2/5 errors under both sets, warnings remark, constants hash differs) in tests/analysis/factory_judge_check.cpp and tests/analysis/CMakeLists.txt

## Phase 4: User Story 3 - facts (P2)

- [x] T007 [US3] Facts (bars, seconds, lanes used, own, doubles, roles, industrial tuning) in judgementJson in src/analysis/factory_judge.cpp
- [x] T008 [US3] Unit case `facts` (tuning 33-40 and none, double and empty roles) in tests/analysis/factory_judge_check.cpp

## Phase 5: Polish

- [x] T009 Document `--rules` in docs/cli/README.md
- [x] T010 Build Release and run `^analysis\.factory_judge|^cli\.factory_post$|^cli\.chart|^mcp\.chart_cli_parity$`

## Dependencies

T001 -> T002 -> (T003 -> T004 -> T005), T006; T007 -> T008; T009-T010 last.
