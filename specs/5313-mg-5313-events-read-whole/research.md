# Research: records that can be read only in part (MG-5313)

Read in the code at 2294b190e9 and in the documents named at the end. Nothing was run for this page. Where a statement is a conclusion and not a
quotation of the code or a document, it says so.

## 1. How a list breaks off today

The store reads a list row by row. SQLite answers each step with "a row", "done" or an error [S1]. Qt's `next()` answers "no more" for both
of the last two; only `lastError()` tells them apart [S2]. The list readers in src/workspace_qt/sqlite_store.cpp loop on `next()` and never
ask. An error at the first step is reported by `exec()` and is an error today. An error at a later step ends the list silently.

**Decision**: the reader notes the first later step that failed, for every list read through it, and gives it on demand (`whole()`,
[contract](contracts/records-whole.md)). The deciding places ask before they decide.

**Rationale**: opening a song and Undo read the same list (`DocumentBridge::attach` → `commitRecord`, src/workspace/service.cpp:131) and must not
refuse. One note covers the lists of sessions, tasks, versions and requests too, which the same decisions read.

**Alternatives considered**:
- An error from the list reader itself, as in MG-5309 for budgets and requests. Rejected: a song with a damaged list of events wouldn't open any more.
- A second, strict function beside each list reader. Rejected: five lists, and the next caller takes the wrong one without noticing.
- A check of the whole file before each request. Rejected: slow for large songs, and it doesn't see an error of a moment.

## 2. What the readers get in four situations

| Situation | What SQLite and the system do | What our readers return today | Seen by us? |
|---|---|---|---|
| **a. Another program holds the file** | Readers and writers of SQLite don't block each other in the journal mode that we use, with three exceptions: exclusive mode, clean-up at the last close, recovery after a crash. These give SQLITE_BUSY [S3, section 9]. The snapshot of a read is fixed at its first statement [S3, 2.2]; so BUSY comes at the start and not in the middle (conclusion). A program that isn't SQLite can lock a part of the file. On Windows the read is then tried again up to 10 times, with pauses that grow by 25 ms [S4], and ends as an input/output error | At the start: an error after the waiting time of 5 s (`busyTimeoutMs`). In the middle: **a shorter list, no error** | At the start yes. In the middle no: **this feature** |
| **b. Another program replaces the file while the song is open** | Windows doesn't allow an open database to be removed or renamed [S5, 2.5], so the usual way of replacing a file fails there. On macOS and Linux it works, and the open connection goes on with the old file [S5, 2.5]. Writing over the content in place isn't prevented; "nothing that the SQLite library can do" about it [S5, 1] | macOS and Linux: the open window reads and writes the old file; every connection opened later (each role's loop, the run's stored status) reads the new one. In place: old pages, new pages or a damaged page | A damaged page in the middle of a list: this feature. A whole other file: **no** |
| **c. An older copy is put back while the song is closed** | The file is whole. SQLite has no older state to compare it with | A whole, shorter list. The check at the opening finds nothing | **No.** See section 3 |
| **d. The file beside the song (`-wal`) is lost or belongs to another state** | Committed changes that weren't copied into the song file yet are in that file; without it they "might be lost, or the database file might become corrupted" [S3, section 4]. Its frames are checked against the file's own numbers and a checksum [S6, 4.1]. Nothing in it names the database that it belongs to [S6, 4]. So a newer one beside an older song file is applied (conclusion) | Lost: as c, the newest changes are missing. A foreign one: a mixture. The check at the opening may find it or not | Lost: **no**. Mixture: when a page doesn't fit |

When the last connection closes, SQLite copies everything into the song file and removes the `-wal` [S3, section 6]. So d needs a crash, or a
program that copies the folder while the song is open.

## 3. Does anything of ours notice an older copy?

| Second record outside the song file | Holds | Would it notice? |
|---|---|---|
| Call list and cost journal of the AI verbs (`calls.jsonl`, `budget-journal.jsonl`, application data folder, per song) | each request of an AI verb | Yes for the verbs: they never decide from the song file, and they compare the two with each other (src/ai/api_verb_route.cpp:263) |
| Record of Compose without a song folder (MG-5309) | each of those requests | It isn't about song folders |
| Batch records (`<song folder>/batches`) | each batch that was sent | Partly: they aren't in the song file, but in the same folder, which the same program may put back as a whole |
| Record of withdrawn consents (application data folder) | consents only | A withdrawn consent stays withdrawn. It says nothing about requests |
| Key ledger of the key ring (command line) | totals per key | No: it doesn't name a song or a turn |
| **Runs of roles, their tool loops, plans, songs from one sentence, pauses, limits, budgets of a song folder** | **only in the song file** | **No** |

