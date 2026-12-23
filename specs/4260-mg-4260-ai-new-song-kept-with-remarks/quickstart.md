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
| in the line above Send, forget the panel's own song (`recordSong`) | `openSongPanelSaysTheCopyBeforeSending` |
| in `~MainWindow`, free the consent record before the panels (the state of main) | `closingTheWindowAfterAPreview` in `test_verb_api_route_follows_limits`: the program crashes |
| the API session that was made before a song was opened stays in use (in `StudioAiConnection`, don't compare the open song) | the same test, at the send after the song was opened: the call is in no song's record |

   The five gaps that the reader found, all in `test_verb_reply_kept`:

| Fault | Test |
|---|---|
| in the answer box, treat a paid answer to a question like a stand-in's | `paidQuestionAnswerStays` |
| in the panel, let `resultGone` empty such an answer | the same test |
| in the panel, leave out the question about a running request | `runningPaidRequestIsAskedAbout`, `newSongWindowClosesAfterTheStop`, `mainWindowClosesAfterTheStop` |
| in the brief part, say "Nothing was kept" for a song on the draft line | `briefPartSaysWhereTheSongIs`; `everyReplyOfASendIsListed` in `test_proof_e_gui` |
| in the new-song window, don't connect the Apply of the brief part | `briefPartStoresTheNewSong` |
| in the new-song window, close after every stored song | `storedSongKeepsTheWindowForOtherAnswers` |
| in the Claude Code transport, don't hand over the text of a stopped answer | `stoppedWholeAnswerThatWasNotSaved` |

   The second reading (its repairs aren't built yet):

| Fault | Test |
|---|---|
| in the panel, let another kind of request empty the running one | `anotherRequestLeavesTheRunningOne` in `test_verb_reply_kept` |
| on the first page, let Create reach the window of a running request | `createOnTheFirstPageLeavesTheRunningRequest` |
| in the brief part, leave the mark "applied" on an answer whose song is gone | `briefAnswerWhoseSongIsGone`, 4 rows |
| in `StudioAiConnection`, stop the running request at every change (`retire`) | `changedSettingsLeaveTheRunningRequest` in `test_verb_api_route_follows_limits`, the first 6 rows |
| there, forget a session that was left | the same test, `cap, then offline` |
| in the stream reader, drop what came | `test_stream`, `test_streaming_claude`; `partOfABrokenStreamIsShown` shows the panel's half |
| in the kept transcript, leave the part out | `core` session record check |

   Reader AA (2026-12-23), as patches in `MidiGenesis-tmp/spec-handover/planted-4260-*.patch` (`git apply`, run the test, `git apply -R`):

| Patch | Fault | Test |
|---|---|---|
| `planted-4260-unstreamed-failure.patch` | without streaming, a transport failure hands nothing over | `test_streaming_claude`: `unstreamedBrokenAnswerIsHandedOver`, `unstreamedTimeoutKeepsWhatCame`, `unstreamedTooLargeAnswerIsHandedOverAsFarAsRead` |
| `planted-4260-abort-drops.patch` | the deadline drops the bytes that came before it aborts | `unstreamedTimeoutKeepsWhatCame` |
| `planted-4260-unreadable.patch` | a body that can't be read hands nothing over | `unstreamedUnreadableAnswerIsHandedOver` |
| `planted-4260-too-large-cleared.patch` | a body over the limit is emptied | `unstreamedTooLargeAnswerIsHandedOverAsFarAsRead` |
| `planted-4260-send-after-refused-apply.patch` | the edit branch of Apply keeps the request | `refusedApplyLeavesSendOff` in `test_verb_reply_kept` |
| `planted-4260-send-old-song.patch` | Send doesn't compare the song with the preview's | `songChangedAfterThePreviewSendsNothing` |
| `planted-4260-songgone-stale-only.patch` | only a stale Apply makes the brief part's answer unsaved | `briefAnswerWhoseSongIsGone`, row `disk Apply` |
| `planted-4260-personal-after-run.patch` | the question about personal details after a new run | `personalQuestionCancelKeepsTheSong` |
| `planted-4260-retire-no-reason.patch` | the stop by a setting reads "Cancelled." | `changedSettingsLeaveTheRunningRequest`, rows `offline`, `local only`, `host removed`, `cap, then offline` |
| `planted-4260-why-only-when-cancelled.patch` (converge T065) | a retired route names its setting only for a call that ended cancelled | `core.api_verb_route`: the `retire_why_network` case |
| `planted-4260-brief-stop-unnamed.patch` (reader HH 1) | the brief part drops the words of a stop by a setting | `test_verb_api_route_follows_limits`: `briefPartNamesTheSettingThatStopped` |
| `planted-4260-second-apply-unsaved.patch` (reader HH 2) | a working Apply after a refused one leaves the answers unsaved | `test_verb_reply_kept`: `secondApplyStoresTheAnswer` |

4. By hand, optional: studio with Claude Code as the AI, make a new song, look for the line that names the file.
