# Feature Specification: Cancel, Pause and Save & close stop the run that is sending

**Feature Branch**: `feat/mg-4749-cancel-stops-sends`

**Created**: 2026-12-25

**Status**: Draft

**Input**: MG-4749 (MONEY; lead brief of 2026-12-25 and its follow-up from research's sweep F). In Create > Run controls, "Cancel run"
marks the saved session as cancelled and says "Run cancelled.", but the AI run goes on and sends more paid requests, up to its 32 calls.
Pause and Save & close have the same gap. "Resume interrupted run" does not look at the session status, and Run controls can show another
session than the one that is sending.

## Facts at the copy's commit (integ/rolling 9c3edf840f, read 2026-12-25)

- `SessionControls::cancel` fires its own signal (src/orchestration/session_controls.cpp:264). No product code or test connects anything to
  `SessionControls::signal()`. The run listens to the composer session's own signal (src/gui/composer_session.cpp:268-271, 500, 755).
- The two gates that read the stored status before new work, `PauseControl::admit` and `SessionCanceller::admit`, are called by no product
  code that sends.
- Pause is also shown as not available during an AI song run: approving the plan does not record a run start, so the reason shown is "the
  run has not been started", and Start is offered while the run is already sending.
- Run controls choose their session once, when the tab is built (src/gui/studio_shell.cpp:1457).
- `ComposerSessionService::resumeInfo` reads the run's own record and its tool loops, not the session status.
- A run started in the Session tab after an AI song run keeps writing to the AI song run's session (`durableSession_` is never cleared).
- MG-4486 has a ledger row (state pending) and no spec folder on any branch.

## Clarifications

### Session 2026-12-25

Agent defaults under the owner's rule of autonomous work; each is reversible.

- Q: Does Pause end the run and start it again on Resume, or hold it? → A: It holds the same run at its next request or role. Ending it would
  send single requests again on Resume, because only tool turns are recorded.
- Q: What does Save & close do with a request that is under way? → A: The run is held and the session is stored as paused. Then the window
  closes as its own close does: for a paid request it asks "Stop the request and close" or "Keep the window open" (MG-4399). No second
  question is added.
- Q: What happens when the session was cancelled or closed in the store by another way? → A: The run ends before its next request and says why.
- Q: Does the Session tab's Cancel cancel the saved session too? → A: No, as today (MG-611: such a run can be resumed). Run controls' Cancel
  run does.
- Q: May the tab switch to another session by itself? → A: Yes, only while a run is going, and the text names the run. After the run the tab
  keeps showing that run's session.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Cancel run stops the paid requests (Priority: P1)

A person composes a song with a cloud model, sees something wrong and presses Cancel run in Run controls. Nothing more is sent.

**Why this priority**: today the person reads "Run cancelled." while further paid requests go out.

**Independent Test**: hold a stand-in model in its first request, press Cancel run in the studio window, release it, and count requests.

**Acceptance Scenarios**:

1. **Given** a run whose first request is under way, **When** the person presses Cancel run and confirms, **Then** the request is asked to
   stop once, no further request is sent, the saved session is cancelled, and the text says that the run is stopping until the request has
   ended and "Run cancelled." after that.
2. **Given** a run between two roles, **When** the person cancels, **Then** the next role sends nothing.
3. **Given** a role that is using its tools, **When** the person cancels between two of its turns, **Then** the next turn is not sent.
4. **Given** a request whose answer arrives although it was asked to stop, **When** the run ends, **Then** the paid answer is kept and its
   changes are listed for approval.
5. **Given** a saved session that was cancelled without the run being told, **When** the run is about to send, **Then** nothing is sent and
   the run ends.

---

### User Story 2 - Pause and Save & close stop new requests (Priority: P1)

A person pauses the run to think, or saves and closes the studio. Nothing new starts. After Pause the request under way
finishes and its answer is kept; Resume goes on where it stopped.

**Why this priority**: the same money fault as Cancel, on two more buttons.

**Independent Test**: hold the stand-in model in its first request, press Pause, release it, count requests; press Resume and count again.

**Acceptance Scenarios**:

1. **Given** a run whose first request is under way, **When** the person presses Pause, **Then** that request is not stopped, its answer is
   kept, no further request is sent, and the text says "Pausing" until the answer is there and "Paused" after that.
2. **Given** a paused run, **When** the person presses Resume, **Then** the run goes on once with the next request, and no request that was
   answered before is sent again.
3. **Given** a run whose request is under way, **When** the person presses Save & close, **Then** no new request starts, the session is
   saved as paused, and the studio closes as its own close does.
4. **Given** a paused run, **When** the studio is stopped and started again, **Then** nothing is sent until the person resumes, and no
   answered tool turn is sent again.

---

### User Story 3 - The controls act on the run that is sending (Priority: P1)

A person opened Run controls before the run started, or has several sessions in the song. The controls follow the run that is going.

**Why this priority**: a Cancel that reports success for another session leaves the paid run going.

**Independent Test**: open Run controls, then start a run, press Cancel run in the open tab, and count requests.

**Acceptance Scenarios**:

1. **Given** the Run controls tab was built before the run started, **When** a run starts, **Then** the tab names that run, and Cancel run
   stops it: 0 further requests.
2. **Given** the tab showed another session, **When** the person presses Cancel run, **Then** the question names the run that would be
   stopped, and the other session is unchanged.
3. **Given** a run that has no saved session (started from a brief in the Session tab), **When** the person uses Cancel run or Pause,
   **Then** that run is stopped or paused, and no saved session is changed.

---

### User Story 4 - A cancelled run is not offered again (Priority: P2)

**Why this priority**: resuming a cancelled run sends paid requests for a run the person ended.

**Independent Test**: cancel a run in Run controls and look at "Resume interrupted run", now and after the song is opened again.

**Acceptance Scenarios**:

1. **Given** a run cancelled in Run controls, **When** the person looks at the Session tab, now or after the song was opened again,
   **Then** Resume interrupted run is not available, no text offers it, and resuming is refused with "the run was cancelled".
2. **Given** a run whose session is paused or interrupted, **When** the person chooses Resume interrupted run, **Then** it goes on, and
   answered tool turns are not sent again.

### Edge Cases

- The saved session cannot be read before a request: nothing is sent, the run ends, and the text gives the reason.
- Cancel or Pause cannot be stored (the song file is busy): the run is stopped or held all the same, and the text says that it could not be
  saved. Success is never reported for the store.
- Cancel while paused: the run ends; nothing is sent.
- Cancel pressed twice: the request is asked to stop once.
- A provider that asks to wait and then repeats a refused request (rate limit): the repeat asks the same gate; paused holds it, cancelled
  ends it.
- The window is closed while the run is paused: nothing is sent, and the run can be resumed later.
- Another song is opened during a run: the gate still reads the run's own session in its own song.
- An offline run: Pause and Cancel hold or stop it between roles in the same way; nothing is ever sent.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Run controls' Cancel run, Pause, Resume and Save & close MUST act on the composer run that is going, through the owner of
  that run, before anything is stored. There is one stop path; the Session tab's Cancel uses the same one.
- **FR-002**: Before every request of a run with a saved session (each role, each tool turn, each repair, each repeat after a rate limit)
  the run MUST read the stored status of its session. Cancelled, completed or interrupted, or a status that cannot be read: nothing is
  sent and the run ends. Paused or a pause that is pending: the run waits and sends nothing.
- **FR-003**: Cancel MUST ask a request under way to stop exactly once, and MUST keep and list what was answered. It is never resent.
- **FR-004**: Pause MUST let the request under way finish and keep its answer, and MUST start no new role and no new request until Resume.
- **FR-005**: Resume MUST continue the paused run where it stopped, once, and MUST NOT send an answered request again.
- **FR-006**: "Run cancelled." MUST appear only when nothing more will be sent and no request is under way. Until then the text says that
  the run is stopping, in the wording that the Session tab already uses. "Paused" follows the same rule; until then the text says that the
  request already sent finishes.
- **FR-007**: While a run is going, Run controls MUST show that run, also when the tab was built before it or showed another session, and
  MUST name it in the text and in the Cancel question. A run without a saved session is named as such. No other session is changed.
- **FR-008**: While a run is going, Pause MUST be available, and Start MUST NOT be.
- **FR-009**: If the stored part of Cancel, Pause or Save & close fails, the run MUST stay stopped or held, and the text MUST say that it
  could not be saved and why.
- **FR-010**: Resume interrupted run MUST NOT be offered for a cancelled or completed session, or for one that cannot be read, and MUST be
  refused with the reason. A paused or interrupted session can be resumed; resuming lifts the stored pause first, and if that fails nothing
  is sent.
- **FR-011**: A run started in the Session tab MUST NOT be tied to the session of an earlier AI song run.
- **FR-012**: A stop while paused MUST NOT leave a turn recorded as sent when nothing was sent.
- **FR-013**: The report MUST list every place that starts a paid run with the stop button that reaches it, and what closing the window,
  opening another song and changing the account do to a running run.
- **FR-014**: Requests, prompts and their hashes MUST be unchanged. No outbound data is added; the gate reads only the local song file. No
  request is resent, and no other provider is used.

### Key Entities

- **Run**: one composer session run of the studio window; it may belong to one saved session.
- **Saved session**: the stored record of a run in the song: active, paused, interrupted, completed or cancelled.
- **Send gate**: the one place each request of a run passes: go, wait, or stop with a reason.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: After Cancel run, Pause or Save & close during the first request, the stand-in model receives 0 further requests.
- **SC-002**: With the direct stop disconnected, the stored status alone gives 0 further requests.
- **SC-003**: After Pause and Resume, the number of requests equals that of the same run without a pause.
- **SC-004**: A tab built before the run stops the right run in 100% of the tested cases, and the other session's record is unchanged.
- **SC-005**: A cancelled run is offered 0 times by Resume interrupted run, before and after the song is opened again.
- **SC-006**: The tests fail with today's wiring put back, and fail with the stored-status check taken out.

## Assumptions

- The Session tab's own Cancel stops the run and leaves the saved session open, so such a run can be resumed as today (MG-611). Only Run
  controls' Cancel run cancels the saved session.
- MG-459 has passed; its folder and its contract stay as they are. This feature adds the connection that its bar lacks.
- MG-4486 keeps the durable task dispatch side of a pending pause (`PauseControl::admitTask`, a session with running tasks that settles to
  paused). MG-4749 owns the composer run and its paid requests.
- Paid batches with their own stop button (factory Run page, provider batch, variants, contextual actions) keep it. They are listed.
- Tests use stand-in models only. Nothing is sent over a network.
- New visible texts are listed for the owner in the report.
