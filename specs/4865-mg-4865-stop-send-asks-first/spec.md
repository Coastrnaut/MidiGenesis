# Feature Specification: The studio says what became of a stopped paid call

**Feature Branch**: `feat/mg-4864-safe-questions` (ledger id MG-4865, spec folder `specs/4865-mg-4865-stop-send-asks-first`)

**Created**: 2026-12-25 (rewritten the same day after ruling 324)

**Status**: Draft

**Input**: MG-4865, rulings 299 and 324. Evidence: sweep AA, finding AA-1.

## Background

- Sweep AA found that Escape during a paid Claude Code send closed the window. The outcome and the call number were lost, and the
  studio said "nothing will be resent" as if nothing had gone out.
- MG-4439 keeps the window open for Escape and the close button. MG-4936 says there how to stop, makes Stop certain, and asks before the
  studio closes. This feature first planned a question in that window; ruling 324 replaced it.
- What stays here is what the studio says and keeps about a call that was stopped, cancelled or never sent.

## Clarifications

### Session 2026-12-25

Autonomous run: each question is answered with the recommended option (reversible, for the lead to see).

- Q: Which file is named when a stopped call left both a reply and a raw stream? → A: The reply; the raw stream only when there is no reply.
- Q: What does the studio say when it doesn't know whether a request went out? → A: It adds no sentence, and it doesn't claim that nothing was sent.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A stopped call is named (Priority: P1)

A person who stopped a Claude Code send reads that it counts as a call, its number, and where its answer is.

**Why this priority**: the person needs to know what was used up and where the answer they paid for is.

**Independent Test**: stop a send, then read the message in the window that asked for it.

**Acceptance Scenarios**:

1. **Given** a send that the person stopped, **When** the result is shown in the AI panel or in the brief part, **Then** the message names
   the call number and says that it counts as a call, before any word about not sending again.
2. **Given** a stopped send with a saved reply or a saved partial answer, **When** the result is shown, **Then** the file is named.
3. **Given** a stopped send, **When** the outcome record of the call is read, **Then** it holds the call number.

---

### User Story 2 - An unsent request is said to be unsent (Priority: P2)

**Why this priority**: it costs nothing, but the person should not have to wonder.

**Independent Test**: close the window before Send.

**Acceptance Scenarios**:

1. **Given** the window was closed before Send, **When** the result is shown, **Then** the message says that this request was not sent.
2. **Given** a Write whose answer arrived and whose chart has errors, **When** the person agrees to a repair and closes its window before
   Send, **Then** the message says that this request was not sent, and never that nothing was sent.

---

### User Story 3 - A cancelled Claude API request isn't called unsent (Priority: P1)

**Why this priority**: such a request may be charged.

**Independent Test**: cancel a request to the Claude API stand-in after it went out.

**Acceptance Scenarios**:

1. **Given** a Claude API request that was cancelled after it went out, **When** the result is shown, **Then** the message says that it
   had been sent and may be charged, and names its record.

### Edge Cases

- The guard refuses the start: nothing was started, and the refusal is shown as before.
- A stopped call whose complete answer could not be saved: the message names the call and no file.
- Stop before Claude Code has started: MG-4936 decides that nothing starts; the message says that this request was not sent.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The outcome of a stopped send MUST reach the window that asked for it with the call number and the name of a saved file.
- **FR-002**: A message about a cancelled request MUST say whether a request had gone out, when the studio knows it.
- **FR-003**: "Nothing will be resent" MUST NOT stand alone after a request that had gone out; the sentence about the request comes first.
- **FR-004**: The outcome record of the call MUST keep the call number of a stopped send.
- **FR-005**: The consent text and the text shown before Send MUST stay as they are.

### Key Entities

- **Call**: one start of Claude Code, with a number, an outcome and, where something arrived, a saved file.
- **Sentence about the request**: plain words that go with a cancelled result.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: A stopped send is named with its call number in 100 % of the messages about it in the AI panel and the brief part.
- **SC-002**: 0 messages say or imply that nothing was sent after a request that had gone out.
- **SC-003**: Each acceptance point has a planted fault that turns its named test red.

## Assumptions

- MG-4936 owns the window, the Stop button, a Stop before the start, and the end of the studio during a send.
- New words, as defaults for the owner: "Call %1 was stopped. It counts as a call and is not sent again."; "Call %1 was started with
  Claude Code and counts as a call."; "What Claude Code had written so far is saved in %1."; "The window was closed before Send, so this request
  was not sent."; "The request had been sent to the Claude API (%1) and may be charged."
- The factory's Ask window belongs to MG-4850 and MG-4852, the last look before a send to MG-4802 and MG-4805, a lost call record to
  MG-4774.
