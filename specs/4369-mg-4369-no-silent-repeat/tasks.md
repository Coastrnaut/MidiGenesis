# Tasks: Claude Code never repeats a request by itself unnoticed (MG-4369)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/records.md, quickstart.md in this folder
**Tests**: requested (lead's brief, step 2: tests first, red for the right reason on today's code). The test tasks below were
written before the code (commits 4e5b6fe068, 969818c927, bc4bc6b9c5); their boxes stay open until a reader has seen them red
on today's code and green on the new code.
**Boxes**: every box stays open; they are ticked only from a build and a log (lead's rule).
**Commit groups** (plan, Structure Decision): G1 core reader and environment, G2 factory (for acd7's cherry-pick onto
round2/factory-2), G3 studio and provider, G4 tool loop and experiment lanes, G5 guide. Each task names its group.

## Format: `[ID] [P?] [Story] Description`

## Phase 1: Setup

- [X] T001 Branch feat/mg-4369-no-silent-repeat from integ/round3-small dc08261326 in C:/GIT/MidiGenesis/.claude/worktrees/agent-guard; .specify/feature.json stays uncommitted [log: C:/GIT/MidiGenesis-tmp/mg4119-logs/ git log dc08261326..51bfb0a541]
- [X] T002 List every place that starts Claude Code with its environment and stream reader (src/qt/claude_cli.cpp:197 runClaudeCli; src/qt/cli_studio_route.cpp:1083 and :1573 version, help and `/usage`; tests/tools/cli_bridge/cli_tool_loop.cpp:332 and :392), from the MG-4116 test everyPlaceThatStartsClaudeCodeIsKnown in tests/qt/test_claude_cli_flags.cpp:367 [log: C:/GIT/MidiGenesis-tmp/mg4119-logs/ plan.md and research.md (places listed); no build needed]

## Phase 2: Tests written first (red on today's code)

- [X] T003 [P] Fixtures tests/fixtures/claude_cli/api_retry_two.jsonl, net_fault_nothing.jsonl, net_fault_text.jsonl, net_fault_usage.jsonl, net_fault_words_only.jsonl, rate_429.jsonl and their paragraph in tests/fixtures/claude_cli/README.md (made up; no real stream copied) (written, 4e5b6fe068 and 969818c927) [log: C:/GIT/MidiGenesis-tmp/mg4119-logs/ mg4369-tests-2.log (61/61 at 51bfb0a541)]
- [X] T004 [P] [US1] tests/qt/test_claude_cli_stream.cpp apiRetriesAreCounted: two lines give `repeats.count` 2 with lines (unknown, null) and (rate_limit, 429), unknown_events 0; success.jsonl gives 0 (written) [log: C:/GIT/MidiGenesis-tmp/mg4119-logs/ mg4369-tests-2.log (61/61 at 51bfb0a541), mg4369-plant-p2-line-not-counted.log]
- [X] T005 [P] [US3] tests/qt/test_claude_cli_stream.cpp networkFaultSaysWhatCameBack: cli.network, not retryable, came_back nothing / text / usage; the words-only stream stays cli.error_result; rate_429 is cli.rate_limited and overloaded is cli.overload (written) [log: C:/GIT/MidiGenesis-tmp/mg4119-logs/ mg4369-tests-2.log (61/61 at 51bfb0a541), mg4369-plant-p5-other-class-uncertain.log]
- [X] T006 [P] [US2] tests/core_standalone/factory_config_dir_check.cpp environmentList: CLAUDE_CODE_MAX_RETRIES is "0" for parent none/7 times extra none/5; cliIsolationVariables() keeps 4 names without it (written) [log: C:/GIT/MidiGenesis-tmp/mg4119-logs/ mg4369-tests-2.log (61/61 at 51bfb0a541), mg4369-plant-p1b-no-repeat-variable.log]
- [X] T007 [P] [US2] tests/qt/test_claude_cli_invoker.cpp: extraEnv 5 gives env 0 (written) [log: C:/GIT/MidiGenesis-tmp/mg4119-logs/ mg4369-tests-2.log (61/61 at 51bfb0a541), mg4369-plant-p1-variable-not-passed.log]
- [X] T008 [P] [US1] tests/qt/test_claude_cli_provider.cpp: the cell record's `repeats` has limit_requested 0, limit_confirmed false, count 0; isolation.variables still size 4 (written) [log: C:/GIT/MidiGenesis-tmp/mg4119-logs/ mg4369-tests-2.log (61/61 at 51bfb0a541)]
- [X] T009 [P] [US2] tests/qt/test_cli_tool_loop.cpp toolLoopEnvironmentAsksForNoRepeats: allowListedEnvironment gives 0 with and without extra 5 (written) [log: C:/GIT/MidiGenesis-tmp/mg4119-logs/ mg4369-tests-2.log (61/61 at 51bfb0a541), mg4369-plant-p1b-no-repeat-variable.log]
- [X] T010 [P] [US1] tests/cli/factory/test_factory_cli_retries.cpp and its CTest cli.factory_cli_retries in tests/cli/CMakeLists.txt: two/none/own/net faults/words/429/529 through `factory run --fake-claude` (written) [log: C:/GIT/MidiGenesis-tmp/mg4119-logs/ mg4369-tests-2.log (61/61 at 51bfb0a541), mg4369-plant-p2b-factory-line-not-counted.log]
- [X] T011 [P] [US2] tests/gui/test_factory_ask.cpp approvalNamesThisProgram and anotherOrEmptyProgramSumIsStale (written, bc4bc6b9c5) [log: C:/GIT/MidiGenesis-tmp/mg4119-logs/ mg4369-tests-2.log (61/61 at 51bfb0a541), mg4369-plant-p3-ask-view-old-call.log]

## Phase 3: User Story 1, a repeat is never hidden (P1)

Goal: every reader counts `system/api_retry` lines and every record holds them in `repeats`; the person sees them in plain
words when above 0. Independent test: T004, T008, T010 green.

- [X] T012 [US1] G1: in include/midigenesis/ai/claude_cli.h add to CliStreamRecord the repeat lines (attempt, error, status as optional integer) and a function that writes `repeats` {count, lines}; and a function cliRepeatsSentence(count, lines) giving "Claude Code repeated the request N times although 0 repeats were asked for (errors: ...)" for N > 0 and "" for 0 [log: C:/GIT/MidiGenesis-tmp/mg4119-logs/ mg4369-tests-2.log (61/61 at 51bfb0a541)]
- [X] T013 [US1] G1: in src/ai/provider/claude_cli_stream.cpp parseCliStream reads `system/api_retry` lines into the repeat lines and no longer counts them as unknown events (line ~321); streamRecordJson writes "repeats" (line ~479) [log: C:/GIT/MidiGenesis-tmp/mg4119-logs/ mg4369-tests-2.log (61/61 at 51bfb0a541), mg4369-plant-p2-line-not-counted.log]
- [X] T014 [US1] G2: in include/midigenesis/ai/factory.h StreamFacts and src/ai/factory/factory_join.cpp streamFacts (~583) read the same lines through the G1 function [log: C:/GIT/MidiGenesis-tmp/mg4119-logs/ mg4369-tests-2.log (61/61 at 51bfb0a541), mg4369-plant-p2b-factory-line-not-counted.log]
- [X] T015 [US1] G2: in src/ai/factory/factory_run.cpp the attempt record writes "repeats" {limit_requested 0, limit_confirmed false, count, lines, not_passed}; runStatus gives each measured cell its `repeats` [log: C:/GIT/MidiGenesis-tmp/mg4119-logs/ mg4369-tests-2.log (61/61 at 51bfb0a541), mg4369-plant-p2b-factory-line-not-counted.log]
- [X] T016 [US1] G2: in src/cli/factory_batch_cli.cpp `factory status` text prints cliRepeatsSentence after a cell's line when its count is above 0; `--json` already carries `repeats` [log: C:/GIT/MidiGenesis-tmp/mg4119-logs/ mg4369-tests-2.log (61/61 at 51bfb0a541), mg4369-plant-p6-status-words.log]
- [X] T017 [US1] G3: in src/qt/claude_cli_provider.cpp cliCellRecordJson (~126-160) writes "repeats" beside "isolation" (which keeps its four names) [log: C:/GIT/MidiGenesis-tmp/mg4119-logs/ mg4369-tests-2.log (61/61 at 51bfb0a541)]
- [X] T018 [US1] G3: in src/gui/ai_verb_transport.h VerbSendResult gains repeatsNote; src/gui/cli_verb_transport.cpp fills it from the call record's `repeats`; src/gui/ai_verb_panel.cpp reply() adds it to the status line in plain words; the factory's Ask view song list shows it beside the cell's outcome (src/gui/factory_ask_view.cpp) [log: C:/GIT/MidiGenesis-tmp/mg4119-logs/ mg4369-tests-2.log (61/61 at 51bfb0a541), mg4369-plant-p9-panel-note.log]

## Phase 4: User Story 2, the number of repeats is chosen on purpose (P1)

Goal: CLAUDE_CODE_MAX_RETRIES=0 in every child environment from one function; a person's own value is named, never passed.
Independent test: T006, T007, T009, T010 (own) green.

- [X] T019 [US2] G1: in include/midigenesis/ai/claude_cli.h and src/ai/provider/claude_cli_args.cpp add cliRepeatVariables() = {CLAUDE_CODE_MAX_RETRIES: "0"}; buildCliEnvironment (~230) puts the name on its reserved list (as CLAUDE_CODE_EFFORT_LEVEL) and sets it after `extra`, so no caller or parent changes it; not in cliIsolationVariables() [log: C:/GIT/MidiGenesis-tmp/mg4119-logs/ mg4369-tests-2.log (61/61 at 51bfb0a541), mg4369-plant-p1b-no-repeat-variable.log]
- [X] T020 [US2] G3: in include/midigenesis/qt/claude_cli.h CliRunResult gains notPassed (names); src/qt/claude_cli.cpp runClaudeCli (~197) names CLAUDE_CODE_MAX_RETRIES there when the parent environment held it (any value, 0 included); the records write the names only [log: C:/GIT/MidiGenesis-tmp/mg4119-logs/ mg4369-tests-2.log (61/61 at 51bfb0a541), mg4369-plant-p1-variable-not-passed.log]
- [X] T021 [US2] G3: src/qt/cli_studio_route.cpp: the `/usage` start (~1573) builds its environment through buildCliEnvironment; the version and help questions (askProgram, ~239) built their own (reader FF, CHK020) and now use buildCliEnvironment too, the test seam's extraEnv on top, credential names never passed. Tests: the stand-in notes the environment of both questions (tests/qt/test_claude_cli_flags.cpp questionsGetTheSendEnvironment) and of a studio send (tests/qt/test_claude_cli_studio_route.cpp allowedSendIsExactAndRecorded) (reader tick01, 2026-12-24: src/qt/cli_studio_route.cpp:255, :1126, :1635; test_claude_cli_flags and test_claude_cli_studio_route Passed)
- [X] T022 [US2] G4: tests/tools/cli_bridge/cli_tool_loop.cpp allowListedEnvironment (162-170) adds cliRepeatVariables() after `extra`, not by a copy of the isolation list [log: C:/GIT/MidiGenesis-tmp/mg4119-logs/ mg4369-tests-2.log (61/61 at 51bfb0a541), mg4369-plant-p1b-no-repeat-variable.log]
- [X] T023 [US2] G4: tests/tools/real_validation.cpp writes plan "repeats" {limit_requested 0, limit_confirmed false} beside plan "isolation" (~2858) and "repeats" in the cell records (~2448, ~2461); a lane resumed on a newer build says so in its record; the lane's text report prints cliRepeatsSentence for a cell whose count is above 0 [log: C:/GIT/MidiGenesis-tmp/mg4119-logs/ mg4369-tests-2.log (61/61 at 51bfb0a541), mg4369-plant-p7-lane-plan-repeats.log]
- [X] T024 [US2] G3: src/gui/factory_ask_view.cpp approve() passes the program's sum to fac::writeConsent and runStep() sets ro.programSha256 (as src/gui/factory_run_page.cpp:305 and :364) [log: C:/GIT/MidiGenesis-tmp/mg4119-logs/ mg4369-tests-2.log (61/61 at 51bfb0a541), mg4369-plant-p3-ask-view-old-call.log]
- [X] T025 [US2] G2: src/ai/factory/factory_run.cpp consentStale (~463): an empty or unreadable sum on either side is no match ("binary"); every test route with the subscription guard that runs without a sum (factory_config_dir_check, factory_reset_wait_check, test_factory_panel, and the guarded rows of factory_run_check, factory_cells_check, factory_drills_check, factory_interleave_check) names one; none is loosened [log: C:/GIT/MidiGenesis-tmp/mg4119-logs/ mg4369-tests-2.log (61/61 at 51bfb0a541) (core.factory_drills, direct consentStale checks)]

## Phase 5: User Story 3, a network fault says what it is (P2)

Goal: structure A or B gives cli.network with came_back; anything else keeps today's outcome. Independent test: T005, T010
(net faults, words) green.

- [X] T026 [US3] G1: in src/ai/provider/claude_cli_stream.cpp classify shape A (the `<synthetic>` error mark or terminal_reason "api_error" without api_error_status) and shape B (init seen, no result line, the program ended non-zero by itself) as cli.network, kind network, not retryable, with network {came_back, shape, processed "unknown"}; 429 and 529 stay cli.rate_limited and cli.overload; the words alone change nothing [log: C:/GIT/MidiGenesis-tmp/mg4119-logs/ mg4369-tests-2.log (61/61 at 51bfb0a541), mg4369-plant-p5-other-class-uncertain.log]
- [X] T027 [US3] G2: in src/ai/factory/factory_run.cpp (~235-266) cli.network gives class network, state uncertain, and pauses like a rate limit, then goes on with cells not yet sent; the attempt record writes "network"; the class's next action says that the request may have been processed and that sending it again can cost again; the cell is sent again only by the person's "again" (the Run page's question at src/gui/factory_run_page.cpp:402 already says the first try may have used allowance; it stays) [log: C:/GIT/MidiGenesis-tmp/mg4119-logs/ mg4369-tests-2.log (61/61 at 51bfb0a541) (cli.factory_cli_retries net faults)]
- [X] T028 [US3] G3: the studio's failure text for cli.network says what had come back and that nothing is resent (src/qt/claude_cli_provider.cpp failure message) (reader tick01, 2026-12-24: src/ai/provider/claude_cli_stream.cpp:469, :615, :620-626 cliNetworkWords; test_claude_cli_stream Passed)

## Phase 6: Guide, build and proof

- [X] T029 G5: docs/cli/README.md: CLAUDE_CODE_MAX_RETRIES=0 "asked for, not confirmed"; repeats were possible before this feature; `repeats` and `network` in the records; a repeat can cost again; the guide never claims that the studio's consent text says so (FR-015) (reader tick01, 2026-12-24: docs/cli/README.md:802-826)
- [X] T030 Row for cli.factory_cli_retries in tests/test-audit.tsv if the census asks for one (governance check) (reader tick01, 2026-12-24: tests/test-audit.tsv:4740 AUDIT-04973)
- [X] T031 Build when the lead allows (about 09:30 EST), through the build token, -j 5, targets mg_core_tests mg_qt_tests midigenesis_ws and the gui test target; or hand the uncompiled branch to a77 or acd7 [log: C:/GIT/MidiGenesis-tmp/mg4119-logs/ mg4369-build8-all.log, mg4369-tests-2.log (ninja -n: no work to do)]
- [X] T032 Targeted tests (quickstart step 2) plus the touched areas (core.factory_*, cli.factory_*, test_claude_cli_*, test_cli_tool_loop, test_factory_ask); log in C:/GIT/MidiGenesis-tmp/mg4119-logs/ [log: C:/GIT/MidiGenesis-tmp/mg4119-logs/ mg4369-tests-2.log (61/61 at 51bfb0a541)]
- [X] T033 Planted fault 1, the variable not passed (drop it from cliRepeatVariables()): core.factory_config_dir, test_claude_cli_invoker, test_cli_tool_loop, cli.factory_cli_retries red; log named [log: C:/GIT/MidiGenesis-tmp/mg4119-logs/ mg4369-plant-p1-variable-not-passed.log, mg4369-plant-p1b-no-repeat-variable.log]
- [X] T034 Planted faults 2 and 2b, a repeat line not counted, one per reader: skip `system/api_retry` in the provider's reader (claude_cli_stream.cpp), test_claude_cli_stream red; skip it in the factory's reader (factory_join.cpp), cli.factory_cli_retries red; log named [log: C:/GIT/MidiGenesis-tmp/mg4119-logs/ mg4369-plant-p2-line-not-counted.log, mg4369-plant-p2b-factory-line-not-counted.log]
- [X] T035 Planted fault 3, the Ask view's old call without the sum: test_factory_ask approvalNamesThisProgram red; log named [log: C:/GIT/MidiGenesis-tmp/mg4119-logs/ mg4369-plant-p3-ask-view-old-call.log]
- [X] T036 (gate 29 on 25f1369be9, .autonomy/evidence/MG-1807/20261230T185651Z/test-product.log: cli.factory_cli_retries no. 4441 and test_claude_cli_provider no. 1483 Passed; the attempt record is a made-up one without `repeats`, not a real one of that day) Old records read as before (SC-005): an attempt record of 2026-12-22 and a cell record without `repeats` open and show unchanged
- [x] T037 (2026-12-30: nothing left to hand over: G1 and G2 are on main since gate 2, as the outside converge at fc642405e1 read them; independent reader: met, C:/GIT/MidiGenesis-tmp/closeout/reads-g22-c.md, second part, sha256 e1ab6dd818, read at 0d1c7622e0; the owner's answer of 12-30 21:08, closeout/owner-answers-gate-17.txt) Hand groups G1 and G2 to acd7 (a list of commit ids, in order) for round2/factory-2; name the files changed on both sides

## Dependencies

- T003-T011 are written. T012 and T019 (G1) come before every other code task.
- US1 (T012-T018) and US2 (T019-T025) touch the same files in G1 and G2; do them in order within a file.
- US3 (T026-T028) needs T012 and T013.
- T029-T030 can run beside the code; T031-T037 come after all code tasks.

## Parallel work

- G4 (T022, T023) and G5 (T029) touch files of their own and can be written beside G2 and G3.

## Implementation strategy

MVP is US1 and US2 in G1 and G2 (what Music needs on round2/factory-2), then G3, G4 and G5. No build before the lead allows
one; the code goes to a77 or acd7 uncompiled if the build stays closed.

## Phase 7: Convergence

- [X] T038 Test shape B of a network fault: a made-up stream with init and part of a reply but no result line, from a stand-in that ends non-zero by itself, gives cli.network with shape no_result and came_back text; the same stream after the wall limit or a cancellation stays as today (tests/qt/test_claude_cli_invoker.cpp or tests/qt/test_claude_cli_provider.cpp) per FR-009 (missing) [log: C:/GIT/MidiGenesis-tmp/mg4119-logs/ mg4369-tests-2.log (61/61 at 51bfb0a541), mg4369-plant-p4-time-limit-kept.log]
- [X] T039 Test the plain words: `factory status` text names "repeated the request 2 times" for the api_retry_two cell and nothing for a cell with 0; `--json` holds `repeats` (tests/cli/factory/test_factory_cli_retries.cpp) per FR-007 (missing) [log: C:/GIT/MidiGenesis-tmp/mg4119-logs/ mg4369-tests-2.log (61/61 at 51bfb0a541), mg4369-plant-p6-status-words.log]
- [X] T040 Test the lane records: the lane plan and the result's cli block hold repeats {limit_requested 0, limit_confirmed false}; a checkpoint written by another build gives resumed_on_new_build (the mg_real_run lane tests under tests/tools or tests/cli) per FR-006 (missing) [log: C:/GIT/MidiGenesis-tmp/mg4119-logs/ mg4369-tests-2.log (61/61 at 51bfb0a541), mg4369-plant-p7-lane-plan-repeats.log]
- [X] T041 Count `system/api_retry` lines in the tool loop's own reading of the stream and write `repeats` in its loop record (tests/tools/cli_bridge/cli_tool_loop.cpp); until then a loop record has no `repeats` (not measured) per FR-001, FR-002 (partial) [log: C:/GIT/MidiGenesis-tmp/mg4119-logs/ mg4369-tests-2.log (61/61 at 51bfb0a541), mg4369-plant-p10-tool-loop-count.log]
- [X] T042 Show the repeats note in the factory Run page's cell table, as the Ask view's song list does (src/gui/factory_run_page.cpp) per FR-007 (partial) (reader tick01, 2026-12-24: src/gui/factory_run_page.cpp:567-568)
- [X] T043 Test the AI panel's status line with a planted call record whose repeats count is 2 (tests/gui) per FR-007 (missing) [log: C:/GIT/MidiGenesis-tmp/mg4119-logs/ mg4369-tests-2.log (61/61 at 51bfb0a541), mg4369-plant-p9-panel-note.log]
- [X] T044 Show Claude Code's own repeats in the brief part of the AI panel (Get AI brief, Write, repair): ProofEPanel::dispatcher keeps each send's repeatsNote and the status says it (src/gui/brief_editor.cpp; test tests/gui/test_proof_e_gui.cpp repeatsAreSaidOnTheBriefPanel) per FR-007 (reader FF) (reader tick01, 2026-12-24: src/gui/brief_editor.cpp:721, :822; test_proof_e_gui Passed)
- [X] T045 Test the cell record with two repeats: api_retry_two.jsonl gives count 2 and both lines with error word and status (tests/qt/test_claude_cli_provider.cpp cellRecordNamesTwoRepeats) per SC-001 (reader FF, R15) (reader tick01, 2026-12-24: test_claude_cli_provider.cpp:157; test_claude_cli_provider Passed)
- [X] T046 Test the way through CliRouteVerbTransport: the fake's two repeat lines reach the brief panel's status through the studio route's call record (tests/gui/test_verb_reply_kept.cpp codeRepeatsAreSaidInThePanel) per SC-001, FR-007 (reader FF, R15) (reader tick01, 2026-12-24: test_verb_reply_kept.cpp:1429; test_verb_reply_kept Passed)

Note 2026-12-30: T036 is written: an attempt record without `repeats` through `factory status`, text and `--json`
(tests/cli/factory/test_factory_cli_retries.cpp; the file stays as it is), and a cell record without it
(tests/qt/test_claude_cli_provider.cpp, cellRecordNamesTwoRepeats). Not built; the box waits for the log of the gate.
