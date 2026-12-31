---
description: "Task list for MG-4619: a cut-off or empty Claude Code reply is a typed failure"
---

# Tasks: A cut-off or empty Claude Code reply is a typed failure, never a complete answer

**Input**: `specs/4619-mg-4619-cli-cut-off-reply-refused/` (spec.md, plan.md, research.md, data-model.md, contracts/cli-cut-off.md, quickstart.md)

**Tests**: required. Each FR's test comes first and must fail before its change. Each FR has a plant: a patch that undoes
the change and must turn the named test red. Plant patches are stored as `C:/GIT/MidiGenesis-tmp/spec-handover/mg-4619/P<n>.patch`
(described here and in quickstart.md). Each plant is applied, run red, and reverted. A plant is never committed.

**Rules for every task**: no automatic resend, no silent switch, no new raw-text storage. Changed user-visible text must be
one of T1-T6 in spec.md (each waits for the owner's yes). No text sent to the AI changes. mg_core stays Qt-free. Builds and
tests go through the build/test token (`cmake -P cmake/msvc_env.cmake -- cmake -P cmake/build_token.cmake -- …`), Release only,
Qt tests with `QT_QPA_PLATFORM=offscreen`.

## Phase 1: Setup

- [x] T001 Write the synthetic fixture `tests/fixtures/claude_cli/max_tokens.jsonl`: a copy of `success.jsonl` with `"stop_reason":"max_tokens"` on the assistant line and on the result line, the placeholder text `Fake plan text for tests.` kept in both. The `Cli` helper of `tests/gui/test_verb_reply_kept.cpp:222-255` replaces that placeholder, so one fixture carries half of `tests/fixtures/proof_e/write_funk_clean.txt` (cut before END OF SONG), a whole chart or half an answer (reader R4619: a fixed half chart could not serve the whole-chart and Ask cases) (ticked by hand from MidiGenesis-tmp/t1-build-logs/cutoff-targeted1.log, spec-handover/mg-4619/green.log and P<n>.log)
- [x] T002 [P] Write the synthetic fixture `tests/fixtures/claude_cli/empty_result.jsonl`: a copy of `success.jsonl` whose assistant content is `[]` and whose result line has `"result":""` and `"stop_reason":"end_turn"` (ticked by hand from MidiGenesis-tmp/t1-build-logs/cutoff-targeted1.log, spec-handover/mg-4619/green.log and P<n>.log)
- [x] T003 [P] Write the synthetic fixture `tests/fixtures/claude_cli/no_stop_success.jsonl`: a copy of `success.jsonl` with `stop_reason` removed from the assistant and the result line, the placeholder kept. It goes through the studio route like `success.jsonl` (same init line), so T015 and T021 use it for the not-reported case (reader R4619: the earlier `no_stop_cut_chart.jsonl` was used by no task) (ticked by hand from MidiGenesis-tmp/t1-build-logs/cutoff-targeted1.log, spec-handover/mg-4619/green.log and P<n>.log)
- [x] T004 Add one line per new fixture to `tests/fixtures/claude_cli/README.md` ("synthetic, written by hand for MG-4619") and register them in the fixture lists or CMake copy step if the README or CMake names each file (ticked by hand from MidiGenesis-tmp/t1-build-logs/cutoff-targeted1.log, spec-handover/mg-4619/green.log and P<n>.log)

## Phase 2: Foundational (stream reader and verb result; blocks every story)

- [ ] T005 Before any code change, grep `tests/` for tests that parse `no_stop_reason.jsonl` or `two_lines.jsonl` and assert a stop reason (research.md fixture count; `malformed.jsonl` fails as `cli.malformed` before the stop code), and for tests that read a success stream with empty text (`factory_truncated_empty.jsonl` in `cli.factory_cli_route`). List them in the task note. Expected: only `inferredStopReason` in `tests/qt/test_claude_cli_stream.cpp:76-85` changes; `cli.factory_cli_route` stays as it is
  Task note (from C:/GIT/MidiGenesis-tmp/closeout/reads-nightB5.md, sha256 3fe5fcf194, list E, read at cd0451833d; box left open for a re-read): `no_stop_reason.jsonl`: only `inferredStopReason` (tests/qt/test_claude_cli_stream.cpp:77) asserts a stop reason. `two_lines.jsonl`: test_claude_cli_flags, test_claude_cli_invoker and test_claude_cli_preflight use it for the output and the process, none for a stop reason. Empty text with success: `emptyResult` (test_claude_cli_stream.cpp:98) and `cli.factory_cli_route` (test_factory_cli_route.cpp:320).
- [x] T006 Test first, FR-001: change `inferredStopReason` in `tests/qt/test_claude_cli_stream.cpp` to expect `StopReason::None`, `stopReasonRaw` "" and `stopReasonInferred` true. Plant P1: in `src/ai/provider/claude_cli_stream.cpp` put back `stop = "end_turn"` when no stop was reported → `inferredStopReason` red (ticked by hand from MidiGenesis-tmp/t1-build-logs/cutoff-targeted1.log, spec-handover/mg-4619/green.log and P<n>.log)
- [x] T007 Test first, FR-002: add `emptyResult` in `tests/qt/test_claude_cli_stream.cpp` (parse `empty_result.jsonl`: not ok, code `cli.empty_reply`, kind MalformedResponse, `retryable` false, usage kept; and parse `factory_truncated_empty.jsonl`: still ok with `StopReason::MaxTokens`, so an empty cut reply is not called empty). Plant P2: remove the empty-text failure → `emptyResult` red (the `empty_result.jsonl` half) (ticked by hand from MidiGenesis-tmp/t1-build-logs/cutoff-targeted1.log, spec-handover/mg-4619/green.log and P<n>.log)
- [x] T008 Test first, FR-003: add `maxTokensKept` in `tests/qt/test_claude_cli_stream.cpp` (parse `max_tokens.jsonl`: ok, `StopReason::MaxTokens`, raw `max_tokens`, inferred false). Plant P3: in the reader, turn an ok MaxTokens reply into a failure → `maxTokensKept` red (ticked by hand from MidiGenesis-tmp/t1-build-logs/cutoff-targeted1.log, spec-handover/mg-4619/green.log and P<n>.log)
- [x] T009 Implement FR-001 and FR-002 in `src/ai/provider/claude_cli_stream.cpp:485-496`. With no stop reported, keep `stop` "" (`parseStopReason("")` is `None`) and set `rec.stopReasonInferred = true`. Then, if `resp.text` has only spaces or line ends, `resp.toolCalls` is empty and the stop is neither MaxTokens nor ContextWindowExceeded, `fail(FailureKind::MalformedResponse, "cli.empty_reply", "the CLI result held no text")`, set `retryable=false`, and keep usage. MaxTokens and ContextWindowExceeded stay ok (FR-003). No `normalizeResponse` call in `src/qt/claude_cli_provider.cpp` (ticked by hand from MidiGenesis-tmp/t1-build-logs/cutoff-targeted1.log, spec-handover/mg-4619/green.log and P<n>.log)
- [x] T010 Add the fields `std::string stopReasonRaw;  // "" when Claude Code reported none` and `bool stopReasonInferred = false;` to `VerbSendResult` in `src/gui/ai_verb_transport.h`. Fill them in `src/gui/cli_verb_transport.cpp`: `stopReasonRaw = r.response.stopReasonRaw` and `stopReasonInferred = r.response.ok && r.response.stopReasonRaw.empty()`. After T009, an empty raw value on a parsed Claude Code reply means nothing was reported (ticked by hand from MidiGenesis-tmp/t1-build-logs/cutoff-targeted1.log, spec-handover/mg-4619/green.log and P<n>.log)
- [x] T011 Test first, FR-011: add a no-stop-reason case to `tests/core_standalone/role_tool_use_check.cpp`. A turn with raw stop "" and a JSON answer but no tool calls is accepted as the answer. The same turn with tool calls fails as `tool.protocol`. Add a second case: the tool budget is spent and the final turn without tools (`toolloop.cpp:294-305`) answers with raw stop "" and text; it is accepted as the answer, not `tool.final_turn_invalid`. Plant P11: remove `case StopReason::None` at :162 → the turn case red. Plant P11b: drop `None` from the final-turn check at :304 → the final-turn case red (ticked by hand from MidiGenesis-tmp/t1-build-logs/cutoff-targeted1.log, spec-handover/mg-4619/green.log and P<n>.log)
- [x] T032 Before T012, grep `tests/core_standalone/role_*_check.cpp` and `tests/ai/**` for planted tool-loop turns that leave `stopReason` at its default (`None`) and expect `tool.protocol`. Each such case becomes `StopReason::Unknown` with a raw value, so it keeps testing the unexpected-stop path, and the change is named in the commit (ticked by hand from MidiGenesis-tmp/t1-build-logs/cutoff-targeted1.log, spec-handover/mg-4619/green.log and P<n>.log)
- [x] T012 Implement FR-011 in `src/ai/provider/toolloop.cpp:162`: add `case StopReason::None:` beside EndTurn/StopSequence; at :304 accept `StopReason::None` beside EndTurn/StopSequence (ticked by hand from MidiGenesis-tmp/t1-build-logs/cutoff-targeted1.log, spec-handover/mg-4619/green.log and P<n>.log)

**Checkpoint**: the stream reader and the tool loop are done. Run `ctest -R "claude_cli_stream|role_tool_use_check|claude_cli_flags|claude_cli_invoker"`

## Phase 3: User Story 2 - every studio verb over Claude Code knows a cut or empty reply (P1)

Goal: FR-004, FR-005, FR-009 (US1's max_tokens path depends on this phase). Independent test: `ctest -R verb_reply_kept`.

- [x] T013 [US2] Test first, FR-004: add `cliCutOffReplyNotUsed` in `tests/gui/test_verb_reply_kept.cpp`. Create over the fake CLI (`Cli(tmp, svc, reply, "max_tokens.jsonl")`) with half a chart gives `ok` false, `failureCode` `route.cli.reply_cut_off`, failure text T1, `stopReasonRaw` `max_tokens`, Apply disabled, the text shown as not used, and one fake CLI start. Repeat with a whole chart ending in END OF SONG (Create, GlobalChange, SectionEdit regression from R174): this row is the one P4 really needs, because a half chart is refused by Create's shape check with or without the mapping. Each row asserts the send result's `failureCode` (or the status text holding `route.cli.reply_cut_off`), not only Apply. Plant P4: remove the mapping in `src/gui/cli_verb_transport.cpp` → the whole-chart row red (Apply enabled, no code) (ticked by hand from MidiGenesis-tmp/t1-build-logs/cutoff-targeted1.log, spec-handover/mg-4619/green.log and P<n>.log)
- [x] T014 [US2] Test first, FR-005: add `cliEmptyReplyNotDeclined` in `tests/gui/test_verb_reply_kept.cpp`. `empty_result.jsonl` gives code `route.cli.reply_empty` and text T2. The answer label holds no text starting "The AI declined", and the outcome is recorded as refused, not declined. Plant P5: map `cli.empty_reply` to ok with "" → red (ticked by hand from MidiGenesis-tmp/t1-build-logs/cutoff-targeted1.log, spec-handover/mg-4619/green.log and P<n>.log)
- [x] T015 [US2] Test first, FR-009: add `askNoStopReasonMarked` in `tests/gui/test_verb_reply_kept.cpp`. Ask with `no_stop_success.jsonl` shows the answer and the notice T5; Ask with `success.jsonl` (end_turn) shows no T5. Ask with `max_tokens.jsonl` is not ok and shows the "did not complete" message. Plant P9: drop the notice → red (ticked by hand from MidiGenesis-tmp/t1-build-logs/cutoff-targeted1.log, spec-handover/mg-4619/green.log and P<n>.log)
- [x] T016 [US2] Implement FR-004 and FR-005 in `src/gui/cli_verb_transport.cpp:121-130`. An ok reply with MaxTokens or ContextWindowExceeded gets `out.ok=false`, `failureCode="route.cli.reply_cut_off"`, `failureText`=T1 and `out.reply` kept (shown, never applied, MG-4260). A failure with code `cli.empty_reply` gets `failureCode="route.cli.reply_empty"` and `failureText`=T2. Add no send call (ticked by hand from MidiGenesis-tmp/t1-build-logs/cutoff-targeted1.log, spec-handover/mg-4619/green.log and P<n>.log)
- [x] T017 [US2] Implement FR-009 in `src/gui/ai_verb_panel.cpp` (Ask branch after `c.kind == v::ReplyKind::Text`): when the send result's `stopReasonInferred` is true, show T5 under the answer (ticked by hand from MidiGenesis-tmp/t1-build-logs/cutoff-targeted1.log, spec-handover/mg-4619/green.log and P<n>.log)
- [x] T018 [US2] Regression: `tests/gui/test_mg4048_verb_reply_refused.cpp` (API route `route.api.reply_cut_off`) stays green and unchanged (ticked by hand from MidiGenesis-tmp/t1-build-logs/cutoff-targeted1.log, spec-handover/mg-4619/green.log and P<n>.log)

## Phase 4: User Story 1 - a cut-off Proof E song never reaches the draft (P1, MVP)

Goal: FR-007, FR-012. Independent test: `ctest -R proof_e_flow`.

- [ ] T019 [US1] Test first, FR-007 and FR-012: add `cutOffWriteNeverOnDraft` in `tests/core/test_proof_e_flow.cpp`. Use the `cap.replies` pattern at :210. Case (a): the write reply is `write_funk_clean.txt` with END OF SONG removed and no stop reason. The run outcome is `cut_off`, the code `proof_e.reply_cut_off`, the message T3, `songOnDraft` false, the draft head equal to before, `run.sends` 1 and no repair attempt. Case (b): the write send fails as `route.cli.reply_cut_off` (Dispatch Failed): no commit and `run.sends` 1. Case (c): the industrial case at :271 (reader error with END OF SONG) still repairs. Case (d), R174's Proof E brief row (none needed, regression): a brief reply that is `brief_funk.json` cut in half fails the strict one-object parse, no brief event is written and nothing is resent (reader R4619: no task named this regression). Plant P7: remove the `cutOff` refusal in `src/orchestration/sentence_song.cpp` → case (a) red. Then add `cutOffWriteNotResent` in `tests/gui/test_verb_reply_kept.cpp`, beside `draftOfWriteHoldsTheChartText` (:1037-1063), which already drives a `ProofEPanel` over the fake CLI: `Cli code(tmp, *s.svc, <write_funk_clean.txt cut before END OF SONG>, "max_tokens.jsonl")`, `localBrief()`, `write()`, `confirmSend()`. No song is on the draft, the status holds the "did not complete" message with `route.cli.reply_cut_off`, and `code.route->programStarts()` is 1 (reader R4619: `tests/gui/test_proof_e_gui.cpp` drives only scripted transports and has no fake CLI, so it cannot count program starts). Plant P12: in the dispatcher `src/gui/brief_editor.cpp:700-730`, resend once on `route.cli.reply_cut_off` → `programStarts()` 2, `cutOffWriteNotResent` red
- [x] T020 [US1] Implement FR-007. Add `bool cutOff = false;  // MG-4619: no END OF SONG line, or a fatal reading` to `VerbCheck` in `include/midigenesis/ai/verbs.h`, and set it in `src/ai/verb_reply.cpp` Create from `!doc.finished || !doc.fatal.empty()`. In `src/orchestration/sentence_song.cpp:262`, after the ChartSong check and before the commit lambda: if `chk.value().cutOff`, set `run.outcome="cut_off"`, `run.code="proof_e.reply_cut_off"`, `endRun`, and return failure with T3. Record no reply text (FR-013) (ticked by hand from MidiGenesis-tmp/t1-build-logs/cutoff-targeted1.log, spec-handover/mg-4619/green.log and P<n>.log)

## Phase 5: User Story 3 - the call record says how a reply ended (P2)

Goal: FR-006, FR-013. Independent test: `ctest -R claude_cli_studio_route`.

- [x] T021 [US3] Test first, FR-006 and FR-013: add record checks in `tests/qt/test_claude_cli_studio_route.cpp` near the record checks at :383. `max_tokens.jsonl` gives `stop_reason` `max_tokens`, `stop_reason_inferred` false and `failure_code` `route.cli.reply_cut_off`. `no_stop_reason.jsonl` gives `stop_reason` "" and `stop_reason_inferred` true. `empty_result.jsonl` gives `failure_code` `cli.empty_reply`. Use `no_stop_success.jsonl` for the not-reported case. In all three, the record holds no reply text, only `reply_sha256`: the check searches the whole `calls.jsonl` line for a marker string placed in the reply (as `kMarker` in test_verb_reply_kept), not only for a key name. Plant P6: drop the two keys → red. Plant P13: add the reply text to the record under any key → the marker search red (ticked by hand from MidiGenesis-tmp/t1-build-logs/cutoff-targeted1.log, spec-handover/mg-4619/green.log and P<n>.log)
- [x] T022 [US3] Implement FR-006 in `src/qt/cli_studio_route.cpp`. Extend `studioCliCallRecord` (:848) with `stop_reason` (raw, "" when not reported) and `stop_reason_inferred` (bool), with values from the stream record `cell` or the response. At :819-822, set the failure code for an ok MaxTokens/ContextWindowExceeded reply to `route.cli.reply_cut_off`. Keep the reply `.txt` file as now. Keep the schema `mg.studio_cli_call/1` (keys added only) (ticked by hand from MidiGenesis-tmp/t1-build-logs/cutoff-targeted1.log, spec-handover/mg-4619/green.log and P<n>.log)

## Phase 6: User Story 4 - repair, factory and role loops (P2)

Goal: FR-008, FR-010 (FR-011 is in Phase 2). Independent test: `ctest -R "proof_e_flow|factory_run_check"`.

- [x] T023 [P] [US4] Test first, FR-008: add `cutRepairBlockRefused` in `tests/core/test_proof_e_flow.cpp`. Use the three-reply script at :271. The repair reply is `repair_industrial.txt` with its one row cut before its last rest: `PAT hook LEAD` and `M A4 4 C5 4` (8 shorter than the sent `M A4 4 Q4 4 r 8`). The Captured transport returns that Dispatch with `stopReported=false`. (Reader R4619: `repair_industrial.txt` has only one row, so "cut after its first row" left it whole; the test would have been red with and without the plant.) The attempt is refused with code `chart.repair.reply_cut_off` and message T4, and the draft head is unchanged. The same block with `stopReported=true` is handled as today. Plant P8: skip the length check → red (ticked by hand from MidiGenesis-tmp/t1-build-logs/cutoff-targeted1.log, spec-handover/mg-4619/green.log and P<n>.log)
- [x] T024 [US4] Implement FR-008. Add `bool stopReported = true;  // MG-4619: false when the reply came with no stop reason` to `Dispatch` in `include/midigenesis/orchestration/chart_patch.h`, and set it in `src/gui/brief_editor.cpp:727-731` as `stopReported = !r.stopReasonInferred`. In `src/orchestration/chart_repair.cpp`, once the reply block is parsed and before the patch is staged: when `!dispatch.stopReported` and the reply block's length in ticks (read in the run's dialect, summed from the rows as written so that a refused pitch such as `Q4 4` still counts its length, the same way for both blocks) is shorter than the sent block's, call `refuseAttempt("chart.repair.reply_cut_off", T4)` (ticked by hand from MidiGenesis-tmp/t1-build-logs/cutoff-targeted1.log, spec-handover/mg-4619/green.log and P<n>.log)
- [x] T025 [P] [US4] Test first, FR-010: in `tests/core_standalone/factory_run_check.cpp` (planted answers :211, truncated run :986-1003), add a planted answer that carries a raw stream (as at :1352) with no stop reason on any line, and a chart with no END OF SONG line. Its class is `truncated`, its state `held` and its next text T6. Add a twin with END OF SONG, which stays `ok` / `replied`. Plant P10: drop the rule → red (ticked by hand from MidiGenesis-tmp/t1-build-logs/cutoff-targeted1.log, spec-handover/mg-4619/green.log and P<n>.log)
- [x] T026 [US4] Implement FR-010. Add `bool stopReasonInferred = false;` to `StreamFacts` in `include/midigenesis/ai/factory.h:226`, set by `streamFacts` only when the stream has a result line and no stop reason was reported on it or on the last assistant line (an empty or absent stream leaves it false). Pass it to `classify` in `src/ai/factory/factory_run.cpp` (:270, called at :1221). Before `if (r.ok && !r.text.empty())`, add: when `r.ok`, the facts say not reported and no line equals "END OF SONG", return `{"truncated", "held", "", T6 with the cell number}`. Planted answers with no stream (`ok("SONG \"x\"\n")` at factory_run_check.cpp:210) have no facts and stay `ok` / `replied`. The FR-010 test case therefore plants a raw stream (as at :1352) with no stop reason (ticked by hand from MidiGenesis-tmp/t1-build-logs/cutoff-targeted1.log, spec-handover/mg-4619/green.log and P<n>.log)

## Phase 7: Polish and cross-cutting

- [ ] T027 Owner-text gate: list every changed user-visible sentence in the diff (`git diff main -- src`) and match it to T1-T6 in spec.md. Any other sentence is removed or gets an FR. Report T1-T6 as "waits for the owner's yes" in the hand-off. No AI-sent text changed
- [x] T028 [P] Regression of R174's "none needed" rows: `ctest -R "proof_e_flow|factory_run_check|role_output_budget_check|role_fallback_check|role_loop_resume_check|mg4048_verb_reply_refused|proof_e_gui|claude_cli_flags|claude_cli_invoker|claude_cli_mg4067_reply_kept|factory_cli_route"` green (`cli.factory_cli_route` holds `factory_truncated_empty.jsonl` as `truncated`, FR-002) (ticked by hand from MidiGenesis-tmp/t1-build-logs/cutoff-targeted1.log, spec-handover/mg-4619/green.log and P<n>.log)
- [x] T029 Plant run: apply each of P1-P13 and P11b from `C:/GIT/MidiGenesis-tmp/spec-handover/mg-4619/` in turn, run its named test, record red (test name and failing line), and revert. Save the results beside the patches. All 14 must go red (ticked from the test logs P1.log to P11b.log and P13.log of 2026-12-24 there, each with its named test red, and P12-2026-12-26.log at 432cb8db7c: test_verb_reply_kept cutOffWriteNotResent red. The P12.log of 2026-12-24 was green: the test did not count the sends then)
- [ ] T030 Final targeted run (cycle-time rule 2) after the last `git merge main`: (a) this feature's tests `ctest --preset agent-ninja-release -R "claude_cli_stream|verb_reply_kept|claude_cli_studio_route|proof_e_flow|factory_run_check|role_tool_use_check"`, (b) the touched areas' suites (src/gui, src/qt, src/orchestration, src/ai tests and the studio suite), (c) `ctest --preset agent-ninja-product`, because tests/ and the fixtures change
- [ ] T031 Ledger: a wording note on MG-4619's acceptance ("same normalizeResponse" → the API route's refusal at the verb route; research.md D3), through `mg_ledger wording`

