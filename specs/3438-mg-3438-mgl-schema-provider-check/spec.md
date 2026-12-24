# Feature Specification: MGL schema checked by the provider schema checker (MG-3438)

**Feature Branch**: `feat/g-critique-5`

**Created**: 2026-12-21

**Status**: Draft

**Input**: Ledger MG-3438 (research ask RP-336, started under owner decision 323). Scope: src/ai/provider/structured.cpp
checkProviderSchema; docs/mgl/mgl-1.schema.json. AC-1: a core test calls checkProviderSchema on docs/mgl/mgl-1.schema.json
and asserts the result. AC-2: if the schema is refused, the schema or the checker is fixed so the shipped schema is
accepted, with a planted unsupported keyword still refused.

## Clarifications

### Session 2026-12-21

Answered by the agent with the recommended option under the owner's standing rule for routine, reversible choices.

- Q: The shipped schema is refused; may the checker be loosened so it passes? → A: No. checkProviderSchema states the provider's documented subset for constrained decoding; accepting minimum, maximum, minLength, maxLength or oneOf, or more than 24 optional parameters, would make it claim what the provider refuses. The checker stays as it is.
- Q: May the schema be changed so it passes? → A: Not in this feature. Passing needs every range and length bound removed (MGL's own validation and `mgl schema` drift goldens use them), the three oneOf unions rewritten and about 90 optional fields cut to 24 or made required, which changes what MGL accepts. That is a change of a public contract that needs an owner or research decision (for example a separate provider projection of the schema); it is reported, not faked.
- Q: What does the test assert then? → A: The real result: refused, with the problem count of each category pinned, so any change to the schema or the checker shows up; plus a small accepted schema, and the same schema with one planted unsupported keyword refused.

### Session 2026-12-23

Independent reader's repair (reader acc0, 2026-12-23), recorded as the answer of this autonomous run.

- Q: Who reads this feature's result? → A: Audience: engineers and research; no end-user behaviour changes.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Know whether the MGL schema can be sent for constrained decoding (Priority: P1)

Audience: engineers and research; no end-user behaviour changes.

An engineer or researcher wants to know, from a test, whether the shipped MGL schema passes the provider schema checker,
and why not.

**Why this priority**: It is AC-1 and the honest half of AC-2.

**Independent Test**: core test on docs/mgl/mgl-1.schema.json: refused; the tally of problems by category equals the
pinned tally; a planted unsupported keyword in an accepted schema is refused.

**Acceptance Scenarios**:

1. **Given** the shipped schema, **When** the test checks it, **Then** the result is asserted (refused) and each problem category's count equals the pinned count.
2. **Given** a small schema inside the subset, **When** checked, **Then** it is accepted; **and** with one planted `minimum` (or `oneOf`) it is refused naming that keyword.
3. **Given** the schema file is missing or not JSON, **When** the test runs, **Then** it fails with a clear message.

### Edge Cases

- A schema edit that removes a refused keyword changes the tally: the test fails until the pin is updated with the edit.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: A core test MUST run checkProviderSchema on docs/mgl/mgl-1.schema.json and assert ok and the problems.
- **FR-002**: The test MUST pin the count of problems per category (unsupported keyword by name, additionalProperties, optional-parameter limit, union limit, other).
- **FR-003**: The test MUST show a planted unsupported keyword refused in a schema that is otherwise accepted.
- **FR-004**: Neither the checker nor the schema changes in this feature; AC-2's fix is reported as needing an owner or research decision.

### Key Entities

- **Tally**: problem category -> count.

## Success Criteria *(mandatory)*

- **SC-001**: The test asserts the shipped schema's result and its full tally (100% of problems counted in a category).
- **SC-002**: 2 planted unsupported keywords are each refused.
- **SC-003**: No MGL file, golden or schema byte changes (0 goldens changed).

## Assumptions

- The checker reflects the provider's documented subset (structured.h comment); research rule RP-723 item 5 already notes the MGL schema is refused.
