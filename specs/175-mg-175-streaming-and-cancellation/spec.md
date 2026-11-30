# Feature Specification: MG-175 Streaming and cancellation

**Feature Branch**: `main` (spec directory `175-mg-175-streaming-and-cancellation`)

**Created**: 2026-11-30

**Status**: Draft

**Input**: User description: "MG-175 Streaming and cancellation: Parse supported provider streaming events, stop safely and handle partial responses. Define prioritized user stories, non-goals, constraints, error paths, and measurable acceptance: Fragmented streams, timeout, cancellation and no partial score commit. Use existing MidiGenesis code and preserve historical gates."

## Clarifications

### Session 2026-11-30

Autonomous run: documented reversible defaults, not owner approvals. Owner blockers unchanged (enabling a
provider, real keys, spending, the real call MG-181).

- Q: Is streaming on by default? → A: No; off by default and persisted per user (`providers/claude/stream`). Non-streaming requests are unchanged.
- Q: What is the idle timeout and how does it relate to the overall timeout? → A: Idle 30 s by default (no bytes for that long ends the request with `provider.stream_idle`); the overall request timeout (provider limit, default 60 s) still applies to the whole stream.
- Q: What happens to partial text on failure? → A: It is discarded; it can only have been shown through a preview callback. No failure carries text or tool calls; continuation/resume of interrupted streams is not implemented (documented as possible by the provider, out of scope).
- Q: What does a cancelled studio job do? → A: The job's cancel flag is polled by the transport; the request ends as cancelled, the plan request does not fall back to the offline planner, the job ends "cancelled" and the score is untouched. Stalls and other provider failures still fall back offline (complete, labelled algorithmic output).
- Q: How is it demonstrated without a real provider? → A: Core tests feed the documented event sequences (fetched 2026-11-30) in every split; Qt tests use a 127.0.0.1 mock that writes SSE chunks with delays, stalls, early closes and error events; a GUI test cancels a streaming studio job mid-stream and compares the score byte-for-byte.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - See progress while the model answers (Priority: P1)

A user who enabled streaming in the Models panel asks Claude for a plan. The answer arrives incrementally
as server-sent events; MidiGenesis assembles it correctly no matter how the bytes are split on the wire
and can show the text so far as a preview. The result is used only after the provider signals the end of
the message.

**Why this priority**: Streaming is the documented way to receive long answers progressively; parsing must
be correct for any fragmentation.

**Independent Test**: The documented event sequence split into pieces of 1..64 bytes (including split
line endings and split multi-byte characters) yields the same text, stop reason and usage.

**Acceptance Scenarios**:

1. **Given** a documented text stream fragmented arbitrarily, **When** received, **Then** the assembled text, stop reason and cumulative usage equal those of the unfragmented stream.
2. **Given** a tool-use stream with partial JSON input fragments, **When** received, **Then** the tool input is parsed once the block is complete and equals the documented object.
3. **Given** ping events, unknown event types and thinking/signature deltas, **When** received, **Then** they are ignored and never appear as text.

---

### User Story 2 - Stop safely at any moment (Priority: P1)

The user cancels a running provider job, or the stream stalls, or the server ends the stream early or
sends an error event. In every case nothing partial is used: the request ends with a typed failure
(cancelled, timeout, incomplete, overloaded ...) and the connection is closed promptly.

**Why this priority**: Acceptance requires timeout and cancellation handling and no partial commit.

**Independent Test**: A 127.0.0.1 mock streams slowly, stalls, closes early or sends an error event;
cancellation is requested mid-stream.

**Acceptance Scenarios**:

1. **Given** a stream that stalls after partial text, **When** the idle limit elapses, **Then** the request fails with a timeout within the limit plus a small margin and returns no text.
2. **Given** cancellation requested after the first partial text, **When** the stream is still running, **Then** the request ends as cancelled within 1.5 s and the server has not sent the remaining events.
3. **Given** a server that closes before the end-of-message event, **When** read, **Then** the request fails as incomplete with no text.
4. **Given** an error event in the stream, **When** read, **Then** the failure kind matches the error type (for example overloaded, retryable).

---

### User Story 3 - The score never receives a partial plan (Priority: P1)

