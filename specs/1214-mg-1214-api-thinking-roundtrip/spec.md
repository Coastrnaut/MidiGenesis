# Feature Specification: API thinking blocks kept between tool turns (MG-1214)

**Feature Branch**: `feat/mg-1210-1214-cli-bridge` (spec folder `specs/1214-mg-1214-api-thinking-roundtrip`)

**Created**: 2026-12-11

**Status**: Draft

**Input**: User description: "MG-1214 api-thinking-roundtrip. The shared MG-174 tool loop rebuilds each assistant turn as
text plus tool_use, and the Claude adapter drops thinking and redacted_thinking blocks (non-streamed and streamed).
Claude Opus 5.5 always thinks; assistant turns sent back without their thinking blocks (with signatures) lose the
reasoning or fail the API's history check between tool turns. Keep the assistant's content blocks in order and send a
preserved assistant turn back unchanged on the next request of the tool loop (pause_turn and the MG-1101 final turn
included). Source: docs/lab/engineering/claude-api-parity/cli-backend-gap-analysis.md section 2.7, feature B5; ledger
MG-1214."

## Clarifications

### Session 2026-12-11

Autonomous run (CLAUDE.md "Work autonomously"): each question took the recommended default, recorded here as a
reversible lead decision.

- Q: Should the loop's returned transcript keep the preserved blocks, or strip them before returning? → A: Keep them in
  memory on the transcript turns (the next request needs them); any code that writes a transcript to disk keeps writing
  only text, tool calls and tool results, so thinking never reaches a file (FR-003, FR-008).
- Q: Should the durable journal (MG-494) and the paid-run checkpoint save the preserved blocks so a resumed loop keeps
  its thinking? → A: No, not in this feature; their saved formats stay unchanged and a replayed answer has no thinking
  (recorded limitation; a later MG id may add encrypted storage).
- Q: Should request hashes used for records (dispatch lines, checkpoints, audit) change when a turn carries thinking?
  → A: No; record hashes are computed exactly as before and never include thinking text or signatures (FR-008).

## User Scenarios & Testing *(mandatory)*

The users are the research and engineering sessions that run paid experiment cells through the API backend, and the
owner who compares the API backend with the planned Claude Code CLI backend (MG-1210..1224).

### User Story 1 - A tool loop sends the model's thinking back unchanged (Priority: P1)

A paid experiment cell runs a role tool loop on the API backend. The model answers with thinking, then text, then a
tool call. The next request of the loop carries that assistant turn exactly as the model produced it: the same blocks,
in the same order, with the thinking block's text and signature byte for byte, followed by the tool results.

**Why this priority**: Without it the model loses its reasoning between tool turns (or the request fails the API's
history check), so API cells are weaker than they should be and cannot be compared fairly with CLI cells, which keep
their own thinking.

**Independent Test**: Replay a recorded API response (thinking + text + tool_use) through a scripted provider in the
tool loop and inspect the request body built for the next turn.

**Acceptance Scenarios**:

1. **Given** a recorded response whose content is thinking (with signature), text and tool_use, **When** the tool loop
   runs the tool and builds the next request, **Then** the assistant message of that request holds the same three
   blocks in the same order, and the thinking block's `thinking` and `signature` values are identical to the recorded
   ones.
2. **Given** a recorded response with a redacted_thinking block, **When** the next request is built, **Then** the
   redacted_thinking block is sent back with its `data` unchanged and in its original position.
3. **Given** a response that ends with pause_turn and carries thinking, **When** the loop continues, **Then** the
   assistant turn is sent back with its thinking unchanged.
4. **Given** the loop reaches its provider-call limit with the MG-1101 final turn on, **When** the final request without
   tools is built, **Then** every earlier assistant turn keeps its thinking blocks unchanged.

---

### User Story 2 - Old requests stay byte-identical (Priority: P1)

Every request that has no thinking blocks (local providers, mock fixtures, old recorded runs, plan-only requests) is
built exactly as before.

**Why this priority**: Historical fixture hashes and the paid-run parity tests depend on the request bytes; a change
there would invalidate recorded evidence.

**Independent Test**: Build request bodies for the existing test fixtures (turns without thinking) before and after the
change and compare the bytes.

**Acceptance Scenarios**:

1. **Given** an assistant turn without preserved blocks, **When** the request body is built, **Then** it is byte
   identical to the body built by the previous code.
2. **Given** a response without thinking, **When** it is parsed, **Then** the parsed text, tool calls, stop reason and
   usage are unchanged and no preserved blocks are kept.

---

### User Story 3 - Streamed and non-streamed answers agree (Priority: P2)

A streamed answer keeps the same thinking text and signature as the same answer delivered in one piece.

**Why this priority**: Lanes may run with streaming on; a difference between the two delivery modes would silently drop
reasoning only in streamed cells.

**Independent Test**: Feed a recorded event stream (thinking_delta and signature_delta events) and the matching
non-streamed message to the two parsers and compare the preserved blocks.

**Acceptance Scenarios**:

1. **Given** a stream with a thinking block built from several thinking_delta events and one signature_delta, **When**
   the stream completes, **Then** the preserved blocks equal those parsed from the equivalent non-streamed message.

---

