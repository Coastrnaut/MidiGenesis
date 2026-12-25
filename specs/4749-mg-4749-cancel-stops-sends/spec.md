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

### Session 2026-12-25, after research's judgement J4749

Agent defaults again; each is reversible.

- Q: May a request leave that waited for another AI action when Pause was pressed? → A: No. The studio sends one request at a time over its
  AI connection. When a run's request gets its turn, the run asks once more. Paused: it gives the turn back, so the other AI actions can
  go on, and waits.
- Q: May a paused run go on after the person changed the song? → A: Only if Approve would still take its changes: the same music, whatever
  locks were set or removed. Otherwise it stays paused, says why, and sends nothing. Undoing the change makes Resume possible again.
- Q: What happens to a held run when the studio closes? → A: The run ends without another question when no paid request is under way. The
  window waits until it has ended and its answers are stored, and closes then. The saved session stays paused.
- Q: What is stored so that Resume interrupted run sends no answered request again? → A: In a run that can be resumed every answer is
  recorded before the next request, single requests as well as tool turns. A request that was sent and whose answer is not recorded is
  never repeated by itself: the person decides, as today.
- Q: What do Cancel and Pause do for the run of a song that the person left? → A: Opening another song stops that run, once, as Cancel in
  the Session tab does. Its Run controls are switched off and say that another song is open. Nothing is written to the new song.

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
   saved as paused, and the studio closes as its own close does: for a paid request it asks first, and "Keep the window open" leaves the
   run paused with 0 further requests.
4. **Given** a paused run, **When** the studio is closed, or its program is ended by force, and started again, **Then** nothing is sent
   until the person chooses Resume interrupted run, and no answered request, single or tool turn, is sent again.
5. **Given** a run whose request waits for another AI action, **When** the person pauses it and the other action ends, **Then** the text
   says "Paused", and 0 requests of the run leave until Resume.
6. **Given** a paused run, **When** the person changes the music and presses Resume, **Then** the run stays paused, the text says why, and
   0 requests are sent. **When** only locks changed, **Then** the run goes on.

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
   **Then** that run is stopped or paused, and no saved session is changed. Save & close pauses it, saves the song and closes the studio;
   such a run cannot be resumed after that, and its answers wait for approval.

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
- Another song is opened during a run: the run is stopped once and sends nothing more. Run controls of the song before are switched off and
  never use its records again; choosing the tab again shows the new song's session. An answer that arrives after that is not stored in
  either song.
- After a restart Resume in Run controls changes only the saved session; no AI run starts. The text then points to Resume interrupted run.
- Cancel run while a role is not finished: the answers which that role already got are lost although they were paid. The Cancel question
  says so.
- An offline run: Pause and Cancel hold or stop it between roles in the same way; nothing is ever sent.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Run controls' Cancel run, Pause, Resume and Save & close MUST act on the composer run that is going, through the owner of
  that run, before anything is stored. There is one stop path; the Session tab's Cancel uses the same one.
- **FR-002**: Before every request of a run with a saved session (each role, each tool turn, each repair, each repeat after a rate limit)
  the run MUST read the stored status of its session. Cancelled, completed or interrupted, or a status that cannot be read: nothing is
  sent and the run ends. Paused or a pause that is pending: the run waits and sends nothing. A request that waits for its turn behind
  another AI action, or for a rate limit, is not under way; the run MUST ask again when its turn has come, directly before it is sent.
- **FR-003**: Cancel MUST ask a request under way to stop exactly once, and MUST keep and list what was answered. It is never resent. When
  its answer does not arrive, the text MUST say that the outcome is not known and that it may be charged.
- **FR-004**: Pause MUST let the request under way finish and keep its answer, and MUST start no new role and no new request until Resume.
- **FR-005**: Resume MUST continue the paused run where it stopped, once, and MUST NOT send an answered request again. Before the stored
  pause is lifted, the song MUST be compared with the one the run was made from, by the rule of Approve (changed locks alone are allowed).
  If the music differs, the run MUST stay paused, say why and send nothing. The run goes on with the provider it was started with, and the
  text names it.
