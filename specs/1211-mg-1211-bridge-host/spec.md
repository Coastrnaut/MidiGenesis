# Feature Specification: Tool bridge host (MG-1211)

**Feature Branch**: `feat/mg-1210-1214-cli-bridge` (spec folder `specs/1211-mg-1211-bridge-host`)

**Created**: 2026-12-11

**Status**: Draft

**Input**: User description: "MG-1211 bridge-host. The parent run's side of the tool bridge: serves forwarded tool calls
with the same handlers, locks and limits as the API tool loop. Ledger MG-1211; gap analysis feature B2."

## Clarifications

### Session 2026-12-11

Autonomous run (CLAUDE.md "Work autonomously"): recommended defaults, recorded as reversible lead decisions.

- Q: Should the host share code with the API tool loop, or reimplement the per-call rules and prove them equal? → A:
  Reimplement in the host with the same helper functions (schema validation, clipping) and prove equality with a
  side-by-side test; the API loop's code stays byte for byte unchanged (no risk to recorded API cells) (FR-002..FR-004).
- Q: Does the whole-loop call cap count saved (journal-replayed) results? → A: Yes, every call that reaches the host counts
  toward the cap, as every tool_use counts toward the API loop's per-turn limit (FR-005).
- Q: What does the host do with a schema-invalid input when the invalid-input limit is passed: answer the call first or
  stop at once? → A: Stop at once with `tool.invalid_input` and answer that call `bridge.stopped`, as the API loop returns
  without sending a further result (FR-002, FR-007).

## User Scenarios & Testing *(mandatory)*

Users: the experiment lanes running CLI cells and the research session comparing CLI cells with API cells. The host is
what makes a tool call from a CLI cell behave exactly like the same call from an API cell.

### User Story 1 - Forwarded calls behave exactly like in-process calls (Priority: P1)

Each call that arrives from the bridge runs the cell's own tool handler with the same checks as the API tool loop: the
input is validated against the tool's schema, the handler runs on the cell's snapshot, the result is clipped or refused
by the same bound, and the same event is logged.

**Why this priority**: if a forwarded call could do something an API call cannot (or the reverse), CLI cells would not
be the same experiment.

**Independent Test**: one scripted series of calls runs through the host and, as tool_use turns, through the API tool
loop with a scripted provider; tool results and event logs are compared.

**Acceptance Scenarios**:

1. **Given** a scripted series of valid calls, **When** it runs through the host and through the API tool loop, **Then**
   each tool result (text and error flag) and each logged event (tool, executed, error flag, note) is identical.
2. **Given** a call on a locked track, **When** it is forwarded, **Then** the handler refuses it exactly as in process
   and the model receives the same error result.

---

### User Story 2 - Invalid inputs and limits match the API loop (Priority: P1)

A call whose input does not match the schema is answered as an error with the same message and counted; after the same
number of invalid inputs the loop stops. A result over the bound is clipped or refused as in the API loop. The total
number of calls is capped.

**Why this priority**: the limits are part of the experiment's settings; they must mean the same on both backends.

**Independent Test**: scripted invalid inputs and oversized results through host and loop; counts, messages and stop
points are compared.

**Acceptance Scenarios**:

1. **Given** an input that fails the schema, **When** it is forwarded, **Then** the answer is an error with the same text
   as the API loop and the invalid-input count rises by one.
2. **Given** more invalid inputs than allowed, **When** the limit is passed, **Then** the host stops with the same failure
   code (`tool.invalid_input`) and refuses every later call with `bridge.stopped`.
3. **Given** more calls than the loop cap allows, **When** the next call arrives, **Then** the host stops with
   `tool.too_many_calls` and runs no handler.

---

### User Story 3 - Unknown tools stop the loop; durable runs are journaled (Priority: P2)

A refusal notice from the bridge (the model called an unlisted tool) stops the loop with `tool.unknown`, as the API loop
does. When the run has a journal (MG-494), each call is recorded before and after the handler runs, and a saved result is
reused instead of running the handler.

