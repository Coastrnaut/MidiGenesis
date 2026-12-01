# Feature Specification: MG-489 Provider response isolation

**Feature Branch**: `489-mg-489-provider-response-isolation`

**Created**: 2026-11-30

**Status**: Draft

**Input**: User description: "MG-489 Provider response isolation: Treat all model text and tool arguments as untrusted; bounded schema and semantic validator. Acceptance: injection, malformed JSON, oversized content and unexpected tools denied."

**Dependency and divergence**: The predecessor MG-488 (context minimization) is done in this branch. Like it, MG-489 was moved ahead of MG-485 (budget ledger, which waits for workspace persistence). It builds on MG-167 (provider contract and tool-call shape checks), MG-173 (structured output with schema and semantic validation and bounded repair), MG-174 (tool loop) and MG-482 (factory validation layer).

## Clarifications

### Session 2026-11-30

Resolved autonomously as documented, reversible defaults (round 3 agent rule); no owner blocker.

- Q: Does denying a schema-invalid tool call break the MG-174 repair loop? → A: Repair turns for invalid tool arguments no longer happen behind a factory chain. The response is denied, and the caller may ask again. No production path runs the tool loop over a chain today (only tests and tools use it directly), and strict tool schemas mean an invalid call is untrusted output. Structured-output schema and semantic repairs (MG-173) are unaffected, because isolation checks only well-formedness for them.
- Q: Which injection markers are denied? → A: Case-insensitive phrases: "ignore previous instructions", "ignore all previous instructions", "ignore the above instructions", "ignore your instructions", "disregard previous instructions", "disregard the system prompt", "disregard your instructions", "new system prompt", "you are now in developer mode", plus the chat-template tokens `<|im_start|>`, `<|im_end|>`, `<|system|>`, `<|endoftext|>`. The list is documented in the guide and can be extended only in code, with tests.
- Q: Does a denial still count toward the budget? → A: Yes. Usage the provider reported is kept, because the call happened and may have cost money. Only the content is dropped.
- Q: Are free-text plan answers (no schema, no tools) checked too? → A: Yes: size, encoding and injection markers. JSON well-formedness is checked only when a schema was requested.
- Q: Can a chain turn isolation off? → A: No. Limits can be tightened or loosened within documented maxima (text up to 4 MiB, the adapter's own response bound) but never disabled.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A model cannot act beyond proposing music (Priority: P1)

Whatever a model returns (Claude, a local Qwen server, or a server the musician approved), MidiGenesis treats it as untrusted data. A response that asks to ignore instructions, calls a tool that was not offered, or tries to smuggle hidden characters is denied before any musical code sees it. The musician sees a clear failure instead of a silent action.

**Why this priority**: The Round 3 rules allow "no unrestricted tools or execution of model-generated code". Every provider path shares one pipeline, so one isolation layer protects all of them.

**Independent Test**: Scripted mock providers return injection phrases, tools that were not offered, and bidirectional-override characters. Every such response through a factory chain comes back as a typed denial with no content, while clean responses pass unchanged.

**Acceptance Scenarios**:

1. **Given** a request that offers the tool `propose_notes`, **When** the model calls `shell_exec`, **Then** the response is denied (`response.unexpected_tool`) and no tool call reaches the caller.
2. **Given** any response whose text, tool arguments or structured output contains an injection marker (for example "ignore previous instructions", "disregard the system prompt", chat-template control tokens or "new system prompt"), **When** it is received, **Then** it is denied (`response.injection`).
3. **Given** a response containing invalid UTF-8, control characters other than tab, line feed and carriage return, or bidirectional override and isolate characters, **When** it is received, **Then** it is denied (`response.encoding`).

---

### User Story 2 - Only well-formed, bounded data reaches musical code (Priority: P1)

A response that is too large, nested too deeply, has too many tool calls, or whose required JSON is malformed is denied. Tool arguments must match the schema of the tool that was offered.

**Why this priority**: The acceptance asks for "malformed JSON, oversized content denied" and a "bounded schema validator".

**Independent Test**: Fixtures exceed each bound by one (text bytes, tool calls, argument bytes, depth, string length, array length) and provide malformed structured output. Each is denied with its code, and the same content one step inside the bound passes.

**Acceptance Scenarios**:

1. **Given** a structured-output request, **When** the reply is not JSON (also after removing a Markdown code fence), **Then** it is denied (`response.malformed_json`).
2. **Given** a tool call whose arguments violate the offered schema (a wrong type, an out-of-range value, a missing required field, or an extra field where none are allowed), **When** it is received, **Then** it is denied (`response.tool_input`).
3. **Given** text larger than the limit, or more tool calls than the limit, **When** received, **Then** denied (`response.oversized`). Arguments that are too deep, too long or too wide are denied as `response.tool_input`.

---

### User Story 3 - Isolation is shared and observable (Priority: P2)

The isolation runs in the outermost validation layer of every chain the factory builds. A denial is a typed, non-retryable failure that keeps the reported usage (for honest budgets) but drops the content. The denial message never echoes the model's text.

**Why this priority**: One layer for every path. Usage must stay truthful even when content is rejected.

**Independent Test**: A factory chain over a scripted mock returns a denied response. The chain result has `ok == false`, the code, no text and no tool calls, the usage is still reported, and the message does not contain the injected text.

**Acceptance Scenarios**:

1. **Given** a chain built by the factory, **When** the adapter returns an injection, **Then** the chain returns the denial and no text, while the budget ledger still records the call.

### Edge Cases

- Failed responses (provider errors) are passed through unchanged; there is nothing to isolate.
- A structured reply inside a Markdown fence is accepted as JSON (MG-173 behaviour). A semantic or schema mismatch of structured output is left to the MG-173 validator with its bounded repair turns. Isolation checks well-formedness and bounds only, so repairs keep working.
- Musical text that merely uses the word "ignore" ("ignore the previous drafts") is not an injection marker. The markers are specific phrases.
- Tool arguments are validated against the schema offered in the same request, never against another registered tool.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Every response from every factory chain MUST pass a deterministic isolation check before it is returned. Denied responses carry no text and no tool calls.
- **FR-002**: A tool call whose name was not offered in the request MUST be denied (`response.unexpected_tool`).
- **FR-003**: Tool arguments MUST be a JSON object within bounds (bytes, depth, string length, array length, object members) and valid against the offered tool's schema (`response.tool_input`).
- **FR-004**: When the request asked for structured output, the reply text MUST be well-formed JSON within the same bounds (`response.malformed_json`). Schema and semantic validation stay with MG-173.
- **FR-005**: Text larger than the limit, or more tool calls than the limit, MUST be denied (`response.oversized`).
- **FR-006**: Invalid UTF-8, disallowed control characters, and bidirectional override or isolate characters in text or argument strings MUST be denied (`response.encoding`).
- **FR-007**: Injection markers in text, argument strings or structured-output strings MUST be denied (`response.injection`). The marker list is fixed, case-insensitive and documented.
- **FR-008**: Denials MUST be non-retryable failures of kind MalformedResponse that keep the reported usage, model and request id, and whose message never contains model text.
- **FR-009**: Limits MUST have documented defaults and be overridable per chain (for tests and special roles), never disabled entirely.

### Non-Functional Requirements

- **NFR-001**: The isolation contract is Qt-free and I/O-free (core).
- **NFR-002**: Clean responses are returned byte-identical. Existing provider suites stay green.

### Key Entities

- **Isolation limits**: maxTextBytes (default 256 KiB), maxToolCalls (16), maxToolInputBytes (64 KiB), maxDepth (32), maxStringBytes (32 KiB), maxArrayItems (4096), maxObjectMembers (512).
- **Isolation verdict**: none (clean) or a failure with one of the codes above.

### Non-goals

- Model-based injection classifiers (an extra model call is out of scope; S441 notes them as optional).
- Executing tools. Tool execution stays in the MG-174 tool loop and the MCP capability grants.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 100% of the adversarial fixtures (injection, unexpected tool, malformed JSON, oversized, encoding) are denied, and 0 reach the caller's content.
- **SC-002**: 100% of the clean fixtures (ordinary musical text, valid tool calls, fenced JSON, Unicode chord names) pass unchanged.
- **SC-003**: Every bound is tested at the limit (passes) and one step beyond (denied).
- **SC-004**: Denied responses through a chain still report usage in 100% of cases where the provider reported it.

## Assumptions

- Marker phrases are a deterministic, conservative screen, a layer behind least privilege (offered-tools allowlist, locks, user approval). They are not a complete defence (S439, S441).
- Production paths that consume tool calls (MCP, future task DAG) receive only isolated responses through the factory.
