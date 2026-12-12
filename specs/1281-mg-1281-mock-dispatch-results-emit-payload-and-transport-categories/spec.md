# Feature Specification: Mock dispatch results emit payload and transport categories

**Feature Branch**: `feat/mg-1273-1281-evidence-arms` (group branch; ledger MG-1281)

**Created**: 2026-12-12

**Status**: Draft

**Input**: User description: "Each mock-provider dispatch result emits payload_categories (derived from the serialised payload), declared_categories, transport_attempts and network_objects. Source group PG-58 (E15, chore C22). Nearest: MG-779, MG-948, MG-292."

## Background

The E15 network-isolation entry checks that a studio CLI run with a mock provider sends nothing beyond what it
declares and opens no network transport. Its analysis reads four values from each mock unit's result, but the studio
CLI never wrote them (chore C22 did not land), so every mock unit is reported "unobservable". This feature makes the
studio's provider dispatch write those values, derived from what the mock provider actually receives.

## Clarifications

### Session 2026-12-12

- Q: Should each payload entry carry the sent text, or only the category name? → A: The text, as sent to the in-process mock or replay provider: E15 looks for its canary inside undeclared entries. The result is written only to the local output (no credentials are ever in a request; FR-002).
- Q: Do offline results also carry transport_attempts and network_objects? → A: Yes, both 0 with the same source label; offline results carry no payload or declared categories, since nothing is dispatched (FR-005, US3).
- Q: Should the E15 analysis also refuse mock units without the counter keys? → A: Not in this feature: the recorded MG-948 cases have transport_attempts but no network_objects, so requiring it would turn their mock units unobservable; it follows once those recordings are re-captured from the studio (FR-006).
- Q: Are the captured E14 fixtures re-captured? → A: No: they are inputs of the E14 analysis and keep their bytes; the new keys are additive, and E15 gets its own captured fixture.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Mock dispatch reports what it carried (Priority: P1)

A researcher runs a studio command with a mock provider. The result states which categories of content the mock
received (with the text of each), which categories the command declared it would send, how many network transport
attempts were made and how many network objects were opened.

**Independent Test**: `core.r6_studio_mock_categories` (key presence on the real output of an in-process studio
`provider send` with a mock script) and `research.r6_e15` (E15-030: a mock unit without payload categories is
unobservable).

**Acceptance Scenarios**:

1. **Given** a recorded consent and open budget, **When** `studio provider send --provider mock:<script>` runs, **Then**
   the result carries `payload_categories` (system and user_text entries holding the system text and the prompt),
   `declared_categories` (system, user_text), `transport_attempts` 0 and `network_objects` 0.
2. **Given** the same send refused before dispatch (no consent, or no budget session), **When** it runs, **Then** the four
   keys are still present, with `payload_categories` empty because the mock received nothing.
3. **Given** a mock result without payload categories, **When** the E15 analysis reads it, **Then** the unit is
   reported `unobservable:payload_categories`, never counted with a default of [] (existing check E15-030, unchanged).

---

### User Story 2 - Categories come from the payload, not from the declaration (Priority: P1)

**Independent Test**: `core.r6_studio_mock_categories` dispatching planted requests.

**Acceptance Scenarios**:

1. **Given** a request that carries an assistant turn the caller did not declare (planted), **When** it is dispatched to
   a mock, **Then** `payload_categories` lists assistant_text and `undeclared_categories` reports it.
2. **Given** a caller that declares tool_results but sends none (planted), **When** it is dispatched, **Then**
   `absent_categories` reports tool_results.
3. **Given** any dispatch, **When** the result is compared with the declaration, **Then** `payload_categories` differs
   from `declared_categories` whenever the payload differs (it is never a copy).

---

### User Story 3 - Offline stays isolated from mock state (Priority: P2)

**Independent Test**: `core.r6_studio_mock_categories`.

**Acceptance Scenarios**:

1. **Given** a project in which a mock send recorded consent and spent one budget attempt, **When** an offline send runs
   in the same project, **Then** its result has no consent scope, no attempt, `provider_calls` 0, `transport_attempts` 0
   and `network_objects` 0, and the budget attempt count is unchanged.

### Edge Cases

- A system text or user turn that is empty adds no category entry.
- Tool definitions, tool calls, tool results and an output schema are their own categories.
- Replay providers are in-process too and carry the same keys.
- A dry run (`--dry-run`) sends nothing: payload_categories empty.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Every dispatch result of a mock or replay provider MUST carry `payload_categories`, `declared_categories`,
  `transport_attempts`, `network_objects`, `undeclared_categories` and `absent_categories`, on success and on refusal.
- **FR-002**: `payload_categories` MUST be derived from the request object the provider receives at its send call, as a
  list of {category, text} in request order, with categories `system`, `user_text`, `assistant_text`, `tool_calls`,
  `tool_results`, `tool_definitions` and `output_schema`; it is empty when nothing was sent.
- **FR-003**: `declared_categories` MUST be given by the calling command (`provider send`: system, user_text; the song
  flow: system, user_text, assistant_text).
- **FR-004**: `undeclared_categories` MUST list payload categories not declared; `absent_categories` MUST list declared
  categories not in the payload, but only when a payload was sent.
- **FR-005**: `transport_attempts` and `network_objects` MUST be 0 with a `transport_source` label stating the studio CLI
  has no network code and mock and replay providers run in-process; offline results carry the same two values.
- **FR-006**: The E15 analysis keeps reporting a mock unit `unobservable:payload_categories` or
  `unobservable:declared_categories` when either is absent (unchanged). Requiring the two counter keys there as well is
  out of scope: the recorded E15 cases (MG-948) predate `network_objects`, so it needs those recordings re-captured
  first (follow-up).
- **FR-007**: Offline dispatch MUST NOT read or write consent or budget state, whatever a mock dispatch did before.

### Key Entities

- **Payload category entry**: {category, text}.
- **Dispatch result (mg.studio.provider_run)**: gains the six keys of FR-001 and `transport_source`.

## Success Criteria *(mandatory)*

- **SC-001**: 100% of mock and replay results in the tests carry the four keys.
- **SC-002**: Each planted undeclared and absent category is reported (2 of 2).
- **SC-003**: `research.r6_e15` stays green with E15-030 (absent categories are unobservable).

## Assumptions

- The studio CLI has no network code (offline default; providers are mock and replay only), so 0 transport attempts is
  a stated fact of the build, labelled with its source; a process-level probe stays E15's job.
- No real provider is contacted; all tests use in-process mock scripts and planted requests.
