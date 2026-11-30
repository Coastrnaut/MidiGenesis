# Feature Specification: MG-174 Strict tool use

**Feature Branch**: `main` (spec directory `174-mg-174-strict-tool-use`)

**Created**: 2026-11-30

**Status**: Draft

**Input**: User description: "MG-174 Strict tool use: Implement Claude client tool definitions/results, correlation IDs, bounded loop and stop reasons. Define prioritized user stories, non-goals, constraints, error paths, and measurable acceptance: Mock multi-turn tool sequence and unknown tool refusal. Use existing MidiGenesis code and preserve historical gates."

## Clarifications

### Session 2026-11-30

Autonomous run: documented reversible defaults, not owner approvals. Owner blockers unchanged (enabling a
provider, real keys, spending, the real call MG-181).

- Q: Should an unknown tool be answered with an error result (letting the model retry) or stop the loop? → A: Stop the loop with `tool.unknown` and run nothing of that turn. Strict mode guarantees valid names, so an unknown name signals spoofing or a protocol fault; refusing is the safe default. (Reversible: an error-result mode could be added later.)
- Q: Is the whole turn refused when one call is bad (unknown tool, reused id, too many calls)? → A: Yes; these whole-turn checks run before any handler. Schema-invalid inputs are per call (error result, others still run).
- Q: Where are tool results placed and how large may they be? → A: In the next user turn, one per call in call order, before any text; content clipped to 16000 characters; handler failures set the error flag.
- Q: How is the correlation id formed? → A: The caller may pass one; otherwise `toolloop-<n>` from a process-wide counter. Every event records the loop id and the provider's call id; ids are not secrets and contain no prompt text.
- Q: How is the acceptance demonstrated without a real model? → A: Core tests with a scripted provider (multi-turn sequence, unknown tool, invalid input, bounds, stop reasons) count provider calls and handler runs; a Qt test checks the Claude request bodies of a two-turn exchange at a 127.0.0.1 mock that answers a queue of hand-written documented responses.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - The model can use the musical tools it is offered, over several turns (Priority: P1)

When a provider-backed assistant needs information or an action (for example "what key is the song in",
"suggest a chord for bar 3"), MidiGenesis offers a fixed set of typed tools. The model asks for tool
calls; MidiGenesis runs each requested tool, answers every call with a result tied to the call's id, and
continues the conversation until the model finishes, all within a bounded number of round trips.

**Why this priority**: Tool use is how the assistant works with the score; without the loop no musical
tool can be used.

**Independent Test**: A scripted provider asks for one tool, then two tools in parallel, then finishes;
every handler runs once in order, every result carries the matching id, and the final text is returned.

**Acceptance Scenarios**:

1. **Given** three scripted turns (one call, two parallel calls, final answer), **When** the loop runs, **Then** exactly three provider calls are made, three tool handlers run in order and the final text is returned.
2. **Given** the second request, **When** inspected, **Then** it repeats the assistant's previous turn unchanged followed by a user turn whose first items are the results for every call, matched by id.
3. **Given** a loop, **When** it runs, **Then** every logged event carries the loop's correlation id and the provider's call id.

---

### User Story 2 - Unknown tools are refused (Priority: P1)

If the model asks for a tool that was not offered (for example a file or shell tool), nothing from that
turn is executed and the loop stops with an "unknown tool" refusal.

**Why this priority**: Acceptance criterion; prevents tool injection.

**Independent Test**: A scripted turn calls one known and one unknown tool; no handler runs, 1 provider
call, refusal reported.

**Acceptance Scenarios**:

1. **Given** a turn with a known and an unknown tool, **When** received, **Then** no handler runs, the loop stops with "unknown tool" and the log names the refused tool.

---

### User Story 3 - Inputs are validated before any tool runs (Priority: P1)

Every tool is declared strict; its input schema is checked against the provider's documented subset and
limits before sending. Every call's input is validated against the tool's schema before the handler runs;
an invalid input is answered with an error result (the model may retry) up to a small bound.

**Why this priority**: Strict mode guarantees conforming inputs only when the provider honours it; the
client must still not run unvalidated input.

**Independent Test**: An invalid input followed by a valid one; too many invalid inputs; an unsupported
schema and too many strict tools refused locally with 0 calls.

**Acceptance Scenarios**:

1. **Given** an invalid input then a valid one, **When** the loop runs, **Then** the first gets an error result naming the path and the handler runs only for the second.
2. **Given** three invalid inputs, **When** the loop runs, **Then** it stops with "invalid input" and no handler ran.
3. **Given** 21 strict tools or a schema using an unsupported keyword, **When** started, **Then** the loop refuses locally and the provider receives nothing.

