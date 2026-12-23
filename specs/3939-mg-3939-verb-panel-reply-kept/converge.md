# MG-3939: requirement by requirement

Each row was judged by reading the code and the assertion. Whether the tests pass is in C:/GIT/MidiGenesis-tmp/spec-texts-logs/locks-20261222/results/MG-3939-results.md.

| Requirement | Code | Assertion read | Verdict |
|---|---|---|---|
| FR-001 | `src/ai/api_verb_route.cpp:194` (void ApiVerbRoute::saveReply), called before the outcome is judged; the Claude Code route saves by MG-3588 | `tests/ai/budget/api_verb_route_check.cpp:289` (void replyFileCase): also for a failed call that brought text | met |
| FR-002 | the kept reply of `src/gui/ai_verb_panel.cpp:380` (keptReplyText) | `tests/gui/test_verb_reply_kept.cpp:304` (void TestVerbReplyKept::refusedReply): three failures on two connections, the text shown and copied equals the reply; `tests/gui/test_verb_reply_kept.cpp:394` (unreadableReply), `tests/gui/test_verb_reply_kept.cpp:377` (failedCallWithText) | met |
| FR-003 | `src/gui/ai_verb_panel.cpp:383` (keptReplyPlace) | `refusedReply`: reason at the start, place at the end, the file equal byte for byte; "only in this window": `tests/gui/test_verb_reply_kept.cpp:427` (unsavedReplyIsAskedAboutBeforeTheNextSend); a redacted file is not called full: `tests/gui/test_verb_reply_kept.cpp:408` (privatePartsAreOnlyInTheWindow) | met |
| FR-004 | `src/gui/ai_verb_panel.cpp:424` (mayLoseReply) | next request: `unsavedReplyIsAskedAboutBeforeTheNextSend`; button, Escape and window frame: `tests/gui/test_verb_reply_kept.cpp:476` (newSongThatCannotBeStored); main window: `tests/gui/test_verb_reply_kept.cpp:510` (mainWindowAsksBeforeClosing); no question when a file holds it: `tests/gui/test_verb_reply_kept.cpp:454` (savedReplyAsksNothing) | met |
| FR-005 | none of the new steps calls the transport | `refusedReply`: one call, the song with its locks equal | met |
| FR-006 | `saveReply` redacts and writes beside the call records | `replyFileCase`: address, key and user name are gone; `tests/gui/test_verb_reply_kept.cpp:581` (archiveHoldsNoReply): outside the song folder, in no entry of the archive | met |
| FR-007 | `src/gui/ai_verb_panel.cpp:432` (The reply was not deleted) | `tests/gui/test_verb_reply_kept.cpp:550` (deleteTheReply): No, a file that cannot be removed, Yes; the call record is unchanged | met |
| FR-008 | standard buttons with names | `refusedReply`: focus by Tab, Space, no naming defect | met |
| SC-001 | as FR-002, FR-003 | `refusedReply`, 6 rows | met |
| SC-002 | as FR-005 | `refusedReply` | met |
| SC-003 | as FR-004 | `newSongThatCannotBeStored`: asked once for each try to close, No keeps the text | met |
| SC-004 | as FR-006 | `archiveHoldsNoReply` | met |
| SC-005 | none, it is about the tests | planted fault 3939a in C:/GIT/MidiGenesis-tmp/spec-texts-logs/locks-20261222/results/MG-3939-results.md | met |
| AC-1 | as FR-002, FR-003 | `refusedReply` | met |
| AC-2 | as FR-004 | `unsavedReplyIsAskedAboutBeforeTheNextSend`, `newSongThatCannotBeStored`, `mainWindowAsksBeforeClosing` | met |
| AC-3 | as FR-005 | `refusedReply` | met |
| AC-4 | as FR-006, FR-007 | `replyFileCase`, `archiveHoldsNoReply`, `deleteTheReply` | met |
