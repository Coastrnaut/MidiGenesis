# Feature Specification: A composer run without tools keeps each paid proposal as it arrives (MG-4103)

**Feature Branch**: `fix/mg-4103-composer-keeps-each` (from main)
**Created**: 2026-12-22
**Status**: Draft
**Input**: Ledger MG-4103 (dependency MG-4048). Scope (verbatim): "On the tools-off path (coordinator.cpp:893,
roles/role.cpp:512, composer_session.cpp:454 and :154) the proposals are kept only at the end of the run, so a failure or
crash in a later role loses the answers already paid for". Acceptance (verbatim): "AC-1: with the answers good, good,
failure two proposals are stored and shown, and the record names three requests [planted: storing at the end only] |
AC-2: after a crash they are there on reopening and nothing is sent again by itself | AC-3: when storing fails no further
request is sent".

## Checked in the code (main ddf6e82066, 2026-12-22)

- The composer run works in the background: each role's answer goes into the run's memory and nothing of the run is
  written to the song folder while it runs (the session's save step does nothing while a run is in progress); the
  candidates and the session record are written only when the run has ended.
- With tools on and a song session, every exchange with the model is already recorded as it happens, and a resumed run
  replays what was saved instead of sending it again (MG-611 follow-up). With tools off, the single request of a role has
  no such record.
- So a crash, or a stop that never reaches the end of the run, loses every answer already paid for. The fault is real.

## Clarifications

### Session 2026-12-22

- Q: Is resuming an interrupted tools-off run part of this feature? → A: No. Reopening lists the stored answers and sends
  nothing; a new run is started only by the person. A new run lists only its own answers: the answers an earlier run
  stored stay in the song as draft versions ("session/<id>") but leave the session's list (corrected 2026-12-23 after
  reader K 5; keeping them listed beside a new run would need its own id). (A resume of tools-off runs would be a new
  capability with its own id.)
- Q: When do answers stored during a run become approvable? → A: When the run has ended or failed, as today (nothing is
  approvable while a run is in progress); storing early only makes them survive a failure or crash.
- Q: What does the person see on reopening after a crash? → A: The stored answers listed for approval, and a status line
  saying the run was interrupted and that nothing was sent again.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Answers already paid for are kept when a later role fails (Priority: P1)

A person runs the AI composer session with tools off on a new song. The first two roles answer; the third role's request
fails. The two answers already received must be stored in the song folder as they arrive, shown as proposals the person
can approve or reject, and the run's record must say that three requests were sent.

**Why this priority**: those answers were paid for; losing them wastes money and work.

**Independent Test**: through the studio's composer session with a scripted stand-in model answering good, good, failure.

**Acceptance Scenarios**:

1. **Given** a run with tools off and a stand-in answering good, good, failure, **When** the third request is sent,
   **Then** the two earlier answers are already stored in the song folder (AC-1).
2. **Given** the same run after it ended, **When** the person looks at the session, **Then** two proposals are shown for
   approval, the song itself is unchanged, and the run's record names three requests and the failure (AC-1).

---

### User Story 2 - After a crash the answers are there and nothing is sent by itself (Priority: P1)

The studio stops in the middle of a tools-off run (a crash). When the person opens the song again, the answers that had
arrived are there, and the studio sends nothing to any model until the person asks.

**Why this priority**: a crash must not cost answers already paid for, and must never cause a second payment by itself.

**Independent Test**: a run stopped after two answers (a crash stand-in), then a new window on the same song folder.

**Acceptance Scenarios**:

1. **Given** a run stopped after two answers, **When** the song is opened again, **Then** both answers are listed for
   approval, the status line says the run was interrupted and nothing was sent again, and the stand-in model receives no
   request (AC-2).

---

### User Story 3 - When storing fails no further request is sent (Priority: P2)

If an answer cannot be written to the song folder, the run stops before the next request, says why, and nothing more is
sent or paid for.

**Why this priority**: sending more while the results cannot be kept spends money for nothing.

**Independent Test**: a song folder that refuses writes after the first answer.

**Acceptance Scenarios**:

