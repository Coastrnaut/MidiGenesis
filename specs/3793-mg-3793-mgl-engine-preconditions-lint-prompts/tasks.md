# Tasks: Engine compile preconditions in plan lint and planner prompts (MG-3793)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/engine-preconditions.md

## Phase 1: Setup

- [x] T001 Read `checkPlan`/`runEngineStage` (src/mgl/), `gen::fallbackHint`, `CompileResult::familyCounts.fallbacks` and the MCP `mgl.lint` handler (src/mcp/tools/mgl_tools.cpp) to fix the exact fields used

## Phase 2: Foundational

- [x] T002 Add `bool engineCells = false;` to `mgl::LintOptions` in include/midigenesis/mgl/lint.h with a comment (MG-3793, opt-in, compiles once)
- [x] T003 Register the code `lint.engine.precondition` wherever lint codes must be listed (diagnostic registry/census), found by grep for `lint.register.engine_minimum`: a registry row in src/mgl/diagnostic_registry.cpp with an unreachable note (the census lints with default options); regenerate resources/mgl/diagnostics.json with `mg_core_tests r6_mgl_diag_registry_fresh ROOT --write` and update its digest in resources/MANIFEST.json

## Phase 3: User Story 1 - every failing engine cell (P1)

**Independent test**: `core.mgl_lint_engine_preconditions`

- [x] T004 [US1] Implement the rule in src/mgl/lint.cpp: when `engineCells` and `previewCompile` passes within limits, compile once (seed 1, engineFallback true) and add one error per fallback entry (track, section, engine, refusal code and message, `gen::fallbackHint` hint); skip track+engine pairs already `lint.register.engine_minimum`; append the rule to `rulesRun` only when reported (FR-001, FR-002, FR-003, FR-005, FR-010)
- [x] T005 [US1] Set `engineCells` in the CLI `mgl validate --lint` path in src/cli/mgl_cli.cpp (FR-004)
- [x] T006 [US1] Set `engineCells` in MCP `mgl.lint` keeping MG-1258's engine-stage errors unchanged (and pair engine_failed with the rule in the CLI text output), in src/mcp/tools/mgl_tools.cpp (FR-004, FR-006)
- [x] T007 [US1] Write tests/mgl/lint_engine_preconditions_check.cpp: planted plan with a 5-bar-minimum piano engine in a 2-bar and an 8-bar section plus a second refusing cell in another track; default options report no new finding (and no compile); with engineCells both cells are reported with track and section and the 8-bar section is not; a narrow bass register yields `lint.register.engine_minimum` and no duplicate; the MCP `mgl.lint` result carries both findings next to MG-1258's one engine-stage error; a clean plan's report equals the default report (SC-001, SC-002); time the pilot-size lint (SC-005)
- [x] T008 [US1] Register `core.mgl_lint_engine_preconditions` in tests/mgl/CMakeLists.txt (mg_core + mg_mcp, TIMEOUT 300), plus `cli.mgl_lint_engine_cells` (`midigenesis mgl validate tests/fixtures/mgl/engine_cells/planted.mgl --lint`, FR-004) with its fixture and a dropped-list row

## Phase 4: User Story 2 - planners told ranges and minimums (P2)

**Independent test**: `ai.prompt_kit_ranges`

- [x] T009 [US2] Add catalogue entry `plan.ranges` v1 and `planRangesText()` in src/orchestration/prompt_kit.cpp and include/midigenesis/orchestration/prompt_kit.h (FR-007, FR-011)
- [x] T010 [US2] Add `bool ranges = false;` to `PlanPromptOptions` and append the block after the lessons block for versions 2 and 3 in src/orchestration/llm_song_plan.cpp and its header (FR-008)
- [x] T011 [US2] Add the `plan.ranges` v1 pin row in tests/core_standalone/prompt_kit_check.cpp (FR-009, SC-003)
- [x] T012 [US2] Write tests/mgl/prompt_kit_ranges_check.cpp: option off and v1 byte-identical to default; option on (v2, v3) system text ends with the block, user turns equal; repair request likewise; every engine line equals `measureCatalogLimits`; every pitched role listed (SC-003, SC-004)
- [x] T013 [US2] Register `ai.prompt_kit_ranges` in tests/mgl/CMakeLists.txt; add a dropped-list row if the core filter drops `ai.*`

## Phase 5: Polish

- [x] T014 Reconfigure, build `mg_core_tests midigenesis` through the token, run the targeted tests including the fix-it goldens, `core.prompt_kit`, `core.mgl_validate_engine_preconditions`, `unit.mcp_*` lint tests and governance interface_index/r6_test_honesty
- [x] T015 Commit; run `/speckit-converge`

## Dependencies

T001 → T002/T003 → US1 (T004 → T005, T006 → T007 → T008); US2 (T009 → T010 → T011, T012 → T013) independent of US1; T014 after both.

## Phase 6: Convergence

- [ ] T016 Give planners the block through the real request path (lead decision, spec.md Clarifications): plan prompt version 4 in include/midigenesis/orchestration/llm_song_plan.h, src/orchestration/llm_song_plan.cpp and src/orchestration/prompt_kit.cpp replaces the test-only `ranges` option of T010 per FR-008 (partial)
- [x] T017 Assert SC-005 on a pilot-size plan (8 sections, 9 tracks) in tests/mgl/lint_engine_preconditions_check.cpp per SC-005 (partial)
- [ ] T018 Add `--plan-prompt N` to `studio song create` in src/cli/studio/studio_song.cpp and docs/cli/README.md, and regenerate the command catalog per FR-012 (missing)
- [ ] T019 Pin composed version 4 and the lint-clean reference in tests/core_standalone/songwriter_guide_check.cpp and include/midigenesis/mgl/examples.h; show versions 1 to 3 without the block in tests/mgl/prompt_kit_ranges_check.cpp per FR-009, SC-003 (missing)
- [ ] T020 Write tests/cli/studio/song/plan_prompt_check.cpp and register `core.studio_song_plan_prompt` in tests/core/CMakeLists.txt: recorded digest with 4, 2 and no option; refusals save and send nothing per US2/AC1, US2/AC5 (missing)
