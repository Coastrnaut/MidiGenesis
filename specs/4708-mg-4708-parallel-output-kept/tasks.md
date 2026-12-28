# Tasks: Every paid parallel-role answer is kept, and budgets count the worst case (MG-4708)

**Input**: `specs/4708-mg-4708-parallel-output-kept/` (spec.md, plan.md, research.md, data-model.md,
contracts/batch-report.md, quickstart.md)

**Tests**: requested by the spec (every FR has a planted-fault test). Targets: `core.parallel_roles_standalone`
(tests/core_standalone/parallel_roles_check.cpp), `core.full_song_standalone` (tests/core_standalone/full_song_check.cpp),
`core.concurrent_realisation` (tests/workspace/concurrent_realisation/concurrent_realisation_check.cpp),
`core.provider_budget_standalone` (tests/core_standalone/provider_budget_check.cpp).

## Phase 1: Setup

- [X] T001 Merge the current integration tip into the feature branch; run the four tests above as the baseline

## (Moved to MG-4723, lead 2026-12-25: T002-T013 now live in specs/4723-mg-4723-parallel-output-kept-and-budget/tasks.md; the copies that stood here were the same word for word and were taken out on 2026-12-28; MG-4723 is where they are worked)

## Phase 5: Planted faults and polish

- [ ] T014 Targeted tests per cycle-time rule 2: the four tests above, `ctest -R "^core\.(parallel|full_song|concurrent|provider_budget|batch_campaign)"`, and `ctest --preset agent-ninja-product` because tests/ changed — Lead 2026-12-25: the agent skips `agent-ninja-product`; the joiner's check and the batch gate run the product guards. The box stays open until the gate log exists.
- [ ] T015 Part user-path test: a full-song run with a fake provider whose second window answer is valid but does not apply on the merged draft; read the stage report text, then kill after the stage and restart: the kept candidate is listed and nothing is sent again

## Dependencies

T021 → (T022, T023, T026, T030) → T024 → T025. T014 comes with the gate. T015 belongs to the part that MG-4723 builds.

## Phase 8: User Story 3 - The paid answer of a tool turn whose record fails is kept (MG-4708's one part)

- [ ] T021 [US3] Cases in tests/core_standalone/role_loop_resume_check.cpp (MG-4708 block): first write fails and second works (answer used, 1 send, one answered record); first write stored though reported failed (read back, one answered record); both fail (toolloop.record, answer and tokens kept, 1 send, none stored)
- [ ] T022 [US3] In src/workspace/durable_tool_loop.cpp `afterResponse`: read back (`answeredOnRecord`) and write once more; the crash seam is not retried
- [ ] T023 [US3] In src/ai/provider/toolloop.cpp and include/midigenesis/ai/toolloop.h: keep the answer in `ToolLoopResult::unrecordedAnswer` and count its usage when the journal refuses it
- [ ] T024 Plants (C:/GIT/MidiGenesis-tmp/spec-handover/mg-4708/plant-tool-turn.md): no second write → scenario 1 red; no read-back → scenario 2 red; use not counted → scenario 3 red; each restored green
- [ ] T025 Targeted tests: `ctest -R "core\.role_tool_loop_resume|core\.resume_routing|core\.run_trace"` and the studio resume suites (test_composer_resume_run, test_mg4735_one_count, test_run_controls_stop_sends)

- [ ] T026 FR-007 read-back: a failed read writes nothing (src/workspace/durable_tool_loop.cpp); case StoredThenReadsFail in core.role_tool_loop_resume
- [ ] T027 Title, scope, FR-007 and SC-005 say what is built (again 2026-12-28, ruling 497); checklists/tool-turn.md for the judge
- Moved to MG-5292 (ruling 497, 2026-12-28), was T028: Show the lost answer: DurableRoleLoopConfig::onLostAnswer (src/orchestration/durable_role_loops.cpp), ComposerSessionService::lostAnswerText and the panel's box with Copy and Save to file (src/gui/composer_session.cpp, as MG-4448's saveAnswerToFile); case "4708 shown" in core.role_tool_loop_resume; window case TestComposerSession::lostAnswerShownWithSave; plant: no hand-off -> red
- [ ] T029 T002-T013 moved to specs/4723-mg-4723-parallel-output-kept-and-budget/tasks.md (2026-12-26, file present; a move, no build evidence claimed)
- [ ] T030 When the store can't be read after a lost record either, `runDurableToolLoop` still gives the paid answer back with toolloop.record instead of only the store's error (src/workspace/durable_tool_loop.cpp); case StoredThenReadsFail in core.role_tool_loop_resume

## How to go on (2026-12-27)

See "How to go on" in the tasks of MG-4707: these ids are one part.