1. **Given** a run whose second answer cannot be stored, **When** that happens, **Then** no third request is sent, the
   run ends as failed with the storage reason in the session's status, and the first answer stays stored (AC-3); the
   second answer is listed for approval, the status says it is not saved yet, and the next save (with every later save of the song, and at the next Approve, Reject or Cancel; MG-4399) stores it.

### Edge Cases

- A role whose answer brings no proposal: nothing is stored for it, the run continues.
- The person cancels during a run: answers received before the cancellation are kept; nothing further is sent.
- The song changes or the reviewed version is stale when the person approves: refused as today (stale revision rule).
- Locked tracks, chords or notes: a proposal touching them is refused as today.
- Offline runs (no model) and runs with tools on that can be resumed: unchanged (see FR-007).
- The same answer is never stored twice (once while the run is in progress and again when it ends).
- An answer cannot be stored (another program holds the song file, for example): the run stops before the next request;
  that answer is still listed for approval, the status says it is not saved yet, and the session's next save (with every later save of the song, and at the next Approve, Reject or Cancel; MG-4399) stores it.
- The person edits the song while a request is in flight: the answer is stored on the version the run started from, so
  approving it later is refused as stale (the stale revision rule).
- The person switches the branch while a request is in flight: the run stops before the next request with a reason that
  says the branch changed; the answer in flight is listed for approval and saved when the session saves on its branch.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: In a composer run with tools off, each role's answer that brings proposals MUST be stored in the song folder
  before the next request of the run is sent.
- **FR-002**: Proposals stored during the run MUST be shown for approval once the run has ended or failed (not while it
  runs), exactly once each, with the same author (provider and model) as today.
- **FR-003**: The run's record MUST name every request sent, including a failed one, and the failure.
- **FR-004**: After a crash, reopening the song MUST list the stored answers and MUST NOT send any request by itself.
- **FR-005**: On reopening after a crash the status line MUST say that the run was interrupted and nothing was sent
  again. Resuming a tools-off run is out of scope (clarification 1).
- **FR-006**: When an answer cannot be stored, the run MUST stop before the next request, end as failed and name the
  storage problem in the session's status. That answer MUST still be listed for approval, the status MUST say that it is
  not saved yet, and the session's next save MUST try to store it again.
- **FR-007**: Offline runs, approvals, locks and stale-revision refusals MUST behave as today. A run with tools on that can be resumed
  MUST behave as today too. Any other run with tools on MUST store each answer as FR-001 says.
  (Changed 2026-12-23 with MG-4399, after reader FF: before, every run with tools on stayed as it was. Only a run from a plan with a song
  session can be resumed from its records, so in all others a close or a crash lost every answer that had arrived.)
- **FR-008**: The acceptance tests MUST go the person's way through the studio's composer session service on a studio
  document with a song workspace (offscreen, no window or panel; a scripted stand-in model, labelled a mock, passed to
  the session; no network, no spend) on new songs, with one planted fault (storing only
  at the end) that they detect.

### Key Entities

- **Stored answer**: a role's proposals from one answer, its author and the request it answered; kept in the song folder.
- **Run record**: the session's record of requests sent, failures and stored answers.

## Success Criteria *(mandatory)*

- **SC-001**: With answers good, good, failure: 2 proposals stored before the third request and 2 shown afterwards; the
  record counts 3 requests.
- **SC-002**: After a crash after 2 answers: 2 proposals listed on reopening, the interrupted run named in the status, and
  0 requests sent by itself.
- **SC-003**: With the second answer not storable: 2 requests sent in total; the first answer's proposals kept; the
  second answer's proposals listed for approval and stored by the next save (with every later save of the song, and at the next Approve, Reject or Cancel; MG-4399); the status names the reason and says what
  is not saved yet.
- **SC-004**: The planted fault (storing at the end only) makes at least one of the tests fail.

## Assumptions

- "Shown" means listed for approval in the studio (the session's proposals and the approvals inbox) as today.
- The stored form is the one candidates already use, so approval, locks and stale checks need no change.
- The crash in the tests is simulated by ending the window during the run without its normal end, not by killing the
  test program.
- No change to stored formats and no new stored item: the session's own record, written while the run is in progress
  (status running), is what a reopened song restores as interrupted (research R6).
