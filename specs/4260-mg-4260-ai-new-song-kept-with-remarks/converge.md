# Converge MG-4260
Date: 2026-12-24 · Commit: fc642405e1 · Batch: batch-05 (outside converge, decision 446, dialogue A, A3; 5b)
Outcome: gaps
Reader: outside converge reader, batch 05

Entry points (studio): (V) dock tab "AI verbs" `src/gui/studio_shell.cpp:1320-1339` -> `AiVerbPanel`; Send `src/gui/ai_verb_panel.cpp:212` ->
`confirmSend` :567 -> worker :631 -> `src/gui/api_verb_transport.cpp:57,120` -> `src/ai/api_verb_route.cpp:240` (or `src/gui/cli_verb_transport.cpp:134`
-> `src/qt/cli_studio_route.cpp:617`) -> `AiVerbPanel::reply` :648 -> `checkVerbReply` (`src/ai/verb_reply.cpp`) -> preview `src/gui/ai_verb_preview.cpp`
/ `notUsed` :396 -> `AiAnswerBox` (`src/gui/ai_answer_box.cpp`); Apply :216 -> `applyResult` :834. (N) Create on the simple page with no song open
`studio_shell.cpp:1343-1360` -> `AiNewSongWindow` (`src/gui/ai_new_song_window.cpp:51` panel, :55 `setRecordSong`, :63 `store` :106, :71 `reject`).
(B) the brief part inside the panel (`ProofEPanel`/`src/gui/brief_editor.cpp`). (W) `MainWindow::closeEvent` `src/gui/mainwindow.cpp:3605-3614`.
Settings: `src/gui/ai_connection.cpp:799,811,1192,1224` (retire, keep running request). Chain checks: `src/qt/provider_factory.cpp:24-50` (`refusedText`).
Gate tests (all tier_gate, Passed in test-product.log): `test_ai_verbs_gui` #1535, `test_simple_mode` #1808, `test_verb_reply_kept` #1855,
`test_verb_api_route_follows_limits` #1854, `test_mg4048_verb_reply_refused` #1674, `test_api_verb_route` #1539, `core.api_verb_route` #539,
`core.ai_verbs` #598, `test_proof_e_gui` #1749, `test_proof_d_cases` #1748, `test_streaming_claude` #1366, `test_stream` #1262,
`test_claude_cli_mg4067_reply_kept` #1287, `test_mg4207_session_record` #1690, `core.mg4207_session_record_standalone` #807.

