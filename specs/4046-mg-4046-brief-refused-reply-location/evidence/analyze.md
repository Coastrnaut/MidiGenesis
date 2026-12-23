# MG-4046: analysis of spec, plan and tasks

Read on 2026-12-22 after the code was written; the build and the tests are still open. V is `tests/gui/test_verb_reply_kept.cpp`, P is
`tests/gui/test_proof_e_gui.cpp`.

| Requirement | Task | Test that meets it, or the gap |
|---|---|---|
| FR-001 | T004, T006 | V `briefReplyIsNamed`: reason first, path last, the file holds the reply |
| FR-002 | T005, T006 | P `everyReplyOfASendIsListed`: declined and refused repair, first reply saved or not |
| FR-003 | T004, T006 | V `briefReplyIsNamed`: the folder once, one request, song and record without the path |
| FR-004 | T007, T008, T009 | V `unsavedBriefReply`; P `savedReplyThatIsGone` |
| FR-005 | T005, T006 | P `privatePartsRemoved` |
| FR-006 | T005, T008 | P `usedReplyIsNotNamed`, `sendWithoutText` |
| FR-007 | T003, T005 | V `stoppedCodeSendKeepsThePlace` (the outcome is given by the test; that a stop saves the reply is the test of MG-4067) |
| FR-008 | T004, T008 | V `briefReplyIsNamed`: name, Tab, Space; P `savedReplyThatIsGone`: folder gone, system refuses |
| FR-009 | T004 | V `briefReplyIsNamed`: Claude API, Claude Code, window for a new song. Gap: Claude Code in the window for a new song is not a row of its own |
| FR-010 | T012 | P `longPathWraps` |
| SC-001 | T004 | as FR-001 and FR-003 |
| SC-002 | T007, T008 | not saved, deleted, no text |
| SC-003 | T004 | requests and song; the record has no path |
| SC-004 | T011 | open: planted fault 4046a |

The person's way: the panel and its button, offscreen, over both routes. Findings, fixed in the spec: FR-003 spoke of the named file, but no file is
named when the last reply was not saved; the wrapping of a long path had no requirement, and the label did not do it.