## Dependencies and execution order

- Phase 1 → Phase 2 → Phase 3 (US2) → Phase 4 (US1; its case (b) and P12 use the transport mapping from T016) → Phases 5 and 6
  (independent of each other) → Phase 7.
- US3 (T021-T022) and US4 (T023-T026) touch disjoint files and can run in parallel after Phase 2. T024 needs T010.
- Within a story: the test task, then its plant described, then the implementation; each test must be red before the change.

## Parallel examples

- T002 and T003 beside T001.
- T023 and T025 together (different test files); T021 beside them.

## Implementation strategy

MVP is US1 together with the transport part of US2 (T013, T016, T019, T020): it stops the live harm. Then US3 and US4,
then the polish phase. One commit per logical step.

## Plant list (patch descriptions; files P1.patch..P13.patch and P11b.patch in C:/GIT/MidiGenesis-tmp/spec-handover/mg-4619/)

| Plant | FR | Patch | Red test |
|---|---|---|---|
| P1 | FR-001 | put back `stop = "end_turn"` when no stop was reported (claude_cli_stream.cpp) | test_claude_cli_stream `inferredStopReason` (missing stop_reason) |
| P2 | FR-002 | remove the `cli.empty_reply` failure | test_claude_cli_stream `emptyResult` |
| P3 | FR-003 | fail an ok MaxTokens reply in the reader | test_claude_cli_stream `maxTokensKept` |
| P4 | FR-004 | remove the MaxTokens/context mapping (cli_verb_transport.cpp) | test_verb_reply_kept `cliCutOffReplyNotUsed`, whole-chart row |
| P5 | FR-005 | pass `cli.empty_reply` as ok "" | test_verb_reply_kept `cliEmptyReplyNotDeclined` |
| P6 | FR-006 | drop `stop_reason` / `stop_reason_inferred` from studioCliCallRecord | test_claude_cli_studio_route record checks |
| P7 | FR-007 | remove the `cutOff` refusal (sentence_song.cpp) | test_proof_e_flow `cutOffWriteNeverOnDraft` case (a), no stop_reason |
| P8 | FR-008 | skip the repair length check (chart_repair.cpp) | test_proof_e_flow `cutRepairBlockRefused` (row `M A4 4 C5 4`, stopReported false) |
| P9 | FR-009 | drop the Ask notice (ai_verb_panel.cpp) | test_verb_reply_kept `askNoStopReasonMarked` |
| P10 | FR-010 | drop the no-stop/no-end classify rule (factory_run.cpp) | factory_run_check no-stop cut chart |
| P11 | FR-011 | remove `case StopReason::None` (toolloop.cpp:162) | role_tool_use_check no-stop answer |
| P11b | FR-011 | drop `None` from the final-turn check (toolloop.cpp:304) | role_tool_use_check no-stop final turn |
| P12 | FR-012 | resend once on `route.cli.reply_cut_off` (brief_editor.cpp dispatcher) | test_verb_reply_kept `cutOffWriteNotResent` (`programStarts()` 1) |
| P13 | FR-013 | write the reply text into the call record | test_claude_cli_studio_route no-text record check (marker search over the record line) |

## Gate 4c review (2026-12-25)

- T005, T019, T027, T029-T031 stay open: owner texts T1-T6 wait for the owner's yes (checklist CHK017/CHK019 too), the plant run and final targeted run are not recorded, the ledger wording note is not written.
