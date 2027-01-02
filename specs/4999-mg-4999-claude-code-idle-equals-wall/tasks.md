# Tasks: MG-4999 a silent Claude Code call is not stopped before its wall limit

**Input**: spec.md, plan.md, research.md, data-model.md, quickstart.md
**Tests**: required (FR-008). Plants outside the repository in C:/GIT/MidiGenesis-tmp/spec-handover/mg-4999/.
**Shared code**: MG-4848 (a12b08c81ee5ff30e) owns claude_cli.cpp's process start, run loop and end, and
cli_studio_route.cpp's askProgram, factoryProgramRefusal and usage lines; none of them is touched here.

## Phase 1: Setup

- [ ] T001 Confirm the base main af4c1e41fc: CliProgram idleTimeoutMs 120000 and timeoutMs 600000 (include/midigenesis/qt/cli_studio_route.h:58-59); ClaudeCliConfig noOutputMs/onNoOutput exist (include/midigenesis/qt/claude_cli.h:40-43)

## Phase 2: Foundational

- [ ] T002 In include/midigenesis/qt/cli_studio_route.h: `int idleTimeoutMs = 600000;` ("MG-4999, ruling 359: equals timeoutMs; a test may set less") and `int noOutputMs = 300000;` ("MG-4999: = factory::kNoOutputSeconds x 1000; 0 = no notice"); CliStudioRoute::setNoOutputNotice(std::function<void(bool outputCame)>)

## Phase 3: User Story 1 - a long answer is not thrown away (P1)

- [ ] T003 [US1] In src/qt/cli_studio_route.cpp send(): `cfg.run.noOutputMs = prog.noOutputMs;` and `cfg.run.onNoOutput` calling the notice copied at the start of the send (nothing else changes; idleTimeoutMs stays prog.idleTimeoutMs)
- [ ] T004 [US1] New tests/qt/test_claude_cli_mg4999_idle_wall.cpp: (a) shippedLimitsEqual: CliProgram{}.idleTimeoutMs == CliProgram{}.timeoutMs == 600000 and noOutputMs == mg::ai::factory::kNoOutputSeconds * 1000; (b) silentLongerThanOldIdleLimit: the program built from the shipped defaults scaled by 1/30 (wall 20 s, idle 20 s), the stand-in `slow:5000` replaying success.jsonl (three lines 5 s apart: each gap longer than the old idle limit scaled the same way, 4 s), gives the fixture's reply, programStarts() == 1, and the call record's flags hold the system prompt only as "sha256:..." (never its text, FR-006); (c) silentToWallLimit: `silent_hang`, wall and idle 1.5 s: cli.timeout, programStarts() == 1, counted once, nothing started again within a further 2 s
- [ ] T005 [US1] Register backlog.mg4999.ac01_limits_equal, ac01_silent_reply_kept and ac01_wall_stop_once in tests/qt/CMakeLists.txt (next to backlog.mg4067.*, TIMEOUT 300, offscreen environment)

## Phase 4: User Story 2 - the person knows the studio is still waiting (P2)

- [ ] T006 [US2] In src/gui/cli_send_preview.{h,cpp}: before the send starts, route_.setNoOutputNotice(...) posting to the window's thread; when nothing came, show once: "Claude Code has written nothing for %1 since its start. The request may have gone out; nothing is sent again by itself. It goes on; press Stop to stop it." (%1 = "N min", or "N s" under a minute); never after the send ended (a flag set false in finish()); finish() clears the notice
- [ ] T007 [US2] In tests/gui/test_cli_send_preview.cpp: waitingNoticeOnce (noOutputMs 300, stand-in `slow:1500`, asynchronous window: the status shows the sentence once while sending, Stop stays enabled, the final status is "Call 1 finished...", one start) and noNoticeWithEarlyOutput (noOutputMs 3000, quick reply: the sentence never shown)
- [ ] T008 [US2] Register backlog.mg4999.ac02_waiting_notice_once and ac02_no_notice_early_output in tests/qt/CMakeLists.txt (mg_studio_tests test_cli_send_preview <slot>, RESOURCE_LOCK qt-offscreen, TIMEOUT 300)

## Phase 5: Polish

- [ ] T009 Plants in C:/GIT/MidiGenesis-tmp/spec-handover/mg-4999/: idle-below-wall (idleTimeoutMs back to 120000: ac01_limits_equal and ac01_silent_reply_kept red), notice-not-passed (send() leaves noOutputMs 0: ac02_waiting_notice_once red), notice-after-end (the end flag ignored: the notice sentence overwrites the final one in a test with noOutputMs equal to the stand-in's end, ac02 red), notice-each-call (the once flag ignored, so a second notice call shows it again: ac02_waiting_notice_once counts the sentence's appearances and wants 1)
- [ ] T010 Shared build: mg_qt_tests, mg_studio_tests (test_cli_send_preview), mg_core_tests (fake_claude_cli); run `^(backlog\.mg4999\.|backlog\.mg4067\.|test_claude_cli_invoker)` (Stop as today, FR-005: backlog.mg4067.ac02 and cancelStopsChild) and the targeted Qt suites; each plant red
- [ ] T011 Renew the generated lists (test-audit.tsv) in a separate last commit

## Taken over onto today's main (2026-12-31; not built, not run)

- T001: main has the 120,000 ms in include/midigenesis/qt/cli_studio_route.h.
- T002, T003: the notice goes with the send (`CliSendPreview::onSilence`), not with the route, so nothing of a closed window stays behind. `ClaudeCliConfig::everySilence` counts from the last output; the factory leaves it off.
- T006 to T008: the slots are `eachLongSilenceIsSaid` (three silences: three times), `noSilenceNoSentence` and `silenceAfterTheEndIsDropped`; ctest names backlog.mg4999.ac02_each_silence_said, ac02_no_silence_no_sentence, ac02_silence_after_end.
- T009: the plant notice-each-call is dropped; first-silence-only (`everySilence` false) turns ac02_each_silence_said red.

## Dependencies

T001 → T002 → T003 → T004/T005; T006 after T002; T007/T008 after T006; T009-T011 last.
Parallel: T004 (tests/qt) and T006 (src/gui) touch different files.

## Implementation strategy

US1 first (it stops the loss); US2 next. The sentence is visible wording, listed for the owner (it reuses the factory's).
