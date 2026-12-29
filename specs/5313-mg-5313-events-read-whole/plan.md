# Implementation Plan: No paid request from records that can be read only in part

**Branch**: `feat/mg-5313-events-read-whole` | **Date**: 2026-12-28 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `/specs/5313-mg-5313-events-read-whole/spec.md`

## Summary

The store's reader notes when a list breaks off after its first rows. The eleven deciding places of [research.md](research.md), section 5, ask it before they
let something go on, and give its error back. Stops, views and work without a model read as before. The windows have sentences for unreadable records already; the contract marks the new ones.

## Technical Context

**Language/Version**: C++20 (MSVC; GCC and Clang on the other platforms)

**Primary Dependencies**: Qt 6 (Sql, Widgets) outside mg_core; none new

**Storage**: the song's SQLite file, unchanged; no schema change

**Testing**: CTest; Qt tests with made-up song folders and a stand-in provider

**Target Platform**: Windows x64 (of record), Linux x64, macOS arm64

**Project Type**: desktop application and command line over a Qt-free core

**Performance Goals**: no further read of the song file, except the event list once before a plan request

**Constraints**: no live provider; opening a song stays as lenient as today; no code before an outside reader has read the spec

**Scale/Scope**: 2 store files, 18 files in the core that ask or hand the reason on, 7 window files, 1 command, 2 test doubles, 2 new test files, the existing test files named below, 1 guide page

## Constitution Check

*Checked before research and again after the design: no change.*

- **I. Native toolchains**: nothing platform-dependent. PASS.
- **II. Local-first, offline core**: mg_core gets one function in the store's interface, no Qt, no network. PASS.
- **III. Safe optional integrations**: nothing new is sent; in doubt nothing is sent. No resend by itself. PASS.
- **V. Proportionate, honest verification**: each deciding place has a test that is committed before its code. No fault is planted. PASS.
- **VI. No unsupported claims**: the older copy is named as a limit in the spec, the research and the guide. PASS.
- **VII. Privacy**: the error holds a code and the store's own text only. PASS.
- **Studio 2.0**: paid work stops when its records aren't sure. PASS.

## Project Structure

### Documentation (this feature)

```text
specs/5313-mg-5313-events-read-whole/
├── spec.md, plan.md, research.md, data-model.md, quickstart.md
├── contracts/records-whole.md
├── checklists/
└── tasks.md
```

### Source Code (repository root)

```text
include/midigenesis/workspace/store.h             StoreReader::whole(), without a default
src/workspace/store.cpp                           the memory store: always whole
src/workspace_qt/sqlite_store.cpp                 one step function for the lists of data-model.md; it notes the first failed step; read() and write() begin empty
src/workspace/durable_tool_loop.cpp               readLog, openLoops, recordedLoops ask
src/orchestration/run_send_gate.cpp               storedRunStatus asks last, after a cancel or pause that it found
src/orchestration/pause_resume.cpp                resume, admit, admitTask, checkTransition ask; requestPause, settle, state don't
src/orchestration/session_controls.cpp, .h        resume asks, unless its new argument says that the run uses no model; start asks for an autonomous run only
src/orchestration/cancellation.cpp                SessionCanceller::admit asks; cancel doesn't
src/orchestration/llm_song_plan.cpp               begin, retryRateLimited ask; adoptAndStart and resumeApproved when the generation will ask a model
src/orchestration/run_policy.cpp                  apply asks; stage holds the change
src/orchestration/collaborative_mode.cpp, .h      stageOnDraft: the caller gives the cause of the hold
src/orchestration/approval_inbox.cpp              the text for the new cause, without a policy version
src/orchestration/batch_campaign.cpp              run asks before a step that asks a model; no clean-up of reservations with a broken list
src/orchestration/variants/variant_jobs.cpp       next asks for a variant that asks a model
src/orchestration/chart_repair.cpp                repairChart asks
src/orchestration/autonomy/autonomous_mode.cpp    admit and checkTransition ask; stage holds the change
src/orchestration/sentence_song.cpp               startRun and the check before each step ask; the endings "Nothing was sent" and "Nothing more was sent"
src/orchestration/durable_role_loops.cpp, .h      sessionRoleTask, ensureRoleTasks, answerSession ask; a role whose records break off tells the run
src/workspace/request_journal.cpp                 recordIntent and a retry ask when a limit is given
src/workspace/retry_policy.cpp                    successorOf asks
src/composer/ai_song_flow.cpp                     planRunTrace: "not clear" when the list of versions breaks off
src/gui/composer_session.cpp                      the run ends at that role, with the sentence that is there; a run without a model goes on; a free model's start looks too
src/gui/ai_song_flow.cpp, .h                      the new sentences; says whether the generation will ask a model; the order at Approve and Start
src/gui/ai_connection.cpp, .h, studio_shell.cpp   the quiet look "is a model connected?" and its wiring
src/gui/session_controls_bar.cpp                  Resume says whether the run uses a model (:242 a run that is going on, :383 a saved one); the endings
src/gui/run_policy_panel.cpp                      the sentence for a refused change of the rules
src/gui/brief_editor.cpp                          the reason in the "Repair" line
src/cli/studio/studio_song.cpp                    says that its generation is offline; the ending of the message
tests/core_standalone/damage_context_check.cpp, workspace_durability_check.cpp    their own readers pass the question on
tests/gui/test_mg5313_records_whole.cpp           new: the stories; needs nothing new from the product, so it builds with the old code
tests/gui/test_mg5313_reader.cpp                  new: the reader's answer
tests/qt/CMakeLists.txt                           CTest names backlog.mg_5313.*
existing tests                                    only for the new argument or the new answer, see "Existing tests"
docs/guides/ai-composer.md                        what to do after such a refusal; a cancel that couldn't be saved; the limit about older copies
```

