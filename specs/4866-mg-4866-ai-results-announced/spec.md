# Feature Specification: Results and limits of the AI windows are announced

**Feature Branch**: `feat/mg-4864-safe-questions` (ledger id MG-4866, spec folder `specs/4866-mg-4866-ai-results-announced`)

**Created**: 2026-12-25

**Status**: Draft

**Input**: MG-4866. Evidence: sweep AA, findings AA-8, AA-9, AA-10 and AA-12, read at 143b9de2cf and not run.

## Background (read at 322ae6cafd)

- Four windows show the result of paid AI work only as painted text: the AI panel with its brief part, the batch window, the Claude Code
  send window, and Regenerate, Vary and Revise. A person who uses a screen reader isn't told that an answer came or that a limit stopped it.
- After a failed AI action the studio even announces "AI action stored; its candidates wait in Approvals."
- The composer session's refusals are recognised by their first words. "Not started:", "Not resumed:" and "Not applied:" are not among them.
- The connection status in the status bar has a state for a reached cost limit. A request of the AI panel that the cost limit of the
  Claude API stops never sets it.
- Alt+R rejects in the approval inbox. In other panels it restores a candidate, tries a task again, resets values, approves a paid plan,
  releases the rest of a paid batch or resumes a run.

## Clarifications

### Session 2026-12-25

Autonomous run: each question is answered with the recommended option (reversible, for the lead to see).

- Q: Is every status line announced? → A: No. Only the result of a request and the reason why a pressed Send or Start did nothing.
- Q: Which results interrupt what is being read? → A: Failures, refusals and limits do. Answers, finished work and what the person stopped wait their turn.
- Q: Who announces the result of a Claude Code send, its own window or the one that asked? → A: The one that asked, since the send window closes with the result. The send window announces only why Send did nothing, and which key stops a running send.
- Q: Does Alt+R go from every button that isn't Reject? → A: From every button that approves, releases, starts, resumes or tries again, and from every written panel key. Underlined letters of buttons such as Refresh stay: they send nothing and decide nothing.

### Session 2026-12-26

After an outside judge's findings; again answered with the recommended option.

- Q: What does the status bar say when the cost limit stops a request of the AI panel, while another AI is connected? → A: It names only what is stopped: "; AI panel: cost limit reached" stands behind the state of the connected AI, which doesn't change. The bar doesn't say that the program is offline.
- Q: When does that note go? → A: When it no longer holds or nobody knows: the limit, the price, the model, the connection or the song changed, or a later request of the AI panel had room.
- Q: Who announces this limit? → A: The AI panel, once, with what to do. The status bar only shows its note.
- Q: Which other pressed buttons must say why nothing happened? → A: Resume, Stop, Apply and Open approvals too, and any result that could not be stored. A refused AI change is announced with its role, and its status line isn't said a second time.
- Q: Which windows still speak when nobody sees them? → A: The batch window, whose work goes on while it is hidden: a visible window of the studio speaks for it, also when another program is in front. A window that is gone says nothing.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A result is spoken (Priority: P1)

A person who uses a screen reader hears that paid work ended and how, without searching the window.

**Why this priority**: the work costs money, and it can take minutes.

**Independent Test**: count the announcements in each window for an answer, a refusal and a limit.

**Acceptance Scenarios**:

1. **Given** the AI panel or its brief part, **When** an answer arrives, **Then** its status is announced once, politely.
2. **Given** the same, **When** the request fails, is refused or is stopped by a setting or a limit, **Then** the status is announced once
   and interrupts. When the person stopped it but the answer that had come could not be saved, it interrupts as well.
3. **Given** the batch window, **When** the pilot or all songs are done, **Then** the status is announced once, politely; **When** a limit or
   a fault ends the step, **Then** once, and it interrupts.
4. **Given** the Claude Code send window, **When** Send is refused, **Then** the reason is announced once and interrupts; **When** the person
   presses Escape during a send, **Then** "Claude Code is still working. Press Stop to stop it." is announced.
5. **Given** Regenerate, Vary or Revise, **When** nothing was created, **Then** the reason is announced once and interrupts, and the studio
   doesn't say that candidates wait in Approvals.
6. **Given** any of these, **When** the result is announced, **Then** the keyboard focus stays where it was.
7. **Given** a kept answer in the AI panel or a song in its brief part, **When** Apply is refused or its result can't be saved, **Then** the
   reason is announced once and interrupts.
8. **Given** the brief part without an AI, **When** the person presses Write, **Then** it is announced once, politely, that the local engines
   wrote the song.
9. **Given** the batch window, **When** the pilot has ended but some of its songs did not arrive, **Then** the status says how many are missing
   and doesn't call the pilot done; it is announced once and interrupts.
10. **Given** the batch window between two steps, **When** the person presses Stop, **Then** "The batch is stopped. No further song is sent until you press Resume." is
    announced once, politely; **When** the stop can't be written, **Then** the reason is announced once and interrupts.
11. **Given** Vary with several answers, **When** some are stored and others were refused or could not be stored or listed, **Then** the action
    window announces both once and interrupts, and the studio doesn't add that the action is stored.

---

### User Story 2 - A refusal of the composer session is spoken (Priority: P2)

**Why this priority**: the person pressed Start and nothing happens.

**Independent Test**: provoke a refusal and count the announcements.

**Acceptance Scenarios**:

1. **Given** a start, a resume or an approval that the composer session refuses, **When** the refusal is shown, **Then** it is announced once
   and interrupts, whatever its first words are. The same holds for a rejection, and for a decision that could not be saved, in a running, a
   kept and a restored session.
2. **Given** a status that is no refusal, **When** it is shown, **Then** it isn't announced as one.
3. **Given** a change proposed by an AI role, **When** its approval is refused, **Then** one announcement names the role and the reason and
   interrupts, and the status line isn't announced beside it.

