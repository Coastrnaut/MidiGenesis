# Tasks: MG-3538

## Phase 1: Brief, request and check (US1, US3)

- [x] T001 [US1] Write `tests/mgl/song_layers_check.cpp` (FR-001 to FR-005, FR-007, FR-008, SC-001 to SC-003)
- [x] T002 [US1] Add `layers` to brief and draft (`src/composer/brief.cpp`, `src/orchestration/plan_editing.cpp`)
- [x] T003 [US1] Add `song_layers.{h,cpp}`, the text in `src/orchestration/prompt_kit.cpp` and its hash in `tests/core_standalone/prompt_kit_check.cpp`
- [x] T004 [US1] Use them in `src/orchestration/llm_song_plan.cpp` and `src/orchestration/plan_report.cpp`
- [x] T005 [US3] Add the advisories

## Phase 2: Reach and limits (US2)

- [x] T006 [US2] `--layers` in `src/cli/studio/studio_song.cpp`; refresh the command catalog page
- [x] T007 [US2] Argument `layers` in `src/mcp/resources.cpp`; protocol page, recorded prompt list, `tests/unit/test_mcp_resources.cpp`
- [x] T008 [US2] Brief tab and AI start step with limits and cost; capability map; `tests/gui/test_ai_song_flow.cpp`

## Phase 2b: Tuning and further limits (US4)

- [x] T011 [US4] Add `low_tuning.{h,cpp}`; use it in lint, compile, range gate, brief, draft, prompt, command, MCP and Brief tab (FR-011)
- [x] T012 Raise the two limits and count groups for variants (FR-012); adapt `tests/unit/test_structured.cpp` and `tests/core_standalone/variant_jobs_check.cpp`

## Phase 3: Finish

- [x] T009 Register the test and its audit row; compile by targets
- [x] T010 Run the tests of quickstart.md. Run deferred to the final test run. _[ran: ai.song_layers, core.prompt_kit, test_ai_song_flow, test_brief_panel, test_mcp_resources Passed in gate 4 (MG-1000 run 20261215T024320Z, f9c3f0e7d) and gate 6 (MG-1000 run 20261215T072418Z, 9deed70b4) test-product.log; ticked by the ledger helper after checking both logs]_

T002 and T003 before T004; Phase 1 before Phase 2. MVP: Phase 1 with T006.

## Phase 4: Convergence (2026-12-12)

The code was compared with spec.md, plan.md and the contract. Found and done:

- [x] T013 The Plan editor has no field for layers and tuning; the approval takes them from the proposal, so that they are not lost.
- [x] T014 Field counts in `tests/fixtures/pins-manifest.json` and the recorded MCP prompt list follow the two new texts and arguments.

Left open on purpose: the recorded run client keeps its own limits.

## Phase 5: Second read (2026-12-12)

- [x] T015 More than 15 melodic layers: the line `CHANNELS REPEAT` (MG-3546) is asked for and accepted
- [x] T016 The mock connection allows the answer tokens of 32 layers; cases with 9 and 32 layers in `tests/cli/studio/song/song_cli_check.cpp`
- [x] T017 One range for each tuning, the repair hint, "regenerate these bars", PROGRAM together with a tuning
- [x] T018 Cases: a cut answer with layers, a low tuned song through plan, compile, gate and one edit, more than 8 tracks without a group
- The remaining places that use an instrument range are MG-3547.
