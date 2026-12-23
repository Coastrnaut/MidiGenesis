# Quickstart: MG-4260

No step contacts an AI. All answers come from stand-ins in the tests.

1. Build the tests and run the programs (from the build's folder, offscreen for Qt):
   `ctest -C Release -R "ai_verbs|test_api_verb_route|test_verb_api_route_follows_limits|test_verb_reply_kept|test_proof_e_gui|api_verb_route_check|mg4207|mg4048|mg4131|test_simple_mode|proof_d|transcript" --output-on-failure`
2. Expected: all pass. First list the names with `-N`; an empty list isn't a pass.
3. Planted faults, one at a time; the named test has to fail:

| Fault | Test |
|---|---|
| in the check of a new song, put every finding into `diagnostics` | `core` ai verbs: short row; `shortRowSongIsAppliedWithItsRemark` |
| in the panel, don't open the answer's text after a refusal | `refusedSongShowsWholeAnswer` |
| in the answer box, let `mayDrop` always say yes | `closingAsksBeforePaidAnswerIsLost` |
| in the panel, don't pass the route's file to the box | `routeFileIsNamed` |
| in the answer box, don't fill the line about private parts | `privatePartsAreOnlyInTheWindow` |
| in `ApiVerbRoute::send`, write the reply to a file | `replyIsNotStoredCase`, `refusedReply` (API rows) |
| in the outermost checks (`src/qt/provider_factory.cpp`), drop the words of a refused reply | `test_mg4048_verb_reply_refused` (`chainRefusedReplyKept`) |
| in the panel, don't show the answer of a call that failed | the same test, both rows |
| in `ApiVerbRoute::send`, put the reply into the closing record | the same test, both rows; `replyIsNotStoredCase` |
| a second writer beside the chain (planted inside the test) | `oneAnswerGivesOneRowAndOneTranscript` |
| in the check of edits, compare the number of findings | `core` ai verbs: edits with a short row |
| in the new-song window, don't tell the panel which song is open (`setRecordSong`) | `newSongWindowNamesTheSongThatKeepsACopy` |
| the API session that was made before a song was opened stays in use (in `StudioAiConnection`, don't compare the open song) | the same test, at the send after the song was opened: the call is in no song's record |

4. By hand, optional: studio with Claude Code as the AI, make a new song, look for the line that names the file.