- **FR-006**: "Run cancelled." MUST appear only when nothing more will be sent and no request is under way. Until then the text says that
  the run is stopping, in the wording that the Session tab already uses. "Paused" follows the same rule; until then the text says that the
  request already sent finishes.
- **FR-007**: While a run is going, Run controls MUST show that run, also when the tab was built before it or showed another session, and
  MUST name it by its run id and its session id in the text and in the Cancel question. A run without a saved session is named as such. No other session is changed.
- **FR-008**: While a run is going, Pause MUST be available, and Start MUST NOT be.
- **FR-009**: If the stored part of Cancel, Pause or Save & close fails, the run MUST stay stopped or held, and the text MUST say that it
  could not be saved and why.
- **FR-010**: Resume interrupted run MUST NOT be offered for a cancelled or completed session, or for one that cannot be read, and MUST be
  refused with the reason. A paused or interrupted session can be resumed; resuming makes the session active first, and if that fails
  nothing is sent. FR-002 then allows the first request.
- **FR-011**: A run started in the Session tab MUST NOT be tied to the session of an earlier AI song run.
- **FR-012**: A stop while paused MUST NOT leave a request recorded as answered or as unknown when nothing was sent. A turn that was
  recorded before its last question is recorded as not sent when the answer is no.
- **FR-013**: The report MUST list every place that starts a paid run with the stop button that reaches it, and what closing the window,
  opening another song and changing the account do to a running run.
- **FR-014**: Requests, prompts and their hashes MUST be unchanged. No outbound data is added; the gate reads only the local song file. No
  request is resent, and no other provider is used.
- **FR-015**: Closing the studio while a run is held MUST end the run, wait for its end and store its answers before the window goes. It
  MUST NOT ask again when no paid request is under way.
- **FR-016**: In a run that can be resumed, every answered request, single or tool turn, MUST be recorded before the next one is sent, and
  Resume interrupted run MUST use the recorded answer. A request without a recorded answer MUST wait for the person's decision.
- **FR-017**: Opening another song MUST stop the run of the song before, and its Run controls MUST act on nothing and write nothing.
- **FR-018**: Pause MUST record a run that was reopened as resumed, not as started a second time.
- **FR-019**: When a song is opened again, a run that was started before and has no running task MUST be shown as "Opened again: nothing
  runs until you resume", with Resume available, not as "Running."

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
- **SC-006**: The tests fail with each of these faults put back, one at a time: Run controls without the run (Cancel, Pause and Save &
  close each), the stored-status check taken out, the question after the turn taken out, Resume without the comparison of the song, and a
  single answer that is not recorded.
- **SC-007**: After a pause, a close or a forced end of the program, and Resume interrupted run, the requests before and after it add up to
  those of the same run without an interruption.

## Assumptions

- The Session tab's own Cancel stops the run and leaves the saved session open, so such a run can be resumed as today (MG-611). Only Run
  controls' Cancel run cancels the saved session.
- MG-459 has passed; its folder and its contract stay as they are. This feature adds the connection that its bar lacks.
- MG-4486 keeps the durable task dispatch side of a pending pause (`PauseControl::admitTask`, a session with running tasks that settles to
  paused). MG-4749 owns the composer run and its paid requests.
- Other paid senders keep their own stop: the plan request of Compose with AI ("Cancel step"; this feature adds that no plan repair follows
  a cancel), the generation of the same flow (this run), Generate > Compose, the AI panel's own Stop, actions on a selection, variants, the
  provider batch and the factory Run page. The build agent's report lists each with its stop button.
- Resume interrupted run uses the model that is chosen then (MG-4765 looks at that); Resume of a held run does not change the model.
- Tests use stand-in models only. Nothing is sent over a network.
- New visible texts are listed for the owner in the report.
