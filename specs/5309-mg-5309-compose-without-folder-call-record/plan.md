# Implementation Plan: Compose with Claude keeps a call record when the song has no song folder

**Branch**: `feat/mg-5309-compose-without-folder` | **Date**: 2026-12-28 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/5309-mg-5309-compose-without-folder-call-record/spec.md`

**Base**: origin/integ/rolling b8af58b861. Line numbers below are of that commit. After the merge of main (ba65ad1738) `enterInSongRecord` stands
at line 304, `startNewSongCount` at 363 and `composeWithProvider` at 2733 of src/gui/mainwindow.cpp (before: 300, 347 and 2670).

## Summary

In a song folder, `MainWindow::enterInSongRecord` (src/gui/mainwindow.cpp:300) gives the provider chain a budget port over the song's store. The chain
then reserves every request there before it sends (`PersistentBudgetProvider`), and `SongSpan` holds the person's limits against all studio
periods in that store (MG-833, MG-4650). Without a song folder the port is missing. This feature adds the port for Compose with Claude: the same
classes over one store in the application data folder, `compose-calls/calls.sqlite`, beside `compose-plans`. New are only the place of the store,
the check that the store is the one that was there before, the lock per window, the notice at the start and the new count.

## Technical Context

**Language/Version**: C++20 (MSVC of record; GCC/Clang on Linux and macOS)

**Primary Dependencies**: mg_core provider budget ledger (Qt-free), mg_workspace_qt (`SqliteWorkspaceStore`, `ProjectLock`), mg_gui; no new dependency

**Storage**: one store of the existing workspace schema outside the songs; no schema change; one small text file as the sign of earlier entries

**Testing**: mg_core_tests (`budget_limits_check`: the words of the refusals) and mg_studio_tests (new `test_mg5309_compose_record`, offscreen, stand-in
adapter, own temporary folders, one case with a child process that is ended); CTest

**Target Platform**: Windows x64 of record; Linux and macOS through the same classes, no new platform code

**Project Type**: desktop application with a Qt-free core

**Performance Goals**: a reservation with 1,000 earlier periods stays under one second (MG-4650 measured the same query); the start adds one read of a
small store

**Constraints**: no provider call in tests; no schema change; no resend; no build before the lead names a tree

**Scale/Scope**: 1 new source file with its header, 6 changed source files, 1 new test file, 3 changed test files, 2 guide pages

## Constitution Check

*Checked before research and again after the design: no change.*

- **I. Native toolchains**: no new dependency and no new platform code. PASS.
- **II. Local-first, offline core**: mg_core gets one field and other words, no Qt. PASS.
- **III. Safe optional integrations**: nothing new is sent; a missing, damaged or busy record sends nothing. PASS.
- **V. Proportionate, honest verification**: each protection has a test that is written and committed before its code. The faults of the table are planted only after the owner's own yes. PASS.
- **VI. No unsupported claims**: the notice says "may have been billed", never "was billed". The guide names the known limits. PASS.
- **VII. Privacy**: rows hold labels, numbers and codes; no text, key, account or path (FR-011, tested with a marker word). PASS.
- **Studio 2.0**: budget reserved durably before the send, paid work stops when it can't be stored, no automatic resend. PASS.

## Project Structure

### Documentation (this feature)

```text
specs/5309-mg-5309-compose-without-folder-call-record/
├── spec.md, plan.md, research.md, data-model.md, quickstart.md
├── contracts/compose-record.md
├── checklists/
└── tasks.md
```

### Source Code (repository root)

```text
src/gui/compose_record.h, src/gui/compose_record.cpp   new: the store outside the songs (look, open, lock, unfinished requests, new count)
src/gui/compose_record_words.h, src/gui/compose_record_words.cpp   new: every sentence about the record, in one place
src/workspace_qt/sqlite_store.cpp                      a read of budgets or requests that stops early is an error, never fewer rows (FR-020)
src/orchestration/ai_activity.cpp                      a period that can't be read for the count after a cancel is named, with the sentence that is there
src/gui/mainwindow.cpp, src/gui/mainwindow.h           the port in enterInSongRecord; the check before consent; the notice at the start;
                                                       startNewSongCount and noteBudgetStop without a song folder