So, plainly: when an older copy of a song file is put back, a request that was sent after that copy is forgotten by the song. Resume then sends it
again without a question, if the run itself stands in the older copy, and the song's count of requests and cost starts lower. Nothing of ours
notices it today, and this feature doesn't change it.

**Out of scope, an item of its own (MG-5315)**: a small note outside the song for each run (song, run, number of requests that left), written before
each request. At Resume a song with fewer requests than the note says "this song is an older copy; its last requests may have been charged".

## 4. Do the command line and MCP check a song before a paid run?

`midigenesis_ws` and `midigenesis_ws_mcp` check the whole file before each writing command or tool. **`midigenesis_ws studio`, which holds the paid
commands, checks the current version of each branch only** (`recheckForStudioWrite`, src/cli_ws/ws_cli.cpp:3003). The studio checks the whole file once,
at the opening. Nobody checks again during a run. The readers' own answer is therefore the only protection for the command line, and
the only one after a song was opened. This feature adds no check of the whole file.

## 5. Every reader of the event list, and every other list from which a request is decided

A place asks when it **lets something go on**. The outside reading of 2026-12-28 found that several of the places below are shared with stops and views, and that some run
for work without a model too. So the table says for each who asks and who doesn't.

**Lets a request, a start or a Resume go on: gets the rule**

