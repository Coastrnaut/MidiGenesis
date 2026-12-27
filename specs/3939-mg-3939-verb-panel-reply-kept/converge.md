# Converge MG-3939
Date: 2026-12-24 · Commit: fc642405e1 · Batch: batch-05 (outside converge, decision 446, dialogue A, A3; 5b)
Outcome: gaps
Reader: outside converge reader, batch 05

Read against spec.md as changed by amendments/001.md (Claude API: no reply file; FR-004 for every unused API reply; FR-006 replaced).
Common entry chain (studio): `src/gui/studio_shell.cpp:1320-1339` (dock tab "AI verbs" creates `AiVerbPanel`) -> Send button
`src/gui/ai_verb_panel.cpp:212` -> `confirmSend` :571 -> transport `send` on a worker (:631) -> `src/gui/api_verb_transport.cpp:57,120`
-> `src/ai/api_verb_route.cpp:240`, or `src/gui/cli_verb_transport.cpp:134` -> `src/qt/cli_studio_route.cpp:617` -> watcher finished
`ai_verb_panel.cpp:204` -> `AiVerbPanel::reply` :648 -> `notUsed` :396 -> `AiAnswerBox` (`src/gui/ai_answer_box.cpp`).
New-song window: `studio_shell.cpp:1353` (Create on the simple page, no song open) -> `src/gui/ai_new_song_window.cpp:51` (panel), :63 `store`, :71 `reject`.
Gate tests: `test_verb_reply_kept` (tier_gate, Passed, test-product.log #1855); `core.api_verb_route` (tier_gate, Passed, #539);
`test_api_verb_route` (tier_gate, Passed, #1539).

| ID | Entry-point caller (file:line chain) | Gate test (labels, result) | User-facing promise text (checked by) | Gap |
|----|----|----|----|----|
| FR-001 | Claude Code: chain -> `cli_studio_route.cpp:822` `keepNewCallFile(...replies...)` before the reply returns; `cli_verb_transport.cpp:123-124` hands `replyFile`. API (amended): `api_verb_route.cpp:240` writes no file; `ai_verb_panel.cpp:653-656` shows the words as they came, before `checkVerbReply` :692 | `test_verb_reply_kept` (tier_gate, Passed): `refusedReply` CC rows file == reply, API rows `!inAnyFile`; `apiReplyIsStoredNowhere`; `core.api_verb_route` (tier_gate, Passed) | "The full reply is saved in %1. You can show or copy it below." / "This answer is only in this window. ... Save it as a file to keep it." (`ai_answer_box.cpp:167,172`; checked by `refusedReply`) | - |
| FR-002 | `reply` :648 -> refusal :692-697, not stored :733-743, apply refused `applyResult` :834-876 (via `preview_ applyRequested` :216) -> `notUsed` :396 -> `AiAnswerBox::setUnused`; Show/Copy `ai_answer_box.cpp:85-93` | `test_verb_reply_kept` `refusedReply` (6 rows), `failedCallWithText`, `unreadableReply`, `newSongThatCannotBeStored` (tier_gate, Passed) | "Sho&w the reply" / "Cop&y the reply", "The full reply was copied." (`ai_answer_box.cpp:58,92,144`; `refusedReply` uses the buttons and clipboard) | - |
| FR-003 | `notUsed` :401 status = reason + `whereText()`; `AiAnswerBox::updateWhere` :162-175; full-file test `onDisk` :211-218 (byte compare) | `test_verb_reply_kept` `refusedReply` (startsWith reason, endsWith place, `aiVerbReplyPlace` text), `savedReplyAsksNothing` (Passed) | "The reply was refused (%1): %2. The song is unchanged." etc. (`ai_verb_panel.cpp:696,741,856`; checked by `refusedReply`) | - |
| FR-004 | next Send: `confirmSend` :582 `mayDrop(Send)`; new-song window: `ai_new_song_window.cpp:71-77` -> `mayLoseReply` :405; studio: `mainwindow.cpp:3605-3614` `closeEvent` -> `mayLoseReply`; `AiAnswerBox::mayDrop` :247, default button "Go back" :206 | `test_verb_reply_kept` `unsavedReplyIsAskedAboutBeforeTheNextSend`, `newSongThatCannotBeStored`, `mainWindowAsksBeforeClosing`, `savedReplyAsksNothing`, `refusedReply` (API asked) (Passed) | "This answer was paid for and is only in this window. If you go on, it is lost." (`ai_answer_box.cpp:195`; `refusedReply` compares `kLost`); "Nothing was sent. The earlier reply is kept above." (:583, `unsavedReplyIsAskedAboutBeforeTheNextSend`); "Not closed: an AI request is running, or an AI reply is only in this window." (`mainwindow.cpp:3613`, `mainWindowAsksBeforeClosing`) | - |
| FR-005 | the refusal branches only call `record`/`notUsed`; no transport call after `send`; `applyResult` refuses before any write | `test_verb_reply_kept` `refusedReply`: calls == 1, song dump unchanged (Passed) | "...nothing is resent." / "nothing is sent again." (`ai_verb_panel.cpp:688,741`; `refusedReply` checks reason prefixes) | - |
| FR-006 | Claude Code: `cli_studio_route.cpp:146-147,820-822` (`<project>/provider/claude-cli/replies`, MG-3588). API (amended): nothing written; private-parts line `ai_answer_box.cpp:30-39`. Archive: studio export -> `StudioDocument::exportArchive` | `test_verb_reply_kept` `archiveHoldsNoReply` (no "replies" entry, marker absent, file outside song folder), `privatePartsAreOnlyInTheWindow` (Passed) | "This answer holds e-mail addresses, file paths or keys (%1). A file that you save will hold them too." (:39; `privatePartsAreOnlyInTheWindow`) | - |
| FR-007 | Delete button `ai_answer_box.cpp:94` -> `remove` :220-245 (question, default No, failure keeps both) | `test_verb_reply_kept` `deleteTheReply` (No, unremovable file, Yes, API row, call record unchanged) (Passed) | "Delete the text of this reply and its file? The song and the record of the call stay." / "The reply was not deleted: %1 cannot be removed." / "The reply was deleted. The song is unchanged." (:226,239,244; `deleteTheReply`) | - |
| FR-008 | buttons with mnemonics and accessible names `ai_answer_box.cpp:44-82` | `test_verb_reply_kept` `refusedReply`: Tab focus, Space, `namingDefects` empty (Passed) | accessible names "Show or hide the full reply that was not used" etc. (`refusedReply` via `namingDefects`) | - |
| SC-001 | as FR-002/FR-003 | `test_verb_reply_kept` `refusedReply` 6 rows (3 failures x 2 connections) (Passed) | as FR-003 | - |
| SC-002 | as FR-005 | `test_verb_reply_kept` `refusedReply` (Passed) | - | - |
| SC-003 | as FR-004 | `test_verb_reply_kept` `newSongThatCannotBeStored` (asked once per close, No keeps text) (Passed) | as FR-004 | - |
| SC-004 | as FR-006 | `test_verb_reply_kept` `archiveHoldsNoReply` (Passed) | - | - |
| SC-005 | n/a (about the tests): the planted fault of amendment 001 (panel does not hand the reply to its answer box) | no recorded run at fc642405e1 or later in the feature folder: tasks.md T012 still says "SC-005 in the new code is still owed (amendment 001)" | - | not in the gate: the planted-fault run for the merged code is not recorded |

## Gaps
1. SC-005: the planted fault of amendment 001 (`planted-3939-sc005-panel-forgets.patch`) has no recorded result for the merged code;
   T012 still names it as owed. Appended as T013 in tasks.md (Phase 7: Convergence). No code gap was found.