include/midigenesis/workspace/provider_budget.h        SongSpan::songsWithoutFolder (words only)
src/workspace/provider_budget.cpp                      the refusal words for it
src/gui/provider_studio.cpp, src/gui/provider_parameters_panel.cpp   the sentence beside Start a new count, its accessible name
src/qt/provider_parameters.cpp                         limitScopeText: what the limits count, with the songs without a song folder
docs/guides/ai-composer.md, docs/guides/privacy-security.md          the shared count; "Where copies are kept"
tests/gui/test_mg5309_compose_record.cpp               new: the window cases
tests/support/parameters_page.h                        new: the parameters page of a test window, shared with test_mg4650_song_limits
tests/qt/CMakeLists.txt                                their CTest names (backlog.mg_5309.*)
tests/core_standalone/budget_limits_check.cpp          the words
tests/gui/test_mg4650_song_limits.cpp                  newCountButton, paramsNewCount: the sentence beside the button; newCountNoSong: its new text, and
                                                       the next request goes
tests/gui/test_safe_questions.cpp                      rows for the new question (its Enter and Escape test is there) and the new notices
```

**Structure Decision**: the ledger rule stays in mg_core and isn't copied. Everything about the place (files, lock, notice) is a studio matter and
stays in one new file of mg_gui.

## Requirements, tests and planted faults

The window tests are slots of `test_mg5309_compose_record`. The red side is the commit of each story's tests, which comes before its code. The planted faults are
patches outside the repository and are made only after the owner's own yes; without it the evidence says which red sides are missing. For the second look, the record lock and the closed list, "red before the code" proves nothing about the
protection itself; the evidence says so plainly.

| Requirement | Test | Planted fault that would turn it red (needs the owner's yes) |
|---|---|---|
| FR-001 | `enteredBeforeTheSend` (the stand-in reads the record when it is called), `repairIsItsOwnRow` | the port is left out; one row for both requests |
| FR-002 | `unwritableRecordSendsNothing`, `busyRecordSendsNothing` | a failed reservation is ignored |
| FR-003 | `lastRequestGoesOnce` (two windows, 20 tries) | the count is read before the write transaction |
| FR-004 | `usedLimitHoldsAfterRestart` (requests, tokens, cost), `songFolderCountsAlone` | the span is left out of the port; the outside store is used in a song folder too |
| FR-005 | `cutOffRequestCountsFully` | the cut-off request is settled as not sent |
| FR-006 | `killedStudioNamesTheRequest` (child process), `neverSentIsNotNamed`, `finishedIsNotNamed`, `tenLinesThenANumber` | the recovery is left out; every open row is named |
| FR-007 | `namedOnce`, `namedAgainWhenNotClosed`, `unattendedStartKeepsTheNotice` | the told mark is left out; it is written before the notice; an unattended start writes it |
| FR-008 | `runningStudioIsLeftAlone`, `answerAfterAWindowClosed` | every other period counts as ended; the lock ends with the window and not with its last request |
| FR-009 | `missingRecordSendsNothing`, `damagedRecordSendsNothing`, `emptiedRecordSendsNothing`, `newerRecordSendsNothing`, `startNamesTheUnusableRecord` (missing, damaged, newer, not usable now; with and without a song folder open), `firstRequestEverGoes` | a missing store is made anew; the sign is written before the store; `ready()` is left out before the consent question |
| FR-010 | `newCountWithoutAFolder`, `newCountReplacesADamagedRecord`, `newCountRefusedChangesNothing`, `newCountOfASongFolderOnly`, `newCountLeavesANewerRecord`, `newCountLeavesABusyRecord`, `twoStudiosReplaceOnce`, `newCountFailuresAreSaid` (renaming, also of the second and third file: the names are back; new store, with and without a damaged file) | the old refusal; no question; both counts start again; a newer file is renamed; the second look after the Yes is left out |
| FR-011 | `noTextInTheRecord` (marker word; every file in the folder) | the request's role carries the marker |
| FR-012 | `folderLaterCopiesNothing`, `scopeTextNamesTheSharedCount` | the rows are copied at the attach; the old text |
| FR-013 | `startsSendNothing` (part of the cases above: the stand-in counts 0) | the start sends the cut-off request |
| FR-014 | `localModelGoesOn` | the check is made for every way |
| FR-015 | core `budget_limits_check` case "songs without a song folder" and `usedLimitHoldsAfterRestart` | the old words |
| FR-016 | the existing tests of MG-4802, MG-4650, MG-833, MG-4735 and MG-4864, changed only where FR-016 names it | none of its own |
| FR-017 | read by a person with the wording list | none |
| FR-018 | `olderRecordGoesOn` (after an update), `emptyFileWithoutTheSignIsTheFirstTime`, `unreadableForAMomentIsKept`, `damagedRecordSendsNothing` (rows: a damaged file, another program's database, no tables with the sign, no version) | every open that fails counts as damaged |
| FR-019 | `questionNamesTheCutOffRequest`, `questionSaysWhatItCannotRead` (a missing and an unreadable record) | the question without the requests |
| FR-020 | `requestsReadInPartMakeNoRoom`, `songOpensWithADamagedList` (requests, events), `activityNamesTheUnreadablePeriod`; `damagedRecordSendsNothing` (row: a damaged later page of requests) | none: whole old commits show it, to be run with the build. Expected: the first and the third red at the base commit; `songOpensWithADamagedList` green there, its row "events" red at 2e13723aad, where a list of events that is read in part was an error too |

## Lists that are read only in part (FR-020)

SQLite reports a damaged page or a disk error at the row where it meets it. The store took that for the end of the list. It is an error now for the
lists of budgets and requests (`budgetsOf`, `attemptsOf`). Who reads them, and what happens with the error:

| Reader | With the error |
|---|---|
| reserving a request, the plan check, the song's limits (`admissionContext`, `songTotal`) | refused, nothing is sent |
| `startNewSongCount`, `renewSession` | refused, nothing is stored. The old code refused the damaged list of requests in `requestsReadInPartMakeNoRoom` too (`g15-redA`); only `usage()` took it for whole there |
| `usage`, `attempts`, `uncertaintyView`, `verifyUncertain`, the CLI's budget list, the role budget in MCP, the provider handoff | answer with the error |
| batch campaign (`fold`), the request journal's sum | the campaign or the sum answers with the error; nothing is sent |
| marking cut-off requests when a song opens (document.cpp, `recoverInterrupted`) | skipped as before for other errors: they stay open and count with their highest cost; the song opens |
| cost panel | says that it can't read the budget and shows no numbers |
| activity list | names the period |
| the count of requests with no known outcome beside the connection (`AiConnectionWiring::refreshUncertainCount`) | leaves the period out without saying so. **Known limit**: there is no sentence for it, and before it showed a part without saying so |

**Events stay as they were.** Opening a song reads the newest version's events for Undo, so an error there would keep a song closed that opens
today. For this feature no fact about money lives only in events. The booked highest cost, the state of a request and every limit, also one that was made
smaller, are columns of the budgets and requests; their events are copies. What does live only in events makes the count higher or a request
be named again when it is missed: a new count, a renewal, a reset of the breaker, the told mark. Facts about paid requests that live only in events
elsewhere (tool loops, run limits, campaigns, a pending pause) are MG-5313.

User-path test of the part: `killedStudioNamesTheRequest` (send, end the process, restart, read the notice, compose again under the used limit).

## Owner texts

`C:/GIT/MidiGenesis-tmp/closeout/words-5309.md`. All of them speak about money and wait for the owner's yes; they are built as defaults on a commit of
their own. The consent question isn't changed.

## Complexity Tracking

No constitution violation.
