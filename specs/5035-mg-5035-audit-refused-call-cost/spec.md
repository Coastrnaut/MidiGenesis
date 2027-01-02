# Feature Specification: A call that was never sent doesn't make its group's cost unknown

**Feature Branch**: `feat/small-s2-cost-consent`

**Created**: 2027-01-01

**Status**: Draft

**Input**: MG-5035: "A call refused before sending doesn't make its group's cost unknown." In the audit export, one call that a limit or a missing consent had stopped made the cost of all calls of that model unknown.

## Clarifications

### Session 2027-01-01

Answered by the building agent with the default that is easiest to change back; no person was asked.

- Q: How is "never sent" decided? → A: By the rule that the spending limits already use, from what the audit record holds.
- Q: And when the record doesn't prove it? → A: The cost stays unknown. That holds for Claude Code when its program may have run, for a stop whose moment isn't recorded and for kinds of failure this version doesn't know.
- Q: How are such calls shown? → A: The call gets the mark `not_sent`, its group the number `not_sent_calls`. Both are written only when there is such a call, so other exports keep their bytes.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - The cost of a group stays known (Priority: P1)

A person exports the audit of a session and reads what each model cost.

**Why this priority**: it is a money record.

**Independent Test**: export a group with one answered and one refused call.

**Acceptance Scenarios**:

1. **Given** an answered call with a known cost and a call that was refused before sending, **When** the audit is exported, **Then** the group's cost is the answered call's cost, and one call is counted as not sent.
2. **Given** a call that may have been sent and has no reported usage, **When** the audit is exported, **Then** its cost and its group's cost are unknown, as today.

### Edge Cases

- A refusal by the service (it has a status number): sent, so unknown.
- A failure with a reported usage: priced as today.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: A call that the record proves was never sent MUST cost 0 and be counted as not sent, for the call and for its group.
- **FR-002**: A call that may have been sent MUST keep an unknown cost when no usage was reported.
- **FR-003**: An export without such a call MUST keep its bytes.
- **FR-004**: The export MUST still hold no song content, key or path.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: All six tested refusals cost 0; all seven tested doubtful failures stay unknown.

## Assumptions

- Audit records don't change; older audits get the better export too.
