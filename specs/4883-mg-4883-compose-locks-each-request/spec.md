# Feature Specification: Compose with an AI looks at the locks first

**Feature Branch**: `feat/mg-4883-compose-locks-g12`

**Created**: 2026-12-25

**Status**: Draft

**Input**: MG-4883 (money fix): "Generate > Compose with an AI, with Claude and with a local or compatible model alike, asks for no plan while a lock of the
open song keeps the composed song out. The message names the lock and says how to go on. The lock is asked at the press and again right before each request."

## Background (read in the code at 48b5c3ce7f)

- Compose with an AI asks for the plan of a whole new song. Claude is paid for it; a local model takes its time for it.
- The composed song takes the place of the open one. The program refuses that while the open song has any lock, because only the person may change locks.
- The locks are not looked at before the request. Since MG-3935 the refused song is kept and can be used after the lock is taken away, but the person learns of
  the lock only after the request is paid for.
- MG-4740 looks at the locks before the other AI requests for a song change. It left this one to MG-4883. MG-4835 covered Claude only.

## Clarifications

### Session 2026-12-25

Answered with documented defaults in an autonomous run; each answer is reversible.

- Q: Another song or branch is open when the request is about to leave. Does its lock stop the request? → A: No. The composed song is kept for its own song (MG-4843).
- Q: Is a song made offline when a lock stops the request? → A: No. It could not go in either, and the person asked for an AI plan.
- Q: Does an edit that can't be stored stop the request? → A: No, as today: the song is kept if it can't be put in place. A failing save is MG-4707.
- Q: Several reasons stand against the send at once. Which is named? → A: At the press, in this order: no AI allowed, a private mark, a lock, no place to keep the
  paid answer, the question about the recipient.

### Session 2026-12-25, second (the lead added this case)

- Q: The person marks the song or a part of it private after the press. With Claude the job ends; with a local model an offline song takes its place. Which holds? →
  A: The job ends for both. Private is private for every model, nothing takes the place of the stopped request, and the window says why.

### Session 2026-12-28 (built anew on 6ce317f03b, ruling 471)

- Q: What decides that it is still the song of the press? → A: The place that MG-4843 notes at the press: the song opened, its folder and its branch. The version
  doesn't count: an edit, an Undo or setting the lock makes another version of the same song, and a lock must not be skipped for that.
- Q: Does a changed version alone let the request go, since the composed song is then kept aside anyway? → A: No. With a lock the song can't be used even from there until the
  person takes it away.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A locked song costs no request (Priority: P1)

A person has locked the Lead track, opens Generate > Compose, ticks the box that lets an AI plan and presses OK. The window says at once which lock is in the way
and what to do. Nothing is sent and no question about the recipient is put.

**Why this priority**: It is money and time for a song that can't go in.

**Independent Test**: Lock a track, press OK in the Compose window with a stand-in model, count the requests and read the status line.

**Acceptance Scenarios**:

1. **Given** an open song with a locked track and Claude as the AI, **When** the person presses OK, **Then** no request is sent, nothing is booked, no job
   starts, no question is put, and the text names the lock and says how to go on.
2. **Given** the same song and a local or compatible model, **When** the person presses OK, **Then** the same holds, with the same text.
3. **Given** the person takes the lock away, **When** they press OK again, **Then** one request is sent and the composed song is put in place.

---

### User Story 2 - A lock set in the meantime stops the next request (Priority: P1)

A person presses OK, and while the job waits for its turn or gets ready they lock a track. The request does not leave any more.

**Why this priority**: A job can wait for another job, a rate limit or a pause; the lock is then as real as at the press.

**Independent Test**: Set a lock when the stand-in connection is made, and in another run when the first answer comes back.

**Acceptance Scenarios**:

1. **Given** a job that has not sent anything, **When** a lock is set, **Then** nothing is sent, no song is made offline in its place, and the text says that
   nothing was sent, which lock it is and how to go on.
2. **Given** a first answer that is no usable plan, **When** a lock was set before the second request, **Then** the second request is not sent, no song is made
   offline, and the text says that the answer could not be used and was not asked for again. It does not say that nothing was sent.
