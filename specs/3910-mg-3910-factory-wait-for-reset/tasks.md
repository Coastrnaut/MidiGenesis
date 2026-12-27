# Tasks: Factory --wait-for-reset (MG-3910)

**Input**: [plan.md](plan.md), [spec.md](spec.md), [contracts/wait-for-reset.md](contracts/wait-for-reset.md),
[data-model.md](data-model.md), [research.md](research.md)

**Tests**: required by FR-014 (planted faults only)

## Phase 1: Setup

- [x] T001 Register `core.factory_reset_wait` (tests/core_standalone/factory_reset_wait_check.cpp) in tests/core/CMakeLists.txt and `cli.factory_reset_wait` (tests/cli/factory/test_factory_reset_wait.cpp) in tests/cli/CMakeLists.txt, with their rows in the test lists the governance checks read

## Phase 2: Foundational

- [x] T002 Add the run options (wait flag off, interval 600 s, maximum 168 h, one-second tick) and the wait's contract comment to include/midigenesis/ai/factory.h

## Phase 3: User Story 1 - the run goes on after the reset (P1)

**Goal**: a planted reset is waited for and the unsent cells are sent once. **Independent test**: `core.factory_reset_wait` reset cases.

- [x] T003 [US1] In src/ai/factory/factory_run.cpp give the start gate the wait codes when the flag is set and run worker rounds in a loop: a reached limit (or a `cli.usage_limit` refusal confirmed by its after-send reading, or a reading without figures) leads to the wait, a drop leads to the next round (FR-003, FR-007, FR-008)
- [x] T004 [US1] Tests in tests/core_standalone/factory_reset_wait_check.cpp: weekly 100% then low, five-hour at the limit then low, weekly-only reports, one limit reset while the other is reached, a cell refused at the limit is not sent again, two jobs, the limit reached again after a resume

## Phase 4: User Story 2 - waiting costs and risks nothing (P1)

**Goal**: only seldom reads, all logged, ended by a bad answer. **Independent test**: poll counts and times against attempts and events.

- [x] T005 [US2] Polling in src/ai/factory/factory_run.cpp: interval from the wait's start and from the end of each poll, quiet window respected, `reset_poll` event per poll, a refusal of the reader ends the run paused with `factory.usage_unknown`, any other poll without figures keeps it waiting (FR-004, FR-005, FR-006, FR-015); src/cli_ws/factory_host.cpp marks a refusal
- [x] T006 [US2] Tests in tests/core_standalone/factory_reset_wait_check.cpp: interval kept, no cell or attempt added, a suspected model reply gives exactly one poll, readings without figures keep the run waiting and it goes on afterwards, uncertain and failed cells not sent again, quiet file postpones a poll, a send without an after-send reading leads to the wait

## Phase 5: User Story 3 - consent and plan after the wait (P1)

**Goal**: nothing is sent on a stale approval. **Independent test**: planted clock past the consent age; changed run.json.

- [x] T007 [US3] After a drop check run.json on disk (`factory.plan_changed`) and the consent (`consent.stale`), then read the consent receipt again for later attempts; name the consent's end in the first message when it falls inside the wait (FR-007, FR-012) in src/ai/factory/factory_run.cpp
- [x] T008 [US3] Tests in tests/core_standalone/factory_reset_wait_check.cpp: stale consent, changed and missing plan, a new consent during the wait goes on and its receipt is recorded

## Phase 6: User Story 4 - see and end the wait (P2)

**Goal**: visible in status and watch, ended by STOP, PAUSE, maximum or takeover. **Independent test**: `cli.factory_reset_wait`.

- [x] T009 [US4] Write the `waiting` part of status.json, the `reset_wait`, `reset_resume` and `reset_wait_end` events, the maximum wait and the STOP, PAUSE and takeover endings in src/ai/factory/factory_run.cpp (FR-009, FR-010, FR-011)
- [x] T010 [US4] src/ai/factory/factory_watch.cpp: a paused run with `waiting` and a live runner goes on with one line about the wait; a dead runner ends the watch as paused; the needs-a-person list asks for no typed reading during a live wait
- [x] T011 [US4] src/cli/factory_batch_cli.cpp: the flag, `--reset-poll-minutes` 5..120, `--reset-max-wait-hours` 1..192, the refusals of the contract, the test seam, the help text and the waiting lines of `factory status`
- [x] T012 [US4] Tests: endings and watch in tests/core_standalone/factory_reset_wait_check.cpp; the real command over the fake Claude program (status during the wait, reset, STOP, model-like reply, refusals, no flag, interleave) in tests/cli/factory/test_factory_reset_wait.cpp

## Phase 7: Polish

