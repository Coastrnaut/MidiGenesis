# Tasks: A plan cut off at the output limit is reported as cut by song create and provider send

**Input**: Design documents from `specs/4205-mg-4205-cut-reply-is-named-by-song-create/`

**Prerequisites**: plan.md, spec.md, research.md, data-model.md, contracts/cut-reply.md, quickstart.md

**Tests**: requested (each AC needs a test on the user's way with a planted fault). No build in this run: the code is
compiled and run in the second shared round.

**Organization**: by user story. The shared dispatch (Phase 2) blocks all three stories.

## Format: `[ID] [P?] [Story] Description`

## Phase 1: Setup

- [X] T001 Confirm the branch fix/cut-reply-named is based on main 837576e347 and that no other agent owns src/cli/studio/studio_provider.cpp, studio_provider.h or studio_song.cpp (owned-files list of the brief)

## Phase 2: Foundational (the shared dispatch)

- [X] T002 In src/cli/studio/studio_provider.h add the optional last parameter `std::string* receivedOnError = nullptr` to `dispatchProvider` and document it: set to the reply text when a delivered reply is refused (cut or malformed); the run manifest never holds text
- [X] T003 In src/cli/studio/studio_provider.cpp, after `p.provider->send(req)`, write `stop_reason` (`ai::stopReasonName`) and `stop_reason_raw` for a delivered reply and `cut` (true for `ai::StopReason::MaxTokens`, or a failure with code `response.truncated`)
- [X] T004 In src/cli/studio/studio_provider.cpp refuse a cut before any text check: outcome `cut`, code `studio.provider.reply_cut`, `received_bytes`, `received_sha256`, message "the reply was cut at the output limit (stop reason S, N bytes received) and was not used; " + terminal; settlement unchanged (Completed, the reply was delivered); set `*receivedOnError`
- [X] T005 In src/cli/studio/studio_provider.cpp add the one-fence step between the cut check and the JSON-object check (research R5: trimmed text, first line three backticks plus at most one word of letters, digits, `-` or `_`, last line exactly three backticks, no other line starting with three backticks, inner text a JSON object); on a match use the inner text and set `fence_removed` true, else `fence_removed` false; a malformed reply also sets `received_bytes`, `received_sha256` and `*receivedOnError`

## Phase 3: User Story 1 - A cut plan is not taken as finished (P1)

**Goal**: song create refuses a cut plan, keeps and names it, and names every reply's stop reason.

**Independent test**: `core.mg4205.cut_reply` (mode `cut` of r6_studio_song_flow_check), the song-create cases.

- [X] T006 [US1] In src/cli/studio/studio_song.cpp keep a `replies` array of the plan request: one {`turn`, `stop_reason`, `fence_removed`} per delivered reply (turn 0 first, 1 repair), taken from the dispatch manifest on success and from `manifestOnError` on a delivered refusal; write it to `out["plan"]["replies"]` and to the flow record `rec["replies"]`
- [X] T007 [US1] In src/cli/studio/studio_song.cpp pass `&received` to `dispatchProvider`; after a cut build `received` {`text`, `bytes`, `sha256`, `stop_reason`, `turn`}, store it as `rec["cut_reply"]` (saveFlow) and add `received` and `replies` to the error result `er`; the error message adds "the received text is kept as received in this result and as cut_reply in the flow record of draft D" (analyze U1)
- [X] T008 [US1] In src/cli/studio/studio_song.cpp let `--fallback offline` follow outcome `cut` as it follows `provider_failure` (reason `the plan request failed (studio.provider.reply_cut)`), with `received` kept in the result; map `studio.provider.reply_cut` to `ai::FailureKind::LimitExceeded` in `failedResponse`
- [X] T009 [US1] Update the comment of `planReplyText` in src/cli/studio/studio_song.cpp (the dispatch now passes a fenced object's inner text)
- [X] T010 [US1] In tests/cli/studio/song/song_flow_check.cpp let `mockScript` take an optional stop reason per reply, and add mode `cut` with the song-create cases: cut whole plan (exit 10, `studio.provider.reply_cut`, `received` text equals the scripted text, sha256 and bytes match, `replies` [{0, max_tokens}], one call, main unchanged, `cut_reply` in `song status`) [planted: the stop reason ignored -> exit 0, source model]; same with `--fallback offline` (exit 0, announced reason names reply_cut, `received` kept) [planted: received dropped]; `end_turn` plan (exit 0, `plan.replies[0].stop_reason` end_turn) [planted: replies left empty]; a cut empty reply (0 bytes) and a cut non-JSON reply (reply_cut, not malformed_reply); the error message names where the text is kept; a reply with `stop_reason` "" is named `none` and one with "zzz" `unknown`, both handled as today (analyze U1, C1)
- [X] T011 [US1] In tests/cli/studio/song/song_flow_check.cpp add the repair case: a broken first plan (end_turn) and a cut repair reply end with reply_cut, `replies` names turns 0 and 1, `received.turn` 1, two calls
- [X] T012 [US1] Register `core.mg4205.cut_reply` in tests/core/CMakeLists.txt next to core.r6_studio_song_fallback_announced (`mg_core_tests r6_studio_song_flow_check cut "${PROJECT_SOURCE_DIR}" "${CMAKE_CURRENT_BINARY_DIR}/r6_studio_song"`, PASS_REGULAR_EXPRESSION `r6_studio_song_flow_check: OK`, TIMEOUT 600); the program mg_core_tests already has a test-honesty entry

## Phase 4: User Story 2 - provider send says the reply was cut (P1)

**Goal**: provider send names the stop reason and refuses a cut with the received text.

**Independent test**: `core.mg4205.cut_reply`, the provider-send cases.

- [X] T013 [US2] In src/cli/studio/studio_provider.cpp `cmdProviderSend`: pass `&received`; on `studio.provider.reply_cut` set `inv.errorResult` to {`received` {text, bytes, sha256, stop_reason, turn 0}, `stop_reason`, `cut` true} and still write the content-free run file
- [X] T014 [US2] In src/cli/studio/studio_provider.cpp add `stop_reason`, `stop_reason_raw`, `cut`, `fence_removed`, `received_bytes`, `received_sha256` to the provider send output schema of the catalog (open schema, descriptions only)
- [X] T015 [US2] In tests/cli/studio/song/song_flow_check.cpp mode `cut`: provider send with a cut reply (exit 10, reply_cut, `received.text` equals the script, run file outcome `cut`, `stop_reason` max_tokens, no `text` or `reply` key anywhere in the run file) [planted: the stop reason ignored -> `sent` true]; a normal reply (exit 0, `stop_reason` end_turn in result and run file)

## Phase 5: User Story 3 - A plan in one code fence is read (P2)

**Goal**: exactly one fence around a JSON object is taken off and named.

**Independent test**: `core.mg4205.cut_reply`, the fence cases.

- [X] T016 [US3] In tests/cli/studio/song/song_flow_check.cpp mode `cut`: the correct plan inside ```` ```json ... ``` ```` is the model plan with `plan.replies[0].fence_removed` true and the same `text_sha256` as the bare plan [planted: no fence step -> malformed_reply]; prose before the fence and two fences are refused as malformed_reply [planted: a fence taken off around prose]; a broken plan in one fence gets the repair turn (two calls, `replies` two entries)

## Phase 6: Polish & cross-cutting

- [X] T017 [P] docs/cli/README.md: `studio.provider.reply_cut` (exit 10), `stop_reason`, `cut` and `fence_removed` in the run file and results, `received` and `plan.replies`, the fallback after a cut
- [X] T018 List the records to regenerate for the lead (CLI reference and catalog for the provider send output schema; exit-code docs if their check reads codes)
- [X] T019 Converge: specs/4205-mg-4205-cut-reply-is-named-by-song-create/converge.md, a table of each FR, SC and AC to file:line or test, or the gap; send the tip, regex (with the album bible tests as a regression check of the shared dispatch, analyze C2) and "new configure needed" to the second shared round

## Dependencies

- T001 → T002..T005 (Phase 2) → US1 (T006..T012), US2 (T013..T015), US3 (T016) → T017..T019.
- US2 and US3 depend only on Phase 2; US1's test file is shared with US2 and US3, so their test tasks run in order.

## Parallel examples

- T017 (docs) can be written beside T013..T016.
- T013/T014 (studio_provider.cpp) and T006..T009 (studio_song.cpp) touch different files once Phase 2 is done.

## Implementation strategy

MVP is Phase 2 plus US1 (a cut plan is never taken as finished); US2 and US3 follow in the same change, since all three
share one test mode and one product gate.

## Phase 7: Convergence

- [X] T020 Build the branch in the second shared round, run the regex of converge.md, then run each planted fault named in tests/cli/studio/song/song_flow_check.cpp cutMode and see core.mg4205.cut_reply fail per SC-001..SC-004 (missing)
- [X] T021 Cover the provider failure `response.truncated` (refused as cut at src/cli/studio/studio_provider.cpp:481) with a test, or record in the spec why a mock cannot give it, per spec Edge Cases (partial)

## Phase 8: Convergence (lead correction 2026-12-22)

- [X] T022 Keep only the facts of a cut reply in the flow record (cut, stop_reason, bytes, sha256, turn), never its text, and say in the message that the text is not kept in the song and how to keep it, in src/cli/studio/studio_song.cpp, per MG-4131 FR-014 and FR-003 (contradicts)
- [X] T023 Test that the cut text is found in no stored draft of any branch and not in song status, in tests/cli/studio/song/song_flow_check.cpp, planted fault the first version that stored the text, per FR-003 (missing)
- [X] T024 Correct the run-file sentence of docs/cli/README.md: mock and replay record the sent text on purpose (MG-1281), and it never left the computer (partial)
- [X] T025 Prove the privacy promise by bytes: cli.mg4205.cut_privacy searches every file of an on-disk song folder (database, -wal, exports, audit, attempts, run file) for a marker that stands only in the cut reply, in tests/cli/studio/song/song_launch_check.cpp and tests/cli/CMakeLists.txt, per FR-003 (missing)

## Phase 9: Convergence

Written on 2026-12-23 after an independent reader's finding (without `--json` the text was lost); not compiled, so every box
stays open until the build has run.

- [X] T026 Print the text of a cut reply between two marker lines on standard output when a command fails without `--json` (`cutReplyBlock` and `emit` in src/cli/studio/studio_core.cpp, `Invocation::cutReply` in src/cli/studio/studio_core.h, set in src/cli/studio/studio_song.cpp and src/cli/studio/studio_provider.cpp) per FR-007 (partial: written)
- [X] T027 Return the text also when a later step of the command fails, in both modes (`withCutReply` in src/cli/studio/studio_core.cpp) per FR-007 and US1/AC5 (partial: written)
- [X] T028 Tests without `--json` in tests/cli/studio/song/song_flow_check.cpp (song create, provider send, empty cut, malformed reply, offline fallback, later error) and in tests/cli/studio/song/song_launch_check.cpp (no byte in the song folder) per SC-005 (partial: written)
- [X] T029 Build, run the regex of converge.md, then apply each patch planted-4205-plain-error-silent.patch and planted-4205-later-error-loses-text.patch (C:/GIT/MidiGenesis-tmp/spec-handover) and see core.mg4205.cut_reply fail per FR-007 (missing)
- [X] T030 (Closed: carried by MG-4296 (lead decision 2026-12-23).) Decide whether the album bible, which refuses a cut reply through the same dispatch, gives its text back too (mock and replay only today; a lead decision, probably an own id) per the Assumptions (partial)

T020 and T026 to T029 run on 2026-12-23 in trial/reader-fixes-1 (4b33fa6408): converge.md, "Run". T030: carried
by MG-4296 (lead decision 2026-12-23).
