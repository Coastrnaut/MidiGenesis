# Feature Specification: Results go to the branch the person asked on (paid path)

**Feature Branch**: `feat/mg-4958-paid-path`

**Created**: 2026-12-31

**Status**: Draft

**Input**: "The AI verbs take the song from the branch that the person sees, and the answer is booked, shown and applied on
that same branch, also if the person switches while the answer is on its way or the program restarts. The same for the plan
editor. New shown words only if there is no other way."

## Where this comes from

An earlier branch, `feat/mg-4958-results-follow-branch`, holds the whole feature on top of 395 files of other features. That
branch stays as it is. This one takes over by hand what the paid path needs:

| Earlier commit | What it holds | Taken over here |
|---|---|---|
| b13b31da5a, a93be48300, cb323a88f0, 32bbd7007e, 82cb3d31fc, baa80cbbf6 | spec, plan, checklist, tasks | stories 1 and 2, rewritten; story 3 without its new texts |
| 2221c1f037 | the code | the AI verbs tab, the list of kept candidates, the wiring of both |
| d2fb3973af | the tests | the song with two branches, the stand-in, the cases of stories 1 to 3 |
| 6cd74066b8 | join with MG-4929 | nothing; it belongs to that feature |
| d727633f1c | an include for another feature | nothing |

No other commit of the earlier branch belongs to MG-4958.

### Acceptance that stays open here

- After a mere switch of branch the tab says "the song changed after this preview" (W1). Nothing is sent, but the sentence isn't
  quite true. A better one is proposed to the owner and isn't built.

These parts aren't built here. Each belongs to another entry of the ledger.

| Part | Where it belongs |
|---|---|
| Region instruction still works on the main line (story 4 of the earlier spec). It sends nothing: no caller sends a saved instruction. | MG-4686: "The panel uses the branch the person has open and names it" |
| The overlay of AI work and the timeline comparison still show the main line. | MG-5395 |
| The edit window of a kept candidate whose branch is gone has no message of its own. | MG-5396 |
| The list of kept candidates doesn't name its branch; that needs the owner's yes. | MG-5397 |
| Promote writes the main line on purpose, and its question says "into main" before anything is done. | nothing left; MG-5308 and MG-5350 hold the case of a main that changed |
| "Brief and Write" writes the main line on purpose, but says so only after the answer. | MG-5398 |
| Long and unusual branch names in the scope and status lines; the screen reader's description. | MG-5399 |

## Clarifications

### Session 2026-12-31

The person could not be asked. Each answer is the default taken and can be reversed.

- Q: May a text that was prepared on one branch be sent after a switch? → A: No. The person sees another song than the one in
  the text. Nothing is sent, and the tab asks for a new Prepare. (The earlier branch allowed it.)
- Q: May a result be applied while another branch is in front? → A: No. The change would be out of sight. The tab names the
  branch the answer was made for, keeps the answer, and offers Apply again as soon as that branch is in front.