---

### User Story 3 - The status bar shows a reached cost limit (Priority: P2)

**Why this priority**: the limit is seen in the AI panel only; somebody who looks at the status bar believes that the way is open.

**Independent Test**: with another AI connected, send from the AI panel with a cost limit that has no room; then raise the limit.

**Acceptance Scenarios**:

1. **Given** a connected local AI and an AI panel that uses the Claude API with a cost limit that has no room for the request, **When** the
   person sends, **Then** nothing is sent, the panel announces once that the cost limit has no room and what to do, and the status bar shows
   "; AI panel: cost limit reached" behind the unchanged state of the local AI, without an announcement of its own.
2. **Given** that note, **When** the limit, the price, the model, the connection or the song changes, **Then** the note goes.
3. **Given** that note, **When** a later request of the AI panel has room and is sent, **Then** the note goes.

---

### User Story 4 - Alt+R rejects or is harmless (Priority: P2)

**Why this priority**: a habit from one panel must not spend money in another.

**Independent Test**: compare the keys of all panels.

**Acceptance Scenarios**:

1. **Given** the candidate decisions, **When** the person presses Alt+R, **Then** the selected candidate is rejected; Restore has Alt+Z.
2. **Given** the factory Run page, the batch window, the run controls, the task queue or the generator browser, **When** the person presses
   Alt+R, **Then** nothing is approved, released, resumed, tried again or reset.
3. **Given** a new button that takes Alt+R, **When** the tests run, **Then** they fail and name it.
4. **Given** the question whether files are replaced, the list of private marks or the storage window, **When** the person presses Alt+R,
   **Then** nothing is replaced or removed.

### Edge Cases

- The batch window is closed while its songs are made: the result is announced from the window that is in use.
- Another program is in front when the result comes: it is announced from a visible window of the studio.
- The same refusal twice, after two presses: it is announced twice.
- The person stopped the request: the result is announced politely.
- No screen reader is active: nothing changes.
- The AI window goes away before the result: nothing is announced for it.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Each result of a request in the four windows MUST be announced once, with the words that the window shows.
- **FR-002**: Failures, refusals and limits MUST interrupt; answers, finished work and requests that the person stopped MUST NOT.
- **FR-003**: When a pressed Send, Approve, Release, Resume, Stop, Create, Apply or Open approvals does nothing, or its result could not be
  stored, the reason MUST be announced once, and it interrupts.
- **FR-004**: The studio MUST NOT say that candidates wait when none was stored, nor that an action is stored when a part of it is missing.
- **FR-005**: Every refusal of the composer session to start, resume, apply or reject, in a running, a kept and a restored session alike, MUST
  be marked as a refusal and announced exactly once, and it interrupts. The announcement MUST follow the mark, not the first words. A refused
  AI change is announced with its role instead of its status line.
- **FR-006**: While the last request of the AI panel was stopped by the Claude API's cost limit, the status bar MUST say so for the AI panel
  only. The note MUST go when the limit, the price, the model, the connection or the song changes or a request has room, and MUST NOT change
  or replace the state of the connected AI.
- **FR-007**: Alt+R MUST mean Reject wherever a panel writes the key, and MUST NOT approve, release, start, resume, repeat, replace or remove
  anything without a question.
- **FR-008**: No announcement MUST move the focus or open a window.

### Key Entities

- **Announcement**: words that a screen reader speaks by itself, either at once or when it is free.
- **Refusal**: the answer of the composer session that it did not do what was asked, or could not save it, with the reason.
- **Limit note**: the words behind the status bar's state that say that the cost limit stopped the AI panel's last request.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: In each of the four windows an answer, a failure and a limit give exactly 1 announcement each.
- **SC-002**: 100 % of the refusals to start, resume, apply or reject in the composer session are announced, each exactly once.
- **SC-003**: 0 buttons that approve, release, start, resume, repeat, replace or remove without a question react to Alt+R.
- **SC-004**: Each acceptance point has a planted fault that turns its named test red.

## Assumptions

- The tests count the events that the studio raises. No screen reader is run; how one speaks them is not shown.
- The composer session's refusals share one way of being shown. The tests provoke a refused start twice, a refused approval in a running and
  in a restored session, and a second rejection of a decided change; the others are read, not run. That a window which is gone announces
  nothing is read as well: its waiting for the result ends with it.
- New keys, as defaults for the owner: Reject Alt+R and Restore Alt+Z in the candidate decisions; Retry Alt+Y in the task queue; Reset
  parameters Alt+Z in the generator browser; Approve this plan Alt+W on the Run page; Release Alt+E and Resume Alt+U in the batch window;
  Resume Alt+U in the run controls; Request generation Alt+Q in the energy curve.
- New words, as defaults for the owner: "; AI panel: cost limit reached"; "Nothing was sent (code): your cost limit has no room for this
  request. Raise the limit in the Models panel, then press Prepare. The song is unchanged."; "The pilot has ended, but 1 of its 4 songs did not
  arrive. Look at the list before you press Release. Nothing more is sent until then."; "The batch is stopped. No further song is sent until you press Resume."
- New underlined letters: Replace files on F, Remove it (private marks) on M, Remove previewed permanently on V.
- Limits of the other ways to the AI already reach the status bar (read, not run). Limits of Claude Code are said in its send window. When that window
  refuses a Send and the person closes it, the panel that asked then says its own result: those are two events.
- Not covered: the end of a whole run of the composer session. It is shown and not announced; it needs an id of its own.
- The approval inbox's success is MG-4686, the end of a send in its window MG-4936, the batch window's own closing MG-4850 and MG-4852.
