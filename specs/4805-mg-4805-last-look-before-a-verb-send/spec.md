# Feature Specification: One last look before a paid AI verb is sent

**Feature Branch**: `feat/mg-4802-paid-answers-kept`

**Created**: 2026-12-25

**Status**: Draft

**Input**: MG-4805: "Before a paid AI verb leaves, the studio looks once more: Stop or Cancel pressed, or the song changed since the preview. Then nothing is sent and the person learns why."

## Today's fault

Three gaps between Send and the moment the request leaves (sweep I, I-2 to I-4):

- Stop during the check of the Claude Code program leaves no trace. The call is made and counted.
- A Cancel right before a request to the Claude API is wiped by the route's own reset. The page says "nothing will be written or resent", yet the request leaves.
- The song is compared with the preview before the consent question and the Claude Code preview, not after them. If it changed meanwhile, the answer is paid and cannot be applied.

## Clarifications

### Session 2026-12-25

- Q: How is this related to MG-4740 and MG-4749? → A: They brought the look for locks and a changed song at Send, and one last question for each request inside the AI connection. This item asks the same look through that same question. It adds no second look of its own.
- Q: Does a Stop before the start count as a call? → A: No. Nothing was started, so the counter, the proof budget and the call records stay as they are.
- Q: What does the page say after a Cancel before the send? → A: Today's text for a cancelled verb. MG-4784 decides the words for a request that had left.
- Q: Does "Write the song from a sentence" take part? → A: Its Stop does. It starts a new song on a draft, so there is no preview of an existing song to compare; its locks are MG-4740's.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Stop means stop (Priority: P1)

A person presses Send, sees that it was a mistake and presses Stop or Cancel at once.

**Why this priority**: it costs money, and the page says otherwise.

**Independent Test**: Stop while a stand-in program is still being asked for its version and help; Cancel while the consent for the Claude API is being recorded.

**Acceptance Scenarios**:

1. **Given** a Claude Code send whose program is still being checked, **When** the person presses Stop, **Then** Claude Code is not started for the song, no call is counted, and the window says that nothing was sent.
2. **Given** a verb on its way to the Claude API, **When** the person presses Cancel before the request leaves, also while it waits its turn, **Then** nothing is sent or booked and the page says it was cancelled.
3. **Given** a stopped send, **When** the person presses Send again, **Then** it is sent.

---

### User Story 2 - Nothing is paid for a song that changed (Priority: P1)

**Why this priority**: the answer would be paid for and could not be applied.

**Independent Test**: change the song while the consent question, the question about an imported song or the Claude Code preview is open.

**Acceptance Scenarios**:

1. **Given** the consent question for the Claude API is open, **When** the song changes and the person says Yes, **Then** nothing is sent or booked and the page says that the song changed after the preview.
2. **Given** the Claude Code preview is open, **When** the song changes and the person presses Send, **Then** Claude Code is not started, no call is counted and the page gives the same reason.
3. **Given** a lock that refuses every answer is set meanwhile, **When** the person goes on, **Then** the page names the lock, as MG-4740 does at Send.

### Edge Cases

- The request waits for its turn behind another AI request: the look is made after the wait.
- The window closes while the look is being asked: nothing is sent.
- Stop comes after Claude Code started: as today, the call counts and may be charged.
- A Stop in the sentence window (brief, Write or repair) before anything left: the send is recorded as not sent, it isn't counted in the run, and there is no open send for the person to close (as for a lock, MG-4740).
- Nothing changed: the send goes as today, with the same questions.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Directly before a verb leaves, after every question and wait, the studio MUST look whether the person cancelled it and whether the song still is the one of the preview.
- **FR-002**: A Stop pressed between Send and the last look directly before the start MUST prevent the start. A Stop after that look ends the call; it counts and may be charged.
- **FR-003**: A Cancel pressed before a request to the Claude API leaves MUST prevent it, whatever the route resets.
- **FR-004**: A send that is held back MUST NOT be counted, booked or resent. This also holds for a Cancel during a wait or directly after the look: when the connection reports that it was cancelled before anything left, the reservation is released as not sent and the call record is closed as cancelled, not sent. Only a request that had left stays uncertain.
- **FR-005**: For a changed song, a lock in the way or newest edits not stored, the page MUST say that nothing was sent and why. After a Cancel it says that the call was cancelled, in today's words; MG-4784 decides the words about sending and cost.
- **FR-006**: A Stop or Cancel MUST count only for its own send.
- **FR-007**: The look MUST be the one of MG-4740 and MG-4749; there MUST NOT be a second list of reasons.
- **FR-008**: What is sent to the AI MUST stay the same, byte for byte.

### Key Entities

- **Last look**: cancelled or not, and the reason of MG-4740 not to send, if any.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: In each case of stories 1 and 2, 0 requests leave and 0 calls are counted or booked.
- **SC-002**: The next send after a stopped one leaves, once.
- **SC-003**: With each of the six gaps of quickstart.md planted back, its test fails.

## Assumptions

- The studio blocks its own editing while a question is open, so the change comes from another program or a running job.
- A Stop in the few milliseconds between the look and the start still ends the call as today.
- The words of the Claude Code window for a Stop before the start are a default that the owner may change.