**Structure Decision**: the note lives in the store, because only the store sees the failed step. The decision to refuse lives with those who decide.

## Design notes

- **A role whose own records break off**: today the role is made offline and a new run goes on with the next role. That is right for a refused answer, but not here (US1-2). So the
  role's runner tells the run about `ws.store.part_read` (a second callback beside `onNotRecorded`), and the run's `mustStop` and `mayGoOn` answer with it. The run ends at this role, is kept, and
  names the reason with today's sentence. Other read errors stay as they are.
- **An answer that has arrived (FR-013)**: `runDurableToolLoop` reads the records once more after the answer, for the status only. When that breaks off, the result is kept and the status is
  "decision needed", as MG-4708 does for an answer that couldn't be recorded. Without this the stricter reading would throw a paid answer away.
  Two consequences, both meant: a role with an earlier paid answer whose second request is stopped loses its result in this run, but the answer stays in the song and Resume uses it. And when storing an answer failed
  **and** the list then breaks off, the program can't tell whether the answer is there, so it doesn't write it a second time.
- **Stops share readers with starts (FR-014)**: the reader of the pause gives its note beside its answer. `requestPause`, `settle`, `state` and `cancel` ignore the note; `resume`, `admit`, `admitTask` and
  `checkTransition` return it as their error. `SessionControls::resume` asks before it writes anything, on both of its ways.
- **A run without a model (FR-009)**: the window's gate asks the stored status before each role also in an offline run, and so does Resume. `storedRunStatus` reports a cancel or a pause first and the note last; the
  window takes the note as "go on" when the run has no provider. The gate looks at the run's provider **at the moment of asking**, as its existing line `if (!provider_)` does (composer_session.cpp:1301).
  A value taken in `openSendGate()` would be that of the run before, because `start()` chooses the provider later. Only this one error is passed over; the gate's other questions (an answer that wasn't stored, saving, another song) are still asked.
- **Who says it for Resume (FR-009)**: `SessionControls::resume` gets an argument without a default: does the run use a model? It has three callers.
  - session_controls_bar.cpp:242, a run that is going on: the bar asks the run itself whether it has a provider now.
  - session_controls_bar.cpp:383, a saved run: the run record of this session, when there is one that says it; otherwise "with a model".
  - composer_session.cpp:987, Resume in the Session tab: the record that is resumed.
  Today the song gets a run record only for a run with a model (composer_session.cpp:1142). So a paused run without a model that is resumed after the studio was closed counts as one with a model (spec, Edge Cases), and the test needs a made-up record.
  A record without the field `use_provider` counts as "with a model" **for this rule only**. Such a run still gets no provider, as today (:2440), so nothing changes with whole records (FR-010).
- **adoptAndStart and resumeApproved** get one more argument without a default: will the generation ask a model? **One definition for Approve, Start and the button**: yes when the plan came from a model **and** a connection is there.
  A plan that was made offline is always "no", also while a model is connected. `studio song` answers no. With "no" they behave as today. With "yes" they ask.