**Why this priority**: the no-unknown-tools rule and durability are existing guarantees of the API loop.

**Independent Test**: a refusal notice and a journal stub that records hooks and offers one saved result.

**Acceptance Scenarios**:

1. **Given** a refusal notice, **When** the host receives it, **Then** it logs "unknown tool refused", stops with
   `tool.unknown` and refuses every later call.
2. **Given** a journal, **When** a call runs, **Then** beforeTool and afterTool are called in order; a saved result is
   returned without running the handler and logged "ok (saved)"; a journal refusal stops the host with its failure.

### Edge Cases

- A call that arrives after the host stopped: answered `ok:false`, code `bridge.stopped`, no handler runs.
- A malformed pipe message (not JSON, unknown op, missing name): answered `ok:false`, code `bridge.protocol`; not counted
  as an invalid tool input.
- Two bridges connecting: only the first connection is served; any other is closed at once.
- A handler that throws: not expected (handlers never throw by contract); treated as an error result "tool failed".

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The host MUST answer `list` with the cell's tool definitions in order, in the form the pipe protocol
  defines (contract in specs/1210-mg-1210-bridge-mcp-server/contracts/pipe-protocol.md).
- **FR-002**: For each `call`, the host MUST validate the input against the tool's schema with the same rule and message
  text as the API tool loop, answer an invalid input as an error result, count it, and stop with `tool.invalid_input`
  once the count passes the loop's invalid-input limit.
- **FR-003**: For each valid call, the host MUST run the same handler the API loop would run and apply the same result
  rule: clipping to the loop's result length, or, when a byte bound is set, refusing with `gen.result_too_large`.
- **FR-004**: The host MUST log one event per call with the same fields and notes as the API loop (iteration, loop id,
  call id, tool, executed, error flag, note).
- **FR-005**: The host MUST cap the calls of one loop at (provider-call limit × per-turn call limit), stop with
  `tool.too_many_calls` when passed, and record that this cap replaces the per-turn limit on the CLI backend.
- **FR-006**: A refusal notice MUST stop the host with `tool.unknown` and log "unknown tool refused".
- **FR-007**: After any stop, every later call MUST be answered `bridge.stopped` without running a handler.
- **FR-008**: With a journal, the host MUST call the same hooks as the API loop around each call (saved result, before,
  after) and stop with a hook's failure.
- **FR-009**: The host MUST serve exactly one bridge connection over a local pipe whose name it chooses (unique per loop)
  and MUST never open a network connection.

### Key Entities

- **Host limits**: provider-call limit, per-turn call limit, invalid-input limit, result length, result byte bound,
  loop id, journal; taken from the same loop options the API loop uses.
- **Host record**: event log, calls executed, saved results reused, invalid inputs, stopped flag and failure.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: For the scripted call series, 100% of tool results and events from the host equal the API loop's (0
  differences).
- **SC-002**: Invalid-input counts and stop points match the API loop in 100% of the scripted cases.
- **SC-003**: After a stop, 0 handlers run.
- **SC-004**: A locked-track call gives the identical refusal through the host and in process.

## Assumptions

- Owner ruling on the CLI defaults (relayed by the PM about 17:40 EST on 2026-12-11, verbatim "yea approved as
  recommended"): CLI only in lanes started with `--backend cli` (Q2); CLI cells a separate arm, never pooled (Q5); Claude
  Code credentials never touched (Q6; the host reads no file); isolation flags recorded per cell (Q8, by MG-1212 and
  group C). The cap replacing the per-turn limit is recorded on every CLI cell as a divergence.
- The iteration number given to the journal and events is 1 for every call of a CLI loop until the runner (MG-1212)
  knows turn boundaries from the stream; the call id (`mcp-<n>`) keeps each call unique.
- Locks, snapshots and staged proposals live in the handlers (MG-611 role tools); the host adds no lock logic of its own.
