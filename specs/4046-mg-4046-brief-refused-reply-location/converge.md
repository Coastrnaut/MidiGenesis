# MG-4046: requirement by requirement

Each row was judged by reading the code and the assertion. Whether the tests pass is in C:/GIT/MidiGenesis-tmp/spec-texts-logs/locks-20261222/results/MG-4046-results.md.

| Requirement | Code | Assertion read | Verdict |
|---|---|---|---|
| FR-001 | `src/gui/brief_editor.cpp:810` (void ProofEPanel::noteUnusedReplies) | `tests/gui/test_verb_reply_kept.cpp:632` (briefReplyIsNamed): reason first, path last, and the file holds the reply | met |
| FR-002 | one line for each entry of `replies_` | `tests/gui/test_proof_e_gui.cpp:304` (everyReplyOfASendIsListed): two replies, saved or not; one reply gives no list; an earlier send is not in it | met |
| FR-003 | `src/gui/brief_editor.cpp:827` (void ProofEPanel::openReplyFolder): only the folder is given on | `briefReplyIsNamed`: the folder is opened by the person only; one request; song and record of the run without the path | met |
| FR-004 | `src/gui/brief_editor.cpp:814` (const bool there = ) | `tests/gui/test_proof_e_gui.cpp:389` (savedReplyThatIsGone), `tests/gui/test_verb_reply_kept.cpp:689` (unsavedBriefReply): "could not be saved", no path, no button; `stoppedCodeSendKeepsThePlace`: the same for a reply that was complete when the person stopped the send | met |
| FR-005 | `src/gui/brief_editor.cpp:819` (with private parts removed.) | `tests/gui/test_proof_e_gui.cpp:376` (privatePartsRemoved) | met |
| FR-006 | an entry only for a reply with text or a file; `showResult` names nothing for a kept song | `tests/gui/test_proof_e_gui.cpp:452` (sendWithoutText), `tests/gui/test_proof_e_gui.cpp:354` (usedReplyIsNotNamed) | met |
| FR-007 | `src/gui/cli_verb_transport.cpp:102` (out.replyFile = r.replyPath.toStdString();  // MG-4046); `src/qt/cli_studio_route.cpp:592` (out.stoppedWithReply = ) says that it arrived, also when it is not saved | `tests/gui/test_verb_reply_kept.cpp:707` (stoppedCodeSendKeepsThePlace): saved, not saved, none arrived; `tests/qt/test_claude_cli_mg4067_reply_kept.cpp:118` (cancelKeepsUnused): what the route says in the three cases | met |
| FR-008 | `src/gui/brief_editor.cpp:831` (could not be opened.) | `briefReplyIsNamed`: the button takes the focus by Tab (its place in the order is not tested), spoken name, Space; `savedReplyThatIsGone`: folder gone, and refused by the system | met |
| FR-009 | one panel in both places, one result for both ways to reach Claude | `briefReplyIsNamed`: Claude API and Claude Code beside an open song folder, Claude API in the window for a new song. Claude Code in that window is not tested | met |
| FR-010 | `src/gui/brief_editor.cpp:446` (shown.replace(c, QString(c) + kMayWrapHere)) | `tests/gui/test_proof_e_gui.cpp:433` (longPathWraps): the narrowest width with the path is not above that without | met |
| SC-001 | as FR-001, FR-003 | `briefReplyIsNamed`: both ways, one key | met |
| SC-002 | as FR-004, FR-006 | `unsavedBriefReply`, `savedReplyThatIsGone`, `sendWithoutText` | met |
| SC-003 | as FR-003 | `briefReplyIsNamed`: sends, song, record | met |
| SC-004 | none, it is about the tests | planted fault 4046a in C:/GIT/MidiGenesis-tmp/spec-texts-logs/locks-20261222/results/MG-4046-results.md | met |
| AC-1 | as FR-001, FR-003 | `briefReplyIsNamed` | met |
| AC-2 | as FR-004 | `unsavedBriefReply`, `savedReplyThatIsGone` | met |
