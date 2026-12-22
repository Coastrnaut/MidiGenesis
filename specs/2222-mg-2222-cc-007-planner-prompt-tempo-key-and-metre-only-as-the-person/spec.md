# Feature Specification: Planner prompt carries tempo, key and metre only as the person set them (MG-2222)

**Feature Branch**: `feat/r7-g001-privacy`

**Created**: 2026-12-21

**Status**: Draft

**Input**: Ledger MG-2222 (CC-007, source CAP-0581, class privacy-provider-consent-spend, actor musician). AC-1: "The brief carries a
stated bit for tempo and metre; stated values are always sent unchanged and never overridden or dropped." Example: a brief stating
96 BPM in 7/8 gives a planner request with exactly 96 and 7/8, marked stated. Test `backlog.cap_0581.ac01`; planted fault: the omission
logic drops a stated tempo equal to the old default (120). This is a residual of MG-1288 (unstated tempo and metre are not sent),
MG-1982 (values nobody chose) and MG-1280 (a plan's different tempo or metre is announced, never adopted silently).

## Clarifications

### Session 2026-12-21

Autonomous run: each answer is the recommended, reversible default.

- Q: Do the stated marks go into the text sent to the planner? → A: No. They are a record value next to the request; the request
  bytes of every prompt version stay unchanged (FR-006), so no prompt version is added.
- Q: When is the key stated? → A: When the prose states a key under the current key grammar, or the draft carries a key (plan editor).
- Q: Does a tempo word ("slow", "upbeat") count as a stated tempo for the planner? → A: No. Only a number (structured or "<n> BPM"
  in the prose) is a stated tempo, as before; the word itself reaches the planner unchanged in the prose.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - What I stated reaches the planner exactly (Priority: P1)

A musician writes a brief that states a tempo and a metre, in the structured fields or in the prose. The AI planner must receive
those values exactly as written, and the record must show that the musician stated them.

**Why this priority**: a planner that receives a changed or missing tempo plans a different song than the one asked for.

**Independent Test**: build the planner request from briefs that state 96 BPM in 7/8, 120 BPM and 4/4, and compare the request text
and the stated marks.

**Acceptance Scenarios**:

1. **Given** a brief stating 96 BPM in 7/8, **When** the planner request is built, **Then** it carries exactly "Tempo: 96 BPM" and
   "Metre: 7/8", and the stated marks say tempo and metre are stated.
2. **Given** a brief whose structured tempo is 120 and metre 4/4 (the program's own usual values), **When** the request is built,
   **Then** both are sent and marked stated, because the musician chose them.
3. **Given** the same values written only in the prose ("at 120 BPM in 4/4"), **When** the request is built, **Then** both are sent
   and marked stated.
4. **Given** a planted omission rule that drops a stated tempo equal to 120, **When** the test runs, **Then** it fails.

### User Story 2 - What I did not state is not invented (Priority: P1)

A musician writes only a description. The planner must not receive a tempo, metre or key the musician never chose.

**Why this priority**: sending the program's own values as if the person chose them misleads the planner and the record.

**Independent Test**: build the request from a brief with no tempo, metre or key and check for the absence of those lines.

**Acceptance Scenarios**:

1. **Given** a brief with no tempo, metre or key, **When** the request is built, **Then** it has no Tempo, Metre or Key line and the
   stated marks say none is stated.
2. **Given** a brief whose prose states "in D minor", **When** the request is built, **Then** the prose reaches the planner unchanged,
   the key is marked stated, and no separate Key line is added.

### User Story 3 - The plan never overrides what I stated (Priority: P2)

The planner answers with a plan whose tempo or metre differs from what the musician stated.

**Why this priority**: a silent change of a stated value breaks the promise of User Story 1 after the reply.

**Independent Test**: check a mock plan reply with TEMPO 120 and METER 4/4 against a brief stating 96 BPM in 7/8.

**Acceptance Scenarios**:

1. **Given** a brief stating 96 BPM in 7/8 and a mock plan reply with 120 BPM and 4/4, **When** the reply is checked, **Then** the
   resulting draft keeps 96 and 7/8 and the difference is reported, not adopted.

### Edge Cases

- A structured tempo and a different prose tempo: the structured field wins, as before; it is the one sent and marked stated.
- The registered-run client (the plan does not decide unchosen values) keeps sending both lines, byte for byte as before.
- A plan draft opened in the plan editor carries the values shown in the editor; they count as chosen, as before.
- A tempo word only ("a slow ballad"): tempo is marked not stated and no Tempo line is sent; the word stays in the prose.
- A fractional structured tempo is sent as the whole number the plan holds, as before (the plan stores whole BPM).

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: A stated tempo or metre (structured field or prose) MUST be sent to the planner with exactly the stated value, also when
  it equals the program's usual value (120 BPM, 4/4).
- **FR-002**: A tempo or metre nobody stated MUST NOT be sent while the plan decides such values (MG-1288 behaviour, unchanged).
- **FR-003**: The program MUST expose, for a plan draft, which of tempo, metre and key the person stated (the stated marks), for use
  by the request record; key counts as stated when the prose states one or the draft carries a key. While the plan decides
  unchosen values, the tempo mark is set exactly when a Tempo line is sent and the metre mark exactly when a Metre line is sent.
- **FR-004**: No Key line MUST be added to the request for a key that is only in the prose; the prose is sent unchanged.
- **FR-005**: A plan reply's different tempo or metre MUST NOT replace a stated value; it is reported as a difference.
- **FR-006**: The request bytes of every plan prompt version MUST stay as they are; no prompt version changes (MG-3836 rules).
- **FR-007**: The test `backlog.cap_0581.ac01` MUST fail on a planted omission rule that drops a stated 120 BPM tempo.

### Key Entities

- **Stated marks**: for one plan draft, three yes/no values: tempo stated, metre stated, key stated.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: For the 96 BPM in 7/8 brief, the request carries exactly those two values and both marks say stated (1 of 1).
- **SC-002**: For every brief in the test (at least 5 kinds: none, structured, prose, usual values stated, key in prose), the request
  carries a tempo, metre or key line if and only if it was stated or held by the draft.
- **SC-003**: The planted fault is caught (1 of 1), and every existing plan request golden and test stays unchanged (0 bytes changed).

## Assumptions

- Mock providers and local requests only; nothing is sent to a model or the network.
- The key has no structured brief field; a key reaches the planner only in the person's prose.
- The stated marks are derived from the draft and the prose; they add no field to stored briefs or plans.