| Nr | Who asks | What a missed entry does | Who shares the reader and is not refused | Can a person reach it? |
|---|---|---|---|---|
| 1 | `readLog`, `openLoops`, `recordedLoops` (src/workspace/durable_tool_loop.cpp:186, 732, 762) | a sent turn looks unsent; the run's count is too low; a given-up turn looks open | nobody who should go on. Two more readers share it and send nothing: `offlineFallbackOffers` (offline_fallback.cpp:65), whose panel no code in src builds, and `resolveUnknownTurn(s)` (durable_tool_loop.cpp:799, 804), through which Resume stores the person's decision; Resume stops there too, and the run is kept | yes: AI run, Resume, start of a new run |
| 2 | `storedRunStatus` (src/orchestration/run_send_gate.cpp:12) | a cancel or an asked-for pause is missed | a run without a model: the window's gate asks it before each role as well (composer_session.cpp:1291), and so does Resume (:2589). For such a run this one error counts as "go on"; the gate looks at the provider at the moment of asking | yes: before each request of a run |
| 3 | The side that goes on: `SessionControls::resume` (session_controls.cpp:254), `PauseControl::resume`, `admit`, `admitTask`, `checkTransition` (pause_resume.cpp:287, 182, 233, 194), `SessionCanceller::admit` (cancellation.cpp:179) | the same | the stops: `requestPause`, `settle`, `cancel`, `saveAndClose`; the views: `state`, `resumePlan`, the run controls, the "Next step" card. A missed entry there only means a second pause or cancel entry. A run without a model: the callers of `SessionControls::resume` say it (session_controls_bar.cpp:242, 383; composer_session.cpp:987) | Resume: yes. The others have no caller in a window or command |
| 4 | `begin`, `retryRateLimited`; `adoptAndStart` and `resumeApproved` when the generation will ask a model (llm_song_plan.cpp:933, 957, 1549, 1664) | an unanswered plan request isn't named; another attempt looks like the newest; an approved plan is approved once more and gets a second session; a generation that has begun is begun again | `history()`; the approval and start of a plan that was made offline or whose generation runs offline. A plan that was made offline stays so while a model is connected. `studio song` always generates offline, so there only `begin` asks | yes: AI song window, `studio song` |
| 5 | `RunPolicyService::apply`, and the start of an autonomous run in `SessionControls::start` (run_policy.cpp:256, session_controls.cpp:188) | a new version gets a number that is taken, and the list can't be read any more; a run starts with old limits. `apply` asks before its first write (`setMode`) | `current` and `history` for the Run policy panel; the other starts, which send nothing and copy no limit | yes: Run policy panel, run controls |
| 6 | `BatchCampaign::run`, before each step that asks a model (batch_campaign.cpp:629, 689) | a sent step looks unsent; the clean-up at the start (:660) releases a reservation whose entry is only unread, so it is left out then | steps without a model, `view`, `pending`, `resolve` (it stores the person's decision and sends nothing) and the count at the end | no: nothing starts a campaign |
| 7 | `VariantJobService::next`, for variants that ask a model (variant_jobs.cpp:583) | a variant that was sent looks as if it still had to run | `load` and `list` for the panel, `finish` (an answer has arrived), `cancelRemaining`, offline variants | no: the panel uses the offline engine only |
| 8 | `startRun` and the check before each step (sentence_song.cpp:190, 69), `repairChart` (chart_repair.cpp:293) | a request with no known outcome isn't named, so a new run or the next step may be sent. Each step still needs the person's own confirmation | the "Close" button and the closing itself (`openSongSends` in brief_editor.cpp:486, 1040; `closeOpenSend`) | yes: a song from one sentence (brief window). `studio chart repair` uses captured replies only |
| 9 | `AutonomousMode::admit`, `checkTransition` (autonomous_mode.cpp:165, 212) | a limit that was reached looks open, or the number of requests is too low | `usage` (the offline loops read their time from it), `status`, `start` (it only writes new limits; `admit` looks again before each request) | no: `AutonomyLoop` calls `admit` before each of its requests (autonomy_loop.cpp:695), but `studio auto` and the album loop take "offline" and "mock" only (autonomous_album.cpp:145) |
| 10 | `sessionRoleTask`, `ensureRoleTasks`, `answerSession` (durable_role_loops.cpp:41, 66, 76) | the role seems to have no place for its answers: a model that doesn't charge then sends without looking, and a second place is made for a role that has one. Each failed load means "can't be told" | a role that really has no place, and a song without a folder: as today | yes: AI run and Resume |
| 11 | `recordIntent` and a retry by `resolve`, when a limit is given (request_journal.cpp:522, 811); `successorOf` (retry_policy.cpp:132) | the count is too low; a request is retried twice | `budgetUsage` for the views; giving up a request, which counts nothing. `chainIn` (:146) goes from request to request by its id and reads no list | no: I found only callers with a made-up provider (lab_commands.cpp:936) |

**A permission that can't be read: the change waits**

| Reader | What happens |
|---|---|
| `AutonomousMode::stage` (autonomous_mode.cpp:247), `RunPolicyService::stage` through `effectiveFor` (run_policy.cpp:356, 399) | a missed "hold everything" lets a change be taken in without a question. The change has arrived and may be paid for, so it isn't refused: it is held for the person's approval, as with that permission, but with a cause of its own. `AutonomousMode::stage` looks at the note before it asks whether the session was started. Its only caller, `RunPolicyService::stage`, holds the change before that |

**Doesn't decide, or a missed entry is safe: stays as it is**

| Reader | Why |
|---|---|
| `commitRecord` and the other readers of src/workspace/service.cpp, backup, revision_graph, history_manifest, storage_budget, take_history, song_origin, album_store, promotion_view | opening, Undo, history, storage, views (FR-008) |
| `retry_policy.cpp:387`, `provenUnsent` (run_trace.cpp:61) | missing means refused, and missing means sent |
| Revision requests (revision_request.cpp:64), contextual_actions, inline_correction, region_instructions, dependency_invalidation | they read newest first, so a list that breaks off loses the oldest entries. A request is older than its sending; so the request itself is gone before the note of its sending, and "no such request" is refused |
| handover to another provider (provider_handoff.cpp), its approvals | a missed approval means: not allowed |
| removed private marks (private_present.cpp) | a missed removal keeps the mark, so less goes out |
| task histories (session_service.cpp:199), assignments (task_assignment.cpp:205) | compared with the task's row; a difference is an error today |
| budget events (provider_budget.cpp:118, 201, 769) | a missed one makes the count higher or keeps the breaker shut (MG-5309, plan) |
| `ProviderPauseLog` (provider_pause.cpp:28) | read by the offline fallback list and by the resume overview, which nobody calls; no sender asks it |
| `PairwiseJudge::history` (pairwise_judge.cpp:868) | used only to give up an attempt; the judge has no live provider |
| `SongSessionPlanner::history` | shown in the window; the four functions of row 4 make their own check. The window's "Retry" button comes from it too. `studio song --resume` asks it for the earlier attempt first; when that attempt is missing it goes on to `begin`, which refuses |
| `SongSessionPlanner::receive` (the one correction request after an unusable plan) | decides from what is in memory, reads no list |
| session_controls, guided_mode, collaborative_mode, plan_editing, durable_critique, agent_findings, agent_handoff, autonomy_log, candidate_annotations, candidate_branch, candidate_browser, candidate_flow, candidate_rejection, candidate_store, conflict_resolution, preference_feedback, proposal_detail, refused_answer, result_summaries, reviewer_dashboard, stage_history, role_configuration (src/orchestration); cost_token_view, provider_audit, key_rollover_journal (src/workspace); studio_critique, studio_proposals (src/cli/studio); the window's proposals (src/gui/document.cpp); tool_registry (src/mcp) | no request leaves from what they read: the files have no send of their own (provider_audit writes a line about a send that others decided). An AI run asks rows 1 and 2 before each request |
| `VariantJobService::taskOfJob` (variant_jobs.cpp:513) | a missing entry means "no variant job", which is refused today |
| `rolesWithoutRecord`, `storedRequests` (durable_role_loops.cpp:51, 445) | the first names roles that would be paid for again; a role that can't be looked up is named too, as today. The second gives the earlier settings of a role; without them the role's own look refuses before it sends |
| album opinions (album_bible_call.cpp) | their number is a part of the approval code; only made-up and replayed answers are possible there |
| the list of versions in `planRunTrace` (src/composer/ai_song_flow.cpp:309) | it asks and answers "not clear" when the list breaks off, as for every other read error there. The window then asks the person before a generation with a model starts, and nothing is refused |
| the request journal's list (`RequestJournal::pendingDecisions`) | not the event list. It is read at every opening (startup_recovery.cpp:139), so it must stay lenient. The two starters that decide from it (task_launch.cpp:17, resume_routing.cpp:95) have no caller; they read `openLoops` too, which gets the rule |

**Known and not changed here, each with an id of its own**

- **MG-5316, private marks.** The private marks of a song are collected over its list of versions (`presentPrivateMarks`, src/workspace/private_present.cpp:97). When that list breaks off, the marks of the missing
  versions don't count, and marked text could go out with a request. This is the more serious gap, because sent text can't be taken back. It is built right behind this feature with its `whole()`. Exports use the same function,
  so that item has to settle where the rule sits.
- **MG-5317, "tools off" for a role** (`RoleConfigService::all`, src/gui/mainwindow.cpp:724). When its entries can't be read, the window takes "tools on" today: more requests within the agreed limit, and more song content through the tools.
- **MG-5315, a note outside the song for each run** (section 3).
- **MG-5318, a stop that can't be stored.** When a role's own entries are damaged, the session can't be loaded, so a cancel isn't stored. After a restart the run counts as interrupted, and Resume is offered as soon as the records can be read (spec, Edge Cases).

## Sources

- [S1] SQLite, "Evaluate An SQL Statement", https://www.sqlite.org/c3ref/step.html, and "Result and Error Codes", https://www.sqlite.org/rescode.html
- [S2] Qt 6, QSqlQuery, https://doc.qt.io/qt-6/qsqlquery.html
- [S3] SQLite, "Write-Ahead Logging", https://www.sqlite.org/wal.html
- [S4] SQLite, "Standard File Control Opcodes", SQLITE_FCNTL_WIN32_AV_RETRY, https://www.sqlite.org/c3ref/c_fcntl_begin_atomic_write.html
- [S5] SQLite, "How To Corrupt An SQLite Database File", https://www.sqlite.org/howtocorrupt.html
- [S6] SQLite, "Database File Format", section 4, https://www.sqlite.org/fileformat2.html

All read on 2026-12-28. What a cloud program does in detail (which locks, how it replaces a file) isn't documented there and wasn't tested;
the table says only what SQLite and the system do.
