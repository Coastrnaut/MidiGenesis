# Feature Specification: Unstated tempo and metre marked as changeable defaults in the plan prompt (MG-1965)

**Feature Branch**: `feat/r7-g050-mgl`

**Created**: 2026-12-22

**Status**: Draft

**Input**: MG-1965 (source CAP-0409, actor system, artifact plan prompt defaults). AC-4: "The plan prompt sends tempo and
metre only when the person set them; unstated values are marked as changeable defaults, and stated values are never
overridden. Test ai.prompt_defaults_marked [fail: The prompt states 120 BPM as if the person chose it.]"

## Background (what already exists)

- MG-1288: the brief text of the plan request leaves the Tempo and Metre lines out when nobody chose them and the plan
  decides such values (the default for every client except the registered-run client).
- MG-1280 amendment 001: a tempo or metre nobody chose takes the plan's value.
- Research item 11b: a tempo or metre the person stated is never replaced; a different plan value is recorded as a
  divergence and adopted only when the person chooses it.

Missing: the request never tells the model that an unstated value is a changeable default. It is either silent (the
model cannot tell whether the program has a value) or, in the registered-run client, stated as a plain
"Tempo: 120 BPM" line that reads as the person's choice.

## Clarifications

### Session 2026-12-22

Autonomous run: each answer is the recommended option, recorded as a reversible lead decision.

- Q: Which clients turn the marking on in this feature? → A: Only `studio song create` (new flows). The studio window,
  MCP and the experiment clients keep their requests unchanged; turning it on there is a later change with its own id.
