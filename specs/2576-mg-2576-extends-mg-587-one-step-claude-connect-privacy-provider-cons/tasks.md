# Tasks: MG-2576 One-step Claude connect residual

**Beside a tick**: "gate 32" is run 20261230T231236Z at cd0451833d (C:/GIT/MidiGenesis-tmp/evidence-backup-g32/test-product.log, sha256 a8c23d45e4), tests no. 1912, 2187 to 2189, 3618, 3619, 3652, 6369 and 6370 Passed. "night B3" is the independent reader's yes in C:/GIT/MidiGenesis-tmp/closeout/reads-nightB3.md, block 3 (kept as reads-nightB3-fixed-1230.md, sha256 fd8a6bc80f), read at cd0451833d. Ticked by hand from that report on 2026-12-30.

**Input**: spec.md, plan.md, data-model.md, contracts/connect-reopen.md, quickstart.md
**Tests**: requested (FR-006: backlog.r8_303.ac01, backlog.r8_303.ac02)

## Phase 1: Setup

- [x] T001 Declare SavedConnection, ReopenCheck, NextStepModel, ConnectEntry, DetectedLocal and ConnectFlow with their functions in include/midigenesis/ai/connect_reopen.h (state one of `old_route` | `current` | `retired_offer` | `retired_no_offer`; requestsSent always 0)

## Phase 2: Foundational

- [x] T002 Create src/ai/provider/connect_reopen.cpp with the JSON helpers reopenCheckToJson and connectFlowToJson (keys `state`, `announcement`, `requests_sent`, `offered_model`; `entry`, `steps`, `local_offer`)

## Phase 3: User Story 1 - retired saved model announced on reopen (P1)

**Independent test**: backlog.r8_303.ac01

- [x] T003 [US1] Implement checkSavedModelOnReopen in src/ai/provider/connect_reopen.cpp: old route without a kept list or saved model in it; offer by selectNewestOpus over the kept list; the clarified announcement wording
- [x] T004 [US1] Implement applyReopenAnswer and nextStepModel (held with `connect.saved_model_retired`) in src/ai/provider/connect_reopen.cpp
- [x] T005 [US1] Write mode `reopen` of tests/core_standalone/mg2576_connect_reopen_check.cpp: the five acceptance scenarios, 0 requests, no key text, and a planted reverted decision (saved retired model used silently) that must be caught

## Phase 4: User Story 2 - one connect flow, consent first, loopback LM Studio (P2)

**Independent test**: backlog.r8_303.ac02

- [x] T006 [US2] Implement connectFlowSteps in src/ai/provider/connect_reopen.cpp (same steps for `file_connect_ai` and `settings_ai_section`; `consent_statement`, [`local_offer`], `connect`; local offer only when isLoopbackHost(host))
- [x] T007 [US2] Write mode `flow` of tests/core_standalone/mg2576_connect_reopen_check.cpp: both entries equal, consent first, loopback offered, remote and none not offered; planted reverted decisions (consent after connect; remote host offered) caught

## Phase 5: Polish

- [x] T008 Register the program and backlog.r8_303.ac01/ac02 in tests/privacy_provider_r7.cmake and add their rows to tests/governance/gate_core_step/core-step-dropped-tests.tsv
- [x] T009 Reconfigure, build mg_core_tests and run the quickstart regex; tick the tasks

## Dependencies

T001 → T002 → US1 (T003-T005) and US2 (T006-T007) → T008 → T009. US1 and US2 share one source and one test file, so they run in order.

## Implementation strategy

MVP is US1 (AC-1); US2 adds the flow decision. The window wiring is the slot 8 split named in plan.md.

## Phase 6: Convergence

- [X] T010 Call checkSavedModelOnReopen at studio reopen, show the announcement and the offer, and apply the answer with applyReopenAnswer, per FR-001/FR-002/SC-001 (done: test_mg2576_retired_model_studio reopenAnnounces, C:/GIT/MidiGenesis-tmp/spec-handover/mg-2576/logs/studio-direct-1.log)
- [X] T011 Route the real next AI step's model through nextStepModel so a kept retired model is held with `connect.saved_model_retired`, per FR-003/SC-002 (done: test_mg2576_retired_model_studio reopenAnnounces, C:/GIT/MidiGenesis-tmp/spec-handover/mg-2576/logs/studio-direct-1.log)
- [X] T012 (File > Connect AI and the kept model list; the settings button is T015) Build File > Connect AI and the settings AI section from connectFlowSteps (consent first, loopback-only local offer) and write the kept model list into the saved settings at connect, per FR-004/FR-005/SC-003 (done: test_mg2576_retired_model_studio keptAtConnect, entries, C:/GIT/MidiGenesis-tmp/spec-handover/mg-2576/logs/studio-direct-1.log)
- [X] T013 Add a registered gate test that drives these from the studio or CLI entry point, not only the decision functions, per FR-001..FR-005 (done: test_mg2576_retired_model_studio all four slots, 6 passed, C:/GIT/MidiGenesis-tmp/spec-handover/mg-2576/logs/studio-direct-1.log)

