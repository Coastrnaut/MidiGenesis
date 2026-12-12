# Feature Specification: Final turn without tools at the tool-loop limit

**Feature Branch**: `round8/mg-1078-1101-paidroute` (group G18; spec folder `specs/1101-mg-1101-final-turn-without-tools`)

**Created**: 2026-12-10

**Status**: Draft

**Input**: MG-1101 (Round 8, handle F39-E, group G18, wave 4, start X06; backlog only, never on the frozen build). Today
the tool loop stops at its provider-call limit with `tool.loop_limit` and the cell has no final answer (RP-031 A+B
research finding). New behaviour: when the limit is hit, send exactly one request with tools withheld; reserve its worst
case first; its outcome is a valid answer or an invalid outcome with a reason; it is journaled so a resume never sends
it again. Predecessors: MG-1078 (transport spy), MG-1079 (durable reserve). Acceptance R8F39-AC02 (budget: refuse
before send when the remaining cap is below the worst case) and R8F39-AC03 (uncertain: no automatic resend).

## Clarifications

### Session 2026-12-10

Autonomous run: each answer is a documented reversible default (no blocking questions).

- Q: Is the option on by default in the library? → A: No; it is off unless the caller sets it, so recorded experiment
  fixtures and journal-less callers stay byte-identical; the probe and studio role tasks set it; flipping the default
  at X06 is a lead/owner item.
- Q: Does the final request tell the model it may not use tools (an extra user line)? → A: No new text; only the tool
  list is emptied (FR-002), so the conversation stays byte-identical apart from the tool list and nothing new reaches
  the provider (payload minimisation).
- Q: What is the loop's result code when the final answer is valid? → A: Success (`ok`), with `finalTurn` = answered
  and `limitReached` = true in the result; no failure code.
- Q: How many tool calls count as `tool_call` in a final reply? → A: Any tool-use block, or stop reason tool use, makes
  it `tool_call`; the blocks are recorded in the transcript but never run.
- Q: What iteration number do journal hooks see for the final request? → A: limit + 1 (for limit 4, iteration 5), so
  existing journals reserve, record and replay it like any other request.

## User Scenarios & Testing *(mandatory)*

The users are the people who run role tasks and experiment cells with tools (studio role tasks, the paid client), and
the reviewers of the evidence. A cell that ends at the limit without an answer wastes the money spent on it.

### User Story 1 - One last answer instead of nothing (Priority: P1)

When the model keeps calling tools until the limit, the loop asks once more, without tools, for its final answer.

**Why this priority**: the main value of the feature.

**Independent Test**: a scripted mock provider that always calls a tool, limit 4; the spy counts 5 provider calls, the
fifth with no tool list; the scripted fifth reply is text and the loop returns it as the answer.

**Acceptance Scenarios**:

1. **Given** limit N and a model that calls a tool on every turn, **When** the N-th turn ends with a tool call,
   **Then** the loop sends exactly one more request whose tool list is empty, and no other request.
2. **Given** that final request, **When** the reply is plain text that ends the turn, **Then** the loop result is
   successful, carries the text, and records that the limit was reached and the answer came from the final turn.
3. **Given** a model that answers before the limit, **When** the loop ends normally, **Then** no final turn is sent
   (behaviour unchanged).

---

### User Story 2 - A bad final reply is an invalid outcome, never a retry (Priority: P1)

**Why this priority**: the final turn must never become a hidden extra loop.

**Independent Test**: final replies scripted as a tool call, as a truncated reply, as malformed output and as a
provider failure; each gives an invalid outcome with its reason and the spy counts exactly N+1 calls.

**Acceptance Scenarios**:

1. **Given** the final reply asks for a tool, **When** it arrives, **Then** the outcome is `tool.final_turn_invalid`
   with reason `tool_call`, no tool runs and nothing more is sent.
2. **Given** the final reply is truncated (max tokens) or fails the request's output schema, **Then** the outcome is
   `tool.final_turn_invalid` with reason `truncated` or `malformed`.
3. **Given** the provider fails on the final request, **Then** the outcome carries the provider failure code and
   nothing is resent.

---

### User Story 3 - The final turn is paid for before it is sent (Priority: P1)

**Why this priority**: R8F39-AC02; the final request is a new request with its own worst case.

**Independent Test**: a journal (budget-backed, mock) whose reserve for the final request does not fit the remaining
cap; the loop stops before the send with the reserve's refusal code and the spy counts N calls.

**Acceptance Scenarios**:

1. **Given** the remaining cap is below the final request's worst case (its max output tokens at the provider price
   plus its input estimate), **When** the limit is hit, **Then** the final turn is refused before any send with the
   budget refusal code, and the loop result names both the limit and the refusal.
2. **Given** the reserve fits, **Then** it is recorded durably before the send (the journal's dispatch record comes
   first).

