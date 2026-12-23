# MG-3939: test run and planted faults

22 December 2026, Windows, Release. The programs were built from a local test branch: main, the lock features of the same day and switches for the
planted faults (`MG_PLANT`), which are not on this branch. Without a switch the programs run as built from the branches. feat/locks-central was in
it at ae6205cfea, feat/locks-follow-up at df8baf8c6c.

## Tests

The tests of quickstart.md, no switch.

| Test | Result | Seconds |
|---|---|---|
| `ai.brief_form_check` | passed | 0.24 |
| `backlog.cap_0208.ac04_brief_plan_conflict_choice_recorded` | passed | 0.42 |
| `backlog.cap_0223.ac06_lyric_prosody_from_brief` | passed | 0.65 |
| `backlog.cap_0352.ac01_show_brief_adherence_constraint_load` | passed | 0.30 |
| `cli.brief_genre` | passed | 3.69 (*) |
| `cli.brief_genre_planted` | passed | 8.65 |
| `cli.compose.title_from_brief` | passed | 61.56 |
| `cli.r6_brief_robustness` | passed | 71.42 |
| `cli.request_reading_brief_mark` | passed | 8.20 |
| `cli.request_reading_brief_mark_planted` | passed | 6.85 |
| `composer.brief_genre_accepted` | passed | 0.41 |
| `composer.brief_genre_one_list` | passed | 0.26 |
| `composer.brief_genre_planted` | passed | 0.43 |
| `composer.brief_genre_unknown` | passed | 0.30 |
| `core.api_verb_route` | passed | 1.02 |
| `core.brief.tempo_beat_unit` | passed | 0.51 |
| `core.brief.tempo_words` | passed | 0.46 |
| `core.brief_adherence` | passed | 0.76 |
| `core.brief_personal` | passed | 0.37 |
| `core.composer_brief` | passed | 0.31 |
| `core.factory_brief` | passed | 1.99 |
| `core.factory_sent_brief` | passed | 1.31 |
| `core.proof_e_flow` | passed | 1.57 |
| `core.r6_plan_brief_conflict` | passed | 0.35 |
| `core.r6_plan_brief_scripted_approval` | passed | 0.38 |
| `evidence.brief_grammar` | passed | 3.24 (*) |
| `fullsong.fsb_brief` | passed | 27.42 |
| `governance.r6_brief_robustness_selftest` | passed | 1.73 |
| `test_ai_verbs_gui` | passed | 2.35 |
| `test_api_verb_route` | passed | 1.60 |
| `test_brief_panel` | passed | 4.31 |
| `test_brief_personal_gui` | passed | 1.56 |
| `test_claude_cli_studio_route` | passed | 11.27 |
| `test_cli_send_preview` | passed | 4.61 |
| `test_proof_e_gui` | passed | 4.32 |
| `test_simple_mode` | passed | 15.55 |
| `test_verb_reply_kept` | passed | 10.94 |

(*) Run in the shared build of batch Q at 8aff65a9b8: the local build does not have the program or has an older script of MG-4135.

## Planted faults

Each fault was switched on for one run of the tests that have to catch it, and was off again afterwards. "Rows" are the data rows of a
test function that failed; the first failing assertion is quoted.