In the studio, a Claude plan request that is cancelled, times out or ends early never changes the score.
A cancelled job ends cancelled; a failed provider stream falls back to the offline planner (a complete,
labelled algorithmic composition); only a complete streamed plan is applied as the model plan.

**Why this priority**: Acceptance criterion "no partial score commit".

**Independent Test**: Studio job against a streaming mock: cancel mid-stream (score unchanged, job
cancelled), stall (offline fallback recorded with the stream failure), complete (model plan applied once).

**Acceptance Scenarios**:

1. **Given** a streaming plan job, **When** the user cancels it mid-stream, **Then** the job state is cancelled and the score is byte-identical to before.
2. **Given** a stalled stream, **When** the idle limit elapses, **Then** the score receives only a complete algorithmic composition labelled as such, with the stream failure named in the plan note.
3. **Given** a complete stream, **When** the job finishes, **Then** the model plan is applied and labelled nondeterministic.

### Edge Cases

- Lines ending in LF, CRLF or CR, and CR/LF split across chunks.
- A byte-order mark at the start of the stream.
- Event name differing from the data's type, data that is not JSON, events before message start, content for an unknown or closed block, end of message with an open block: protocol failure.
- Oversized lines, events, text, tool input or total stream: bounded failure.
- A refusal stop reason in the stream: refusal failure with no text.
- An HTTP error status before any event: parsed like a non-streamed error.
- Bytes arriving after the end-of-message event: ignored (the reader stops).

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The system MUST decode server-sent events from arbitrarily fragmented input (LF, CRLF, CR line endings; comments, id and retry fields ignored; multi-line data joined), with bounded line and event size.
- **FR-002**: The system MUST assemble the documented Messages stream: message start (model, usage), content blocks by index (text deltas, tool input JSON deltas parsed at block stop), message delta (stop reason; cumulative usage replacing earlier values), message stop; ping and unknown event or delta types ignored; error events end the stream with a typed failure.
- **FR-003**: A response MUST be successful only after the end-of-message event with all blocks closed; otherwise it MUST be a failure carrying no text or tool calls. Partial text MAY be offered as a preview only.
- **FR-004**: The transport MUST deliver streamed bytes incrementally, enforce an idle timeout (default 30 s) and the overall timeout, stop reading when the reader says so, and honour cancellation (cancel flag or an external cancellation check) promptly.
- **FR-005**: The Claude adapter MUST request streaming only when configured (`stream: true`, event-stream accept header) and otherwise behave exactly as before.
- **FR-006**: The Models panel MUST offer a streaming option for Claude (off by default, persisted).
- **FR-007**: Studio provider jobs MUST pass the job's cancellation to the provider; a cancelled plan request MUST NOT fall back to the offline planner and the cancelled job MUST NOT change the score; other provider failures fall back to the offline planner only.
- **FR-008**: Failures MUST be typed: cancelled, timeout (idle: `provider.stream_idle`), incomplete (`stream.incomplete`), protocol (`stream.protocol`/`stream.malformed`), bounds (`stream.too_large`), and provider error types from error events.

### Key Entities

- **SSE event**: name and data.
- **Stream state**: waiting, in message, complete, failed; blocks; usage; partial text (preview only).
- **Streaming settings**: enabled flag; idle timeout.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 100% of fragmentation variants (at least 7 piece sizes x 3 line-ending styles) produce identical results.
- **SC-002**: A stalled stream fails within the idle limit + 2 s; a cancelled stream ends within 1.5 s of the request.
- **SC-003**: In 100% of cancelled/stalled/early-closed cases no text or tool call is returned and the studio score is unchanged by partial data.
- **SC-004**: Non-streaming behaviour is unchanged (all historical adapter tests pass).
- **SC-005**: No real network call or key is used.

## Assumptions

- Autonomous run; documented reversible defaults, not owner approval. Real streaming against the provider is MG-181 (owner-blocked).
- Facts from the official streaming page (fetched 2026-11-30; research.md). Error recovery by continuation is documented but not implemented here (a failed stream falls back offline; budgets/retries are MG-176/177).
- Non-goals: streaming for the local compatible adapter, fine-grained tool streaming, resuming interrupted streams, UI preview widget beyond the callback.
