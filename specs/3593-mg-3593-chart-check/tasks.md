# Tasks: chart_check (MG-3593, design v2 F1)

**Input**: spec.md, plan.md in this folder. Tests: tests/mgl/chart_check_check.cpp (core.chart_check, mcp.chart_check).

## Phase 1: Core (US1)

- [x] T001 [US1] Add code, severity and phase to `chart::Diagnostic` (include/midigenesis/mgl/chart.h) and the classifier table in src/mgl/chart_codes.cpp; call it from the reader's and the expansion's say()/remark() (FR-001)
- [x] T002 [US1] `checkChart`, `CheckOptions`, `LaneManifest` hook and `checkJson` in include/midigenesis/mgl/chart_check.h and src/mgl/chart_check.cpp (FR-002, FR-003, FR-004)

## Phase 2: Surfaces (US1)

- [x] T003 [US1] MCP `chart.check` read-only tool in src/mcp/tools/mgl_tools.cpp; regenerate the MCP tools/list golden through cmake/goldens_update.cmake class mcp in the same commit (FR-005)
- [x] T004 [US1] `studio chart check <file> --dialect` in src/cli/studio/studio_chart.cpp returning `checkJson` (FR-006, FR-008)

## Phase 3: Corpus (US2)

- [x] T005 [US2] Corpus check rows and totals (raw reply and effective source apart; per dialect, all, raw_from=source, industrial 001-014) and `studio chart check-corpus` (FR-007, FR-008)

## Phase 4: Tests (US3)

- [x] T006 [US3] tests/mgl/chart_check_check.cpp: fixture codes, 20 planted pairs by fixed seed (10 per dialect), controls, three funk variants, lane hook with a synthetic manifest, MCP equals core JSON; register core.chart_check and mcp.chart_check (SC-001, SC-002)
- [ ] T007 Build and run core.chart_check, mcp.chart_check, the chart parity tests and the touched MCP/studio suites through the token wrapper (SC-004)

## Phase 5: Free run

- [x] T008 Run the check over the 400 corpus manifests and the planted pairs on the corpus; summary table under C:/GIT/MidiGenesis-tmp/f1-corpus/ (SC-003)