- **The order at Approve and Start**, so that nobody is asked for consent and then told something that was known before:
  1. `resumeApproved` with "no", which only reads and stores nothing. At Approve, an approval that it finds gives today's "already approved"; every other answer goes on. At Start, "has run" gives today's text.
     (`adoptAndStart` with "no" can't be this first look, because it stores the approval.)
  2. Only for a plan that came from a model: look up the connection. A question about consent may come here, as today.
  3. With a connection, the call with "yes"; without one, with "no". The same connection is handed to `startRun`, which doesn't look it up again.
  One case is left: the list is broken, the first look finds nothing, and consent is still missing. Then the question comes before the refusal. A run may still be possible there, because without consent it is offline.
- **resumeApproved** reads the session, its requests and its roles' entries through one reader (`loadSessionFrom`), so that one question covers them all. When the part that it could read shows already that the generation has run, it returns "has run" and not the new error.
- **The button that goes away (FR-005)**: `refreshAdoptedPlan` keeps the error of `resumeApproved` instead of yes or no. For a plan that was made offline it asks with "no", and the button stays, also while a model is connected.
  For a model's plan it asks with "yes"; only when that gives `ws.store.part_read` does it look whether a model is connected. Without one it asks again with "no", and the button stays.
  With one, the button isn't offered, and the contract's sentence stands in the status line of step 4 and in the line above the sections.
- **The quiet look**: `refreshAdoptedPlan` runs at opening and at each update of the composer, so it must not use `songConnection()`. That one can show the question about consent or the offer to use Claude, accepts the model for this session and counts a
  request as started (ai_connection.cpp:556). The flow gets a second source, "is a model connected?", which `studio_shell.cpp` fills from `StudioAiConnection::peek` (:482). It reads the settings and builds the connection; it asks nothing, accepts nothing and
  counts nothing. A flow that has a connection but no quiet source takes "yes".
- **The "Repair" line (FR-005)**: `repairChart` keeps its reason in the record already. `showResult` shows it for `ws.store.part_read` in the "Repair" line. The answer of the Write step is on the draft and stays.
- **A model that doesn't charge**: `LoopTaskResolver` answers "this role has no place" and "that can't be told" differently. In the second case nothing is sent, for every model, and the run is told as above. The same holds when the song has a folder but can't be
  opened for the role. At the start such a run looks through the earlier records too, but only `ws.store.part_read` refuses it; other old damage stays as MG-4783 decided. The two functions that make places read everything through one reader and ask before they
  write, so no second session and no second place is made.
- **Which error counts there**: when a role's entries break off, loading the session often fails first with `orch.session.corrupt`, because the entries don't fit the role's row (session_service.cpp:226). Each failed load means "can't be told". When the reader wasn't whole,
  `ws.store.part_read` is given as the reason, and not the error that followed from it.
- **A permission that can't be read**: both `stage` functions hold the change for approval. Refusing would throw away work that has arrived. `AutonomousMode::stage` looks at the note **before** its question whether the person has started the session,
  because the entry of the start may lie in the lost part. The hold gets its own cause, `records_unread`, and the inbox shows it without a policy version. `effectiveFor` gives its note beside its answer.
- **Changing the rules**: `apply` asks before `setMode`, which is its first write. Otherwise a refused change would leave the new mode in the song.
- **Clean-up in a campaign**: `BatchCampaign::run` first releases reservations that no entry names (batch_campaign.cpp:660). With a broken list a reservation whose entry is only unread looks the same. So this clean-up is left out when the list isn't whole. The question goes to the read that gives the list of entries (`fold`), not to a second one. Nothing is released, and the
  next step that asks a model is refused.
- **Pause in a broken list**: `requestPause` stores its entry at the end of the list. `settle` reads the list, which breaks off before that entry, so the session isn't marked as paused. That is so today, and it is safe: the program holds the run, and the entry counts as soon as the list can be read.
  So the test looks for the entry after the list was put back, not for the mark.
- **begin, retryRateLimited**: they read the song's events once, ask, and only then record anything. The window saves the brief before; that is meant (SC-005). `history()`, which the window shows, stays lenient.
- **Endings of the message**: the message says nothing about sending. `sentence_song` adds ". Nothing was sent", or ". Nothing more was sent" after an earlier request of the same song; `studio song` adds "; nothing was sent"; the AI song window has its endings already.
- **Lists shared with MG-5309**: `budgetsOf` and `attemptsOf` keep their own error. If both changes meet in one hunk, both stay.

### Existing tests

They stay unchanged except for the new argument and the new answer. Every commit has to build, so they change in the commit that changes the function.

- `adoptAndStart`, `resumeApproved` (T014): tests/core_standalone/llm_song_plan_check.cpp, ai_song_flow_check.cpp, plan_divergence_check.cpp, proposal_review_check.cpp, refused_plan_check.cpp; tests/cli/studio/song/song_flow_check.cpp;
  tests/orchestration/recheck/plan_brief_scripted_approval_check.cpp; tests/tools/real_validation.cpp (built only, never run here).
- the answer of `sessionRoleTask` (T011): tests/core_standalone/run_send_gate_check.cpp; tests/gui/test_mg4649_loop_time.cpp, test_mg4765_resume_model.cpp, test_mg4783_crash_says_sent.cpp, test_run_controls_stop_sends.cpp.
- `SessionControls::resume` (T017): tests/core_standalone/mg2788_resume_no_resend_check.cpp, next_action_check.cpp, run_send_gate_check.cpp, session_controls_check.cpp, and any window test that calls it itself and not through the bar.

## Requirements and tests

Each test makes a song with 60 entries, damages a page in the middle of the list, and counts what the stand-in gets. The damage is made after the song is
open, because the studio opens a damaged song read-only. "Red" says what was expected on the old code; what the run showed stands in tasks.md, "Evidence".

| Requirement | Test | Red on the old code? |
|---|---|---|
| FR-001 | `readerSaysWhole` (rows: each list of data-model.md; whole and broken off; the next read begins empty) | can't be built there: the function is new. Said so in the evidence |
| FR-002 | `resumeSendsNothing`, `runningRunSendsNothing` (rows: the run's status, the role's own records), `newRunSendsNothing`, `planSendsNothing`, `retryPlanSendsNothing`, `approvedPlanIsNotApprovedAgain`, `startedPlanIsNotStartedAgain`, `sentenceSongSendsNothing` (rows: a new run, the next step, the request that corrects the chart), `freeModelSendsNothing` (rows: the list of roles, the list of sessions, an earlier run at the start; no second place is made), `campaignSendsNothing` (also: no reservation is released), `variantIsNotSentAgain`, `retryIsNotSentTwice` | yes |
| FR-003 | `pauseIsNotMissed`, `cancelIsNotMissed`, `limitIsNotMissed` (rows: rules of the run, autonomous mode, request journal), `permissionHoldsTheChange` (rows: run policy, autonomous mode; the cause and the inbox's text) | yes |
| FR-004 | read by an outside reader: table 5 of research.md against `eventsFor(`, `events(`, `sessions(`, `tasks(`, `attemptsForSession(` and `branches(` in src | none |
| FR-005 | the words in each window test above, each sentence whole, so that a doubled ending is red; `startButtonNamesTheReason` (the button isn't offered; the text of the status line and of the line above the sections); `repairLineNamesTheReason`; `runControlsNameTheReason` (rows: Resume of a run paused in this window, Resume of a saved run, start of an autonomous run); `refusedRulesStay` (the text, and mode and rules are as before); `cliNamesTheReason` | yes |
| FR-005 | `looksBeforeItAsks`, with the studio's own wiring and a broken list (rows: several refreshes of the window; Approve of a plan that is approved; Start of a plan that has run): no question appears, no model is accepted, no request is counted | green: it guards against going too far |
| FR-006 | `readableAgainGoesOn` (the page is put back: Resume asks about the open request and doesn't repeat an answered one); each test in which nothing had been started compares the song's requests, plan attempts, sessions and run entries before and after; only the brief and the person's decision may be new | the second half is green there |
| FR-007 | `nothingIsTriedByItself` (the count stays 0 after 3 s with the window open) | green there or red with the first request |
| FR-008 | `songStaysUsable` (rows: open, undo, edit and save, export, run controls, "Next step" card, panel of the run's rules) | green: it guards against going too far |
| FR-009 | `offlineRunGoesOn` (rows: a start without a model; a plan that was made offline; the same plan while a model is connected: button, Approve and Start; a model's plan without a connection; `studio song create` offline; Resume of an offline run through the run controls, paused in this window; the same after a reopen, with a made-up record that says "no model") | green. In a song whose own list breaks off, storing an approval or a new plan fails on the old code too, because the entry stands behind that point and isn't found again. So for Approve and for `studio song create` the test says that the old answer stays, not the new one, and that both work when the list can be read again |
| FR-014 | `aStopIsNeverRefused` (rows: Cancel, Pause, "Save and close", closing a request of a song from one sentence; the list is put back: the entry of the cancel or pause is there, and the cancelled run isn't offered) | green: it guards against going too far |
| FR-010 | the existing tests of MG-4749, MG-4765, MG-4783, MG-4871 and MG-458, unchanged except for the new argument and the new answer ("Existing tests"); `wholeRecordsAsBefore` | green |
| FR-011 | `reasonHoldsNoText` (marker words in the entries) | not buildable there |
| FR-013 | `arrivedAnswerIsUsed` (the stand-in damages the page while it answers; the role uses the answer, the next role sends nothing) | the first half is green there |
| FR-012 | read by a person with the wording list | none |

User-path test of the part: `resumeSendsNothing` (a run is cut off after its request left; the list is damaged; Resume; the text in the window; the page is put back; Resume asks first).

## Owner texts

`C:/GIT/MidiGenesis-tmp/closeout/words-5313.md`: the new sentences, the message behind the code with its endings, and the guide's paragraph. They wait for the owner's yes and are built
as defaults on a commit of their own.

## Complexity Tracking

No constitution violation.
