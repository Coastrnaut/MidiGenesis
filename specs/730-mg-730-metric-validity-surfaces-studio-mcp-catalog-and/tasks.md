# Tasks: Metric validity surfaces: studio, MCP catalog and GUI tooltip

**Input**: Design documents from `specs/730-mg-730-metric-validity-surfaces-studio-mcp-catalog-and/`
**Prerequisites**: plan.md, spec.md, research.md, data-model.md, contracts/metric-card.md, quickstart.md
**Tests**: requested (test-first): `cli.r6_studio_metric_card`, `mcp.r6_metrics_catalog_validity`, `ux.r6_metric_tooltip`

## Phase 1: Setup

- [X] T001 Create the test folders `tests/cli/studio/metric_card/` and `tests/r6/metric_cards/`

## Phase 2: Foundational (blocks every story)

- [X] T002 Add `std::string metricCardText(const MetricCard&)` ("Validity: <status>. <interpretation>. Construct: <construct>. Evidence: <reference>. Known failure modes: <failure modes>." — fields verbatim, no trimming, no clipping) and `Json metricCardJson(const MetricCard&)` ({construct, evidence_status, reference, known_failure_modes, interpretation, text}) to include/midigenesis/analysis/metric_registry.h and src/analysis/metric_registry.cpp; registryJson() unchanged

## Phase 3: User Story 1 - The card on the command line (P1)

**Goal**: `studio metrics card <id>|--all` and `evidence_status` on `analyze seeds` rows.
**Independent test**: `cli.r6_studio_metric_card`.

- [X] T003 [US1] Write tests/cli/studio/metric_card/r6_studio_metric_card.cmake: for every id of docs/metrics/metric-registry.json run `midigenesis_ws studio metrics card <id> --json`, compare id/family/kind and the five card fields with the export, recompute the card text from the export fields, require 9 relations, `unchecked` ids start `Validity: unchecked.`; `--all` count 118 and identical cards; negatives (no id → 2 studio.usage.metric_id, id + --all → 2, unknown → 5 studio.validation.unknown_metric, no `card`); `analyze seeds --n 1` rows carry the export's evidence_status; a self-test plants an altered field and must be reported; writes `cards_all.json` to WORK
- [X] T004 [US1] Register `cli.r6_studio_metric_card` in tests/cli/CMakeLists.txt (cmake -P, -DWS -DEXPORT -DFIXTURES -DWORK, PASS_REGULAR_EXPRESSION "r6_studio_metric_card: OK", TIMEOUT 600, Qt PATH env)
- [X] T005 [US1] Implement src/cli/studio_metric_cards.cpp: `addMetricCardCommand(Registry&)` with CommandRow "metrics card", exit codes {0,1,2,5}, songOptional, catalog record (closed params {args: one id, id, all}; output schema midigenesis.r6.metric_card.v1 / metric_cards.v1; sideEffect read; baseRevision none; examples exit 0/2/5); declare it in src/cli/studio_core.h and call it from addBuiltinCommands in src/cli/studio_commands.cpp
- [X] T006 [US1] Add the value-less flag `all` (kFlags and params["all"] = true) in src/cli/studio_core.cpp
- [X] T007 [US1] Add `evidence_status` to each metric row of seedVarianceToJson in src/analysis/registry_report.cpp and to the required list of the analyze-seeds output schema in src/cli/studio_analyze_seeds.cpp; regenerate tests/fixtures/r6_registry_report/analyze_seeds_pop_n5.json (UPDATE=1) and the pins manifest (goldens_update CLASS pins)
- [X] T008 [US1] Regenerate docs/lab/reference/cli/command-catalog.md (`r6_studio_catalog_check docs ... --write`)

## Phase 4: User Story 2 - The card in the MCP catalog (P1)

**Goal**: every `metrics.catalog` item carries the required card. **Independent test**: `mcp.r6_metrics_catalog_validity`.

- [X] T009 [P] [US2] Write tests/r6/metric_cards/mcp_catalog_validity_check.cpp: page `metrics.catalog` (limit 25) to the end, each item's card equals metricCardJson of the registry and an independent recomputation of the text, every id once, 118 total, result bytes <= kMaxToolResultBytes for limit 200; the output schema refuses an item without `card` and one with a non-string evidence_status
- [X] T010 [US2] Register `mcp.r6_metrics_catalog_validity` in tests/cli/CMakeLists.txt (mg_core_tests program linking mg_mcp)
- [X] T011 [US2] Add the card to each item and the required `card` schema in src/mcp/inspection_tools.cpp; regenerate the MCP goldens (goldens_update CLASS mcp) and check docs/mcp/tool-catalog.md

## Phase 5: User Story 3 - The card as tooltip (P2)

**Goal**: tooltip first line, accessible description and keyboard status line. **Independent test**: `ux.r6_metric_tooltip`.

- [X] T012 [P] [US3] Write tests/r6/metric_cards/test_metric_tooltip.cpp (QtTest, offscreen): compare two candidates; every row's metric item tooltip first line and Qt::AccessibleDescriptionRole equal metricCardText; Down key moves the current cell and the status line equals the row's card text; unchecked rows start `Validity: unchecked.`; namingDefects empty
- [X] T013 [US3] Register `ux.r6_metric_tooltip` in tests/qt/CMakeLists.txt (mg_studio_tests program, RUN_SERIAL, TIMEOUT 300, QT_QPA_PLATFORM=offscreen)
- [X] T014 [US3] Implement the tooltip, accessible description and currentCellChanged status line in src/gui/compare_metrics_panel.cpp

## Phase 6: Polish

- [X] T015 Build, run the three named tests plus regressions (r6_studio_analyze_seeds, r6_studio_catalog, test_compare_metrics_panel, mcp goldens/interop, core.metric_baseline, r6_seed_variance); count check `ctest -N` = 3; write evidence to .autonomy/evidence/MG-730/

## Dependencies

T002 → all stories. US1, US2, US3 independent after T002 (different files except tests/cli/CMakeLists.txt, edited by T004 and T010 in sequence). MVP: US1.

## Parallel examples

T009 and T012 (test files) in parallel with T003.
