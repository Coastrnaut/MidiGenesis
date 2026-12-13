# Tasks: MG-3538

## Phase 1: Brief, request and check (US1, US3)

- [ ] T001 [US1] Write `tests/mgl/song_layers_check.cpp` (FR-001 to FR-005, FR-007, FR-008, SC-001 to SC-003)
- [ ] T002 [US1] Add `layers` to brief and draft (`src/composer/brief.cpp`, `src/orchestration/plan_editing.cpp`)
- [ ] T003 [US1] Add `song_layers.{h,cpp}`, the text in `src/orchestration/prompt_kit.cpp` and its hash in `tests/core_standalone/prompt_kit_check.cpp`
- [ ] T004 [US1] Use them in `src/orchestration/llm_song_plan.cpp` and `src/orchestration/plan_report.cpp`
- [ ] T005 [US3] Add the advisories

## Phase 2: Reach and limits (US2)

- [ ] T006 [US2] `--layers` in `src/cli/studio/studio_song.cpp`; refresh the command catalog page
- [ ] T007 [US2] Argument `layers` in `src/mcp/resources.cpp`; protocol page, recorded prompt list, `tests/unit/test_mcp_resources.cpp`
- [ ] T008 [US2] Brief tab and AI start step with limits and cost; capability map; `tests/gui/test_ai_song_flow.cpp`

## Phase 2b: Tuning and further limits (US4)

- [ ] T011 [US4] Add `low_tuning.{h,cpp}`; use it in lint, compile, range gate, brief, draft, prompt, command, MCP and Brief tab (FR-011)
- [ ] T012 Raise the two limits and count groups for variants (FR-012); adapt `tests/unit/test_structured.cpp` and `tests/core_standalone/variant_jobs_check.cpp`

## Phase 3: Finish

- [ ] T009 Register the test and its audit row; compile by targets
- [ ] T010 Run the tests of quickstart.md. Run deferred to the final test run.

T002 and T003 before T004; Phase 1 before Phase 2. MVP: Phase 1 with T006.