## Phase 7: Convergence

- [x] T014 (gate 32; night B3: built now, and the wording is A1 of closeout/wording-gate-11-APPROVED-1227.md, line 29) Ask before the look for a local model server: StudioAiConnection::askLocalLook in src/gui/ai_connection.cpp, "Do not allow" preselected, 0 connections before "Allow"; test asksBeforeTheLook in tests/gui/test_mg2576_retired_model_studio.cpp, per FR-004/FR-007/SC-003/SC-005 (written 2026-12-26, not built; the wording is on the owner's list)
- [ ] T015 Give the settings AI section its "Connect AI..." button back (second entry of T012), per FR-004/SC-003, together with T014. It was built and then taken out on 2026-12-25 (lead decision, reversible): its text says "nothing is sent until you agree", but the connect flow looks for a model server on this computer (127.0.0.1) as soon as the button is pressed, before any statement is shown. The core decision for both entries (connectFlowSteps) stays and stays tested by backlog.r8_303.ac02. **Written 2026-12-31 on feat/low-hanging-4 (not built)**, now that T014 asks before the look: the button `aiConnectAi` on the settings AI page with the words of File > Connect AI, src/gui/ai_settings_page.cpp, ai_connection_wiring.cpp, studio_shell.cpp; tests entries and asksBeforeTheLook (0 connections before the answer from the settings too).

T014 was decided on 2026-12-26 by the lead: ask first.

## Gate 4c review (2026-12-25)

- T010-T013 open: checkSavedModelOnReopen, nextStepModel, connectFlowSteps and applyReopenAnswer have no product caller and no gate test through a product entry point.
- Closed on feat/mg-2576-retired-model after this review: T010-T013 are built and tested through the studio (see their notes above); T014 stays open.

## Phase 8: Retired-model repair (2026-12-26, covers MG-4587)

- [x] T016 (gate 32; night B3) [US1] A model whose retirement date has passed counts as retired: src/ai/provider/connect_reopen.cpp; tests datedModel and tests/core_standalone/mg2576_connect_reopen_check.cpp, per FR-001
- [x] T017 (logs slot4-next/pl2576-notsaid-test.log: answerNotSaved red with the fault, and pl2576-end-test.log: answerNotSaved passed, both at 5df2dfae6a, judge-faults-36.md; closeout/converge-2576.md: only two test tools changed up to 2437c8934f) [US1] Say when the answer could not be saved: src/gui/ai_connection.cpp; test answerNotSaved, per FR-008
- [x] T018 (logs slot4-next/pl2576-keptlist-test.log: retryRefreshes red with the fault, and pl2576-end-test.log: retryRefreshes passed, both at 5df2dfae6a, judge-faults-36.md; closeout/converge-2576.md: only two test tools changed up to 2437c8934f) [US1] A key check renews the kept list: src/qt/providersettings.cpp, src/gui/ai_connection.cpp; test retryRefreshes, per FR-009
- [x] T019 (gate 32; night B3; the planted faults' red runs are another reader's finding at 5df2dfae6a, C:/GIT/MidiGenesis-tmp/closeout/judge-faults-36.md, lines 22 to 25) Build, run backlog.r8_303.*, test_mg2576_retired_model_studio and the product tests without the credential-store tests; show a planted fault red for T014 and T016 to T018 (after the owner's yes to planted faults)
- [x] T020 (gate 32; night B3) [US2] The other programs that press Connect AI answer the question before the look: tests/tools/task_harness/journeys_round4.cpp (one more click, counted as a step), tests/tools/screenshot_inventory.cpp; the five new window parts have rows in tools/repo_check/data/ux/capability-map.md; tests ux.screenshot_inventory_plan, ux.capability_map and ux.capability_map_negative, per FR-004 (found by the product test run of 2026-12-26 at 5df2dfae6a)
