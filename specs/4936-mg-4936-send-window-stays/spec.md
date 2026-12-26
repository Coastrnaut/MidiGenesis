# Feature Specification: The Claude Code send window stays until the send has ended

**Feature Branch**: `feat/mg-4864-safe-questions` (ledger id MG-4936, spec folder `specs/4936-mg-4936-send-window-stays`)

**Created**: 2026-12-25

**Status**: Draft

**Input**: MG-4936, rulings 324, 315 and 346. Evidence: the reading of the send window on 2026-12-25, and outside reader F on MG-4439.

## Background

- Escape or the close button could end the send window during a paid send. The program could then end with unsaved work, or say that
  nothing had been started although the call may have been charged.
- MG-4439 already keeps the window open for Escape and the close button, and stops the send when the window is destroyed. Three faults
  stay: the person isn't told how to stop, a call can still be reported as "nothing started", and a Stop pressed early is lost, so
  that the paid send still starts.
- What is said about a stopped or unsent call afterwards belongs to MG-4865. This feature owns the window, the Stop button and the end
  of the studio during a send.

## Clarifications

### Session 2026-12-25

Autonomous run: each question is answered with the recommended option (reversible, for the lead to see).

- Q: What does the studio do when its window goes away during a send: leave the send running, or stop it? → A: Stop it and wait for its end, so that the outcome is known.
- Q: How long may that wait last? → A: Claude Code's process is ended at once, not asked to finish; the waits for its end have limits of their own (at most 5 s for a call). Before a call, the
  program may be asked about its version and options: each question has at most 10 s to start and 20 s to answer, and there are at most
  four, only when Claude Code was replaced since the last look.
- Q: The answer arrives before the person has answered the studio's closing question with "Stop the request and close"; does the studio close? → A: No. It stays open and says that an answer isn't saved.
- Q: Does a Stop before the call is counted leave a call in the records? → A: No. Nothing is counted, and no call number is given.

### Session 2026-12-26

- Q: What does a Stop do after the call was counted, while Claude Code is still starting? → A: Claude Code is ended and never given the text. The call stays counted, since the count is
  saved before the start so that a crash can't hide a call.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Only Stop ends a running send (Priority: P1)

A person who presses Escape or the close button during a send learns how to stop it, and nothing else happens.

**Why this priority**: a send that is ended by habit costs a call and loses its answer.

**Independent Test**: a slow stand-in; press Escape, then the close button, and let the send end.

**Acceptance Scenarios**:

1. **Given** a running send, **When** the person presses Escape or the close button, **Then** the window stays, the send goes on, and the
   window says "Claude Code is still working. Press Stop to stop it."
2. **Given** that the person pressed both, **When** the answer comes, **Then** the send has run once and its answer is handed on.
3. **Given** a running send, **When** the person presses Stop, **Then** the send ends and the window closes by itself.
4. **Given** a send whose call isn't counted yet, **When** the person presses Stop, **Then** nothing is started and no call is counted.
5. **Given** a send that was stopped, **When** the person sends again, **Then** the earlier Stop has no effect on it.
6. **Given** a prepared request, **When** the window opens and asks for consent, **Then** the consent text and the text shown before Send
   read as they did before this feature (FR-009).
7. **Given** a counted call and a Claude Code that is still starting, **When** the person presses Stop, **Then** it is ended without the
   text, and the call is named with its number.
8. **Given** a send whose call isn't counted yet and that Claude Code's own checks are about to refuse, **When** the person presses Stop,
   **Then** the send is told as stopped and not as refused, nothing is started and no call is counted.

---

### User Story 2 - A window that goes away loses nothing (Priority: P1)

**Why this priority**: unsaved work and the word about a paid call are at stake.

**Independent Test**: destroy the studio window that owns the send window during a send.

**Acceptance Scenarios**:

1. **Given** a running send, **When** its window is destroyed from outside, **Then** the program goes on, the send is stopped, and the
   result names the call as started.
2. **Given** the same, **When** the call's record is read, **Then** it holds that one call.

