# Feature Specification: Cancel says when a request had already been sent

**Feature Branch**: `feat/mg-4802-paid-answers-kept`

**Created**: 2026-12-26

**Status**: Draft

**Input**: MG-4784: "Cancel in the AI verb panel, brief editor, sentence song and AI song flow: 'Cancelled. A request had already been sent, so it may still be charged.' appears only once a request has gone out; before that, today's text stays."

## Clarifications

### Session 2026-12-26

Autonomous run: these are the author's defaults, not answers of the owner; each can be changed later.

- Q: What counts as "gone out" with Claude Code, where the studio can't see the request itself? → A: The start of the program for this send. From then on the request may have left, and the sentence says "may".
- Q: What does a Cancel say when the kind of end is known only later? → A: Nothing about a charge until the call has ended; the words while it is stopping stay.
- Q: Does a stop by a setting (Offline, Local only, a changed limit) get the sentence? → A: No. It has its own words and is not the person's Cancel.
- Q: Does closing an earlier cancelled send say it too? → A: Yes, when it is recorded that its request had left. For a send without that record nothing is claimed.
- Q: Does a request that the provider refused for a rate limit count when the person cancels during the wait for the next try? → A: No. The provider refused it, so it is not charged; the text of before stays (judge, 2026-12-26).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Cancel of an AI verb names the possible charge (Priority: P1)

Someone sends an AI verb and presses Cancel while the answer is on its way. Today the page says "Cancelled. Nothing was written and nothing will be resent." They read that nothing happened, but the provider can still charge the request.

**Why this priority**: the text leaves out that money may be spent.

**Independent Test**: cancel a stand-in call once after its request left and once before, and read the page.

**Acceptance Scenarios**:

1. **Given** the request has left, **When** the person cancels, **Then** the page says "Cancelled. A request had already been sent, so it may still be charged. Nothing was written and nothing will be resent."
2. **Given** the request has not left (a question is open, or it waits for its turn), **When** the person cancels, **Then** the page says today's text and nothing about a charge.
3. **Given** the request has left and an answer or a part of it had arrived, **When** the person cancels, **Then** the sentence about the charge comes first and today's words about what arrived follow.

---

### User Story 2 - Stop in the sentence window names it too (Priority: P1)

Someone writes a song from a sentence and stops the brief, the Write or a repair while it is under way. Later they close that send, so that a new run can start.

**Why this priority**: the same missing fact, in a window with up to four sends.

**Independent Test**: stop a stand-in brief, Write and repair after the request left, and stop a brief before; then close the open send.

**Acceptance Scenarios**:

1. **Given** the brief or Write request has left, **When** the person stops it, **Then** the message holds the sentence about the charge.
2. **Given** a repair request has left, **When** the person stops it, **Then** the result holds the sentence about the charge.
3. **Given** the request has not left, **When** the person stops it, **Then** today's text stays.
4. **Given** a stopped send whose request had left, also after the song was closed and opened again, **When** the person closes the send, **Then** the message says that it had already been sent and may still be charged (words: MG-5256).
5. **Given** a stopped send whose request had not left, **When** the person closes it, **Then** today's text stays.

---

### User Story 3 - Cancel of a plan request names it too (Priority: P1)

Someone asks AI for a plan and cancels.

**Why this priority**: today's text says that planning "is not available", without the possible charge.

**Independent Test**: cancel a stand-in plan request after it left and while it waits for its turn.

**Acceptance Scenarios**:

1. **Given** the plan request has left, **When** the person cancels it, **Then** the status starts with the sentence about the charge, and today's text with the way to go on follows.
2. **Given** the first answer had arrived but was not usable, **When** the person has cancelled and no second request is sent, **Then** the status starts with the sentence, because the first request was sent.
3. **Given** the plan request has not left, **When** the person cancels it, **Then** today's text stays.

### Edge Cases

- The contextual actions ("Vary with AI" and the like) have a Cancel with words of their own that name the possible charge: "Cancelled after N request(s) ... The request may be charged all the same". They stay as they are and are left out here.
- A request was refused for a rate limit and the person cancels while the next try waits: it doesn't count as a request that had left, and nothing is said about a charge.
- After a Cancel in the plan flow the answer that arrived can't be stored: the message says "The request keeps an unknown outcome", as before, without the sentence.
- The answer arrived whole and valid just before the Cancel took effect in the plan flow: the plan is shown as today; nothing was lost, so there is no sentence.
- The call ends with words of its own about a possible charge (the network mode stopped it): those words stay and the sentence isn't added.
- Cancel while the music is being generated already names a request in flight; that text stays.
- A stand-in (mock) call gets the same sentence as a real one.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: After a Cancel by the person, the AI verb page, the sentence window and the AI song flow MUST show "Cancelled. A request had already been sent, so it may still be charged." when a request of this action had left.
- **FR-002**: When no request had left, the texts MUST stay word for word as they are today.
- **FR-003**: Whether a request had left MUST come from the connection that sent it, not from the moment the button was pressed.
- **FR-004**: What today's texts say beside it (nothing written, nothing resent, what had arrived, how to go on) MUST stay, after the sentence.
- **FR-005**: The record of a stopped send in the sentence window MUST hold that its request had left, and closing that send MUST say "A request had already been sent, so it may still be charged."
- **FR-006**: What is sent, the booking of a call, outcome codes, and the rule that nothing is sent again MUST stay as they are.

### Key Entities

- **Cancelled send**: a send that the person stopped, with the fact whether its request had left.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: In 100% of the tested Cancels after the request left, the text names the possible charge.
- **SC-002**: In 0 of the tested Cancels before the request left does it name one, and the text equals today's.
- **SC-003**: With each planted fault a test turns red.

## Assumptions

- The sentence is a reversible decision of the engineering lead; the owner may still change it.
- The note that the AI song flow shows for an earlier request after the song is opened again is out of scope: it is not the answer to a Cancel, and it says already that the outcome is unknown.
