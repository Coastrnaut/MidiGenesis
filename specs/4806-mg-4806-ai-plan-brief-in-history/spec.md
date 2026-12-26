# Feature Specification: A brief sent to the AI is in the prompt history

**Feature Branch**: `feat/mg-4802-paid-answers-kept`

**Created**: 2026-12-25

**Status**: Draft

**Input**: MG-4806: "A brief sent with 'Ask AI for a plan' is listed in the prompt history; if the record fails, nothing is sent."

## Today's fault

"Plan song" and the quick start list the brief in the History tab before they hand it on (MG-450). "Ask AI for a plan" saves only a draft. So a brief that went to an AI, also a paid one, cannot be found, used again or deleted in History.

## Clarifications

### Session 2026-12-25

- Q: Is a question listed that was then stopped, for example by a lock or a missing connection? → A: Yes. The brief is recorded before the checks that follow it, as with "Plan song", and can be used again (reversible default).
- Q: Is a repeated request after a rate limit listed twice? → A: No, "Retry this step" repeats the same question.
- Q: Does deleting reach the saved plan and drafts? → A: No, the History tab says so today; MG-4521 owns that question.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Find the brief again (Priority: P1)

A musician asks the AI for a plan and later wants the same words back, or wants them gone.

**Why this priority**: the words can go to another company; the person must be able to see and delete them here.

**Independent Test**: ask with a stand-in, open History, use the entry, delete it.

**Acceptance Scenarios**:

1. **Given** a brief, **When** the person chooses "Ask AI for a plan" and then opens History, **Then** the brief is the newest entry, without reopening the song.
2. **Given** that entry, **When** the person chooses "Reuse in the brief", **Then** all fields of the brief are back and nothing is sent.
3. **Given** that entry, **When** the person deletes its words, **Then** the entry shows only that it was deleted, and the words are no longer found by the search.

---

### User Story 2 - No record, no request (Priority: P1)

**Why this priority**: otherwise a request leaves without a trace.

**Independent Test**: a full history; ask; nothing reaches the stand-in.

**Acceptance Scenarios**:

1. **Given** a history that is full, **When** the person asks for a plan, **Then** nothing is sent, the page says why and that the brief is saved as a draft.
2. **Given** the person then deletes an entry, **When** they ask again, **Then** the request leaves.

### Edge Cases

- The song is open read-only: nothing is sent, as today.
- History is open in the same tab group while the person asks: it is up to date when it is shown next.
- An empty or refused brief is not recorded and not sent, as today.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: "Ask AI for a plan", also as "Ask for a new plan", MUST record the brief in the prompt history before the AI is asked.
- **FR-002**: If the brief cannot be recorded, nothing MUST be sent, and the page MUST say why and, if the draft was saved, that the brief is saved as a draft.
- **FR-003**: The History tab MUST show the entry when it is shown next, without reopening the song.
- **FR-004**: The entry MUST offer the same as the others: search, reuse, delete.
- **FR-005**: Deleted entries MUST NOT count towards the limit of the history, so that deleting one makes room.
- **FR-006**: What is sent to the AI MUST stay the same, byte for byte.

### Key Entities

- **History entry**: a question that the person asked, not a proof that it was sent; the brief, its time, branch and version; after deleting only the marker and its date.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: After one question the history has exactly one new entry with the exact brief.
- **SC-002**: With a history that cannot take the entry, 0 requests leave; after deleting one entry, 1 leaves.
- **SC-003**: With today's behaviour planted back, the tests of SC-001 and SC-002 fail.

## Assumptions

- The entry carries the same source name as "Plan song"; both ask for a plan.
- The limit of 5000 entries stays.
- `song create` on the command line keeps its own records; it is not part of this item.