- [x] T013 Docs: the flag, options, codes and what is never sent in docs/cli/README.md (FR-013)
- [x] T015 The rejected windows, the named limits, the known reset time and extra usage in src/ai/factory/factory_run.cpp; tests in tests/core_standalone/factory_reset_wait_check.cpp (FR-016)
- [x] T014 Run the quickstart.md tests, the existing factory, usage and guard tests, and the two governance checks (FR-001, SC-004)

## Dependencies

T001, T002 → T003 → T005 → T007 → T009; T010 and T011 after T002; each test task after its code; T013 any time; T014 last.
All runner tasks touch factory_run.cpp, so they run in order; T010, T011 and T013 are different files.

## Implementation strategy

MVP: phases 1 to 5 together (a wait without its safety rules is never delivered). Phase 6 makes it usable.

## Phase 8: Convergence

- [x] T016 Name `factory.session_limit` as a code of a wait in spec.md, contracts/wait-for-reset.md and docs/cli/README.md per FR-003 (partial)

## Phase 9: Follow-up of the lead's review

- [x] T017 Ask again at the time that the reader names (`cli.usage.folder_limit`), else one interval later (`cli.usage.start_record_unwritable`), in src/qt/cli_studio_route.cpp, src/cli_ws/factory_host.cpp and src/ai/factory/factory_run.cpp; tests in tests/core_standalone/factory_reset_wait_check.cpp and tests/cli/factory/test_factory_reset_wait.cpp; one planted build that ignores the time (FR-015)
- [x] T018 core.factory_reset_wait names a refusal of the reader that is asked again, and does not run into its time limit (FR-006)

## Phase 10: An unknown weekly figure (independent reader, lead 2026-12-22)

- [x] T019 `weeklyReported` of a usage reading: include/midigenesis/ai/cli_send_guard.h, src/ai/cli_send_guard.cpp, src/ai/cli_usage_reader.cpp, src/qt/cli_studio_route.cpp, src/ai/factory/factory_run.cpp, src/gui/factory_run_page.cpp (FR-015)
- [x] T020 Tests of FR-015 for a rejection without a weekly figure: tests/core_standalone/factory_reset_wait_check.cpp, tests/ai/cli_usage_reader_check.cpp, tests/qt/test_claude_cli_usage_reader.cpp, tests/cli/factory/test_factory_reset_wait.cpp (the real command) and tests/gui/test_factory_panel.cpp; planted fault: `figures()` prints the number again

## Results

Ticked on 2026-12-22 after these results: the 44 tests of 79b9c75c26 (among them core.factory_run, core.factory_interleave, core.factory_reset_wait, cli.factory_reset_wait, test_claude_cli_stream, test_claude_cli_usage_reader, test_factory_panel, test_ai_verbs_gui, cli.factory_post, cli.factory_from_cell) and cli.factory_cli_route on 7b7ccd80e2 (538.48 s). The planted faults were built together on 7b7ccd80e2: with a weekly number printed that nobody reported, core.factory_reset_wait failed as it should (T020).

Planted fault of T017, 2026-12-23, on main's code 5a4c65af3e, whose gate had passed without the patch (.autonomy/evidence/MG-1807/20261223T064613Z). Four independent faults were in this one build (3910, 3911, 3912, 4119); log C:/GIT/MidiGenesis-tmp/mg4119-logs/planted-main-ctest.log, patch C:/GIT/MidiGenesis-tmp/spec-handover/planted-3910-T017.patch: with the reader's time ignored, core.factory_reset_wait failed for all four cases "asked again once, at the time the reader named" (300 and 7200 seconds, at the start and at a poll), and cli.factory_reset_wait failed with "folder limit: the next reading is at the time the reader names". T014: the quickstart's two tests, the factory, usage and guard tests, governance.interface_index and governance.r6_test_honesty passed in the gate named above.

Log of the planted fault of T020 (7b7ccd80e2, 2026-12-22 22:59 EST): C:/GIT/MidiGenesis-tmp/mg4119-logs/planted-7b7ccd80e2.log:87-97. core.factory_reset_wait fails with "the events say unknown", and the printed events have `weekly=0.0` (lines 91 and 94) although nobody reported a weekly figure. No other fault of that build changes this text. Patch C:/GIT/MidiGenesis-tmp/spec-handover/planted-3910-T020-3912-T039-on-7b7ccd80e2.patch; the patch file and the header of the log were made on 2026-12-23 from the unchanged script that planted the faults. The files of this rule and its tests are the same on 7b7ccd80e2 and on main 5a4c65af3e, but for one check of the usage hold that MG-3929 added to src/ai/factory/factory_run.cpp and one line of src/ai/provider/claude_cli_stream.cpp.
