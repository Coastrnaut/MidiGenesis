# Feature Specification: MG-2709 MGL grammar as an optional plan prompt reference

**Feature Branch**: `feat/r7-g046-mgl` (spec directory `2709-mg-2709-plan-prompt-mgl-grammar`)

**Created**: 2026-12-21

**Status**: Draft

**Input**: User description: "MG-2709: rule-8 addition to the passed MG-751: the plan system prompt can include the MGL grammar as an optional reference."

## Clarifications

### Session 2026-12-21

Autonomous run: documented reversible defaults under the owner's standing instruction.

- Q: Does a plan written from a song spec (the plan.from_spec prompts) also get the grammar? → A: No; only the plan and repair requests of the plan prompt versions 2 to 7 (FR-002); the song spec path is out of scope.
- Q: Does the grammar change the request's token budget? → A: No; max tokens are unchanged, because the grammar is input text, not reply text (FR-004 covers only the off case).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Send the planning model the grammar when asked (Priority: P1)

A person or an experiment lane that asks a model to write an MGL plan can choose to send the MGL grammar with the plan instructions, so the model can check its statement forms against the same grammar `midigenesis mgl grammar` prints. Without the choice nothing that is sent changes.

**Why this priority**: AC-1 of MG-2709.

**Independent Test**: `ai.mg2709_plan_grammar` builds plan and repair requests with and without the option.

**Acceptance Scenarios**:

1. **Given** the option is on and a plan prompt version of 2 or later, **When** a plan request or a repair request is built, **Then** its system text is the system text without the option followed by a blank line, the plan.grammar v1 header and the grammar text exactly as `midigenesis mgl grammar` prints it.
2. **Given** the option is off (the default), **When** any request is built, **Then** its bytes and digest equal those of the same request before this feature.
3. **Given** the historical version 1, **When** the option is on, **Then** the request is unchanged (version 1 never changes).

### Edge Cases

- The option together with the lessons block: both blocks are added, lessons first, grammar last.
- The grammar text grows when the grammar changes: the block always carries the current grammar; the header pin covers only the header.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The plan prompt options MUST offer a grammar choice, off by default.
- **FR-002**: With the choice on and version 2 or later, plan and repair requests MUST end their system text with "\n\n", the catalogue block plan.grammar v1 and the grammar text that `midigenesis mgl grammar` prints, byte for byte.
- **FR-003**: The plan.grammar v1 header MUST say the grammar is a reference for statement forms and adds no rule; it gets its own catalogue pin.
- **FR-004**: With the choice off, or with version 1, requests MUST keep their bytes and digests; every existing catalogue pin MUST stay unchanged.
- **FR-005**: Offline; building a request sends nothing.
- **FR-006**: The option MUST NOT change the request's maximum reply tokens or its user turns; the plan.from_spec prompts are not affected.

### Key Entities

- **plan.grammar v1**: a catalogue block, the header sentence; the grammar text follows it in the request.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: For each of versions 2 to 7, 2 of 2 request kinds (plan, repair) with the choice on end with the exact block and grammar text.
- **SC-002**: The same requests with the choice off, and version 1 with it on, have unchanged digests.
- **SC-003**: All existing catalogue pins pass unchanged; the new pin passes.
- **SC-004**: A planted fault (the choice ignored) fails the test.

## Assumptions

- The choice is an option of the planning library used by the studio, experiments and tests; a CLI switch for it is a later change (no person-facing option is promised here).
- The grammar text is the EBNF form; the JSON form is not sent.
