# Tasks: Metric documentation cards (MG-733)

**Input**: spec.md, plan.md, data-model.md, contracts/metric-cards.md
**Tests**: requested (named tests core.r6_metric_cards, cli.r6_metric_cards_results), written first.

## Phase 1: Setup

- [ ] T001 Planted result files in tests/r6/metric_cards/results/ (cited.json, second.json, no_entry_hash.json, bad_verdict.json, unknown_metric.json, second_source.json, not_json.json; the repeated-metric, interval, `untested`-in-file and partner refusals are planted inline in core.r6_metric_cards) per contracts/metric-cards.md ("entry_hash 64 lowercase hex, required"); pins classes for the new files

## Phase 2: Foundational

- [ ] T002 Core API in include/midigenesis/analysis/metric_cards.h: CardResultInput {path, bytes}, CardResults, parseCardResults, metricCardFullJson, metricCardMarkdown, metricCardsIndexMarkdown, qualityReadings, kMetricCardResultsSchema

## Phase 3: US1 One complete card per metric (P1)

- [ ] T003 [US1] Test first: tests/r6/metric_cards/metric_cards_check.cpp (core.r6_metric_cards): one card per registered metric, definition fields, validity record, 9 relations, every result field `untested` without results, no quality reading (plus a planted "better" reported and the registry negation allowed), byte-identical twice; registered in tests/core/CMakeLists.txt
- [ ] T004 [US1] Implement definition and untested result fields and the quality scan in src/analysis/metric_cards.cpp
- [ ] T005 [US1] `studio metrics card` prints the full card (src/cli/studio_metric_cards.cpp), catalog output schema updated

## Phase 4: US2 A verdict changes only with a cited result (P1)

- [ ] T006 [US2] Test first: tests/cli/studio/metric_card/r6_metric_cards_results.cmake (cli.r6_metric_cards_results) through midigenesis_ws from WORKING_DIRECTORY = a work copy: cited fields (file, sha256, entry hash), other metrics untested, refusals exit 5 with no card, unreadable exit 3, absolute path exit 2, byte-identical runs; registered in tests/cli/CMakeLists.txt
- [ ] T007 [US2] Implement parseCardResults validation and merge (src/analysis/metric_cards.cpp): verdict words "holds/fails" and "supported/not_supported/undetermined", interval lo <= hi, partners registered and not self, rho in [-1, 1], one source per field
- [ ] T008 [US2] `--results` option: src/cli/studio_core.cpp passes `results` and `markdown`; src/cli/studio_metric_cards.cpp reads files, path checks, codes studio.usage.results / studio.io.results / studio.validation.results

## Phase 5: US3 Reader-facing pages (P2)

- [ ] T009 [US3] Markdown page and index (src/analysis/metric_cards.cpp); `--markdown <folder>` with `--overwrite` (exit 3 missing folder, 7 existing page and nothing written, 2 without --all) in src/cli/studio_metric_cards.cpp; covered in T006's script
- [ ] T010 [US3] Generate committed pages docs/lab/engineering/rounds/round6/metric-cards/ (`mg_core_tests r6_metric_cards_check --write <repo root>`); core.r6_metric_cards compares them

## Phase 6: Polish

- [ ] T011 Honesty reasons for metric_cards_check.cpp and r6_metric_cards_results.cmake in tests/r6/end_user_paths/honesty-reasons.json; regenerate docs/lab/reference/cli/command-catalog.md, the studio action audit and count markers; MCP catalog if changed
- [ ] T012 Count check `ctest -N -R "^(core\.r6_metric_cards|cli\.r6_metric_cards_results)$"` = 2; run both plus cli.r6_studio_metric_card, governance.* and docs.*
- [ ] T013 Evidence under .autonomy/evidence/MG-733/ (command, exit code, log sha256, revision); checklists 0 unchecked

## Dependencies

T001, T002 -> US1 (T003-T005) -> US2 (T006-T008) -> US3 (T009-T010) -> T011-T013. T001 and T003 can run in parallel.
MVP: US1.
