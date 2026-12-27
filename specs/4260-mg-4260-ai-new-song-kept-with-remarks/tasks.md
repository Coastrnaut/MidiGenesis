# Tasks: An AI's new song with only remarks is kept, and a paid answer is never lost (MG-4260)

**Input**: Design documents from `specs/4260-mg-4260-ai-new-song-kept-with-remarks/`

**Prerequisites**: plan.md, spec.md, research.md, data-model.md, contracts/answer-of-the-ai.md, quickstart.md

**Tests**: asked for by the ledger; one planted fault for each acceptance point.

**Boxes**: a task whose code isn't compiled yet stays open.

## Phase 1: Setup

- [ ] T001 Bind MG-4260 to this folder with `mg_ledger bind` after the id is in `.autonomy/ledger.json` (after the gate; done by the lead or on the lead's word)

## Phase 2: Foundational

- [ ] T002 Add `VerbCheck::warnings` and `holdsChartText` to `include/midigenesis/ai/verbs.h` and `src/ai/verb_reply.cpp`
- [ ] T003 Add `recordedExchange` (first `exchange`, see T032) to `VerbSendResult` (the file is `replyFile` of MG-3939) in `src/gui/ai_verb_transport.h`
- [ ] T004 Write the answer box with text, place line, Save and `mayDrop` in `src/gui/ai_answer_box.h` and `src/gui/ai_answer_box.cpp` (rules in data-model.md)

## Phase 3: User Story 1 - A new song with only remarks can be used (P1)

**Goal**: only errors and a missing end refuse a new song; the filled row is named before Apply.

**Independent Test**: stand-in answers with a 20-step and a 36-step row; same notes as `midi-export`.

- [ ] T005 [US1] Test in `tests/core/test_ai_verbs.cpp`: 20 and 36 steps can be applied, remark text, notes equal to the compiled chart; a cut-off song without markers is refused and not a decline
- [ ] T006 [US1] Test `shortRowSongIsAppliedWithItsRemark` in `tests/gui/test_ai_verbs_gui.cpp`: Apply on, row and rests in the preview, notes after Apply; without remarks the preview has none of the new lines (FR-014)
- [ ] T007 [US1] Split errors and remarks of a new song in `src/ai/verb_reply.cpp`
- [ ] T008 [US1] List the remarks in `src/gui/ai_verb_preview.cpp`; unchanged text without remarks

## Phase 4: User Story 2 - A refused answer can be read and saved (P1)

**Goal**: the whole answer beside the reasons, and a file on request.

**Independent Test**: stand-in song with an error; shown text and file equal the answer; one request.

- [ ] T009 [US2] Test `refusedSongShowsWholeAnswer` in `tests/gui/test_ai_verbs_gui.cpp`: text, reasons, file byte for byte, a failed save, one request, one outcome; the new controls have names and take the keyboard focus (FR-015)
- [ ] T010 [US2] Test `refusedByRuleOrStaleKeepsAnswer` in `tests/gui/test_ai_verbs_gui.cpp`: a change outside the selection and a stale Apply keep the answer
- [ ] T011 [US2] Add `showRefused` in `src/gui/ai_verb_preview.h` and `src/gui/ai_verb_preview.cpp`
- [ ] T012 [US2] Give every answer to the box and open it after every refusal in `src/gui/ai_verb_panel.h` and `src/gui/ai_verb_panel.cpp`
- [ ] T013 [US2] Pass on text that came with a failure or before a cancel in `include/midigenesis/ai/api_verb_route.h` and `src/ai/api_verb_route.cpp`

## Phase 5: User Story 3 - A paid answer isn't thrown away by accident (P1)

**Goal**: a question before a paid answer is dropped; the stored file is named; an encrypted copy when transcripts are on.

**Independent Test**: stand-ins for both routes; close the window.

- [ ] T014 [US3] Test `droppingAsksBeforePaidAnswerIsLost` in `tests/gui/test_ai_verbs_gui.cpp`: Cancel, Send and a Prepare that drops a usable song ask; go back, save, failed save, discard; no question for a stand-in, a saved, an applied and a filed answer
- [ ] T015 [US3] Test `closingAsksBeforePaidAnswerIsLost` in `tests/gui/test_simple_mode.cpp`: the new-song window by Close, Escape and X, and the studio window; an applied song whose folder can't be made counts as unsaved again
- [ ] T016 [US3] Test `routeFileIsNamed` in `tests/gui/test_ai_verbs_gui.cpp` and the route's own file in `tests/gui/test_proof_d_cases.cpp`
- [ ] T017 [US3] Test `apiAnswerIsNotStoredByItself` and `transcriptsOnKeepEncryptedCopy` in `tests/gui/test_api_verb_route.cpp`; also `partOfAnAnswerIsShown` for a call that failed on the way
- [ ] T018 [US3] Superseded by T032: no writer of its own; the chain of MG-4207 keeps the encrypted copy
- [ ] T019 [US3] Pass on `recordedExchange` in `src/gui/api_verb_transport.cpp` and the text of a cancelled call in `src/gui/cli_verb_transport.cpp`
- [ ] T020 [US3] Ask in Send, Cancel and a Prepare that drops a usable result, say whether the encrypted copy was kept in `src/gui/ai_verb_panel.cpp`
- [ ] T021 [US3] Ask on closing, give the answer back after a failed store, and ask before a second Create in `src/gui/ai_new_song_window.h` and `src/gui/ai_new_song_window.cpp`
- [ ] T022 [US3] Ask every AI panel first in `closeEvent` of `src/gui/mainwindow.cpp`

## Phase 6: User Story 4 - An edit with only remarks can be used (P2)

**Goal**: new errors refuse, new remarks are shown.

**Independent Test**: stand-in edits with a short row, with an error, outside the selection, on a locked lane.

- [ ] T023 [US4] Test in `tests/core/test_ai_verbs.cpp`: section edit and whole-song change with a short row; an old remark isn't new; an error, a change outside and a lock refuse as before
- [ ] T024 [US4] Compare findings by content for both kinds of edit in `src/ai/verb_reply.cpp`

## Phase 7: Polish

- [ ] T025 [P] Describe what happens to an answer on each route in the user guide under `docs/guides/`
- [ ] T026 Run configure, build and the tests of quickstart.md; update the interface index if it asks for it
- [ ] T027 Run the planted faults of quickstart.md and note the failing tests in this folder

## Dependencies

- T002 before T007, T024 and T012; T003 before T012 and T019; T004 before T012.
- User Story 1 needs only the check and the preview. User Story 2 needs the box. User Story 3 needs User Story 2. User Story 4 needs T002.
- T026 needs a free machine (no gate); T027 comes after T026.

## Parallel work

- The core check (T005, T007, T023, T024), the transcript helper (T018) and the guide (T025) touch different files from the panel.

## Strategy

First User Story 1: paid songs stop being refused for a short row. Then 2 and 3 together, then 4.

## Phase 8: One rule with MG-3939

- [ ] T028 Merge 5d5cefd573: the answer box takes over Show, Copy, Delete and the question of MG-3939 (`src/gui/ai_answer_box.*`, `src/gui/ai_verb_panel.*`)
- [ ] T029 No automatic file on the API route (`src/ai/api_verb_route.cpp`); unused API answers of the brief part are offered in `src/gui/brief_editor.cpp`
- [ ] T030 Tests for the brief part: an unused API answer is shown, can be saved, and is asked about before the next Send and before closing, in `tests/gui/test_verb_reply_kept.cpp`; planted fault: the box isn't made
- [ ] T031 As the lead decided on 2026-12-23 (table in spec.md), bring the expectations of MG-3939 for the API route up to the merged rule (`tests/gui/test_verb_reply_kept.cpp`, `tests/ai/budget/api_verb_route_check.cpp`, `tests/gui/test_proof_e_gui.cpp`), drop `replyFile` from `SendOutcome`; amendments for MG-3939 and MG-4046
- [ ] T032 Merge MG-4207 (fef635768e): one writer for transcripts (FR-020); test `oneAnswerGivesOneRowAndOneTranscript` in `tests/gui/test_verb_api_route_follows_limits.cpp` counts rows and transcripts, and a planted second writer is counted as two
- [ ] T033 Say in the box and in the guide that a crash or a power cut loses an unsaved API answer (`src/gui/ai_answer_box.cpp`, `docs/guides/ai-composer.md`)
- [ ] T034 Say above Save and in the question whether e-mail addresses, file paths or keys were found (`src/gui/ai_answer_box.cpp`); test `privatePartsAreOnlyInTheWindow`
- [ ] T035 Say in the preview of the new-song window that the open song keeps an encrypted copy, and name it (`src/gui/copy_notice.*`, `src/gui/ai_verb_panel.cpp`, `src/gui/brief_editor.cpp`, `src/gui/ai_new_song_window.cpp`); test `newSongWindowNamesTheSongThatKeepsACopy` in `tests/gui/test_verb_api_route_follows_limits.cpp`
- [ ] T036 Keep a call in the record of the song that is open when it is prepared (`src/gui/ai_connection.*`, `src/ai/api_verb_route.*`, `src/gui/mainwindow.cpp`); the same test covers a song opened after the preview

## Phase 9: One rule with MG-4048 and MG-4131

- [ ] T037 `StructuredResponse::refusedText` (`include/midigenesis/ai/provider.h`), filled by the outermost checks in `src/qt/provider_factory.cpp` together with the row number, read by `src/ai/api_verb_route.cpp`; case in `tests/ai/budget/api_verb_route_check.cpp`; planted fault: the words are dropped (FR-023, FR-025)
- [ ] T038 Merge 717cfd14e8 and bring `tests/gui/test_mg4048_verb_reply_refused.cpp` up to FR-023 and FR-024; planted faults: the box stays empty; the words are written to a record

## Phase 10: The reader's five gaps (lead's decisions of 2026-12-23)

- [ ] T039 Ask about every paid answer, also one to a question and a decline, and keep it through another kind of request and Prepare (`src/gui/ai_answer_box.*`, `src/gui/ai_verb_panel.cpp`; FR-009, FR-018); test `paidQuestionAnswerStays`
- [ ] T040 Ask while a paid request runs, and close when it has stopped (`src/gui/ai_verb_panel.*`, `src/gui/brief_editor.*`, `src/gui/ai_new_song_window.*`, `src/gui/mainwindow.cpp`; FR-026); tests `runningPaidRequestIsAskedAbout`, `newSongWindowClosesAfterTheStop`, `mainWindowClosesAfterTheStop`
- [ ] T041 Say where the brief part's song is, and that an archive holds it (`src/gui/brief_editor.cpp`, `src/orchestration/sentence_song.*`; FR-027); test `briefPartSaysWhereTheSongIs`
- [ ] T042 Store every applied song of the new-song window (`src/gui/ai_new_song_window.*`, `src/gui/ai_verb_panel.*`, `src/gui/brief_editor.*`; FR-028); test `briefPartStoresTheNewSong`
- [ ] T043 Keep the new-song window open while another answer or request is unsettled (`src/gui/ai_new_song_window.cpp`; FR-029); test `storedSongKeepsTheWindowForOtherAnswers`
- [ ] T044 Show a Claude Code answer that was whole when it was stopped and couldn't be saved (`src/qt/cli_studio_route.cpp`, `src/gui/cli_verb_transport.cpp`, both parts of the panel; FR-012); tests `stoppedWholeAnswerThatWasNotSaved`, `test_claude_cli_mg4067_reply_kept`
- [ ] T045 Bring `test_ai_verbs_gui`, `test_proof_e_gui` and the Claude Code row of `briefReplyIsNamed` up to the table in spec.md
- [ ] T046 Guide: the question about a running request, answers to questions, the draft line (`docs/guides/ai-composer.md`)
- [ ] T048 Say it also in the AI verbs of the open song and in its brief part (`src/gui/copy_notice.*`; FR-021); test `openSongPanelSaysTheCopyBeforeSending` in `tests/gui/test_verb_api_route_follows_limits.cpp`, red before the change
- [ ] T049 Closing the studio after a preview over the Claude API must not crash (`~MainWindow` in `src/gui/mainwindow.cpp`; edge case in spec.md); test `closingTheWindowAfterAPreview` in the same file, red before the change
- [ ] T047 Run the second table of planted faults in quickstart.md and note the failing tests in this folder

## Phase 11: The second reading (lead's decisions of 2026-12-23)

Written on 2026-12-23 and not built; nothing here is ticked before a run.

- [ ] T050 [US3] Tests `anotherRequestLeavesTheRunningOne` and `createOnTheFirstPageLeavesTheRunningRequest` in `tests/gui/test_verb_reply_kept.cpp` (FR-030)
- [ ] T051 [US3] Nothing takes a running request away (`src/gui/ai_verb_panel.*`, `src/gui/ai_new_song_window.cpp`, `src/gui/studio_shell.cpp`; FR-030)
- [ ] T052 [US3] Test `briefAnswerWhoseSongIsGone` (4 rows) in `tests/gui/test_verb_reply_kept.cpp` (FR-031)
- [ ] T053 [US3] Take "applied" back when the brief part's song is gone (`src/gui/brief_editor.*`; FR-031)
- [ ] T054 [US3] Test `changedSettingsLeaveTheRunningRequest` (11 rows) in `tests/gui/test_verb_api_route_follows_limits.cpp` (FR-032, SC-011)
- [ ] T055 [US3] Let the running request finish after a change, stop it for Offline, Local only, a removed host and a withdrawn consent, and say it (`src/gui/ai_connection.*`, `src/gui/ai_verb_panel.*`, `src/gui/brief_editor.*`, `src/gui/api_verb_transport.*`; FR-032); amendments for MG-4105 and MG-4106
- [ ] T056 [US2] Tests: the part that came in `tests/unit/test_stream.cpp` and `tests/qt/test_streaming_claude.cpp`, `partOfABrokenStreamIsShown` in `tests/gui/test_mg4048_verb_reply_refused.cpp`, the encrypted copy in `tests/core_standalone/mg4207_session_record_check.cpp` (FR-033, SC-012)
- [ ] T057 [US2] Hand on the part of a broken stream (`src/ai/provider/stream.cpp`, `src/ai/provider/resilience.cpp`, `src/qt/claude.cpp`, `src/ai/consent/audit.cpp`; FR-033)
- [ ] T058 Name MG-624's local draft in `docs/guides/privacy-security.md`; describe FR-030 to FR-033 in `docs/guides/ai-composer.md`
- [ ] T059 Run the third table of planted faults in quickstart.md

## Phase 12: Reader AA (lead's decisions of 2026-12-23)

Written on 2026-12-23 and not built; nothing here is ticked before a run.

- [ ] T060 [US2] Without streaming, hand over the body as far as it came, marked as not complete; keep the size limit and say the rest wasn't read (`src/qt/llm.cpp`, `src/qt/claude.cpp`; FR-007, FR-033, SC-012); four `unstreamed…` cases in `tests/qt/test_streaming_claude.cpp`
- [ ] T061 [US2] Send stays off after a refused Apply of an edit, and Send compares the song with the preview's (`src/gui/ai_verb_panel.cpp`; FR-034); tests `refusedApplyLeavesSendOff`, `songChangedAfterThePreviewSendsNothing`
- [ ] T062 [US3] Every refused Apply of the brief part makes its answer unsaved; the question about personal details before a new run (`src/gui/brief_editor.*`; FR-031); row `disk Apply`, test `personalQuestionCancelKeepsTheSong`
- [ ] T063 [US3] Name the setting that stopped a request (`include/midigenesis/ai/api_verb_route.h`, `src/ai/api_verb_route.cpp`, `src/gui/api_verb_transport.cpp`, `src/gui/cli_verb_transport.cpp`, `src/gui/ai_connection.cpp`, `src/gui/ai_verb_panel.cpp`; FR-032; the Claude Code half has no panel test yet); `changedSettingsLeaveTheRunningRequest`, `core.api_verb_route`
- [ ] T064 Run the fourth table of planted faults in quickstart.md (reader AA)

## Phase 13: Convergence

- [ ] T065 When the route was retired with a reason (Offline, Local only, a removed host) and the call then ends as a network failure because MG-4227's watch in `src/qt/llm.cpp` aborted it (`net.uncertain_delivery`), name the setting (`route.api.stopped_by_settings` with its reason) and keep the transport's words as the detail (`src/ai/api_verb_route.cpp`); a core case in `tests/ai/budget/api_verb_route_check.cpp` and a row of `changedSettingsLeaveTheRunningRequest` through the real transport with its watch, red before the change, per FR-032 (partial)
- [ ] T066 The Tools > Transcripts message with no song open says "A song keeps no AI transcripts" (MG-4283's text, taken at the merge in `src/gui/mainwindow.cpp`), while songs keep encrypted transcripts when they are on (MG-4207); settle one text with MG-4283's contract item 5 and `tests/gui/test_transcripts_message.cpp`, per FR-011 (contradicts)
- [ ] T067 `test_mg4048_verb_reply_refused` now searches the words only in the call records (`calls.jsonl`) and the budget journal (lead, at the merge), while the table "Tests of MG-3939 and MG-4046 that changed" in spec.md says no file under the studio's test folder, the song's database included; bring the table in line by a wording note, or widen the search again, per SC-004 (contradicts)
- [ ] T068 The song as it stands that the new-song window stores for an edit without a folder (FR-028) commits as the person's manual edit without a model (`storeSong` in `src/gui/ai_new_song_window.cpp`); confirm with MG-4146 whether an AI edit there must name its model, per FR-028 (partial)

## Phase 14: Convergence

- [ ] T069 Name the setting for a Claude Code request that Offline or Local only stopped, in both parts of the panel, with `route.cli.stopped_by_settings` as FR-032 says (today `src/qt/cli_studio_route.cpp:800-801` turns the stop into a `net.offline`/`net.local_only` failure, so the branch at `src/gui/cli_verb_transport.cpp:106-114` is reached only for a cancel), and add a Claude Code row to `changedSettingsLeaveTheRunningRequest` or `briefPartNamesTheSettingThatStopped` in `tests/gui/test_verb_api_route_follows_limits.cpp` per FR-032 (partial)