- Q: What happens to a branch name that the person typed in the plan editor? → A: It stays; only an untouched field follows.
- Q: Which words are shown? → A: Words the studio has already, from MG-3592, MG-4805 and MG-5284, and two new ones, W6 and W7 of the contract.
- Q: Does the window name the branch before the send? (the lead's point of 2026-12-31) → A: Yes, with an existing text: the
  studio's status bar shows "Branch: X" at all times (MG-382), and the scope line of the AI verbs tab gets the same words,
  beside the text to be sent. In a song with one branch the scope line stays as it was.

## User Scenarios & Testing *(mandatory)*

The **branch in front** is the branch the studio window shows. A branch is **gone** when the song no longer has it.

### User Story 1 - The AI gets the song the person sees (Priority: P1)

A person works on the branch "idea" and asks the AI for a change. Today the AI gets the song of the main line, and the answer
changes the main line. The branch on the screen stays as it was.

**Why this priority**: The request is paid, is about the wrong song, and sends music the person did not mean to send.

**Independent Test**: With "idea" in front and another tempo on the main line, prepare, send to a stand-in and apply; read
the text that was sent and compare both branches before and after.

**Acceptance Scenarios**:

1. **Given** "idea" is in front, **When** the person prepares a request, **Then** the text to be sent holds the music of
   "idea" and none that only the main line has, and the text that is sent is that same text.
2. **Given** the answer to it, **When** the person applies it, **Then** "idea" has a new version and the main line is unchanged.
3. **Given** a new song was asked for with "idea" in front, **When** it is applied, **Then** it becomes the next version of
   "idea" and the main line is unchanged.
4. **Given** a text is prepared on "idea", **When** the person switches to the main line and presses Send, **Then** nothing is
   sent and the tab says that a new Prepare is needed. The same holds when the switch comes after Send but before the request leaves.
5. **Given** the main line is in front from the start, **When** the person asks and applies, **Then** all is as before.
6. **Given** a song with more than one branch, **When** the person looks at the tab before Send, **Then** the scope line names
   the branch the request is for; while a request of this window runs or its answer waits, it names the branch of that request.
   While a stored answer waits for another branch, the scope line names the branch in front, because the next request is for
   that one; the status line names the branch of the stored answer.

---

### User Story 2 - The answer stays with its branch (Priority: P1)

A person asks on "idea" and switches to the main line, or closes the program, before the answer is used.

**Why this priority**: The answer is paid. It must not change a song the person did not ask about, and must not be lost.

**Independent Test**: Hold the stand-in's answer back, switch, let it arrive, look; then switch back and apply.

**Acceptance Scenarios**:

1. **Given** the request left for "idea" and the main line is in front, **When** the answer arrives, **Then** it is kept on
   "idea", no branch changes, the tab names "idea" as the branch of the answer, and Apply is off.
2. **Given** scenario 1, **When** the person goes back to "idea", **Then** the result is offered and Apply changes "idea" only;
   one request was sent in all.
3. **Given** a stored answer for "idea" was not used before the program ended, **When** the song is opened again with "idea" in
   front, **Then** the answer is offered and Apply changes "idea" only, without a new request.
4. **Given** the same with the main line in front, **When** the tab shows the answer, **Then** it names "idea" and Apply is off;
   **When** the person switches to "idea", **Then** the answer can be applied there.
5. **Given** "idea" is gone when the answer arrives, **Then** no branch changes, the whole answer stays in the tab, and the tab
   says that the song no longer has that branch.
6. **Given** an answer for "idea" waits and the main line is in front, **When** the person prepares and sends a request there,
   **Then** nothing is asked, declined or discarded, the tab says that an answer for "idea" is waiting, and back on "idea" the
   answer is there and Apply works. The answer for the main line waits for the main line in the same way.
7. **Given** scenario 6 and an answer whose only copy is in the tab, **When** the person closes the window, **Then** the tab asks
   first, as it does for the answer on the screen.
8. **Given** scenario 6, **When** "idea" goes while its answer waits, **Then** the answer comes back once its place in the tab is free
   after a Cancel or a switch; it can be shown, copied, saved and deleted, Apply is off, and the tab says that the song no longer has
   that branch.
9. **Given** an answer waits for "idea" and the person asks a question on the main line, **When** they switch to "idea" before the
   reply comes and the program ends, **Then** the reply is offered when the song is opened again; **When** they go back to the
   main line instead and see it, **Then** it isn't offered again.
10. **Given** two unused stored answers after a restart, one for "idea" and one for the main line, and the tab shows the first, **When**
    the person applies it, puts it aside or deletes it, **Then** the tab first says what became of it and then shows the next one, with
    no restart and no new request; after Delete of an answer that can be applied, the next one comes after Cancel.
11. **Given** a stored answer for "idea" and an answer that came in this session for the main line and waits in the tab unseen, **When**
    the person applies the stored one, **Then** the other isn't offered a second time as an earlier answer; it is shown once, when the
    main line is in front.
---

### User Story 3 - The candidate list shows the branch in front (Priority: P2)

After Apply the AI verbs tab says that Undo is in the candidate list. Today that list shows the main line only.

**Why this priority**: Without it the sentence would be false for a result on another branch.

**Independent Test**: Keep one candidate on each of two branches, switch, and compare the list and what Apply changes.

**Acceptance Scenarios**:

1. **Given** each of two branches has a kept candidate, **When** the person switches, **Then** the list shows the candidate of
   the branch in front only, and Apply, Discard and Undo act on that branch.
2. **Given** Apply showed what it changes and was not confirmed, **When** the person switches, **Then** nothing is applied and
   the candidate is still open on its own branch.
3. **Given** the edit window of a candidate of "idea" is open, **When** the person switches and keeps the edit, **Then** the
   child is kept on "idea".

---

### User Story 4 - The plan editor starts on the branch the person sees (Priority: P1)

A person on "idea" starts a session from a plan. Today the field "Branch" says main.

**Why this priority**: A session can go on to paid work, and its song lands on the branch in the field.

**Independent Test**: Open the plan editor with "idea" in front, save a plan, press Start session and read the session's branch.

**Acceptance Scenarios**:

1. **Given** "idea" is in front, **When** the plan editor is opened and a session is started, **Then** the field said "idea" and
   the session belongs to "idea".
2. **Given** the field was not touched, **When** the person switches, **Then** the field names the new branch in front.
3. **Given** the person typed a branch name, **When** they switch, **Then** the typed name stays.

### Edge Cases

- A question of the tab is open and the person switches: the question goes, nothing is sent, and a new Prepare is needed.
- A decline or a plain answer to a question never changes a song. It is shown whatever branch is in front, unless an answer waits for
  the branch in front: then that one is shown, and the plain answer waits for its own branch. It is offered again, also after a
  restart, until it was seen.
- After a restart two unused answers wait, one for each of two branches: one is shown, first one that can be applied to the branch in
  front. Once it was applied, put aside or deleted, the next one is shown without another restart. After Delete of an answer that can
  be applied, its result has to be closed with Cancel first. A mere switch of branch doesn't show the second one.
- A read-only window and the New song window don't show the next stored answer after the first; it is offered at a later opening. In a
  read-only window Cancel marks nothing as used, so the same answer would come back at once.
- An answer that was asked on another branch is judged "older version" against its own branch, not the one in front.
- Two branches with the same music: a switch still ends a prepared text.
- A second window shows the same song, read-only, and another branch: each window names its own branch, and the text prepared in the
  first window is sent for the branch of the first window.
- The new-song window has a song with one branch only: nothing changes there.
- "Brief and Write" in the same tab still writes the main line (MG-3603 FR-012).

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The AI verbs tab, the list of kept candidates and the plan editor's branch field MUST use the branch in front
  from when they are first shown and after every switch.
- **FR-002**: A request MUST belong to the branch in front at Prepare. Its text, lock check, the branch in its record, the kept
  candidate, Discard and Apply MUST use that branch.
- **FR-003**: When another branch comes in front before the request leaves, nothing MUST be sent, and the tab MUST say so.
- **FR-004**: While a result is of another branch than the one in front, Apply MUST be off, no branch may change, the answer
  MUST stay available, and the tab MUST name the branch of the answer, or say that the song no longer has it.
- **FR-005**: When the branch of a waiting result comes in front again, the result MUST be offered for Apply without a new request.
- **FR-006**: A stored answer that is offered after a restart MUST follow FR-004 and FR-005 as well.
- **FR-007**: The list of kept candidates MUST close an unconfirmed Apply on a switch, and an open edit window MUST keep its
  edit on the branch of its candidate.
- **FR-008**: The plan editor's branch field MUST keep a name that the person typed.
- **FR-009**: The feature MUST NOT add shown words other than the line of FR-011 and the sentence W7, nor requests or stored record fields, and MUST
  NOT send again by itself.
- **FR-010**: In a song with more than one branch the tab MUST name the branch of the request before it is sent, in the
  existing words "Branch: X".
- **FR-011**: A request on one branch MUST leave the result or stored answer that waits for another branch as it is: its kept
  candidate, its file and its record, with no outcome recorded for it. One line per such answer MUST name its branch. When that
  branch is in front and no request runs, the answer MUST be shown again and FR-005 holds. When the branch is gone, the answer
  comes back once its place in the tab is free after a Cancel or a switch. An answer that was laid aside before it was shown MUST be
  offered again until it was seen, also a decline and an answer to a question.
- **FR-012**: When another branch comes in front while Send asks the person something, nothing MUST be sent, whatever the reply.
- **FR-013**: When a stored answer that was offered after a restart was applied, put aside or deleted, the tab MUST show the next
  unused stored answer of the song, after the sentence that says what became of the first. FR-004 to FR-006 hold for it too. After
  Delete of an answer that can be applied, the next one MUST come once its result was closed with Cancel. An answer that waits in the
  tab already MUST NOT be offered a second time. A read-only window and the New song window don't show the next one; there it is
  offered at a later opening.

### Key Entities

- **Branch in front**: the branch whose song the window shows.
- **Branch of a request**: fixed at Prepare; for a stored answer that comes back after a restart it is the branch recorded with
  the answer. It ends when the result is applied, cancelled, refused or replaced.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: With another branch in front, a request, its answer and its Apply make 0 changes to the main line and 1 new version
  on the branch in front. The same check fails before this change.
- **SC-002**: The text that is sent holds the tempo of the branch in front and 0 times the tempo of the main line.
- **SC-003**: With a switch after the request left, 1 request is sent, 0 branches change until the person is back, and then 1 does.
- **SC-004**: With a switch before the request leaves, 0 requests are sent.
- **SC-005**: After a restart the stored answer is applied to its own branch with 0 new requests.
- **SC-006**: A session started from the plan editor belongs to the branch in front in 1 of 1 cases.
- **SC-007**: In a song with two branches the scope line names the branch of the request in 3 of 3 checks (before Send, while it
  runs, while its answer waits); in a song with one branch it names a branch 0 times.
- **SC-008**: With an answer waiting for "idea" and a request on the main line, 0 answers are lost, 0 outcomes "declined" are
  recorded, and Apply on "idea" afterwards makes 1 new version there with 0 further requests.

## Assumptions

- Kept candidates that are stored today stay on the branch they were kept for. Nothing is moved.
- An archived branch is still in the song: the answer names it and waits until that branch is in front again.
- When the plan editor's field still shows the branch in front, a session may be started there; the session's own rules decide
  whether it works on a draft.
- This builds on `fix/branch-switch-draft` (6b36a4bd50): a switch stores the typed texts first.
