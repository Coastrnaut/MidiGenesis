# Feature Specification: Length-stop messages that state reasoning only when it was reported

**Feature Branch**: `feat/w1-g001-provider` (group branch; spec folder `1293-mg-1293-privacy-provider-experiment-runner-mg-evidence-musician-pres`)

**Created**: 2026-12-18

**Status**: Draft

**Input**: User description: "MG-1293 Privacy/provider: experiment runner (mg_evidence), musician: present. Return
length stop with separately reported reasoning tokens; correlate typed reason with visible message. Plant same stop
with unknown reasoning breakdown; UI must avoid asserting a cause."

## Clarifications

### Session 2026-12-18

Autonomous run (lead brief: documented defaults, no owner questions).

- Q: Is the "reasoning reported" mark stored in workspace records? → A: No; it lives on the reply in memory where the
  message is built. Stored usage records keep their current fields (no schema change).
- Q: Which providers set the mark? → A: The OpenAI-compatible adapter (local servers) when its usage has a
  completion_tokens_details.reasoning_tokens field; mocks may set it; every other provider leaves it unset (FR-002).
- Q: Is a truncated reply that still holds text affected? → A: No; it stays a truncated success; only the no-answer
  cut-off message changes (Edge Cases).
- Q: What words are banned in the unknown case? → A: The message must not contain "reasoning used", "spent on hidden
  reasoning" or "reasoning models use"; it says "did not report how many were reasoning tokens" (FR-004).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - The cut-off message says what is known and nothing more (Priority: P1)

A musician (or the experiment runner on their behalf) sends a request to a model; the reply stops at the output limit
before any answer. When the provider reported how many of the output tokens were hidden reasoning, the musician sees a
message that names the typed reason (the answer was cut off at the output limit) and the numbers: for example "8128 of
the 8192 output tokens were reasoning tokens". When the provider did not report a breakdown, the message names the same
typed reason but says the breakdown is not known and does not claim that reasoning used the limit.

**Why this priority**: it is the acceptance item; today the message always blames hidden reasoning, even with no data.

**Independent Test**: build a mock reply that stops at the output limit with no answer, once with a reported
reasoning count and once without; check the typed reason and the visible message of each.

**Acceptance Scenarios**:

1. **Given** a reply stopped at the output limit with no answer, 8192 output tokens of which 8128 were reported as
   reasoning, **When** it is classified, **Then** the typed reason is the cut-off code (`response.truncated`, stop
   reason max_tokens) and the visible message names the output limit and "8128 of the 8192 output tokens were
   reasoning tokens".
2. **Given** the same stop with no reasoning breakdown reported, **When** it is classified, **Then** the typed reason is
   the same, and the visible message says the provider did not report how many were reasoning tokens and asserts no
   cause (no "reasoning used", no "hidden reasoning" as an explanation).
3. **Given** either case, **When** the advice for the failure is shown, **Then** it tells the musician to raise the
   output limit and does not assert that hidden reasoning was the cause.
4. **Given** a reply that reports a breakdown of 0 reasoning tokens, **When** it is classified, **Then** the message
   says no output tokens were reasoning tokens (a known zero, not unknown).

### Edge Cases

- A cut-off reply that still has text or a tool call stays a (truncated) success, as today.
- A breakdown larger than the output total (inconsistent provider data): the message reports the numbers as given and
  asserts no cause.
- Usage not reported at all: the message says the token counts are not known.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: A reply stopped at the output limit with no answer MUST keep its typed reason (failure code
  `response.truncated`, kind limit exceeded, stop reason max_tokens) whatever the breakdown.
- **FR-002**: The usage of a reply MUST record whether the provider reported a reasoning breakdown, separately from the
  reasoning count, so "not reported" is never read as zero.
- **FR-003**: When a breakdown was reported, the visible message MUST name the output limit and give the reasoning
  count and the output total.
- **FR-004**: When no breakdown was reported, the visible message MUST say so and MUST NOT name hidden reasoning as the
  cause.
- **FR-005**: The advice shown for the cut-off code MUST recommend raising the output limit and MUST NOT assert a cause.
- **FR-006**: The message MUST stay free of prompts, reply text and credentials (existing redaction rule).

### Key Entities

- **Token usage**: input, output, reasoning count, whether reasoning was reported, whether usage was reported.
- **Cut-off failure**: typed code, kind, visible message, advice.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: In 100% of cut-off replies with a reported breakdown, the message contains both numbers.
- **SC-002**: In 0% of cut-off replies without a breakdown does the message name reasoning as the cause.
- **SC-003**: The typed reason is identical in both cases (one code for one stop).
- **SC-004**: The planted unknown-breakdown stop passes only when no cause is asserted.

## Assumptions

- The experiment runner, the studio and the command line all show the shared provider layer's failure message; fixing
  it there fixes every surface.
- Today only OpenAI-compatible servers report a reasoning count; the Claude API does not split thinking tokens out, so
  its cut-off stops are the "not reported" case.
- Carried rows merged into this item (MG-1299, MG-1316, MG-1318, MG-1323, MG-1351, MG-1352, MG-1366) are not part of
  this acceptance.
