# Feature Specification: An answer of an AI action that can't be stored stays in the window (MG-4448)

**Feature Branch**: `feat/mg-4319-4448-no-answer-lost`
**Created**: 2026-12-23
**Status**: Draft
**Input**: MG-4448 (paid work; left open by MG-4400): "if the last answer itself can't be stored, it is still lost; the window must keep showing it and closing must ask"

## The fault in this version

Read in the code, not reproduced. It is about **AI Regenerate**, **AI Vary** and **AI Revise** with a connected model.

- Each answer is stored in the song as it arrives. When that fails (a second program holds the song file, the disk is full), only
  the error is kept; the answer is dropped, one that can be used and a refused one alike.
- With no earlier answer the window says "Not created: ..." with the reason of the failed write. It doesn't say that an answer had arrived and was
  paid for, and "Create candidate" stays on: a second press sends and pays again.
- With earlier answers the window says "1 more answer arrived but could not be stored" and no more.
- Closing the action's window or the studio asks nothing; only the AI verbs and the composer session have a question.

The same loss in the composer session is MG-4399, on main. This feature covers the action's window only.

## Clarifications

### Session 2026-12-23

Decided by the writer with the careful default.

- Q: May the studio keep the unstored answer in a file outside the song? → A: No. The text of an AI reply is stored only as today; it stays in
  memory, the window says so, and the person can copy it.
- Q: Does the window try again by itself? → A: Only when it is closed. Otherwise the person presses "Store the answer". A silent retry could
  put an answer into Approvals while the person is reading that it failed.
- Q: Is a new request from the same window allowed while an answer is unstored? → A: No. It would most likely be unstorable too, and it is
  paid. Another action's window isn't blocked: it may be for the offline engine, and it has its own rule when it fails.
- Q: Does the question appear for a refused answer too? → A: Yes. It was paid for, and MG-4131 keeps refused answers for the person to read.
- Q: One question for each window at closing the studio? → A: Yes, one per window with an unstored answer, as for the AI verbs panels.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - The answer that couldn't be stored is still there (Priority: P1)

A person asks for one new version of four bars. The answer arrives while another program holds the song file. The window says that the
answer has arrived and isn't stored, and offers to store it again. When the file is free, one press stores it and it waits in Approvals.

**Why this priority**: the answer is paid for, and today the only way on is to pay again.

**Independent Test**: a stand-in model answers once while the song file is locked; unlock it and press "Store the answer".

**Acceptance Scenarios**:

1. **Given** an action whose only answer can't be stored, **When** it ends, **Then** the window says that the answer arrived, isn't stored
   and why, that nothing is sent again, and it shows the answer. It doesn't say "Not created".
2. **Given** that window and a song that can be written again, **When** the person presses "Store the answer", **Then** the answer waits in
   Approvals, the window says so, and nothing was sent.
3. **Given** that window and a song that still can't be written, **When** the person presses "Store the answer", **Then** the window says so
   with the reason and the answer stays.
4. **Given** three alternatives asked for and the third can't be stored, **When** the action ends, **Then** the first two are listed as
   today (MG-4400), and the third stays in the window as in scenario 1.
5. **Given** an unstored answer, **When** the person looks at "Create candidate" and "Preview again", **Then** they are off, with the
   reason beside them, until the answer is stored or discarded.

---

### User Story 2 - Closing asks (Priority: P1)

The person closes the action's window, or the studio, while an answer isn't stored. The studio tries once more to store it. If that fails it asks.

**Why this priority**: closing is the usual next step after a failure, and it would lose a paid answer without a word.

**Independent Test**: with an unstored answer and a locked song file, close the action's window, and in a second run the studio.

**Acceptance Scenarios**:

1. **Given** an unstored answer and a song that can be written again, **When** the window is closed, **Then** the answer is stored, no
   question comes, and the status line says that it waits in Approvals.
2. **Given** an unstored answer and a locked song file, **When** the window or the studio is closed, **Then** one question names the loss.
   Go back is the default and Escape; it leaves everything open and the answer there. Discard closes.
