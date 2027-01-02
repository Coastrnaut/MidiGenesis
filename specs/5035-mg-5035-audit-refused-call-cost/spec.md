# Feature Specification: A call that was never sent doesn't make its group's cost unknown

**Feature Branch**: `feat/small-s2-cost-consent`

**Created**: 2027-01-01

**Status**: Draft (the code was written before this revision of the spec)

**Input**: MG-5035: "A call refused before sending doesn't make its group's cost unknown." In the audit export, one call that a limit or a missing consent had stopped made the cost of all calls of that model unknown. Acceptance AC-1: with a planted refused call the group's cost is still known. Research, 2026-12-25: "A call that was never sent costs 0 and is counted as 'not sent'; it never makes the cost of a group unknown. A call that may have been sent stays unknown."

## Clarifications

### Session 2027-01-01

Five questions. Answered with the default that is easiest to change back; no person was asked.

- Q: How is "never sent" decided? → A: By the rule that the spending limits already use, from what the audit record holds (kind, code and status number).
- Q: And when the record doesn't prove it? → A: The cost stays unknown. That holds for Claude Code when its program may have run, for a stop whose moment isn't recorded and for kinds of failure this version doesn't know.
- Q: How are such calls shown? → A: The call gets the entry `not_sent`, its group the number `not_sent_calls`. Both are written only when there is such a call, so other exports keep their bytes.
- Q: Does the session total of the same export follow the same rule? → A: Yes (FR-005). Otherwise one export would call the same call 0 and unknown.
- Q: The person set aside an amount for a call that was then never sent: which figure counts? → A: The cost is known to be 0, so the amount isn't used and is counted as unused, as for any other known cost.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - The cost of a group stays known (Priority: P1)

A person exports the audit of a session and reads what each model cost.

**Why this priority**: it is a money record. An "unknown" that is really 0 hides what was spent.

**Independent Test**: export a group with one answered and one refused call and read the group's cost.

**Acceptance Scenarios**:

1. **Given** an answered call with a known cost and a call of the same model that was refused before sending, **When** the audit is exported, **Then** the group's cost is the answered call's cost, no call of the group has an unknown cost and one call is counted as not sent.
2. **Given** a group that holds only a call refused before sending, **When** the audit is exported, **Then** the call and its group cost 0 and the call is marked as not sent.
3. **Given** a call that may have been sent and has no reported usage, **When** the audit is exported, **Then** its cost and its group's cost are unknown, as before, and nothing is marked as not sent.

### User Story 2 - The session total says the same (Priority: P2)

The same export also gives a total for the session, with the basis of each call's cost and the cost per accepted song.

**Why this priority**: two figures of one export that contradict each other are worse than one unknown.

**Independent Test**: export the session of Story 1 and compare the total's basis for the refused call with the call's own line.

**Acceptance Scenarios**:

1. **Given** the session of Story 1, scenario 1, **When** the audit is exported, **Then** the session total counts the refused call as known with cost 0, and the total isn't unknown because of it.

2. **Given** an amount that the person set aside for the refused call, **When** the audit is exported, **Then** that amount is counted as unused and isn't part of the upper bound.

### Edge Cases

- A refusal by the service (it has a status number): it was sent, so its cost is unknown.
- A failure with a reported usage: priced from the usage, as before.
- A practice, replayed or offline call: costs 0 as before and gets no mark, whether it failed or not.
- A kind of failure that this version doesn't know, or a record without a kind: unknown.
- Claude Code ended and its program may have run: unknown.
- A stop by the person whose moment the record doesn't hold: unknown.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: A call to a paid or local service that the record proves was never sent MUST cost 0 and be counted as not sent, for the call and for its group.
- **FR-002**: A call that may have been sent MUST keep an unknown cost when no usage was reported.
- **FR-003**: An export without a call that was never sent MUST keep its bytes.
- **FR-004**: The export MUST still hold no song content, prompt, answer, key or path.
- **FR-005**: Every cost figure of one export, the session total and the cost per accepted song included, MUST treat a call that was never sent in the same way.
- **FR-006**: Once the owner has said yes to the words (they are about money; nothing is written before), the handbook and the command's own description MUST say what the cost of a call that was never sent is and name the two new entries.

### Key Entities

- **Audit record of a call**: who was asked, the outcome with its kind, code and status number, and the usage that was reported, if any. It isn't changed.
- **Group**: the calls of one model in one setup; the export gives one summary for each.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: All six tested kinds of refusal cost 0 and are counted; all seven tested doubtful failures stay unknown.
- **SC-002**: In a group of one answered call (2.00 USD) and one refused call the shown cost is 2.00 USD.
- **SC-003**: For one session, no figure of the export calls a call unknown that another figure of it calls 0.

## Assumptions

- Audit records don't change, so older audits get the better export too.
- A session's limits already use a rule for "never sent"; a second rule would drift from it.
- Nothing is sent and no price is looked up online by an export.