| ID | Entry-point caller (file:line chain) | Gate test (labels, result) | User-facing promise text (checked by) | Gap |
|----|----|----|----|----|
| FR-001 | V/N -> `verb_reply.cpp:612-625` (remarks to `warnings`, never a refusal) | `core.ai_verbs` (20 and 36 steps applied), `test_ai_verbs_gui` `shortRowSongIsAppliedWithItsRemark` (Passed) | - | - |
| FR-002 | `ai_verb_preview.cpp:82-83` "Remarks (the result can be applied):" | `core.ai_verbs` (filled-row text "36 steps, bars here have 16; filled with 12 rests to 3 bars", test :138), `shortRowSongIsAppliedWithItsRemark` (Passed) | "Remarks (the result can be applied):" (`shortRowSongIsAppliedWithItsRemark`) | - |
| FR-003 | Apply create -> `applyResult` :846-852 `importChart` | `shortRowSongIsAppliedWithItsRemark` (notes after Apply), `core.ai_verbs` (notes equal to the compiled chart) (Passed) | - | - |
| FR-004 | `verb_reply.cpp:138,470,612` "no END OF SONG line: the chart is cut off" | `core.ai_verbs` :161-167 (with and without markers; not a decline) (Passed) | "no END OF SONG line: the chart is cut off" (`core.ai_verbs`) | - |
| FR-005 | `verb_reply.cpp:312,467` `newFindings(before, after)` by content | `core.ai_verbs` (section and whole-song edit with a short row; old remark not new) (Passed) | "Other remarks:" (`ai_verb_preview.cpp:56`) | - |
| FR-006 | unchanged lock/selection/field/echo checks in `verb_reply.cpp` | `core.ai_verbs` (error, change outside, lock refuse as before), `test_ai_verbs_gui` `refusedByRuleOrStaleKeepsAnswer` (Passed) | - | - |
| FR-007 | `reply` :648-697 hands every text to the box; API route `api_verb_route.cpp:326` (`refusedText` too); unstreamed body `src/qt/claude.cpp`/`src/qt/llm.cpp` | `test_ai_verbs_gui` `refusedSongShowsWholeAnswer`, `test_streaming_claude` `unstreamed…` (four cases), `test_api_verb_route` `partOfAnAnswerIsShown` (Passed) | "This answer is only in this window. ..." (`ai_answer_box.cpp:172`; `test_verb_reply_kept` `refusedReply`) | - |
| FR-008 | Save button `ai_answer_box.cpp:80-84` -> `save` :178; private-parts line :30-39 | `refusedSongShowsWholeAnswer` (file byte for byte, failed save), `test_verb_reply_kept` `privatePartsAreOnlyInTheWindow` (Passed) | "Sav&e the answer as a file...", "The answer was not saved: %1. It is still here.", "This answer holds e-mail addresses, file paths or keys (%1). A file that you save will hold them too." (those tests) | - |
| FR-009 | `AiAnswerBox::mayDrop` :247 (save/discard/go back, default Go back :206); callers Send :582, Cancel :476, close :405, N :71-77, W :3605 | `test_ai_verbs_gui` `droppingAsksBeforePaidAnswerIsLost`, `test_simple_mode` `closingAsksBeforePaidAnswerIsLost`, `test_verb_reply_kept` `paidQuestionAnswerStays`, `unsavedBriefReply`, `secondApplyStoresTheAnswer` (Passed) | "This answer was paid for and is only in this window. If you go on, it is lost." (`test_verb_reply_kept`) | - |
| FR-010 | API route writes no file (`api_verb_route.cpp:240-330`); place line :172 | `test_api_verb_route` `apiAnswerIsNotStoredByItself`, `core.api_verb_route` `replyIsNotStoredCase`, `test_verb_reply_kept` `apiReplyIsStoredNowhere` (Passed) | as FR-007 | - |
| FR-011 | MG-4207 chain writes; panel `sayEncryptedCopy` :778-796; failed append named `mainwindow.cpp:269`; no-encrypt text `src/gui/transcript_controls.cpp:215` | `test_api_verb_route` `transcriptsOnKeepEncryptedCopy` (:252, :260), `test_mg4207_session_record` (Passed) | "An encrypted copy is in this song's transcripts." / "No encrypted copy was kept. Transcripts are on for this song; Tools > Transcripts says whether this computer can encrypt." (`test_api_verb_route`) | - |
| FR-012 | `cli_verb_transport.cpp:117-124` (route file), `unusedReply`; panel :679-680 | `test_ai_verbs_gui` `routeFileIsNamed`, `test_proof_d_cases`, `test_verb_reply_kept` `stoppedWholeAnswerThatWasNotSaved`, `test_claude_cli_mg4067_reply_kept` (Passed) | "Cancelled. ... The answer had arrived whole, but it could not be saved on this computer." (`stoppedWholeAnswerThatWasNotSaved`) | - |
| FR-013 | one `record(...)` per call in `reply`/`applyResult` | `refusedSongShowsWholeAnswer` (one request, one outcome), `core.ai_verbs` (cut-off is refused) (Passed) | - | - |
| FR-014 | request, consent, caps unchanged; preview without remarks unchanged (`ai_verb_preview.cpp:82` only with warnings) | `shortRowSongIsAppliedWithItsRemark` (no new lines without remarks) (Passed) | - | - |
| FR-015 | names in `ai_answer_box.cpp:44-82`; docs/guides/ai-composer.md:213 "The answer in the AI panel", docs/guides/privacy-security.md "What is kept" | `refusedSongShowsWholeAnswer`, `test_verb_reply_kept` `refusedReply` (focus, `namingDefects`) (Passed); guide pages by reading | the guide pages (not checked by a test) | - |
| FR-016 | one `AiAnswerBox` per panel :180; Show/Copy/Delete :85-94 | `test_verb_reply_kept` `refusedReply`, `deleteTheReply` (Passed) | as MG-3939 | - |
| FR-017 | `mayDrop` :250-252 (stand-in asked unless Cancel) | `test_verb_reply_kept` `unsavedReplyIsAskedAboutBeforeTheNextSend`, `paidQuestionAnswerStays` (Passed) | - | - |
| FR-018 | `onDisk` :211-218 compares content | `test_verb_reply_kept` `savedReplyAsksNothing`, `apiReplyIsStoredNowhere` (Passed) | - | - |
| FR-019 | `reply` :724-726 `CandidateFlow::open` failure -> `notStored` | `test_verb_reply_kept` `refusedReply` row "store" (Passed) | "The result could not be kept (%1): %2. ..." (`refusedReply`) | - |
| FR-020 | MG-4207 writer only; panel reads `recordedExchange` :657 | `test_verb_api_route_follows_limits` `oneAnswerGivesOneRowAndOneTranscript` (planted second writer) (Passed) | - | - |
| FR-021 | `src/gui/copy_notice.cpp` (`tell`, `stillTrue` :58); `confirmSend` :569-572 refuses on change | `test_verb_api_route_follows_limits` `newSongWindowNamesTheSongThatKeepsACopy`, `openSongPanelSaysTheCopyBeforeSending` (Passed) | "Nothing was sent: whether the open song keeps a copy has changed since this preview. ..." (`ai_verb_panel.cpp:570`) | - |
| FR-022 | `ai_connection.cpp:811-822` `retireStaleVerbApiRoute` on a different open song | `test_verb_api_route_follows_limits` (send after a song was opened is in its record; `closingTheWindowAfterAPreview`) (Passed) | - | - |
| FR-023 | `provider_factory.cpp:50` `refusedText` -> `api_verb_route.cpp:326` -> box | `test_mg4048_verb_reply_refused` `chainRefusedReplyKept` (Passed) | - | - |
| FR-024 | call record without words | `test_mg4048_verb_reply_refused` (calls.jsonl and budget journal searched), `core.api_verb_route` `replyIsNotStoredCase` (Passed) | - | - |
| FR-025 | `refusedText` separate from `text` (`provider_factory.cpp:24-50`); box shows plain text | `test_mg4048_verb_reply_refused` (Passed) | - | - |
| FR-026 | `mayStopRequest` `ai_verb_panel.cpp:414-437`; N `ai_new_song_window.cpp:76-80`; W `mainwindow.cpp:3608-3614` | `test_verb_reply_kept` `runningPaidRequestIsAskedAbout`, `newSongWindowClosesAfterTheStop`, `mainWindowClosesAfterTheStop` (Passed) | "A paid request to the AI is still running. If you stop it, it may be charged all the same, ..." / "Keep the window open" default (`runningPaidRequestIsAskedAbout`) | - |
| FR-027 | brief part draft-line text in `brief_editor.cpp`, `AiAnswerBox::setDraftLine` :152, :171 | `test_verb_reply_kept` `briefPartSaysWhereTheSongIs`, `test_proof_e_gui` `everyReplyOfASendIsListed` (Passed) | "The song of this answer is the draft line %1 of the open song. ..." (`briefPartSaysWhereTheSongIs`) | - |
| FR-028 | N `store` :106-147 (chart song, edit as it stands), `notStored` :87 | `test_verb_reply_kept` `briefPartStoresTheNewSong`, `newSongThatCannotBeStored` (Passed) | "The new song was not stored: %1" (`ai_verb_panel.cpp:894`) | - (open question T068, model of an edit, is MG-4146's) |
| FR-029 | `store` :148-157 `mayCloseNow`, stays with folder and reason | `test_verb_reply_kept` `storedSongKeepsTheWindowForOtherAnswers` (Passed) | "This window stays open because of another answer or request of the AI." (that test) | - |
| FR-030 | kind list off while busy; Create on the first page leaves the running request | `test_verb_reply_kept` `anotherRequestLeavesTheRunningOne`, `createOnTheFirstPageLeavesTheRunningRequest` (Passed) | - | - |
| FR-031 | `brief_editor.cpp` applied mark taken back | `test_verb_reply_kept` `briefAnswerWhoseSongIsGone` (4 rows), `unusedBriefAnswerOutlivesOtherWrites`, `personalQuestionCancelKeepsTheSong` (Passed) | - | - |
| FR-032 | API: `ai_connection.cpp:799` retire with reason -> `api_verb_route` `route.api.stopped_by_settings` -> panel :661-667; brief part `brief_editor.cpp:724`. Claude Code: `cli_studio_route.cpp:800-801` rewrites a stop by Offline/Local only to a `net.offline`/`net.local_only` failure, so `cli_verb_transport.cpp:106-114` (`route.cli.stopped_by_settings`) is reached only for a cancel | API: `test_verb_api_route_follows_limits` `changedSettingsLeaveTheRunningRequest` (11 rows), `briefPartNamesTheSettingThatStopped`, `core.api_verb_route` `retire_why_network` (Passed). Claude Code half: no gate test (no test names `route.cli.stopped_by_settings`) | "Stopped (route.api.stopped_by_settings): %2. Nothing was written and nothing will be resent." (`changedSettingsLeaveTheRunningRequest`:841) | partial: the Claude Code half is untested in both parts of the panel and does not give the code FR-032 names |
| FR-034 | `applyResult` :874-876 (`request_.reset()`); `confirmSend` :573-580 compares `headToken()` | `test_verb_reply_kept` `refusedApplyLeavesSendOff`, `songChangedAfterThePreviewSendsNothing` (Passed) | "Nothing was sent: the song changed after this preview, so its answer could not be applied. Press Prepare for a new preview." (`songChangedAfterThePreviewSendsNothing`) | - |
| FR-033 | `src/ai/provider/stream.cpp`, `resilience.cpp`, `src/qt/claude.cpp` hand on the part; box as FR-023 | `test_stream`, `test_streaming_claude`, `test_mg4048_verb_reply_refused` `partOfABrokenStreamIsShown`, `core.mg4207_session_record_standalone` (Passed) | - | - |
| SC-001 | as FR-001..003 | `core.ai_verbs`, `shortRowSongIsAppliedWithItsRemark` (Passed) | - | - |
| SC-002 | as FR-007/FR-008/FR-013 | `refusedSongShowsWholeAnswer`, `refusedByRuleOrStaleKeepsAnswer`, `test_verb_reply_kept` `refusedReply` (Passed) | - | - |
| SC-003 | as FR-009 | `droppingAsksBeforePaidAnswerIsLost`, `closingAsksBeforePaidAnswerIsLost`, `test_verb_reply_kept` (Passed) | - | - |
| SC-004 | as FR-010 | `apiAnswerIsNotStoredByItself`, `apiReplyIsStoredNowhere`, `test_mg4048_verb_reply_refused` (call records and journal; T067 scope note) (Passed) | - | - |
| SC-005 | as FR-014 | `shortRowSongIsAppliedWithItsRemark` (Passed) | - | - |
| SC-006 | as FR-021 | `newSongWindowNamesTheSongThatKeepsACopy`, `openSongPanelSaysTheCopyBeforeSending` (Passed) | - | - |
| SC-007 | as FR-023..025 | `test_mg4048_verb_reply_refused` (Passed) | - | - |
| SC-008 | as FR-026 | `runningPaidRequestIsAskedAbout`, `newSongWindowClosesAfterTheStop`, `mainWindowClosesAfterTheStop` (Passed) | - | - |
| SC-009 | as FR-027 | `briefPartSaysWhereTheSongIs` (Passed) | - | - |
| SC-010 | as FR-009/FR-028/FR-029 | `test_verb_reply_kept` (brief-part and new-song cases) (Passed) | - | - |
| SC-011 | as FR-032 | `changedSettingsLeaveTheRunningRequest` (API rows) (Passed) | - | partial with FR-032 (Claude Code rows absent) |
| SC-012 | as FR-033/FR-007 | `test_stream`, `test_streaming_claude` `unstreamed…`, `partOfABrokenStreamIsShown` (Passed) | - | - |
| SC-013 | as FR-015 | `refusedSongShowsWholeAnswer`, `refusedReply` (Passed); guide pages by reading | - | - |

## Gaps
1. FR-032 / SC-011, Claude Code half: a Claude Code request stopped by Offline or Local only reaches the panel as the failure
   `net.offline`/`net.local_only` (its text still names the setting and says it may be charged), not as `route.cli.stopped_by_settings`;
   the branch that sets that code (`src/gui/cli_verb_transport.cpp:106-114`) is reached only for a cancel, and no gate test covers the
   Claude Code half in either part of the panel. Appended as T069 (Phase 14: Convergence).
Record notes: every task box in tasks.md is unticked although the code and tests named are present and passed; T068 (does an AI edit stored
by the new-song window name its model) remains open for MG-4146 and is not a requirement of FR-028's text.
