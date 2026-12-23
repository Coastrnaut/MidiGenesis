# MG-3939: requirement by requirement, with amendment 001

New on 2026-12-23; the version of 22 December proved the rule before amendment 001. Each row was judged by reading the code and the assertion.
All cases are in `tests/gui/test_verb_reply_kept.cpp` if no other file is named. The verdicts are for revision 5c8867df96, where they ran green
(the line beside T012 in tasks.md). Repairs after it (MG-4260, tasks T050 to T057) aren't built yet; "after" says what they add.

| Requirement | Code | Assertion read | Verdict |
|---|---|---|---|
| FR-001, Claude Code | the route saves each reply (MG-3588) | `refusedReply`, Claude Code rows: the file equals the reply | met |
| FR-001, Claude API (replaced) | `src/ai/api_verb_route.cpp` hands the words over and writes none | `replyIsNotStoredCase` in `tests/ai/budget/api_verb_route_check.cpp`; `refusedReply`, API rows: no file holds the reply | met |
| FR-002 | the answer box, `src/gui/ai_answer_box.cpp`; `AiVerbPanel::keptReplyText` | `refusedReply`: three failures on two connections, shown at once, hidden and shown again, the copy equals the reply; `unreadableReply`; `failedCallWithText` | met for these; after: another kind of request chosen while one runs (`anotherRequestLeavesTheRunningOne`), a stream that breaks (`partOfABrokenStreamIsShown`) |
| FR-003 | `AiAnswerBox::whereText` | `refusedReply`: the reason at the start, the place at the end | met |
| FR-004 | `AiVerbPanel::mayLoseReply`, `AiAnswerBox::mayDrop` | next request: `unsavedReplyIsAskedAboutBeforeTheNextSend`; window: `newSongThatCannotBeStored`; studio: `mainWindowAsksBeforeClosing`; no question when a file holds it: `savedReplyAsksNothing` | met for the verbs; after: the brief part when its song can't be applied any more (`briefAnswerWhoseSongIsGone`) |
| FR-005 | none of the steps calls the transport | `refusedReply`: one call, the song with its locks equal | met |
| FR-006 (replaced for the API) | nothing is written; the line about private parts in the box | `privatePartsAreOnlyInTheWindow`; `archiveHoldsNoReply`: neither the archive nor the song holds a reply | met |
| FR-007 | `src/gui/ai_answer_box.cpp`, "The reply was not deleted" | `deleteTheReply`: No, a file that can't be removed, Yes; the API row; the call record is unchanged | met |
| FR-008 | standard buttons with names | `refusedReply`: focus by Tab, Space, no naming defect | met |
| SC-001 | as FR-002, FR-003 | `refusedReply`, 6 rows | met |
| SC-002 | as FR-005 | `refusedReply` | met |
| SC-003 | as FR-004 | `newSongThatCannotBeStored`: asked once for each try to close, No keeps the text | met |
| SC-004 | as FR-006 | `archiveHoldsNoReply` | met |
| SC-005 | none, it is about the tests | the line beside T012 | partly: SC-005 in the new code is still owed (amendment 001) |
| AC-1 | as FR-002, FR-003 | `refusedReply` | met |
| AC-2 | as FR-004 | `unsavedReplyIsAskedAboutBeforeTheNextSend`, `newSongThatCannotBeStored`, `mainWindowAsksBeforeClosing` | met |
| AC-3 | as FR-005 | `refusedReply` | met |
| AC-4 | as FR-006, FR-007 | `archiveHoldsNoReply`, `deleteTheReply`, `privatePartsAreOnlyInTheWindow` | met |