3. **Given** scenario 2 with Claude, **When** the job ends, **Then** the answer that was paid for is kept as today (MG-4802).
4. **Given** a job that has not sent anything, **When** the person marks the song or a part of it private, **Then** nothing is sent, no song is made offline in its
   place, and the text says that nothing was sent, why, and how to go on, the same for Claude and for a local model.

5. **Given** a job that has not sent anything, **When** the person takes back an edit with Undo and then sets a lock, **Then** nothing is sent, as in scenario 1.

---

### User Story 3 - Nothing is refused without need (Priority: P2)

A person whose song could take the plan is not held up by a lock that does not matter.

**Why this priority**: A check that refuses too much is a new fault.

**Independent Test**: Open another, locked song while the job gets ready, and compose on a song without locks.

**Acceptance Scenarios**:

1. **Given** a job of a song without locks, **When** another song or branch with a lock is open by the time of the request, **Then** the request is sent and the
   composed song is kept for its own song (MG-4843).
2. **Given** a locked song, **When** the person composes offline, **Then** everything is as before: the song is made and kept.

### Edge Cases

- Region locks that can't be read count as a lock, as they do when the song is put in place.
- A lock set after the last request has left: as today, the composed song is kept and can be used after the lock is taken away.
- The window is closed while the job is about to ask: nothing is sent, and closing does not hang.
- Several reasons at once: the first of this order is named: no AI allowed, a private mark, a lock, no place to keep the paid answer.
- An edit that can't be stored: the request is sent, and the composed song is kept if it can't be put in place.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Compose with an AI MUST look at the locks of the open song when the person presses OK, before any question, job, reservation or request, the same for
  Claude and for a local or compatible model.
- **FR-002**: The refusal MUST name the lock and say how to go on, in the words of MG-4740 for a whole new song, without the person's reason of a lock.
- **FR-003**: The locks MUST be asked again right before each request of the job, the second one included, after every wait and before money is reserved.
- **FR-004**: A request stopped by a lock MUST NOT be replaced by a song that is made offline.
- **FR-005**: The text MUST say that nothing was sent only when no request of this job was sent; after a first request it MUST say that the answer could not be used
  and was not asked for again.
- **FR-006**: An answer that was paid for MUST stay kept when a lock stops the next request.
- **FR-007**: A lock MUST NOT stop the request when another song or another branch is open at that moment. An edit, an Undo or a Redo in the same song MUST NOT count as
  another song.
- **FR-008**: The check MUST use the rule that decides when the song is put in place, not a rule of its own.
- **FR-009**: Compose offline and the bytes of every request MUST stay as they are.
- **FR-011**: A private mark set after the press MUST end the job like a lock does: no further request, no song made offline in its place, and a text that gives the
  reason of the private mark and the way on, with the distinction of FR-005. This holds for Claude and for a local or compatible model.
- **FR-010**: Closing the window MUST NOT wait for the check, and a job whose window is gone MUST NOT send.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: On a locked song, OK leads to 0 requests, 0 questions and 0 jobs for both kinds of AI.
- **SC-002**: A lock set before the first request leads to 0 requests; one set before the second leads to exactly 1. In neither case is a song made offline.
- **SC-003**: After the lock is taken away the same press leads to exactly 1 request and the song in place.
- **SC-004**: With another locked song open, exactly 1 request is sent and its song is kept.
- **SC-006**: A private mark set before the first request leads to 0 requests and no song made offline, for both kinds of AI.
- **SC-007**: An Undo followed by a lock before the first request leads to 0 requests, for both kinds of AI.
- **SC-005**: Each of the checks, taken out, turns a test red.

## Assumptions

- Only stand-in models are used in the tests. Nothing is sent to a real one.
- A compatible model on another computer can't be asked by Compose today; when it can, it goes the same way and is covered.
- Not part of this feature: a failing save (MG-4707) and each role's own part of a composer session (MG-4357).
- Nothing new is stored; the text is shown in the status line and the list of notices, like the other refusals of Compose.