---

### User Story 4 - Every stop reason is handled honestly and the loop is bounded (Priority: P2)

End of turn returns the answer; tool use continues the loop; a pause resends the assistant turn without
a new user message; truncation, refusal, unknown stop reasons and inconsistent replies stop the loop;
the number of provider calls and tool calls per turn are bounded; provider failures stop the loop.

**Why this priority**: Prevents runaway spend and acting on incomplete calls.

**Independent Test**: Table of scripted stop reasons; a provider that keeps requesting tools.

**Acceptance Scenarios**:

1. **Given** a provider that always asks for a tool, **When** the limit is 3, **Then** the loop stops after 3 calls with "loop limit".
2. **Given** max tokens, context exceeded, refusal, an unknown stop reason, tool calls with end of turn, or tool use without calls, **When** received, **Then** the loop stops after 1 call and no handler runs.
3. **Given** a pause, **When** received, **Then** the assistant turn is resent with no new user message.

### Edge Cases

- Reused or empty call ids (correlation broken): stop before running anything of that turn.
- More than the per-turn call limit (default 8): refused before running any.
- A handler failure is reported as an error result (is_error) and the loop continues.
- Tool results are clipped to a bounded size before being sent back.
- A provider without tool support: refused locally.
- Conversation validity: tool calls only in assistant turns; each followed immediately by a user turn answering every call id exactly once.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The provider contract MUST represent tool calls in assistant turns and tool results (call id, content, error flag) in user turns, and MUST reject conversations where a call is not answered exactly once in the next user turn or where calls/results appear in the wrong role.
- **FR-002**: The Claude adapter MUST send assistant turns with their text and `tool_use` blocks unchanged and user turns with `tool_result` blocks first (with `is_error` when set) followed by any text; tool definitions carry `strict: true`. The local compatible adapter MUST send the equivalent tool-call turns in its format.
- **FR-003**: A tool loop MUST validate tool definitions locally (unique names, handlers, documented schema subset, at most 20 strict tools, at most 24 optional and 16 union-typed parameters across strict schemas) and refuse without sending.
- **FR-004**: Each tool call MUST have a non-empty id unique across the conversation; a known tool name; and an input that validates against the tool's schema before its handler runs.
- **FR-005**: A call to a tool that was not offered MUST be refused: no handler of that turn runs and the loop stops with code `tool.unknown`.
- **FR-006**: Invalid inputs MUST be answered with an error result naming the schema path, up to 2 per loop; the third stops the loop (`tool.invalid_input`).
- **FR-007**: Stop reasons MUST be handled: end_turn/stop_sequence finish; tool_use continues; pause_turn resends the assistant turn; max_tokens/context exceeded stop (`tool.truncated`); refusal stops; unknown or inconsistent replies stop (`tool.protocol`); provider failures stop.
- **FR-008**: The loop MUST be bounded: provider calls per loop (default 8, 1..32), calls per turn (default 8), result size (default 16000 characters).
- **FR-009**: Each loop MUST carry a correlation id (given or generated) recorded with every event together with the provider's call id; the result reports iterations, executed calls, summed usage and the full transcript.

### Key Entities

- **Client tool**: definition (name, description, input schema, strict) and handler.
- **Tool result**: call id, content, error flag.
- **Loop result/event log**: correlation id, per-call events, transcript, usage, failure.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: The mock multi-turn sequence completes with exactly 3 provider calls and 3 handler runs in order.
- **SC-002**: Unknown-tool turns run 0 handlers and make exactly 1 provider call.
- **SC-003**: 100% of stop-reason fixtures (at least 6 stopping cases) end after 1 call with 0 handler runs.
- **SC-004**: Locally refused definitions make 0 provider calls.
- **SC-005**: The Claude wire shape of a two-turn tool exchange (tool_use echoed, tool_result first with matching ids, strict flag) is confirmed against a 127.0.0.1 mock.
- **SC-006**: No real network call or key is used.

## Assumptions

- Autonomous run; documented reversible defaults, not owner approval. Real-provider validation is MG-181 (owner-blocked).
- The musical tool registry and MCP are owned elsewhere (MG-183+); this feature provides the generic client loop and protocol, exercised with test tools.
- Facts from the official tool-use, strict tool use, handle-tool-calls and stop-reason pages (fetched 2026-11-30; research.md).
- Non-goals: server tools, tool_choice forcing, streaming of tool input (MG-175), approvals and transactions (MG-194/196), budgets (MG-176).
