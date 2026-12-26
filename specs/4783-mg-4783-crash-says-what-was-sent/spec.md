# Feature Specification: After a crash the studio says what an AI run sent (MG-4783)

**Feature Branch**: `feat/mg-4783-crash-says-true`

**Created**: 2026-12-25

**Status**: Draft

**Input**: MG-4783 "After a crash the studio says 'nothing was sent' only when the run's own send records hold no send; otherwise it names the answered turns
and those that may have been charged. Test: kill before the first send, after a send, after an answer."

## Background

An AI run with tools saves no session while it runs. When the studio ends during such a run and the song is opened again, the Session tab says "An AI run was
interrupted before its first save; nothing was sent." This is printed without looking at anything. The run may have sent several paid requests by then. Every
request of a run that can cost money is recorded in the song before it leaves (MG-4749), so the true answer is stored; it is only not read. The line shown when a
saved session is restored has the same fault: it ends with "nothing was sent" whatever the run did.

## Clarifications

### Session 2026-12-25

These are documented, reversible defaults of the builder, not answers of the owner.

- Q: What is shown when a run of an earlier version has recorded some requests, but its records may not cover all of them? → A: The counts, with the addition
  that further requests may not be recorded.
- Q: Does a finished run that is restored get counts too? → A: No. Its text says that opening the song sent nothing, which is true, and claims nothing about the
  run.

### Session 2026-12-25, after the outside judgement of 033adde6bf

- Q: Were answered requests charged? → A: Yes. They are called charged; the ones without a saved answer are counted apart, as possibly charged.
- Q: What does Resume promise when the records are incomplete? → A: Nothing about answers that the song doesn't hold: they may be asked and paid for again.
- Q: What if the song can't store the run's own record? → A: By ruling 300 a paid run doesn't start, and one that goes on after a decision sends nothing more.

### Session 2026-12-26

Answered by the lead's rulings 343, 348 and 366 and research's second reading.

- Q: What does Resume promise about answered requests when the records are complete? → A: That they are not sent again without asking the person. A stored answer may
  no longer fit the settings of now; then Resume asks first ([MG-4765](../4765-mg-4765-resume-same-model/spec.md), FR-013).
- Q: Does the rule about a record that can't be stored also hold for a resumed run of a model that does not charge? → A: Yes. Otherwise the record would still name the
  model before.
- Q: May a new paid run start while the run record or a send record in the song can't be read? → A: No (rulings 294 and 367). It would replace the record that may
  name charged requests, or store its answers among damaged ones. The text names the file. An offline start is not held back.
- Q: And a new run with a model that does not charge (ruling 412)? → A: It would replace the run record too, so it doesn't start over a run record that can't be read.
  "Compose with AI" checks this before it asks for a plan, so that no plan is paid for that could not be used.
- Q: What does a resumed run do when its model gives no answer? → A: It stops and is kept; nothing is made offline in its place.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - The person learns that requests went out before the crash (Priority: P1)

The studio ended during an AI run. The person opens the song again and reads in the Session tab how many requests were answered and how many have no saved
answer and may have been charged, so that they can check the bill and decide whether to resume.

**Why this priority**: a false "nothing was sent" hides money that was spent.

**Independent Test**: end the studio with one request on its way, and again after an answer; open the song; read the Session tab's status.

**Acceptance Scenarios**:

1. **Given** a run that ended after its first request left and before the answer was stored, **When** the song is opened, **Then** the status names 0 answered
   requests and 1 without a saved answer that may have been sent and charged, and does not say "nothing was sent".
2. **Given** a run that ended after an answer was stored, **When** the song is opened, **Then** the status names the answered requests and those without a saved
   answer, each with its count.
3. **Given** either case, complete records and a run that can be resumed, **When** the status is read, **Then** it also says how to continue and that answered
   requests are not sent again without asking the person.
4. **Given** either case and a run that can't be resumed (the song was changed since), **When** the song is opened, **Then** the counts are still named,
   with the reason why the run can't be resumed.
5. **Given** a run that ended after an answer was stored and before the next request left, **When** the song is opened, **Then** the answered requests are named,
   as charged for the Claude API and as possibly charged for another server, and nothing is said about requests without an answer.
