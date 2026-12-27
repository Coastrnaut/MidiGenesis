# Feature Specification: Cancel, Pause and Save & close stop the run that is sending

**Feature Branch**: `feat/mg-4749-cancel-stops-sends`

**Created**: 2026-12-25

**Status**: Draft

**Input**: MG-4749 (MONEY; lead brief of 2026-12-25 and its follow-up from research's sweep F). In Create > Run controls, "Cancel run"
marks the saved session as cancelled and says "Run cancelled.", but the AI run goes on and sends more paid requests, up to its 32 calls.
Pause and Save & close have the same gap. "Resume interrupted run" does not look at the session status, and Run controls can show another
session than the one that is sending.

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
  the Session tab does. Nothing is written to the new song. (The next session says what counts as another song.)

### Session 2026-12-25, after research's judgement J4749b and sweep U

Agent defaults and the lead's ruling on late answers; each is reversible.

- Q: What counts as leaving the run's song? → A: Another branch, another song folder, or other music that is not an edit of the run's song.
  Open project, New, Import MIDI, Open from library, a song text or a Compose that replaces the song, Undo, Redo and restoring a version
  can all bring it, with a song folder and without one. The same music loaded again, an edit, and "Kept candidate" (it loads into its own
  window) do not. Notices of the document are not enough: the run asks directly before each request.
- Q: What happens to an answer that arrives after the person left the song? → A: It is stored with the song, version and branch it was made
  for, never with the one shown. Resume interrupted run finds it there, and the text names it when that song is shown again. If it cannot
  be stored, the person is told at once. (Lead's ruling.)
- Q: May the person look at another branch while the run is paused? → A: Yes. A paused run sends nothing, so it waits. Resume is refused
  there and works again on the run's own branch.
- Q: What does Reject do for a run that waits for the decision about its plan, when the song changed or another branch is shown? → A: It is
  refused with the reason, because the run would go on with requests whose changes could not be applied. An offline run goes on as before.
- Q: Are changed locks treated the same for Resume and for Resume interrupted run? → A: No. A held run goes on with changed locks. Resume
  interrupted run needs the same song with the same locks: its requests name the locks, so a recorded answer would no longer fit.

### Session 2026-12-25, after research's ruling 300 and its answer on changed locks

- Q: May a paid request leave when the song has no place to store its answer? → A: No. A role without a task in the saved session gets one
  before the run starts. This happens in every AI song today: its plan has no task for, among others, the music theorist and the transition
  specialist. If no task can be made, the run is not started and the text says why. Offline roles, stand-ins and models on this computer
  cost nothing and may run in memory.
- Q: And a run of the Session tab, which has no saved session? → A: In a song folder its answers get a saved session of their own, used again
  by later runs on that branch until it is closed. Without a song folder there is no place at all, so a paid run is not started.
- Q: What does the person read when only a lock changed after an interrupted run started? → A: Which lock was added or removed, how to go on
  (set it back, or start a new run), and that the answers are kept. The content of the locks is compared, so with the same locks as at the
  start Resume works again.

### Session 2026-12-25, after research's judgement J4749c

- Q: What if the studio can't tell whether a version belongs to the run's song? → A: This happens after a restart, when Undo, Redo or
  Restore brings a version that was not shown since. The run pauses and says so. It goes on only when the person goes back to its version
  and chooses Resume; otherwise the person cancels it.
- Q: What does a refused approval of the plan do? → A: Nothing: the plan goes on waiting and no role runs.
- Q: What if the song takes no record of an answer that arrived? → A: The run sends nothing more and says so at its end. The answer
  of a single request stays in the window; the answer of a tool turn is not used and is lost. The end of the run says for which role, that it may have
  been charged and that the offline engine did that part. MG-4708 owns keeping it: it tries the record once more.
- Q: What does making a song folder during a run do? → A: It stops the run as another song does, because the run began without that folder.

### Session 2026-12-25, after research's judgement J4749d

- Q: Do the tasks that hold paid answers belong to the plan that the person approved? → A: No. The approval, the next task and the end of
  the session leave them out, and an approval stored before still counts.
- Q: What does Resume do with a run that an older version of the studio started? → A: That version kept some answers only in memory. With a
  paid model Resume names the roles without an answer in the song and asks before anything is sent; no answer means nothing is sent.
- Q: Can a paid run that was started from a brief be resumed? → A: No. Its answers are kept in the song, but a new start asks for them again
  and is paid for again. MG-4783 says so after a restart.

### Session 2026-12-25, after research's recheck

- Q: Does a look at another branch tell which song its version belongs to? → A: No. A version that only a branch switch brought counts as one
  that may be of another song, as after Undo, Redo and Restore.
- Q: What if the run itself began on such a version? → A: A song that is opened after the run began is another song for sure, so the run
  stops. For every other version the run pauses.
- Q: What does the text say when a record fails? → A: Whether it was the reply to a request that was sent, or a step before a request left.
  It is said at the end of every such run, also when no role comes after it.
- Q: What does a paused run say when its own version is shown again? → A: The usual text of a pause, without the way back. Resume on a wrong
  version names Undo, Redo and the history.
- Q: Is this pause kept in the saved session? → A: No, only in the run. After a restart nothing is sent until Resume interrupted run, which
  compares the song first. The same pause comes when another program's version is read after a refused edit.

### Session 2026-12-26, after the plant of the lock (plant 19)

- Q: What if the person locks a track during a run, and the lock waits for the next autosave when the run ends? → A: The lock is stored
  first. Then the changes of the run are saved on the version they were made from. If the lock cannot be stored, the changes are not saved
  either; the text says so and the next save of the song tries both again. No change is applied over a lock, stored or shown: Approve refuses it.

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
7. **Given** a paused run, **When** the person shows another branch and presses Resume, **Then** 0 requests are sent and the text says why;
   back on the run's branch Resume goes on.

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
3. **Given** a run that has no saved session (a free model, started from a brief in the Session tab), **When** the person uses Cancel run or Pause,
   **Then** that run is stopped or paused, and no saved session is changed. Save & close pauses it, saves the song and closes the studio;
   such a run cannot be resumed after that, and its answers wait for approval.
4. **Given** a run whose request is under way, **When** another song is shown (Open project, New, Import MIDI or Undo; with a song folder and
   without one), **Then** the request is asked to stop once, 0 further requests are sent, and the text says that another song or branch is open.
5. **Given** the same with a song folder, **When** the answer arrives after that and the first song is shown again, in this window or after a
   restart, **Then** the text names the run, Resume interrupted run is offered, and no answered request is sent again.
6. **Given** an interrupted run on branch B and a run going on branch A, **When** the person switches to B, **Then** the run of A sends 0
   further requests, B still offers its own run, and A offers the other one.
7. **Given** a run whose request is under way, **When** the person locks a track and the run ends before the next autosave, **Then** the lock and
   every change of the run are in the song file, also when the program ends by force right after that. Approve applies a change of other
   tracks, and refuses a change of the locked track, or any change when another program stored the lock, with the reason.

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
- Another song is shown during a run: the run is stopped once and sends nothing more, and the text says why. In the same song folder Run
  controls stay with the saved session. When a folder is opened in a window that had none, they are switched off and never use the records
  before it; choosing the tab again shows the new song's session.
- The person switches the branch during a run: the same. The answers and the record for Resume interrupted run go to the run's own branch;
  the record of an interrupted run on the other branch is not touched, and each branch offers its own run.
- The run waits for the decision about its plan while another song is shown: it stays waiting and sends nothing. Reject is refused there.
- A song without a folder: an answer that arrives after leaving it cannot be stored. The text says at once that it is lost when the studio
  closes.
- The program ends after a turn was recorded and before its last question: the person is asked about that turn as about a lost answer,
  although it never left (FR-016).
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
  A stored pause MUST keep the song's drafts, the record for Resume interrupted run among them, also when the program is then ended by force.
- **FR-005**: Resume MUST continue the paused run where it stopped, once, and MUST NOT send an answered request again. Before the stored
  pause is lifted, the song MUST be compared with the one the run was made from, by the rule of Approve (changed locks alone are allowed),
  and the branch shown with the run's branch. If one differs, the run MUST stay paused, say why and send nothing. The run goes on with the provider it was started with, and the
  text names it.
- **FR-006**: "Run cancelled." MUST appear only when nothing more will be sent and no request is under way. Until then the text says that
  the run is stopping, in the wording that the Session tab already uses. "Paused" follows the same rule; until then the text says that the
  request already sent finishes. Pause holds the requests at once, and its text appears only after the song has stored the pause.
  The controls of a run change to those of an ended run only when its end can be told: stored, and with its answers listed.
- **FR-007**: While a run is going, Run controls MUST show that run, also when the tab was built before it or showed another session, and
  MUST name it by its run id and its session id in the text and in the Cancel question. A run without a saved session is named as such. No other session is changed.
- **FR-008**: While a run is going, Pause MUST be available, and Start MUST NOT be.
- **FR-009**: If the stored part of Cancel, Pause or Save & close fails, the run MUST stay stopped or held, and the text MUST say that it
  could not be saved and why.
- **FR-010**: Resume interrupted run MUST NOT be offered for a cancelled or completed session, or for one that cannot be read, and MUST be
  refused with the reason. It MUST be offered only on the run's own branch and only for the same song with the same locks, also when that
  song was left and is shown again. A paused or interrupted session can be resumed; resuming makes the session active first, and if that fails
  nothing is sent. FR-002 then allows the first request.
- **FR-011**: A run started in the Session tab MUST NOT be tied to the session of an earlier AI song run.
- **FR-012**: A stop while paused MUST NOT leave a request recorded as answered or as unknown when nothing was sent. A turn that was
  recorded before its last question is recorded as not sent when the answer is no.
- **FR-013**: The report MUST list every place that starts a paid run with the stop button that reaches it, and what closing the window,
  opening another song and changing the account do to a running run.
- **FR-014**: Requests, prompts and their hashes MUST be unchanged. No outbound data is added; the gate reads only the local song file. No
  request is resent, and no other provider is used.
- **FR-015**: Closing the studio while a run is held MUST end the run, wait for its end and store its answers before the window goes. It
  MUST NOT ask again when no paid request is under way. Only when an answer that arrived could not be stored, it asks MG-4399's question.
- **FR-016**: In a run that can be resumed, every answered request, single or tool turn, MUST be recorded before the next one is sent, and
  Resume interrupted run MUST use the recorded answer. If the record fails, the run MUST send nothing more and say at its end whether a reply or a step before a request was not stored. A request without a recorded answer MUST wait for the person's decision.
- **FR-017**: Showing another song or another branch MUST stop the run of the song before, except a paused run while another branch is
  shown, which waits. This also holds when the other song comes from an earlier session of the program, by Undo or by restoring a version;
  if it cannot be told whether it is another song, the run MUST pause and say so. A song opened after the run began is always another one.
  Directly before each request the run MUST ask whether its own song, folder and branch are still shown; if not, nothing is sent. A window that is busy
  MUST NOT hold a request back while its song and branch are as they were; a change that is under way, or made since the last look, holds
  it until the window has answered. Nothing of the run is written to another song or branch.
- **FR-018**: Pause MUST record a run that was not started in Run controls, or that was reopened, as already going, not as started a second time.
- **FR-019**: When a song is opened again, a run that was started before and has no running task MUST be shown as "Opened again: nothing
  runs until you resume", with Resume available, not as "Running."
- **FR-020**: An answer that arrives after the person left the song, and the record for Resume interrupted run, MUST be stored with the
  run's own song, version and branch. When that song is shown again, the text MUST name the run and say how many of its changes wait for
  approval, also after a restart; it names the run that Resume interrupted run would start on the branch shown. If an answer cannot be stored, the text MUST say so when the run ends.
- **FR-021**: Reject of the plan MUST be refused, with the reason and without a request, when the run would go on with an AI model and the
  comparison of FR-005 fails. After changed locks alone it MUST go on and store its answers. A refused
  approval MUST leave the plan waiting. A lock that waits for the next autosave when a run ends MUST be stored before the changes of the
  run, and no change MAY be applied over a lock.
- **FR-022**: No request that may cost money MUST leave without a stored place for its answer. Before a paid run starts, every role that may
  use the model MUST have a task in a saved session of this song. If that is not possible, or the song is in no song folder, the run MUST NOT
  start, nothing is sent, and the text says why. Such a task MUST NOT change the approval of the plan, the next task or the end of the session,
  and Pause MUST be stored for a run that has no approved plan. For a run of an older version Resume MUST name the roles without an answer
  and ask before a paid request. The gate MUST refuse a paid request that has no record, whatever way it comes.
- **FR-023**: When only locks differ from the start of an interrupted run, Resume interrupted run MUST stay available to press, send nothing,
  and name the locks that were added or removed, the way out, and that the answers are kept. The stored answers stay listed. When the locks
  are the same again, it MUST go on.
- **FR-024**: Every way to send a request MUST have one last question that the sender can give it, asked in this order: stopped, paused, then
  this question. All three are asked after its turn, after a wait for the rate limit, after the question about the cost and after each
  Resume. Only this question is asked again directly before each send, next to the connection: after consent and after every change of key or account. Its refusal keeps its own
  code and text, ends only that request, gives the turn to the next one, and is recorded as not sent. MG-4740 gives the question about the
  locks. The Claude Code window asks its own questions (preview, usage, consent) before it makes its request; MG-4740 asks after them.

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
  close each), the stored-status check taken out, the question after the turn taken out, Resume without the comparison of the song, a
  single answer that is not recorded, a run that is not stopped when another song is shown, the question about song and branch taken out, a
  late answer that Resume does not find, the resume record written on the branch shown, Reject without the comparison, a paid run without a
  stored place, a role that gets no task, a changed lock that is not named, the last question left out, an older version taken
  for the run's song, a refused approval that ends the run, a run after changed locks that cannot store, a lock that waits for the autosave at the end of a run, a text without the run, a
  failed record that does not stop the run, answer tasks that undo the approval, a pause that needs an approved plan, an older run that is
  resumed without the question, the last question not asked next to the connection, a
  version from a branch switch taken for the run's song, a song opened later that only pauses the run, a failed last record that is
  not told, a lost answer that is not named, and a plan approval asked for a session that holds only answers.
- **SC-007**: After a pause, a close or a forced end of the program, and Resume interrupted run, the requests before and after it add up to
  those of the same run without an interruption.

- **SC-008**: In a paid run, for an AI song and for the Session tab, with tools and without, the song holds as many answers as requests were
  sent. Without a place, 0 requests are sent. An answer that could not be stored ends the run and is the only exception.

## Assumptions

- The Session tab's own Cancel stops the run and leaves the saved session open, so such a run can be resumed as today (MG-611). Only Run
  controls' Cancel run cancels the saved session.
- Two finished tests expected the old behaviour and are changed on purpose: one of MG-4044 (a run went on after another
  song was loaded) and one of MG-4103 (the late answer was only listed, and is now stored). One test of MG-4399, still
  open, changes too: an unsaved answer is now saved on its own branch, so closing has nothing to ask.
- MG-459 has passed; its folder and its contract stay as they are. This feature adds the connection that its bar lacks.
- MG-4486 keeps the durable task dispatch side of a pending pause (a session with running tasks that settles to
  paused). MG-4749 owns the composer run and its paid requests.
- Other paid senders keep their own stop: the plan request of Compose with AI ("Cancel step"; this feature adds that no plan repair follows
  a cancel), the generation of the same flow (this run), Generate > Compose, the AI panel's own Stop, actions on a selection, variants, the
  provider batch and the factory Run page. The build agent's report lists each with its stop button.
- Until MG-4765, Resume interrupted run uses the model that is chosen then; Resume of a held run does not change the model.
- Tests use stand-in models only. Nothing is sent over a network.
- New visible texts are listed for the owner in the report.
