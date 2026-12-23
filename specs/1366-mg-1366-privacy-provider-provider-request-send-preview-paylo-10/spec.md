# Feature Specification: Empty and cut-off replies are provider failures (MG-1366, CAP-0080)

**Feature Branch**: `feat/spec-ahead-7`
**Created**: 2026-12-22
**Status**: Draft
**Input**: Ledger MG-1366 "Privacy/provider: provider request (send preview, payload, egress), system: measure". AC-1: an empty success reply gets its own failure type (fail mode: empty reply treated as success). AC-2: no reference bytes or 16-note runs in requests or results (fail mode: a 16-note reference run not flagged). AC-3: empty or truncated success replies are classified as provider failures. Tests `backlog.cap_0080.ac01..ac03`.

## What already exists on main

- **AC-2 is implemented**: the reference guard (MG-2153, passed) scans requests, snapshots and tool results for listed reference material, using 64-byte windows and runs of 16 consecutive notes. The tests are `backlog.cap_0521.ac01_q9_rule_initial_state_and_injection` and `.ac02_run_guard_empty_state_no_reference` (tests/analysis/CMakeLists.txt:262-270, `reference_guard_check`). This feature adds no new scope there. It registers the AC-2 test name against the same check.
- A reply that stopped at the output limit before any answer becomes a typed failure, `response.truncated` (MG-178). A context-window stop becomes `context.exhausted` (MG-177). Both apply on every provider path (the Claude, batch and compatible adapters).
- A reply that ends normally with no text and no tool calls is still accepted as a success. Only the factory and the contextual actions later turn it into `factory.empty_reply` or `ctx.empty_reply`.
- A reply that stopped at the output limit after some text is accepted as a success, and the text is cut off.

## Clarifications

### Session 2026-12-22

- Q: Where is the partial text of a cut-off reply kept? → A: in a separate field of the reply (the cut-off text), never in the answer text; records that show replies show it labelled as cut off.
- Q: Which failure kinds do the two codes use? → A: `response.empty` uses MalformedResponse; `response.truncated` keeps LimitExceeded with the exchange marked as taken place (as today), so the budget charges both.
- Q: May any caller still accept a cut-off reply as an answer? → A: no; a caller that wants more text raises the output limit and asks again, as the failure message says.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - An empty answer is a failure the person can see (Priority: P1)

A provider returns "success" with no text and no tool call. The studio reports it as a provider failure with its own code, `response.empty`. It is never shown or used as an answer. The usage it reported is still charged.

**Independent Test**: scripted provider replies (end_turn with "", end_turn with whitespace only, and end_turn with one tool call) pass through the one response normaliser. The first two become `response.empty`; the third stays a success.

**Acceptance Scenarios**:

1. **Given** an end-turn reply with no text and no tool call, **When** it is normalised, **Then** it is a failure with code `response.empty`, and its usage is kept.
2. **Given** a reply with only white space, **When** normalised, **Then** the result is the same.
3. **Given** a reply with a tool call and no text, **When** normalised, **Then** it stays a success.

---

### User Story 2 - A cut-off answer is a failure, not a half answer (Priority: P1)

A provider stops at the output limit after writing part of an answer. The studio reports it as `response.truncated`, says how many output tokens were used, and does not treat the partial text as the answer. The partial text is kept for the person to read in the record.

**Independent Test**: a scripted reply with stop max_tokens and the text `{"notes": [` becomes a failure `response.truncated`. Its usage is kept, and the partial text is available as the failure's kept text, not as `text`.

**Acceptance Scenarios**:

1. **Given** a max-tokens stop with partial text and no tool call, **When** normalised, **Then** it is `response.truncated`.
2. **Given** a max-tokens stop with tool calls, **When** normalised, **Then** it is unchanged here; the tool loop's own rule (MG-1954 `tool.arguments_truncated`) applies.
3. **Given** a recorded reply replayed from a journal or a stored run, **When** it is read back, **Then** it is not normalised again, so stored runs replay unchanged.

---

### User Story 3 - Reference material is caught in requests and results (Priority: P2, existing)

This story is already on main (MG-2153). It is listed so the AC-2 test name has a home.

**Acceptance Scenarios**:

1. **Given** a request holding a 16-note run of a listed reference, **When** the injection scan runs, **Then** the run is flagged (existing).

### Edge Cases

- A reply with stop "refusal" and no text stays a refusal (its own failure kind). It is not `response.empty`.
- A streaming reply that ends with no text: the same rule, applied to the accumulated result.
- Callers that already map empty replies (factory, contextual actions) now get the failure earlier. Their own codes stay for the cases they still detect, such as a reply with no role results.
- Usage not reported: the failure says so (MG-1293 wording).
- Features that use a cut-off reply on purpose keep their behaviour and codes: the plan continuation (MG-1128) still continues once from the cut-off text, and the long plan outline still reports its own truncation reason.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: A success reply with stop end_turn or stop_sequence (or no stop reason), no non-blank text and no tool call MUST become a provider failure with code `response.empty`, keeping its usage.
- **FR-002**: A success reply with stop max_tokens, non-blank text and no tool call MUST become a provider failure with code `response.truncated`. The partial text is kept apart from the answer.
- **FR-003**: Both rules MUST apply in the one response normaliser that every provider path already calls. Replayed, recorded replies MUST NOT be normalised again.
- **FR-004**: AC-2 MUST be covered by the existing reference guard. The ledger test name points at it.
- **FR-005**: Features that continue or report a cut-off reply (MG-1128 plan continuation, the long plan outline) MUST keep their behaviour and stop codes, reading the kept cut-off text.
- **FR-006**: Tests use scripted replies only, and they never count as real models.

### Key Entities

- **Provider failure** (existing): gains the code `response.empty`. `response.truncated` now also covers partial text.

## Success Criteria *(mandatory)*

- **SC-001**: 0 empty or white-space-only success replies are accepted as answers, across the planted cases (3 of 3 classified correctly).
- **SC-002**: 0 partial max-tokens replies are accepted as answers, and every one keeps its usage.
- **SC-003**: The planted 16-note run is flagged (existing check, 1 of 1).

## Assumptions

- "Its own failure type" means its own stable code (`response.empty`). The failure kind is MalformedResponse, so no new kind is needed in the key-ring and failover switches.
- About 1.5 hours. No metric rows. No GUI part.