6. **Given** a song that can't store the run's record, **When** the person starts a paid run, or decides the plan of one, **Then** no (further) request leaves
   and the status says why.
7. **Given** a run that used an AI model which can't be used now, **When** the person chooses Resume interrupted run, **Then** nothing is sent and nothing goes on
   offline, the status names the model and says that the run is kept, and the next opening names the same requests.

---

### User Story 2 - "Nothing was sent" stays, where it is true (Priority: P1)

**Why this priority**: a warning about charges that never happened makes the next one worthless.

**Independent Test**: end the studio before the first request of a run; open the song.

**Acceptance Scenarios**:

1. **Given** a run that ended before its first request left, **When** the song is opened, **Then** the status says that nothing was sent.
2. **Given** a request that was refused on this computer before it left, and no other, **When** the song is opened, **Then** the status says that nothing was
   sent.
3. **Given** a run that ended before its first request left and that can't be resumed (it was started from the brief), **When** the song is opened, **Then** the
   status says that nothing was sent and why it can't be resumed.
4. **Given** a restored session of an offline run, **When** the song is opened, **Then** the text is the one of today.

---

### User Story 3 - What can't be known is said to be unknown (Priority: P2)

**Why this priority**: guessing "nothing was sent" from missing or damaged records is the same fault again.

**Independent Test**: damage a run's records, or remove the mark of a version that records every request; open the song.

**Acceptance Scenarios**:

1. **Given** records of the run that can't be read, **When** the song is opened, **Then** the status says that they can't be read, with the reason code, and that
   requests may have been sent and charged.
2. **Given** an online run stored by an earlier version, whose requests without tools were not all recorded, and no recorded send, **When** the song is opened,
   **Then** the status says that the records don't show whether a request was sent.
3. **Given** the same run with one recorded request, **When** the song is opened, **Then** the counts are named and that further requests may not be recorded.
4. **Given** either of these runs and that it can be resumed, **When** the status is read, **Then** it says that answers that the song does not hold may be asked
   and paid for again.
5. **Given** a run record that can't be read, **When** the song is opened, **Then** the status says so and that requests may have been sent and charged, and does not
   say "nothing was sent".
6. **Given** a run of a model that does not charge, started in the Session tab, that ended while a request was on its way, **When** the song is opened, **Then** the
   status says that requests may have been sent, that the model does not charge and that the run has no Resume.
7. **Given** a run record or a send record that can't be read, **When** the person starts a paid run, **Then** no request leaves, the record is unchanged, and the
   status says why and names the file.

### User path

```
PATH      studio (offscreen) > Session tab, AI run with a stand-in provider
INPUT     the studio ends (a) before the first request, (b) with the first request on its way, (c) with the third on its way, after two answers; the song is opened again
SEES      (a) "...nothing was sent. Choose Resume interrupted run to continue it." (b) "Requests answered: 0. Without a saved answer: 1 (may have been sent and charged)." (c) the same with 2 and 1
STORED    nothing new: opening the song writes nothing
KILL      the case itself; opening twice shows the same text, and no request leaves
NOT       an offline run: today's text
TEST      backlog.mg_4783.ac01 to ac22, gate tier, offscreen
```

### Edge Cases

