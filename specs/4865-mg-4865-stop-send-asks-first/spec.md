# Feature Specification: Closing the window during a Claude Code send asks first

**Feature Branch**: `feat/mg-4864-safe-questions` (ledger id MG-4865, spec folder `specs/4865-mg-4865-stop-send-asks-first`)

**Created**: 2026-12-25

**Status**: Draft

**Input**: MG-4865, ruling 299. Evidence: sweep AA, finding AA-1.

## Background

- Sweep AA found that Escape during a paid Claude Code send closed the window. The outcome and the call number were lost, and the
  studio said "nothing will be resent" as if nothing had gone out.
- MG-4439 (2a38efa1d8, merged into this branch) keeps the window open: Escape and the close button do nothing while a send runs. The
  person gets no word about why, and has to find the Stop button.
- The AI panel, the AI actions and the main window already ask before they stop a paid request, with "Keep the window open" preset.

## Clarifications

### Session 2026-12-25

Autonomous run: each question is answered with the recommended option (reversible, for the lead to see).

- Q: Does the window close at once after "Stop the request and close", or when the send has ended? → A: When it has ended, so that the outcome and the call number are known.
- Q: Does the Stop button ask, too? → A: No. Pressing it is a deliberate choice, and the window stays open and shows the outcome.
- Q: Which file is named when a stopped call left both a reply and a raw stream? → A: The reply; the raw stream only when there is no reply.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - The person decides about a running send (Priority: P1)

A person who closes the window during a send is asked whether to stop the request.

**Why this priority**: a stopped send still counts as a call; a key pressed by habit must not stop it.

**Independent Test**: a stand-in that never answers; close the window and give each answer.

**Acceptance Scenarios**:

1. **Given** a running send, **When** the person presses Escape or the close button, **Then** the question "The AI is still working"
   offers "Stop the request and close" and "Keep the window open".
2. **Given** that question, **When** the person presses Enter or Escape or chooses "Keep the window open", **Then** the window stays and
   the send goes on.
3. **Given** that question, **When** the person chooses "Stop the request and close", **Then** the send ends, the window closes after it
   has ended, and nothing is sent again.
4. **Given** that question, **When** the send ends by itself, **Then** the question goes away and the window shows the outcome.

---

### User Story 2 - The studio says what became of the call (Priority: P1)

**Why this priority**: the person needs to know that the call counted and where its answer is.

**Independent Test**: stop a send, then read the message in the window that asked for it.

**Acceptance Scenarios**:

1. **Given** a send that the person stopped, **When** the result is shown in the AI panel or the brief part, **Then** the message names
   the call number and says that it counts as a call, before any word about not sending again.
2. **Given** a stopped send with a saved reply or saved partial answer, **When** the result is shown, **Then** the file is named.
3. **Given** the window closed before Send, **When** the result is shown, **Then** the message says that nothing was sent.
4. **Given** a Claude API request that was cancelled after it went out, **When** the result is shown, **Then** the message says that it
   had been sent and may be charged.

### Edge Cases

- Stop comes before Claude Code has started: the stop is repeated until the send has ended.
- The person answers Stop just as the send ends: the window closes; the outcome that arrived is handed on.
- Closing again while the request is being stopped: no second question.
- The Stop button stops without a question; the window stays and names the call.
- A stopped call with a saved reply names that file; the raw stream is named only when there is no reply.
- The guard refuses the start: nothing was started, and the refusal is shown as today.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: While a send runs, the Cancel button is off, and Escape and the close button MUST ask before anything is stopped; "Keep the window open" MUST be
  the preset answer and the answer for Escape.
- **FR-002**: "Stop the request and close" MUST stop the send, wait for its end and then close. It MUST NOT send again.
- **FR-003**: The question MUST go away when the send ends by itself.
- **FR-004**: The outcome of a stopped send MUST reach the window that asked for it with the call number and the name of a saved file.
- **FR-005**: A message about a cancelled request MUST say whether a request had gone out, when the studio knows it.
- **FR-006**: The outcome record of the call MUST keep the call number of a stopped send.
- **FR-007**: The consent text and the text shown before Send MUST stay as they are.

### Key Entities

- **Call**: one start of Claude Code, with a number, an outcome and, where something arrived, a saved file.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: Enter and Escape at the question stop 0 sends.
- **SC-002**: A stopped send is named with its call number in 100 % of the messages about it.
- **SC-003**: One send starts Claude Code once, whichever answer is given.
- **SC-004**: Each acceptance point has a planted fault that turns its named test red.

## Assumptions

- The two buttons and the title use the words of the other windows. The sentence differs because a Claude Code request counts as a call
  and isn't charged by itself.
- New words, as defaults for the owner: "Claude Code is still working on this request. If you stop it, it counts as a call all the
  same, and its answer may not arrive."; "Stopping the request; this window closes when it has ended."; "Call %1 was stopped. It counts
  as a call and is not sent again."; "Call %1 had been sent to Claude Code and counts as a call."; "What Claude Code had answered is
  saved in %1."; "The window was closed before Send, so nothing was sent."; "The request had been sent to the Claude API (%1) and may be
  charged."
- The factory's Ask window belongs to MG-4850 and MG-4852, the last look before a send to MG-4802 and MG-4805, a lost call record to
  MG-4774.