3. **Given** no unstored answer, **When** the window or the studio is closed, **Then** nothing is asked.
4. **Given** an unstored answer, **When** Windows ends its session, **Then** the studio tries once to store it and asks nothing, whether that works
   or not.

### Edge Cases

- The song was edited meanwhile: the answer is stored on the version it was made for. Approving it is refused as for every older candidate.
- The earlier answers were approved or rejected before the late one is stored: the late one waits in Approvals on its own.
- Another song is opened while the answer is unstored. A project file becomes a new version of the same song folder: the answer is stored on the
  version it was made for, never on the new one. Another song folder is refused in this window. The answer never reaches another song.
- The answer's words hold something like a key: the song stores the notes and the studio's own reasons, never the answer's words. This holds
  for the one try at the end of a Windows session too. Copying or saving the text is the person's own act.
- The reply was cut off or can't be read: the window shows the words that came, and says that the song stores only the reason. A reply without any
  words: the window says so, and there is nothing to copy or save.
- A refused answer is stored, but the end of the action can't be recorded: the window says exactly that. "Open approvals" records the end.
- The unstored answer had been refused by the checks: it is kept the same way and stored among the refused answers, not as a candidate.
- Several answers unstored (a connection that hands over all answers at the end): all are kept; the texts say how many.
- The song is opened read-only or its folder is gone: storing goes on failing; the person can copy the answer's text.
- A stand-in model (mock): the same rule; the texts don't call it paid.
- The computer stops while an answer is unstored: it is lost. It is only in memory, and the window says so.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: An answer of an AI action that arrived and couldn't be stored in the song MUST stay in the action's window until it is stored
  or the person discards it. This holds for a usable and for a refused answer, with and without earlier stored ones.
- **FR-002**: The window MUST say that the answer arrived, that it isn't stored, why, and that nothing is sent again, and MUST show the
  answer's own text, never the studio's words in its place. The answer's text can be copied and, by the person's own press, saved to a file they choose. A saved file is no storing in
  the song: the answer stays in the window and closing still asks.
- **FR-003**: "Store the answer" MUST store it as it would have been stored on arrival (same version of the song, same checks, same
  author) and list it in Approvals, or under Refused AI answers. The action's record MUST then count it as stored.
- **FR-004**: While an answer is unstored the same window MUST NOT send a request. Create candidate and Preview again are off from the moment the
  store fails, also when no earlier answer was kept.
- **FR-005**: Closing the action's window or the studio with an unstored answer MUST first try once to store it, and MUST ask when that
  fails, before anything is closed. The default and Escape leave everything open. Only the person's own press discards the answer.
  When Windows ends its session, the studio tries once to store the answer and asks nothing. The window's text has said before that the
  answer is only in this window.
- **FR-006**: No request MUST be sent by any of this, and the song's notes MUST NOT change.
- **FR-007**: The studio MUST NOT write the unstored answer to any other file by itself.
- **FR-008**: The user guide MUST say what the window does with an answer that can't be stored, and what closing asks.

### Key Entities

- **Unstored answer**: one answer of an action, in memory only, with the action, the version of the song and the model it belongs to.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: With the song file locked while the answer arrives and free afterwards, 1 press stores 1 of 1 answers; the stand-in model has counted 1 request in all.
- **SC-002**: With 3 alternatives and the third unstorable, 2 are listed at once and the third after 1 press; 3 requests in all.
- **SC-003**: Closing with an unstored answer and a locked song file asks 1 question on each of the 2 ways; Go back keeps the answer in 2 of 2; with a free file it asks 0.
- **SC-004**: While an answer is unstored, 0 requests can be started from that window.

## Assumptions

- Predecessors: MG-4400 (earlier answers are listed), MG-4399 (the composer session's rule and question), MG-4443 and MG-4441 (the request of an
  action is stopped before this question comes). The acceptance about the same loss in the other AI windows (AC-3) belongs to MG-4963.
- MG-4443 takes the three actions off the window's thread. It is built first; this feature then uses its end-of-action path. If the order
  changes, only the place where the unstored answer is handed over differs.
- MG-4273 shows the whole text of a refused reply in the same window. Both use one place for the text.
- A studio window with a song folder never changes to another folder (it is refused), so an action's window can't outlive its song.
