# Feature Specification: Leave tempo and metre unset in the plan request unless the musician stated them

**Feature Branch**: `feat/w1-g001-provider` (group branch; spec folder `1288-mg-1288-privacy-provider-mgl-plan-and-diagnostics-musician-interact`)

**Created**: 2026-12-18

**Status**: Draft

**Input**: User description: "MG-1288 Privacy/provider: MGL plan and diagnostics, musician: interact. AC-1: leave tempo
metre unset unless stated: no default tempo or metre sent to the planner. Test
backlog.cap_0002.ac01_leave_tempo_metre_unset_unless_state [fail: Request always carries tempo 120 and 4/4.; Today's
behaviour: unstated defaults 120 BPM and 4/4 sent unmarked (plan_editing.cpp:438-439).]"

## Clarifications

### Session 2026-12-18

Autonomous run (lead brief: documented defaults, no owner questions).

- Q: Should an unstated tempo be left out of the request or sent as "not stated"? → A: Left out entirely; the request
  never names a tempo or metre value nobody chose (FR-001, FR-002).
- Q: Does the rule apply to the registered-run client that keeps the earlier behaviour? → A: No; that client (the plan
  does not decide unchosen values) keeps its exact request bytes (FR-004).
- Q: Do the plan card and plan preview change? → A: No; they keep showing the draft's values with the default marks
  (FR-005). Only the text sent to the planner and stored as the session brief changes.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - The planner hears only what the musician said (Priority: P1)

A musician writes a brief such as "A bright pop song" with no tempo and no metre and asks the AI planner for an MGL
plan. Today the request tells the planner "Tempo: 120 BPM" and "Metre: 4/4" as if the musician had asked for them, so
the planner follows a value nobody chose. After this feature the request carries no tempo line and no metre line when
the musician stated neither; the planner chooses, and the existing plan diagnostics report the plan's choice as the
plan's. When the musician states a tempo or metre (in a field or in the prose, "at 84 BPM in 6/8"), it is sent as
before.

**Why this priority**: it is the whole acceptance item and stops an unchosen value from steering the song.

**Independent Test**: build the plan request from a brief with no tempo or metre and check that its text holds no
tempo and no metre; from a brief stating them, check that both are present.

**Acceptance Scenarios**:

1. **Given** a brief with no tempo and no metre, **When** the plan request is built, **Then** its brief text has no
   "Tempo" line and no "Metre" line (no 120 BPM, no 4/4).
2. **Given** a brief stating 84 BPM and 6/8 in the prose, **When** the plan request is built, **Then** it says "Tempo:
   84 BPM" and "Metre: 6/8".
3. **Given** a brief stating only a tempo, **When** the request is built, **Then** the tempo is sent and no metre is.
4. **Given** the registered-run client (which keeps the earlier rule, the plan does not decide), **When** its request
   is built, **Then** the bytes are unchanged (tempo and metre still sent).
5. **Given** the planted old behaviour (a request that always carries tempo 120 and 4/4), **When** it is checked,
   **Then** the check fails.

### Edge Cases

- A brief whose fields are filled with 120 and 4/4 explicitly by the musician: stated, so sent.
- A draft not made from a brief (the default plan draft opened by hand): its tempo and metre are the draft's values as
  shown on the plan card and are sent (the musician sees and can edit them there).
- The person's stored session brief text follows the same rule, so the stored brief matches what was sent.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: When a plan draft is made from a brief in which the musician stated no tempo (no field, no tempo in the
  prose), the plan request MUST NOT contain a tempo.
- **FR-002**: The same MUST hold for the metre.
- **FR-003**: A stated tempo or metre MUST be sent exactly as today ("Tempo: N BPM", "Metre: N/D").
- **FR-004**: The registered-run client (the plan does not decide unchosen values) MUST keep its request bytes unchanged.
- **FR-005**: The plan diagnostics (plan translation rows) MUST keep marking an unchosen value as the plan's choice or
  the default, as today; nothing in the shown preview claims the musician asked for 120 BPM or 4/4.
- **FR-006**: The stored session brief text and the request's brief text MUST stay the same text.

### Key Entities

- **Plan brief text**: the prompt plus one line per structured field, sent to the planner and stored with the session.
- **Unchosen value marks**: which of tempo and metre nobody chose (known only while the draft is made from a brief).

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 0 plan requests built from a brief without a stated tempo or metre contain a tempo or metre.
- **SC-002**: 100% of stated tempos and metres reach the request unchanged.
- **SC-003**: The registered-run request bytes are identical before and after.
- **SC-004**: The planted always-120-and-4/4 behaviour fails the test.

## Assumptions

- "Unless stated" uses the existing detection: a structured field, or a tempo or metre written in the prose
  (MG-1982 marks).
- The planner chooses the unstated values; the MG-1280 amendment already adopts the plan's value for unchosen ones and
  notes it in the diagnostics.
- Carried rows merged into this item (MG-1328, MG-1345) are not part of this acceptance.