- A request that was repeated by the person after a lost answer counts twice: one answered, one without a saved answer.
- A request that the provider refused after it arrived counts as one without a saved answer: "may" stays true, and the person can check.
- A run whose request changed on the way (a later generation of the same role's records): all its records count.
- A finished run: its session is restored and the text claims nothing about sends except that opening the song sent nothing.
- The program ends after a request was recorded and before it left (it may wait for its turn or a pause there): it counts as one without a saved answer,
  "may have been sent".
- A run with a model that does not charge: only its requests with tools are recorded. The text names those, or says that requests may have been sent, and
  that the model does not charge.
- A run started from the brief keeps no plan and can't be resumed: what it sent is named with that reason, and for a paid run also that its
  answers stay in the song and that a new start asks for them again and pays again.
- Another run's requests in the same song are not counted. A damaged record of another run can't be told apart: the text speaks of some records in this song.
- The record belongs to a branch: on another branch nothing is said about the run. Back on its branch the run is named with what Resume does, without counts.
- "It sent nothing" speaks of the run only, not of a paid plan request made before it (MG-4802).
- The person decides the plan while no request is on its way: the record of the first part is finished then, and is opened again before the run goes on.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: On opening a song with an interrupted AI run, the Session tab MUST take what it says about sent requests from the run's own stored send records.
- **FR-002**: It MUST say "nothing was sent" about a run only when the run was offline, or when the records are complete, readable and hold no request that left.
- **FR-003**: When at least one request left, it MUST name the number of answered requests and the number without a saved answer, say that the former were
  charged by the Claude API, or may have been by another server, and that the latter may have been sent and charged, and leave out the latter when there are none.
- **FR-004**: When the records can't be read or don't cover every request of the run, it MUST say so and that requests may have been sent and charged.
  When such a run has recorded requests all the same, their counts MUST be named together with the remark that more may not be recorded.
- **FR-005**: An interrupted run that sent something MUST be named also when it can't be resumed, with the reason.
- **FR-006**: The line of a restored saved session MUST follow FR-002 to FR-004 for its run.
- **FR-007**: Reading and showing this MUST send nothing, ask for no provider and change nothing in the song.
- **FR-008**: For a run with a model that does not charge, the text MUST say so instead of speaking of a charge.
- **FR-009**: The text MUST name the run (as MG-4749 FR-020 asks), and MUST say what it sent also when the saved session can't be read.
- **FR-010**: An older program MUST still be able to read the run record: its format name and the fields known before stay as they were, and a field
  that a program does not know is passed over.
- **FR-011**: The text MUST promise that answered requests are not sent again without asking the person only for a run whose records are complete. For another run with a model that costs
  money it MUST say that answers that the song does not hold may be asked and paid for again.
- **FR-012**: A run that can cost money MUST NOT start when its record can't be stored, and MUST send nothing more when that fails before it goes on after a
  decision. The status MUST name the reason. The record of an earlier run MUST stay the one that is named.
  A resumed run MUST NOT go on when its record can't be stored, with a model that does not charge either.
- **FR-013**: Resume interrupted run MUST NOT go on offline for a run that used an AI model. When its model can't be used it MUST send nothing, name the model and
  the reason, and leave the run's record as it is. When the model gives no answer after the run went on, MG-4765 FR-007 holds: the run stops and stays resumable.
- **FR-014**: When the run's own record can't be read, the text MUST say so and that requests may have been sent and charged, also after a restored session.
- **FR-015**: Every run with an AI model in a song folder MUST have a run record from before its first request, also one that can't be resumed.
- **FR-016**: A new run that can cost money MUST NOT start while the run record of the shown branch or any send record in the song can't be read. This is checked before
  the consent question. Nothing is sent, the records stay as they are, and the text says why and names the file.
  A run with a model that does not charge MUST NOT replace a run record that can't be read. The AI song flow checks this before it asks for a plan.

### Key Entities

- **Send record** (existing): one entry per request before it leaves, and one for its answer or failure.
- **Run send count**: answered requests, and requests that left (or may have left) without a saved answer, of one run.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: In 3 of 3 end points (before the first request, after a request, after an answer) the shown counts equal the number of requests the stand-in
  received and answered.
- **SC-002**: "Nothing was sent" is shown in 0 cases in which the stand-in received a request, or in which the records are damaged or incomplete.
- **SC-003**: Opening the song sends 0 requests and leaves the stored records unchanged.

## Assumptions

- Outside this feature, in MG-5145: a run record that is missing although the song holds requests of a run, and a start with a model that does not charge while the
  run record can't be read.
- The records of MG-4749 are complete for runs it started; this feature is built on it and joins after it.
- A run whose record doesn't say that every request is recorded counts as one of an earlier version. The record gets one optional field for this; older
  records stay readable.
- "Request" is the word shown to the person; the records call it a turn.
- Resuming, its conditions and the question about a lost answer are those of MG-4749, MG-611 and MG-4765; this feature contains MG-4765 and joins with it or after it. The wording is a default until the owner has read it.