- Q: Does the marking also apply when the registered-run rule (the program's value stays, planDecides false) is in force?
  → A: The option works the same way in both rules (the words "the plan may set another" stay true: under the registered
  rule the plan's value is shown to the person as a divergence), but the registered-run client never turns it on.
- Q: How does the test show that a resumed old flow keeps its old request? → A: The in-process studio test makes a flow up
  to the brief step, removes `plan_defaults` from its stored flow record (as a record written before this feature), resumes
  it to the plan step and checks that the plan request event has no `defaultsMarked`; a second, untouched new flow has
  `plan_defaults: "marked"` and `defaultsMarked: true`. The byte-identical text is shown at the library level (request
  digest with the option off equals the digest of the same brief built without the option).
- Q: What is the planted fault? → A: The test runs its "is a default stated as if chosen?" check on a request built for an
  unstated brief under the registered rule without the marking, which holds the plain "Tempo: 120 BPM" line; the check must
  report it.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - The model sees which values are defaults (Priority: P1)

A person asks for a song without naming a tempo or metre. The plan request names the program's default for each and says
the person did not choose it and the plan may set another, so the model is not misled into treating 120 BPM 4/4 as a
request.

**Why this priority**: it is the acceptance criterion.

**Independent Test**: build the plan request (and a repair turn) for a brief with no tempo and no metre with the marking
on; the text marks both as defaults; no line states "Tempo: 120 BPM" or "Metre: 4/4" as a plain value.

**Acceptance Scenarios**:

1. **Given** a brief with neither tempo nor metre and the marking on, **When** the first plan request is built, **Then**
   its user turn holds "Tempo: 120 BPM (a default: the person did not choose it, so the plan may set another)" and
   "Metre: 4/4 (a default: the person did not choose it, so the plan may set another)".
2. **Given** the same brief, **When** a repair turn is built, **Then** it carries the same two marked lines.
3. **Given** the request was built with the marking on, **When** its request event is stored, **Then** the event records
   `defaultsMarked: true`.

### User Story 2 - Stated values are sent plainly and never overridden (Priority: P1)

A person states 90 BPM in 3/4. The request sends "Tempo: 90 BPM" and "Metre: 3/4" without any default mark, and a plan
reply with TEMPO 140 keeps 90 BPM and records the difference.

**Independent Test**: build the request for a stated brief with the marking on; check the plain lines; check a reply with
another TEMPO yields the stated value and a tempo divergence.

**Acceptance Scenarios**:

1. **Given** a brief with tempo 90 and metre 3/4 and the marking on, **When** the request is built, **Then** the lines are
   "Tempo: 90 BPM" and "Metre: 3/4" with no mark.
2. **Given** that brief and a reply whose plan says TEMPO 140, **When** the reply is checked, **Then** the draft keeps 90
   BPM and a tempo divergence (brief 90, plan 140) is recorded.
3. A brief that states only one of the two: the stated one is plain, the other is marked.

### User Story 3 - Old songs keep their requests (Priority: P2)

A flow started before this change (its flow record has no marking field) keeps its old request text when it is resumed.
A new `studio song create` flow records the field and uses the marking.

**Independent Test**: create a flow with a mock provider and check the flow record holds the field and the recorded
request was marked; remove the field from a stored record, resume, and check the request text is the old one.

**Acceptance Scenarios**:

1. **Given** a new flow, **When** `studio song create` makes the plan request, **Then** the flow record holds
   `plan_defaults: "marked"` and the request event `defaultsMarked: true`.
2. **Given** a stored flow record without `plan_defaults`, **When** the flow is resumed, **Then** the request is built
   without the marking (byte-identical to before this feature) and no `defaultsMarked` field is written.

### Edge Cases

- The marking off (the library default): every request is byte-identical to before; existing prompt pins do not change.
- The registered-run client (planDecides false) never turns the marking on; its requests stay as they are.
- The v1 (MG-593) prompt version ignores the marking (historical text kept).
- The stored session brief text (the text a started session keeps) never carries the mark; only requests do.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The planner MUST offer an opt-in prompt option "mark defaults", off by default.
- **FR-002**: With the option on (prompt versions 2 and later), each of tempo and metre that the person did not choose MUST
  be sent as "Tempo: <default> BPM (a default: the person did not choose it, so the plan may set another)" and
  "Metre: <n>/<d> (a default: the person did not choose it, so the plan may set another)", in the first request and in
  every repair turn.
- **FR-003**: A tempo or metre the person stated MUST be sent as the plain line, with no mark, whatever the option.
- **FR-004**: Stated values MUST never be replaced by the plan's values (the existing divergence rule is kept).
- **FR-005**: With the option on, the request event MUST record `defaultsMarked: true`; with it off the event is unchanged.
- **FR-006**: The stored session brief text MUST stay unchanged (the mark is only in requests).
- **FR-007**: `studio song create` MUST turn the option on for a new flow and record `plan_defaults: "marked"` in its flow
  record; a resumed flow MUST use the option only when its record holds that field.
- **FR-008**: The CTest test `ai.prompt_defaults_marked` MUST pass and MUST catch the planted fault "the prompt states 120
  BPM as if the person chose it" (a plain "Tempo: 120 BPM" line for an unstated tempo).
- **FR-009**: No provider is contacted: tests use scripted mock providers or build requests without sending.

### Key Entities

- **Mark defaults option**: a planner prompt option; off unless a client sets it.
- **Flow record field** `plan_defaults`: "marked" for flows created with this feature; absent in older records.
- **Request event field** `defaultsMarked`: true when the request carried the marks.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: For an unstated brief, 0 plain default lines and 2 marked lines in the request and in a repair turn.
- **SC-002**: For a stated brief, 2 plain lines and 0 marks; the stated tempo survives a plan reply with another tempo.
- **SC-003**: With the option off, the request digest equals the digest built before this feature for the same brief
  (prompt pins unchanged).
- **SC-004**: A new studio flow records the field; a stored flow without it resumes with the old request text.
- **SC-005**: The planted fault makes `ai.prompt_defaults_marked` fail.

## Assumptions

- The program default is the plan draft default (120 BPM, 4/4); the line names whatever value the draft holds.
- "The person set them" is the existing PlanDefaults mark (MG-1982), derived when the draft is made from the brief.
- No provider calls, no spend, no metric registry rows.
