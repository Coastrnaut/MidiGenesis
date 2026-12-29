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
refuse. One note covers the lists of sessions, tasks and requests too, which the same decisions read.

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

**Out of scope, proposed as an item of its own**: a small note outside the song for each run (song, run, number of requests that left), written before
each request. At Resume a song with fewer requests than the note says "this song is an older copy; its last requests may have been charged".

## 4. Do the command line and MCP check a song before a paid run?

`midigenesis_ws` and `midigenesis_ws_mcp` check the whole file before each writing command or tool. **`midigenesis_ws studio`, which holds the paid
commands, checks the current version of each branch only** (`recheckForStudioWrite`, src/cli_ws/ws_cli.cpp:3003). The studio checks the whole file once,
at the opening. Nobody checks again during a run. The readers' own answer is therefore the only protection for the command line, and
the only one after a song was opened. This feature adds no check of the whole file.

## 5. Every reader of the event list, and whether it decides

**Decides about a request, a Resume, a limit, a pause or a permission: gets the rule**

| Nr | Reader | What a missed entry does | Can a person reach it? |
|---|---|---|---|
| 1 | `readLog`, `openLoops`, `recordedLoops` (src/workspace/durable_tool_loop.cpp:186, 743, 773) | a sent turn looks unsent; the run's count is too low; a given-up turn looks open | yes: AI run, Resume, start of a new run |
| 2 | `storedRunStatus` (src/orchestration/run_send_gate.cpp:18) | a cancel or an asked-for pause is missed | yes: before each request of a run |
| 3 | `PauseControl::pending` (pause_resume.cpp:67), `SessionCanceller::record` (cancellation.cpp:149) | the same | yes: Resume lifts the pause (session controls) |
| 4 | `SongSessionPlanner::begin`, `retryRateLimited`, `adoptAndStart`, `resumeApproved` (llm_song_plan.cpp:933, 958, 1549, 1664) | an unanswered plan request isn't named; another attempt looks like the newest; an approved plan is approved once more and gets a second session; a generation that has begun is begun again | yes: AI song window, `studio song` |
| 5 | `storedVersions` and the session's first mode (run_policy.cpp:112, 381) | a later limit or permission is missed; a new version gets a number that is taken | yes: Run policy panel, approval inbox |
| 6 | `fold` (batch_campaign.cpp:136) | a sent step looks unsent | no: nothing starts a campaign |
| 7 | `VariantJobService::load`, `list` (variant_jobs.cpp:533, 545) | a variant that was sent looks as if it still had to run | no: the panel uses the offline engine only |
| 8 | `openSends` (src/orchestration/chart_repair.cpp:128) and `openSongSends` (sentence_song.cpp:530) | a request with no known outcome isn't named, so a new run or the next step may be sent. Each step still needs the person's own confirmation | yes: a song from one sentence (brief window). `studio chart repair` uses captured replies only |
| 9 | `AutonomousMode::usage`, `admit`, `checkTransition` (src/orchestration/autonomy/autonomous_mode.cpp:147, 165, 212) | a limit that was reached looks open, or the number of requests is too low | no: `studio auto` takes the offline and the made-up provider only, and nobody calls `admit` |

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
| `SongSessionPlanner::history` | shown in the window; the four functions of row 4 make their own check. `studio song --resume` asks it for the earlier attempt first; when that attempt is missing it goes on to `begin`, which refuses |
| `SongSessionPlanner::receive` (the one correction request after an unusable plan) | decides from what is in memory, reads no list |
| session_controls, guided_mode, collaborative_mode, plan_editing, durable_critique, agent_findings, agent_handoff, autonomy_log, candidate_annotations, candidate_branch, candidate_browser, candidate_flow, candidate_rejection, candidate_store, conflict_resolution, preference_feedback, proposal_detail, refused_answer, result_summaries, reviewer_dashboard, stage_history, role_configuration (src/orchestration); cost_token_view, provider_audit, key_rollover_journal (src/workspace); studio_critique, studio_proposals (src/cli/studio); the window's proposals (src/gui/document.cpp); tool_registry (src/mcp) | no request leaves from what they read: the files have no send of their own (provider_audit writes a line about a send that others decided). An AI run asks rows 1 and 2 before each request |
| album opinions (album_bible_call.cpp) | their number is a part of the approval code; only made-up and replayed answers are possible there |
| the request journal's list (`RequestJournal::pendingDecisions`) | not the event list. It is read at every opening (startup_recovery.cpp:139), so it must stay lenient. The two starters that decide from it (task_launch.cpp:17, resume_routing.cpp:95) have no caller; they read `openLoops` too, which gets the rule |

**Known and not changed here**: the Roles panel's "tools off" for a role (`RoleConfigService::all`, src/gui/mainwindow.cpp:724). When its entries can't be read at all, the
window takes "tools on" today. The run then asks within the limit that the person agreed to, but with tools. That is a gap of its own.

**Also known and not changed here**: the private marks of a song are collected over its list of versions (`presentPrivateMarks`, src/workspace/private_present.cpp:97). When that list breaks off, the marks of the missing
versions don't count, and marked text could go out with a request. That is about privacy and not about money, and exports use it too; it needs an item of its own. With `whole()` it is one line.

## Sources

- [S1] SQLite, "Evaluate An SQL Statement", https://www.sqlite.org/c3ref/step.html, and "Result and Error Codes", https://www.sqlite.org/rescode.html
- [S2] Qt 6, QSqlQuery, https://doc.qt.io/qt-6/qsqlquery.html
- [S3] SQLite, "Write-Ahead Logging", https://www.sqlite.org/wal.html
- [S4] SQLite, "Standard File Control Opcodes", SQLITE_FCNTL_WIN32_AV_RETRY, https://www.sqlite.org/c3ref/c_fcntl_begin_atomic_write.html
- [S5] SQLite, "How To Corrupt An SQLite Database File", https://www.sqlite.org/howtocorrupt.html
- [S6] SQLite, "Database File Format", section 4, https://www.sqlite.org/fileformat2.html

All read on 2026-12-28. What a cloud program does in detail (which locks, how it replaces a file) isn't documented there and wasn't tested;
the table says only what SQLite and the system do.