---

### User Story 3 - Closing the studio asks first (Priority: P2)

**Why this priority**: it's rarer, since the send window lies over the studio, but it ends paid work all the same.

**Independent Test**: close the studio during a send and give each answer.

**Acceptance Scenarios**:

1. **Given** a running send, **When** the studio is told to close, **Then** the question "The AI is still working" appears, with "Keep the
   window open" as its preset and Escape answer.
2. **Given** that question, **When** the answer is Enter, Escape, the close button or "Keep the window open", **Then** the studio and the send go on.
3. **Given** that question, **When** the person chooses "Stop the request and close", **Then** the send is stopped once and the studio closes when it has ended.
4. **Given** a send asked for in one window while another window is the active one, **When** the send window opens, **Then** it belongs to the
   window that asked, so that closing the studio finds it.

### Edge Cases

- The answer arrives while the closing question is open and the person chooses to stop: the studio stays open and says that an answer isn't saved.
- The studio is told to close again while it waits: no second question.
- Escape after Stop: the window keeps saying that the request is being stopped.
- Closing the window during the usage reading before a send: the reading ends, as in MG-4439; no call is involved.
- Offline or "Local only" ends the send: as before this feature.
- The window is destroyed while Claude Code is asked about itself: the program waits for the end of these questions, about 2 minutes at the
  longest, and shows nothing meanwhile.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: While a send runs, Escape and the close button MUST leave the window and the send as they are, and MUST show the sentence of US1.1.
- **FR-002**: Only Stop, the studio's closing question, the network mode and the end of the window from outside may end a running send.
- **FR-003**: A Stop pressed at any time after Send MUST hold: before the call is counted, nothing is started and no call is counted; after
  that the call counts and is stopped, and when Claude Code has not been given the text yet, it MUST NOT be given it. A send that was stopped MUST be told as stopped, also
  when it would have been refused.
- **FR-004**: A Stop MUST NOT affect a later send.
- **FR-005**: The send MUST NOT depend on the window: the end of the window during a send MUST NOT end the program.
- **FR-006**: The outcome of a send that had begun MUST reach the caller however the window ended, and MUST NOT be reported as unsent.
- **FR-007**: Closing the studio during a send MUST ask the question that the other AI windows use, with the same preset. The send
  window MUST belong to the window that asked for the send, whichever window is active.
- **FR-008**: One press of Send MUST start Claude Code at most once.
- **FR-009**: The consent text and the text shown before Send MUST stay as they are.
- **FR-010**: When a window is destroyed during a send, the studio MUST end Claude Code's process at once and wait for its end.

### Key Entities

- **Send**: from the press of Send to the outcome. It is a call, with a number, from the moment it is counted, right before
  Claude Code starts.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: Escape and the close button end 0 sends.
- **SC-002**: A Stop before the call is counted leads to 0 starts and 0 counted calls; one before the text is handed over leads to 0 texts sent.
- **SC-003**: In 100 % of the ways a window can end during a send, a started call is reported with its number.
- **SC-004**: Each acceptance point has a planted fault that turns its named test red.

## Assumptions

- Ruling 324 takes the place of the question that MG-4865 first planned for this window. Ruling 346 allows the deliberate choice "Stop the
  request and close" in the closing question of the studio to end a send; Enter and Escape there keep it running.
- New words, as defaults for the owner: "Claude Code is still working. Press Stop to stop it."; "Stopping the request. Nothing is sent
  again."; "you stopped it before Claude Code started; nothing was sent" (the words of MG-4805); "The send was stopped before Claude
  Code started, so this request was not sent."
- The rule for a Stop before the start is the one of MG-4805, with the same code and words, so that both branches hold one rule.
- The studio that waits for a destroyed window's send waits as long as ending Claude Code takes: its process is ended at once, within
  5 s. The questions to the program about its version and options have the limits named in the Clarifications.
- Other windows with the same pattern are listed in research.md. The revision request panel and the variant panel belong to MG-4956.
