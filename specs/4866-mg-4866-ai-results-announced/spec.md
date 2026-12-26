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

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A result is spoken (Priority: P1)

A person who uses a screen reader hears that paid work ended and how, without searching the window.

**Why this priority**: the work costs money, and it can take minutes.

**Independent Test**: count the announcements in each window for an answer, a refusal and a limit.

**Acceptance Scenarios**:

1. **Given** the AI panel or its brief part, **When** an answer arrives, **Then** its status is announced once, politely.
2. **Given** the same, **When** the request fails, is refused or is stopped by a setting or a limit, **Then** the status is announced once
   and interrupts.
3. **Given** the batch window, **When** the pilot or all songs are done, **Then** the status is announced once, politely; **When** a limit or
   a fault ends the step, **Then** once, and it interrupts.
4. **Given** the Claude Code send window, **When** Send is refused, **Then** the reason is announced once and interrupts; **When** the person
   presses Escape during a send, **Then** "Claude Code is still working. Press Stop to stop it." is announced.
5. **Given** Regenerate, Vary or Revise, **When** nothing was created, **Then** the reason is announced once and interrupts, and the studio
   doesn't say that candidates wait in Approvals.
6. **Given** any of these, **When** the result is announced, **Then** the keyboard focus stays where it was.

---

### User Story 2 - A refusal of the composer session is spoken (Priority: P2)

**Why this priority**: the person pressed Start and nothing happens.

**Independent Test**: provoke a refusal and count the announcements.

**Acceptance Scenarios**:

1. **Given** a start, a resume or an approval that the composer session refuses, **When** the refusal is shown, **Then** it is announced once
   and interrupts, whatever its first words are.
2. **Given** a status that is no refusal, **When** it is shown, **Then** it isn't announced as one.

---

### User Story 3 - The status bar shows a reached cost limit (Priority: P2)

**Why this priority**: the state exists and is never seen for this way to the AI.

**Independent Test**: send from the AI panel with a cost limit that has no room.

**Acceptance Scenarios**:

1. **Given** the Claude API with a cost limit that has no room for the request, **When** the person sends, **Then** the status bar reads
   "AI: paused (budget limit), working offline", this is announced once, and nothing was sent.

---

### User Story 4 - Alt+R rejects or is harmless (Priority: P2)

**Why this priority**: a habit from one panel must not spend money in another.

**Independent Test**: compare the keys of all panels.

**Acceptance Scenarios**:

1. **Given** the candidate decisions, **When** the person presses Alt+R, **Then** the selected candidate is rejected; Restore has Alt+Z.
2. **Given** the factory Run page, the batch window, the run controls, the task queue or the generator browser, **When** the person presses
   Alt+R, **Then** nothing is approved, released, resumed, tried again or reset.
3. **Given** a new button that takes Alt+R, **When** the tests run, **Then** they fail and name it.

### Edge Cases

- The batch window is closed while its songs are made: the result is announced from the window that is in use.
- The same refusal twice, after two presses: it is announced twice.
- The person stopped the request: the result is announced politely.
- No screen reader is active: nothing changes.
- The AI window goes away before the result: nothing is announced for it.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Each result of a request in the four windows MUST be announced once, with the words that the window shows.
- **FR-002**: Failures, refusals and limits MUST interrupt; answers, finished work and requests that the person stopped MUST NOT.
- **FR-003**: When a pressed Send, Approve, Release or Create does nothing, the reason MUST be announced.
- **FR-004**: The studio MUST NOT say that candidates wait when none was stored.
- **FR-005**: The composer session MUST mark its refusals as such; the announcement MUST follow the mark, not the first words.
- **FR-006**: A request of the AI panel that the Claude API's cost limit stops MUST set the status bar's state for a reached limit.
- **FR-007**: Alt+R MUST mean Reject wherever a panel writes the key, and MUST NOT approve, release, start, resume or repeat anything.
- **FR-008**: No announcement MUST move the focus or open a window.

### Key Entities

- **Announcement**: words that a screen reader speaks by itself, either at once or when it is free.
- **Refusal**: the answer of the composer session that it did not do what was asked, with the reason.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: In each of the four windows an answer, a failure and a limit give exactly 1 announcement each.
- **SC-002**: 100 % of the refusals to start, resume or apply in the composer session are announced.
- **SC-003**: 0 buttons that approve, release, start, resume or repeat react to Alt+R.
- **SC-004**: Each acceptance point has a planted fault that turns its named test red.

## Assumptions

- The tests count the events that the studio raises. No screen reader is run; how one speaks them is not shown.
- The composer session's refusals share one way of being shown. The tests provoke one kind twice; the others are read, not run. That a window
  which is gone announces nothing is read as well: its waiting for the result ends with it.
- New keys, as defaults for the owner: Reject Alt+R and Restore Alt+Z in the candidate decisions; Retry Alt+Y in the task queue; Reset
  parameters Alt+Z in the generator browser; Approve this plan Alt+W on the Run page; Release Alt+E and Resume Alt+U in the batch window;
  Resume Alt+U in the run controls; Request generation Alt+Q in the energy curve.
- New words, as a default for the owner: "The AI request was stopped at your cost limit. MidiGenesis continues offline; nothing was resent.
  Raise the limit, then choose Retry." They replace a sentence that spoke of a budget "for this song".
- Limits of the other ways to the AI already reach the status bar (read, not run). Limits of Claude Code are said in its send window.
- The approval inbox's success is MG-4686, the end of a send in its window MG-4936, the batch window's own closing MG-4850 and MG-4852.
