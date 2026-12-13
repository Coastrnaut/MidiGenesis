# Feature Specification: A plan declares a harmony before it uses it

**Feature Branch**: `feat/b1000-album-app`

**Created**: 2026-12-13

**Status**: Draft

**Input**: Research ruling §246, corrected by research on 2026-12-13: 86 of 114 failed direct plans name a harmony that the plan does not declare, often `main` or the name of the section. These plans came from the benchmark client; in 230 songs of the app's own path there was no such plan. So this feature is a precaution without a shown benefit: the plan prompt and the repair message say which names exist. The compiler never guesses.

## Clarifications

### Session 2026-12-13

Answered with documented, reversible defaults (no owner question needed).

- Q: How can the first request list names that do not exist yet? → A: It cannot. It states the rule: a name is declared before it is used, and no name exists by itself. The repair lists the names that the rejected plan declares.
- Q: Where does the rule stand in the first request? → A: In the person's turn, before its last line. The system prompt is pinned byte by byte and compared between studies, so it stays as it is.
- Q: Which requests change? → A: Those of the app. The registered study client already states that it keeps its old rules, and its requests stay as they were. The historical prompt version 1 also stays.
- Q: Does the program put in a missing name? → A: No. An undeclared name stays an error; only its explanation is longer.
- Q: What if there are many names? → A: The list has at most 150 characters and then says "and N more".
- Q: In what order are the names listed? → A: As they stand in the plan.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - The repair says which names exist (Priority: P1)

A model answered with a plan whose sections use a harmony that the plan never declares; the app asks it once to correct the plan.

**Why this priority**: a repair turn can only help when the message names the choices. No song of the app has needed it so far.

**Independent Test**: a scripted model answers first with a plan that uses an undeclared harmony, then with the corrected plan.

**Acceptance Scenarios**:

1. **Given** a plan that declares `verse` and `chorus` and uses `main`, **When** it is checked, **Then** one repair request goes out that lists `verse, chorus` and says that a name is declared before it is used.
2. **Given** the corrected plan as the second answer, **When** it is checked, **Then** it is accepted.
3. **Given** a plan without any HARMONY that names one, **When** the repair is written, **Then** it says "none declared".

### User Story 2 - The first request states the rule (Priority: P1)

The musician asks for a song, and the app asks the model for its plan.

**Why this priority**: a plan that is right at first needs no repair and costs one request.

**Independent Test**: read the first request of the app.

**Acceptance Scenarios**:

1. **Given** a brief in the app, **When** the plan is asked for, **Then** the request says that each harmony name is declared before it is used and that `main` and section names do not exist by themselves.
2. **Given** the registered study client or prompt version 1, **When** the plan is asked for, **Then** the request is the same as before, byte for byte.

### Edge Cases

- A track that follows an undeclared harmony gets the same explanation as a section.
- A HARMONY without a name has the name `main`; then `main` is in the list.
- A misspelled name keeps its "did you mean" hint; it stands behind the list.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The first plan request of the app MUST state that a harmony name is declared before it is used, and that no name exists by itself.
- **FR-002**: For every undeclared harmony, the repair request MUST list the harmony names that the rejected plan declares, or say "none declared", and repeat the rule.
- **FR-003**: An undeclared harmony MUST stay an error; the program MUST NOT put another name in its place.
- **FR-004**: System prompts, requests of the registered client, requests of prompt version 1, diagnostics of the plan language and results of valid plans MUST stay byte-identical.

## Success Criteria *(mandatory)*

- **SC-001**: The planted plan leads to exactly one repair request that holds every declared name; the corrected plan is accepted with 2 requests in all.
- **SC-002**: 0 changed pins of prompts, model reference and valid plan fixtures.

## Assumptions

- Evidence: `core.prompt_kit_plan` (more cases) and `core.prompt_kit` (one more pin); written and compiled, not run. The run is deferred to the final test run.
- No request is sent to a real model here, and no benefit is claimed. Whether fewer plans fail can only be measured by research.
