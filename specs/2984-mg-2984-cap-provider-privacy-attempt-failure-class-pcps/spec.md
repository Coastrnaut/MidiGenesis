# Feature Specification: MG-2984 Attempt response class with the served model, the runtime and the visible byte count

**Feature Branch**: `feat/r7-g008-privacy` (spec directory `2984-mg-2984-cap-provider-privacy-attempt-failure-class-pcps`)

**Created**: 2026-12-22

**Status**: Draft

**Input**: User description: "MG-2984 (new capability provider-privacy: attempt.failure-class). AC-1: each provider response
(attempt) is classified with the served model, the runtime and the visible byte count; oracle: pass when this holds; a planted
run where it does not must be rejected by the test. Source pending_amend CX011-0008."

## Clarifications

### Session 2026-12-22

Autonomous run: each answer is the recommended option, recorded as a reversible lead-agent default.

- Q: Where does the attempt class appear in this id? → A: As a Qt-free record built from one response next to the provider
  contract; wiring it into a run record, CLI output or screen is a later id, so no existing output changes.
- Q: Does a response that stopped at the output limit but carries tool calls count as answered? → A: No, it is `truncated`;
  the output-limit stop is decided before "answered" (FR-001 order), and the tool call count is still recorded.
- Q: Does the record carry its own schema id? → A: No; it is an in-memory record serialised as a plain object with the fields of
  FR-001..FR-006, so no new interface name is added until a later id writes it to a file.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Every attempt says what kind of answer came back, from which model and runtime (Priority: P1)

A person or researcher reads the record of one request to a model (one attempt). Today the record says whether the request
failed and why, but an answer that arrived is not classified: a reader cannot tell a full answer from one cut at the output
limit, an empty answer, or a refusal, and cannot see which model actually served it, on which runtime, or how much visible
text came back. The attempt record must say all of this in one place.

**Why this priority**: without the class, the served model and the visible size, a cut or empty answer looks like a normal
one, and a mock answer can be mistaken for a real model's.

**Independent Test**: a set of synthetic responses (one per class) is classified; each record has the expected class, the
model name the response reported, the runtime and the byte count of the visible text.

**Acceptance Scenarios**:

1. **Given** a successful response with text and a normal end of turn, **When** it is classified, **Then** the class is
   `answered`, the served model is the model the response reported, the runtime names the provider kind and the attempt time,
   and the visible byte count is the size of the answer text in bytes.
2. **Given** a response that stopped at the output limit, **When** it is classified, **Then** the class is `truncated`, with
   the visible byte count of whatever text did come back (0 included).
3. **Given** a response cut by the context window, a refusal, or a successful response with no text and no tool calls,
   **When** each is classified, **Then** the classes are `context_exhausted`, `refusal` and `empty`.
4. **Given** a failed request (for example a timeout or a server error), **When** it is classified, **Then** the class is
   `failed` and the record names the failure kind and code.
5. **Given** a response whose served model differs from the requested model, **When** it is classified, **Then** the served
   model is the one the response reported, and the requested model is kept separately; a response that reported no model
   shows `unreported`, never the requested model.

### User Story 2 - A mock answer is never shown as a real model's answer (Priority: P1)

When the response came from a mock provider, the runtime says so, so a planted or scripted answer can never be read as a
real model's answer.

**Why this priority**: the project rule is that mocks never count as real models.

**Independent Test**: a scripted mock response classified as `answered` has runtime kind `mock` and the mock flag set.

**Acceptance Scenarios**:

1. **Given** a response from a mock provider, **When** it is classified, **Then** the runtime kind is `mock` and the mock flag
   is true, whatever provider kind the response claims.

### Edge Cases

- Hidden reasoning or thinking blocks are never read, counted or copied; only the visible answer text is counted.
- A response cut at the output limit is `truncated` even when it has tool calls.
- Tool calls count as an answer: a response with tool calls and no text is `answered` with visible byte count 0 and the
  number of tool calls.
- Non-ASCII text is counted in bytes of its UTF-8 form, not characters.
- A negative or unknown attempt time is recorded as unknown (-1), never as 0.
- The served model name is shortened to at most 128 bytes so a hostile server cannot fill the record.
- A failed request whose failure kind is none is still `failed` (fail closed), with kind `none`.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Each attempt response MUST be given exactly one class from {`answered`, `truncated`, `context_exhausted`,
  `refusal`, `empty`, `failed`}, decided in this order: failed request; refusal stop or refusal failure; context-window stop or
  context failure; output-limit stop; no text and no tool calls; otherwise answered.
- **FR-002**: The record MUST name the served model as reported by the response (at most 128 bytes), `unreported` when the
  response reported none, and the requested model separately.
- **FR-003**: The record MUST name the runtime: the provider kind (`claude`, `local-compatible`, `mock`, `offline`), the mock
  flag, the provider name (at most 64 bytes) and the attempt time in milliseconds (-1 when unknown). A mock response MUST always read kind
  `mock` and mock true.
- **FR-004**: The record MUST give the visible byte count (the UTF-8 byte size of the visible answer text) and the tool call
  count; hidden reasoning content is never read for it.
- **FR-005**: A failed attempt MUST name the failure kind and code (at most 64 bytes); other classes leave them empty.
- **FR-006**: The record MUST include the raw stop reason as reported (at most 64 bytes).
- **FR-007**: CTest `backlog.mg2984.ac01` MUST classify synthetic responses only (no provider call, no key) and MUST reject
  two planted records: one whose served model is replaced by the requested model, and one whose visible byte count counts
  the hidden reasoning or is otherwise wrong.

### Key Entities

- **Attempt response class**: class, served model, requested model, runtime (kind, mock flag, provider name, time), visible
  byte count, tool call count, raw stop reason, failure kind and code.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: For the six synthetic responses, one per class, 6 of 6 records carry the expected class, served model, runtime
  and visible byte count.
- **SC-002**: Both planted records are rejected by the independent check (2 of 2).
- **SC-003**: The check sends nothing and reads no key: 0 provider calls.

## Assumptions

- The classification is a Qt-free record built from the existing response shape; wiring it into a run record or a screen is
  a later id.
- The attempt time is given by the caller (the code that timed the request); the classification never measures time itself.
- Synthetic fixtures are not evidence of any real run.