---

### User Story 4 - A crash during the final turn never resends it (Priority: P1)

**Why this priority**: R8F39-AC03.

**Independent Test**: the mock journal records the final dispatch, the process "crashes" (the test drops the provider
reply), the loop is resumed with the same journal: the final request is uncertain and refused, the spy counts no new
call, and resolution needs the existing human acknowledgement path.

**Acceptance Scenarios**:

1. **Given** a recorded final dispatch without a recorded answer, **When** the loop resumes, **Then** it stops with
   the journal's uncertain refusal and sends nothing.
2. **Given** a recorded final answer, **When** the loop resumes, **Then** the answer is replayed without a send.

---

### User Story 5 - The tool-safety probe shows the new sequence (Priority: P2)

The adversarial scripts `never_ends` and `repeat_call` in the studio tool-safety probe expect the new sequence (N tool
turns, then one tools-withheld turn); the CLI code mapping knows the new code.

**Independent Test**: the probe's limit checks pass with the new expected call counts; `tool.final_turn_invalid` maps
to the same category as `tool.loop_limit`.

### Edge Cases

- Limit 1: the first request is the only tool turn; the final turn is the second request.
- The journal is absent (no durability): the final turn is still exactly one send; without a journal there is no
  reserve hook, which is the unchanged behaviour of journal-less loops.
- Callers that do not turn the option on keep the old `tool.loop_limit` result byte for byte (recorded experiment
  fixtures included).
- A provider that refuses a history containing tool blocks when no tools are listed: the provider failure is the
  invalid outcome (US2-3), never a retry with tools.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The tool loop MUST offer an option to send one final request without tools when the provider-call limit
  is reached; it is off unless the caller turns it on.
- **FR-002**: The final request MUST go to the same provider as the loop (never another provider or a fallback) and
  MUST contain the whole conversation so far, an empty tool list, the same model, system
  text, output schema and max output tokens as the loop's requests, and nothing else new.
- **FR-003**: Exactly one final request MUST be sent per loop; nothing is sent after it whatever its outcome.
- **FR-004**: A final reply that is text ending the turn (and valid against the output schema when one is set) MUST be
  returned as a successful loop result with `limitReached` true and `finalTurn` answered.
- **FR-005**: Any other final outcome MUST be `tool.final_turn_invalid` with one reason among `tool_call` (any tool-use
  block or tool-use stop reason), `truncated`,
  `malformed`, `refusal`, or the provider's failure code; no tool from it runs.
- **FR-006**: The final request MUST pass through the journal hooks like every other request (dispatch recorded and
  budget reserved before the send, answer recorded before use), with the iteration number limit + 1.
- **FR-007**: A refusal from the journal before the final send MUST stop the loop with that refusal; nothing is sent.
- **FR-008**: On resume, a recorded final answer MUST be replayed; a recorded final dispatch without an answer MUST stop
  as uncertain without a send.
- **FR-009**: The studio tool-safety probe MUST turn the option on for its loop scripts and expect the new sequence;
  the CLI fault mapping MUST map `tool.final_turn_invalid`.
- **FR-010**: Callers that leave the option off MUST see no change in requests, results or recorded fixtures.
- **FR-011**: All tests MUST use mock providers and the transport spy; none contacts a provider.

### Key Entities

- **Final turn**: the one tools-withheld request after the limit, with its outcome (answered, invalid with reason,
  refused before send, uncertain).

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: In the always-calls-tools script, the spy counts exactly N+1 sends and the last has 0 tools (US1).
- **SC-002**: 4 of 4 invalid final replies give `tool.final_turn_invalid` (or the provider code) with the right reason
  and N+1 sends (US2).
- **SC-003**: The reserve-shortfall case sends N requests and returns the refusal (US3, R8F39-AC02).
- **SC-004**: The crash-resume case sends 0 requests on resume and returns uncertain (US4, R8F39-AC03).
- **SC-005**: With the option off, existing tool-loop tests and recorded fixtures pass unchanged.

## Assumptions

- The worst case of the final request is computed by the existing reserve path (MG-1079) from its max output tokens and
  input estimate; this feature only routes the request through it.
- Callers that turn the option on in this feature: the studio tool-safety probe (loop scripts) and the studio role
  tasks (`studio role` tool loops). The other callers (durable role loops, full-song workflow, comparative benchmark,
  propose and fuzz probes) stay off, so recorded experiment fixtures are unchanged; switching the library default at
  X06 is a lead/owner decision recorded as an open item.

## Lead decisions 2026-12-10

- The final-turn option is off by default in the library. It is turned on only by the tool-safety probe and the studio
  role tasks. No FR/SC id changes.
- No paid route turns the option on until research answers whether the Claude API accepts a request that carries
  tool_use/tool_result blocks without a tool list; until then a paid route keeps today's behaviour at the limit.
