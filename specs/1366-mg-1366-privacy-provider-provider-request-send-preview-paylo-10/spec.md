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
- Q: Which failure kinds do the two codes use? → A: `response.empty` counts as a malformed reply; `response.truncated` counts as a limit that was reached, with the exchange marked as taken place (as today), so the budget charges both.
- Q: May any caller still accept a cut-off reply as an answer? → A: no; a caller that wants more text raises the output limit and asks again, as the failure message says.

### Session 2026-12-31

Main has changed since 2026-12-22. Every caller now judges a cut-off reply by its stop reason: the structured questions
(`structured.truncated`), the tool loop (`tool.truncated`), the roles, the AI verbs (`route.api.reply_cut_off`), the batch run,
the plan (one continuation, `provider.max_tokens`). A test of MG-178 states that a cut-off reply with text keeps its text.

- Q: Is a cut-off reply with text still turned into a failure in the one normaliser? → A: No. That would change six callers and
  the paid continuation of a plan, and no caller uses such a reply as an answer today. FR-002 states what holds and a test
  guards it. (Decision of the engineering agent, reversible.)
- Q: Is every reply without a word a failure? → A: Not when the request offered tools. A model may end its turn without a word
  after its tool calls did the work; the tool loop and its caller judge that, as today.
- Q: Which words does the person read? → A: The same as the editors use for it (MG-2871 calls it `no_answer`): "the model sent
  no answer", followed by what to do.
- Q: What does it cost when no usage is reported? → A: The worst case, booked as for any answer.
- Q: Is it asked for again? → A: No. Until now a structured question and a plan sent a second request after an empty reply.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - An empty answer is a failure the person can see (Priority: P1)

A provider returns "success" with no text and no tool call. The studio reports it as a provider failure with its own code, `response.empty`. It is never shown or used as an answer. The usage it reported is still charged.

**Independent Test**: scripted provider replies (end_turn with "", end_turn with whitespace only, and end_turn with one tool call) pass through the one response normaliser. The first two become `response.empty`; the third stays a success.

**Acceptance Scenarios**:

1. **Given** an end-turn reply with no text and no tool call, **When** it is normalised, **Then** it is a failure with code `response.empty`, and its usage is kept.
2. **Given** a reply with only white space, **When** normalised, **Then** the result is the same.
3. **Given** a reply with a tool call and no text, **When** normalised, **Then** it stays a success.
4. **Given** an empty reply without a reported usage, **When** the failure is recorded, **Then** the worst case is booked and no second request is sent.
5. **Given** an empty reply, **When** the person reads the failure, **Then** it says "the model sent no answer" and what to do.

---

### User Story 2 - A cut-off answer is a failure, not a half answer (Priority: P1)

A provider stops at the output limit after writing part of an answer. No caller treats the partial text as the answer, also when it happens to parse. The person can read the part that came.

**Independent Test**: a scripted reply with stop max_tokens and a text that parses is refused by the structured question and by the tool loop after one request, and is classed as truncated.

**Acceptance Scenarios**:

1. **Given** a max-tokens stop with text that is valid JSON, **When** a structured question or a tool loop reads it, **Then** it fails with its code for a cut-off reply and nothing is sent again.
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

- **FR-001**: A success reply to a request without tools, with stop end_turn or stop_sequence (or no stop reason), no non-blank text and no tool call MUST become a provider failure with code `response.empty`, keeping its usage. Nothing MUST be sent again for it, and without a reported usage the worst case MUST be booked.
- **FR-002**: No caller MUST use a reply with stop max_tokens as a whole answer. Without any text it is `response.truncated` (MG-178); with text each caller fails with its own code or, for a plan, continues once (MG-1128).
- **FR-003**: The rule for empty replies MUST apply in the one response normaliser that every provider path already calls. Replayed, recorded replies MUST NOT be normalised again.
- **FR-004**: AC-2 MUST be covered by the existing reference guard. The ledger test name points at it.
- **FR-005**: Features that continue or report a cut-off reply (MG-1128 plan continuation, the long plan outline) MUST keep their behaviour and stop codes.
- **FR-007**: The person MUST read "the model sent no answer" and what to do; the editors keep their words for it (`ctx.empty_reply`).
- **FR-006**: Tests use scripted replies only, and they never count as real models.

### Key Entities

- **Provider failure** (existing): gains the code `response.empty`.

## Success Criteria *(mandatory)*

- **SC-001**: 0 empty or white-space-only success replies are accepted as answers, across the planted cases (3 of 3 classified correctly).
- **SC-002**: 0 partial max-tokens replies are accepted as answers by the structured question, the tool loop and the attempt classes.
- **SC-003**: The planted 16-note run is flagged (existing check, 1 of 1).

## Assumptions

- "Its own failure type" means its own stable code (`response.empty`). The failure counts as a malformed reply, so no new kind is needed for changing the key or the provider.
- About 1.5 hours. No metric rows. No GUI part.
