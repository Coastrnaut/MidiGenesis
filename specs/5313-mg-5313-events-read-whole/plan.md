# Implementation Plan: No paid request from records that can be read only in part

**Branch**: `feat/mg-5313-events-read-whole` | **Date**: 2026-12-28 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `/specs/5313-mg-5313-events-read-whole/spec.md`

## Summary

The store's reader notes when a list breaks off after its first rows. The eleven deciding places of [research.md](research.md), section 5, ask it before they
let something go on, and give its error back. Stops, views and work without a model read as before. The windows have sentences for unreadable records already; three are new.

## Technical Context

**Language/Version**: C++20 (MSVC; GCC and Clang on the other platforms)

**Primary Dependencies**: Qt 6 (Sql, Widgets) outside mg_core; none new

**Storage**: the song's SQLite file, unchanged; no schema change

**Testing**: CTest; Qt tests with made-up song folders and a stand-in provider

**Target Platform**: Windows x64 (of record), Linux x64, macOS arm64

**Project Type**: desktop application and command line over a Qt-free core

**Performance Goals**: no further read of the song file, except the event list once before a plan request

**Constraints**: no live provider; opening a song stays as lenient as today; no code before an outside reader has read the spec

**Scale/Scope**: 2 store files, 16 deciding files in the core, 3 window files, 1 command, 2 test doubles, 2 new test files, 1 guide page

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
src/orchestration/session_controls.cpp            resume asks; start asks for an autonomous run only
src/orchestration/cancellation.cpp                SessionCanceller::admit asks; cancel doesn't
src/orchestration/llm_song_plan.cpp               begin, retryRateLimited ask; adoptAndStart and resumeApproved when the generation will ask a model
src/orchestration/run_policy.cpp                  apply asks; stage holds the change
src/orchestration/batch_campaign.cpp              run asks before a step that asks a model
src/orchestration/variants/variant_jobs.cpp       next asks for a variant that asks a model
src/orchestration/chart_repair.cpp                repairChart asks
src/orchestration/autonomy/autonomous_mode.cpp    admit and checkTransition ask; stage holds the change
src/orchestration/sentence_song.cpp               startRun and the check before each step ask; the endings "Nothing was sent" and "Nothing more was sent"
src/orchestration/durable_role_loops.cpp, .h      sessionRoleTask, ensureRoleTasks, answerSession ask; a role whose records break off tells the run
src/workspace/request_journal.cpp                 recordIntent and a retry ask when a limit is given
src/workspace/retry_policy.cpp                    successorOf asks
src/composer/ai_song_flow.cpp                     planRunTrace: "not clear" when the list of versions breaks off
src/gui/composer_session.cpp                      the run ends at that role, with the sentence that is there; a run without a model goes on; a free model's start looks too
src/gui/ai_song_flow.cpp                          the new sentences; says whether the generation will ask a model
src/gui/brief_editor.cpp                          the reason in the "Repair" line
src/cli/studio/studio_song.cpp                    says that its generation is offline; the ending of the message
tests/core_standalone/damage_context_check.cpp, workspace_durability_check.cpp    their own readers pass the question on
tests/gui/test_mg5313_records_whole.cpp           new: the stories; needs nothing new from the product, so it builds with the old code
tests/gui/test_mg5313_reader.cpp                  new: the reader's answer
tests/qt/CMakeLists.txt                           CTest names backlog.mg_5313.*
docs/guides/ai-composer.md                        what to do after such a refusal; the limit about older copies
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
  window takes the note as "go on" when the run has no provider. For Resume the window hands on whether the saved run used a model; without that word (a paused session that no run belongs to), it counts as one with a model.
- **adoptAndStart and resumeApproved** get one more argument without a default: will the generation ask a model? The window answers yes when the plan came from a model and a connection is there, and it uses this one
  connection for the start as well, so that the two can't differ. `studio song` answers no. With "no" they behave as today. With "yes" they ask.
- **resumeApproved** reads the session, its requests and its roles' entries through one reader (`loadSessionFrom`), so that one question covers them all.
- **The button that goes away (FR-005)**: `refreshAdoptedPlan` keeps the error of `resumeApproved` instead of yes or no. For `ws.store.part_read` it looks up the connection; without one it asks again with "no model", and the button stays.
  With one, the button isn't offered, and the contract's sentence stands in the status line of step 4 and in the line above the sections. The connection is looked up only in this case, not at each refresh.