### User Story 4 - Thinking stays private (Priority: P2)

Thinking text is opaque data held only to send it back. It is never written to a log line, record, hash input,
transcript file or screen.

**Why this priority**: The project rule is that reasoning text is never parsed for meaning, logged or stored, and the
privacy layer may not leak through a new field.

**Independent Test**: Run a loop with a planted thinking string and check that no log, event note, record or user-visible
text contains it.

**Acceptance Scenarios**:

1. **Given** a planted thinking string, **When** the loop finishes, **Then** the loop's final text, event log and failure
   messages do not contain it, and request hashing used for records is unchanged by its presence.

### Edge Cases

- A response whose content holds only thinking and tool_use (no text): the preserved turn is sent with no empty text
  block added.
- A preserved turn whose text or tool calls were changed after parsing (for example by the privacy layer restoring track
  names): the preserved blocks no longer match, so the turn is rebuilt from its text and tool calls with the thinking
  and redacted_thinking blocks placed first, in their original order.
- A thinking block with an empty `thinking` value (display omitted) but a signature: it is kept and sent back unchanged.
- An unknown block type in the response (server tools, future types): not preserved and not sent back, as today.
- A refusal response: no blocks are preserved (the refusal clears the answer, as today).
- A journal-replayed (saved) answer that was saved without blocks: it is replayed as before, without thinking.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: A parsed Claude response MUST keep its thinking, redacted_thinking, text and tool_use blocks in their
  original order, with every field of the thinking and redacted_thinking blocks unchanged, whenever it contains at least
  one thinking or redacted_thinking block. A refusal or a parse failure clears the preserved blocks together with the
  text and tool calls.
- **FR-002**: A response without thinking or redacted_thinking blocks MUST keep no preserved blocks, so every later
  request is built exactly as before.
- **FR-003**: The tool loop MUST carry a response's preserved blocks onto the assistant turn it appends to the
  conversation, for tool_use turns, pause_turn turns and the end-of-loop turn.
- **FR-004**: The Claude request builder MUST send an assistant turn with preserved blocks back as those blocks, in
  order and unchanged, when the turn's text equals the concatenation of the preserved text blocks and its tool calls
  equal the preserved tool_use blocks (id, name and input). "Unchanged" means every field of every block has an equal
  value (strings byte for byte, the input object equal as JSON); the order of keys inside a block follows the JSON
  writer and is not part of the contract.
- **FR-005**: When the preserved blocks no longer match the turn's text or tool calls, the builder MUST send the
  thinking and redacted_thinking blocks first, in their original order, followed by the text and tool_use blocks built
  as before.
- **FR-006**: An assistant turn without preserved blocks MUST produce a request body byte identical to the previous
  builder's output.
- **FR-007**: The streamed response parser MUST assemble thinking blocks from thinking_delta and signature_delta events
  and redacted_thinking blocks from their start event, giving the same preserved blocks as the non-streamed parser for
  the same answer.
- **FR-008**: Thinking text and signatures MUST NOT appear in any log line, event note, failure message, record, request
  hash input or user-visible text; they are held in memory only to be sent back.
- **FR-009**: The preserved blocks MUST be bounded by the existing response size limits; a streamed thinking block larger
  than the stream's text bound fails as `stream.too_large`, as streamed text does today.

### Key Entities

- **Preserved content blocks**: the ordered list of an assistant answer's content blocks (thinking with signature,
  redacted_thinking, text, tool_use) as the provider returned them; empty when the answer had no thinking.
- **Assistant turn**: the conversation entry appended after each answer; now carries the preserved blocks.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: For the recorded thinking + text + tool_use exchange, 100% of the blocks of the assistant turn appear in
  the next request in the same order with identical thinking and signature values.
- **SC-002**: 100% of the existing request-building fixtures without thinking produce byte-identical request bodies.
- **SC-003**: The streamed and non-streamed parses of the same recorded answer give identical preserved blocks (0
  differences).
- **SC-004**: A planted thinking string appears 0 times in loop results, event logs, failure messages and request hashes.

## Assumptions

- Claude Opus 5.5 returns thinking blocks before the text and tool_use blocks of the same answer; interleaved order is
  still preserved exactly when the turn is unchanged (FR-004).
- The durable journal (MG-494) and the paid-run checkpoint keep their saved formats; a saved answer replays without
  thinking. Extending them is a later feature, recorded as a limitation.
- Local OpenAI-compatible providers do not return thinking blocks; their behaviour is unchanged.
- The privacy layer works on text and tool calls only; it never edits preserved thinking blocks (the model only saw
  aliases, so its thinking holds aliases).
- No owner decision is needed: the change makes the API backend follow the documented Messages API rule and changes
  nothing for requests without thinking.
- Owner ruling on the CLI backend defaults (relayed by the PM about 17:40 EST on 2026-12-11, verbatim "yea approved as
  recommended"): Q5 strict, CLI cells are a separate arm and never pooled with API cells. This feature changes only the
  API backend; it is still needed so that the API arm keeps the model's reasoning between tool turns. Q2-Q4 and Q6-Q8
  (CLI lanes only, usage stops, announced switches, credentials, transcripts, isolation flags) do not apply to this
  API-side feature.