| Fault | What is changed | For | What failed | First failing assertion |
|---|---|---|---|---|
| 3939a | the panel drops the kept reply after a refusal | AC-1 | `refusedReply` (6 rows: check, Claude API; check, Claude Code; store, Claude API; store, Claude Code; ...) | 'QFileInfo::exists(file)' was false |
| 3939a | the same | AC-1 | `failedCallWithText` | Actual (panel.keptReplyText()) : ""; Expected (QString("half of a reply")): "half of a reply" |
| 3939a | the same | AC-1 | `unreadableReply` | 'panel.statusText().startsWith("The reply could not be read; it cannot be applied. The full reply is saved in ")' was false (The reply could not be read; it cannot be applied.) |
| 3939a | the same | AC-1 | `privatePartsAreOnlyInTheWindow` | Actual (panel.keptReplyText().toStdString()): ""; Expected (reply) : "BEGIN EDIT s9.l1.p1\nPAT beatHalf KIT\nkick X... .... .... ....\nEND EDIT\nBEGIN CONTEXT BEFORE\nKICK bar=4 tick=5760 len=60 pitch=36 vel=119\nKICK bar=4 tick=6480 len=60 pitch=36 vel=120\nK |
| 3939a | the same | AC-1 | `unsavedReplyIsAskedAboutBeforeTheNextSend` | 'panel.statusText().endsWith(kOnlyHere)' was false (The reply was refused (ai.verb.unknown_target): the reply edits placement s9.l1.p1, which is not in the select) |
| 3939a | the same | AC-1 | `savedReplyAsksNothing` | Actual (panel.keptReplyText().toStdString()): ""; Expected (second) : "BEGIN EDIT s2.l1.p3\nPAT beatHalf KIT\nkick X... .... .... ....\nsnare .... .... X... ....\nhat (x.x.)x4\nEND EDIT\nBEGIN CONTEXT BEFORE\nKICK bar=1 tick=0 len=60 pitch=36 vel=100\nEND CONT |
| 3939a | the same | AC-1 | `newSongThatCannotBeStored` | 'win.statusText().contains("cannot be created in") && win.statusText().endsWith(kOnlyHere)' was false (The song folder cannot be created in C:/GIT/MidiGenesis-tmp/mg_studio_tests-ieugpX/songs (permissions or disk)) |
| 3939a | the same | AC-1 | `mainWindowAsksBeforeClosing` | 'panel->hasKeptReply()' was false (The reply could not be read; it cannot be applied.) |
| 3939a | the same | AC-1 | `deleteTheReply` | Actual (person.asked) size: 0; Expected (QStringList{"Delete the text of this reply and its file? The song and the record of the call stay."}) size: 1 |
| 3939a | the same | AC-1 | `archiveHoldsNoReply` | 'panel.hasKeptReply()' was false |
| 3939b | the API route does not save the reply | AC-2 | `api_verb_route_check.cpp` | a.ok && a.replyFileComplete && fs::path(a.replyFile) == replies / (a.callRecordId + ".txt") (line 337) |
| 3939b | the same | AC-2 | `refusedReply` (3 rows: check, Claude API; store, Claude API; apply, Claude API) | 'QFileInfo::exists(file)' was false |
| 3939b | the same | AC-2 | `failedCallWithText` | Actual (cli::readAll(panel.keptReplyFile())): ""; Expected (QByteArray("half of a reply")) : "half of a reply" |
| 3939b | the same | AC-2 | `unreadableReply` | 'panel.statusText().startsWith("The reply could not be read; it cannot be applied. The full reply is saved in ")' was false (The reply could not be read; it cannot be applied. The reply could not be saved: it is only in this window and) |
| 3939b | the same | AC-2 | `privatePartsAreOnlyInTheWindow` | 'saved.contains("[email]") && !saved.contains("someone@example.com")' was false |
| 3939b | the same | AC-2 | `savedReplyAsksNothing` | 'prepareSection(panel, *s.svc) && sendAndWait(panel)' was false |
| 3939b | the same | AC-2 | `deleteTheReply` | 'panel.hasKeptReply() && QFileInfo::exists(file)' was false |
| 3939b | the same | AC-2 | `archiveHoldsNoReply` | 'cli::readAll(panel.keptReplyFile()).contains(marker.c_str())' was false |
| 3939b | the same | AC-2 | `briefReplyIsNamed` (2 rows: Claude API; Claude API, window for a new song) | Actual (files.size()): 0; Expected (1) : 1 |
| 3939c | the question before a reply is lost is never asked | AC-3 | `privatePartsAreOnlyInTheWindow` | '!panel.mayLoseReply()' was false |
| 3939c | the same | AC-3 | `unsavedReplyIsAskedAboutBeforeTheNextSend` | '!panel.confirmSend()' was false |
| 3939c | the same | AC-3 | `savedReplyAsksNothing` | '!panel.mayLoseReply()' was false |
| 3939c | the same | AC-3 | `newSongThatCannotBeStored` | 'win.isVisible()' was false |
| 3939c | the same | AC-3 | `mainWindowAsksBeforeClosing` | '!w.close()' was false |
| 3939d | an edit reply that cannot be read counts as an answer | AC-1 | `unreadableReply` | 'panel.statusText().startsWith("The reply could not be read; it cannot be applied. The full reply is saved in ")' was false (Answered. Ask never changes the song.) |