- **The "Repair" line (FR-005)**: `repairChart` keeps its reason in the record already. `showResult` shows it for `ws.store.part_read` in the "Repair" line. The answer of the Write step is on the draft and stays.
- **A model that doesn't charge**: `LoopTaskResolver` answers "this role has no place" and "that can't be told" differently. In the second case nothing is sent, for every model, and the run is told as above. The same holds when the song has a folder but can't be
  opened for the role. At the start such a run looks through the earlier records too, but only `ws.store.part_read` refuses it; other old damage stays as MG-4783 decided. The two functions that make places read everything through one reader and ask before they
  write, so no second session and no second place is made.
- **A permission that can't be read**: both `stage` functions hold the change for approval. Refusing would throw away work that has arrived.
- **begin, retryRateLimited**: they read the song's events once, ask, and only then record anything. The window saves the brief before; that is meant (SC-005). `history()`, which the window shows, stays lenient.
- **Endings of the message**: the message says nothing about sending. `sentence_song` adds ". Nothing was sent", or ". Nothing more was sent" after an earlier request of the same song; `studio song` adds "; nothing was sent"; the AI song window has its endings already.
- **Lists shared with MG-5309**: `budgetsOf` and `attemptsOf` keep their own error. If both changes meet in one hunk, both stay.

## Requirements and tests

Each test makes a song with 60 entries, damages a page in the middle of the list, and counts what the stand-in gets. The damage is made after the song is
open, because the studio opens a damaged song read-only. "Red" says what is expected on the old code; nothing was run yet.

| Requirement | Test | Red on the old code? |
|---|---|---|
| FR-001 | `readerSaysWhole` (rows: each list of data-model.md; whole and broken off; the next read begins empty) | can't be built there: the function is new. Said so in the evidence |
| FR-002 | `resumeSendsNothing`, `runningRunSendsNothing` (rows: the run's status, the role's own records), `newRunSendsNothing`, `planSendsNothing`, `retryPlanSendsNothing`, `approvedPlanIsNotApprovedAgain`, `startedPlanIsNotStartedAgain`, `sentenceSongSendsNothing` (rows: a new run, the next step, the request that corrects the chart), `freeModelSendsNothing` (rows: the list of roles, the list of sessions, an earlier run at the start; no second place is made), `campaignSendsNothing`, `variantIsNotSentAgain`, `retryIsNotSentTwice` | yes |
| FR-003 | `pauseIsNotMissed`, `cancelIsNotMissed`, `limitIsNotMissed` (rows: rules of the run, autonomous mode, request journal), `permissionHoldsTheChange` (rows: run policy, autonomous mode) | yes |
| FR-004 | read by an outside reader: table 5 of research.md against `eventsFor(`, `events(`, `sessions(`, `tasks(`, `attemptsForSession(` and `branches(` in src | none |
| FR-005 | the words in each window test above, each sentence whole, so that a doubled ending is red; `startButtonNamesTheReason` (the button isn't offered; the text of the status line and of the line above the sections); `repairLineNamesTheReason`; `cliNamesTheReason` | yes |
| FR-006 | `readableAgainGoesOn` (the page is put back: Resume asks about the open request and doesn't repeat an answered one); each test in which nothing had been started compares the song's requests, plan attempts, sessions and run entries before and after; only the brief and the person's decision may be new | the second half is green there |
| FR-007 | `nothingIsTriedByItself` (the count stays 0 after 3 s with the window open) | green there or red with the first request |
| FR-008 | `songStaysUsable` (rows: open, undo, edit and save, export, run controls, "Next step" card, panel of the run's rules) | green: it guards against going too far |
| FR-009 | `offlineRunGoesOn` (rows: a start without a model, a plan that was made offline, a model's plan without a connection, `studio song create` offline, Resume of an offline run) | green |
| FR-014 | `aStopIsNeverRefused` (rows: Cancel, Pause, "Save and close", closing a request of a song from one sentence; the list is put back: the cancelled run isn't offered) | green: it guards against going too far |
| FR-010 | the existing tests of MG-4749, MG-4765, MG-4783, MG-4871 and MG-458, unchanged; `wholeRecordsAsBefore` | green |
| FR-011 | `reasonHoldsNoText` (marker words in the entries) | not buildable there |
| FR-013 | `arrivedAnswerIsUsed` (the stand-in damages the page while it answers; the role uses the answer, the next role sends nothing) | the first half is green there |
| FR-012 | read by a person with the wording list | none |

User-path test of the part: `resumeSendsNothing` (a run is cut off after its request left; the list is damaged; Resume; the text in the window; the page is put back; Resume asks first).

## Owner texts

`C:/GIT/MidiGenesis-tmp/closeout/words-5313.md`: the new sentences, the message behind the code with its endings, and the guide's paragraph. They wait for the owner's yes and are built
as defaults on a commit of their own.

## Complexity Tracking

No constitution violation.
