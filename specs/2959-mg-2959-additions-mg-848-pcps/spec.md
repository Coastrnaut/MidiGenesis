# Feature Specification: The Qt-free core is guarded at configure time too (MG-2959)

**Feature Branch**: `feat/done-main-0102` (ledger id MG-2959; written after the fact: the test was already on main)

**Created**: 2027-01-02

**Status**: Draft, for an independent reader

**Input**: MG-2959, an addition to passed MG-848: "Require both configure link closure refusal and include guar[d]". AC-1: "Core include guard self-test exists; complete configure-time transitive-link proof requires separate fixture."

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A hidden Qt or network link stops the configure step (Priority: P1)

A maintainer links a helper library into the core, and that library pulls in Qt three steps further on. No core source
names Qt, so the include check stays green. The configure step must refuse the link and show the chain.

**Why this priority**: it is the gap that the request names.

**Independent Test**: configure the separate fixture project once per case.

**Acceptance Scenarios**:

1. **Given** the fixture with no Qt and no network link, **When** it is configured, **Then** it succeeds and says so.
2. **Given** a Qt library reached directly, through two libraries, through an imported library, inside a conditional
   expression or as a library file, **When** it is configured, **Then** it fails and prints the whole chain.
3. **Given** a network library reached in one of three ways, **When** it is configured, **Then** it fails the same way.

### User Story 2 - A Qt or network header in a core file is refused (Priority: P2)

**Why this priority**: the other half of "both"; it existed before and is only confirmed here.

**Independent Test**: run the include check and its self-test.

**Acceptance Scenarios**:

1. **Given** a copy of the core with one forbidden header put in, **When** the include check runs, **Then** it refuses it.

### Edge Cases

- A refused case must fail with the expected chain in the message; any other failure counts as a failed test.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The configure step MUST refuse a core that reaches Qt or a network library through any number of links.
- **FR-002**: The refusal MUST name the chain from the core to the forbidden library.
- **FR-003**: A fixture separate from the product MUST prove one clean case and every forbidden way.
- **FR-004**: The include check and its self-test MUST stay in the gate beside it.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 1 clean case accepted and 8 of 8 forbidden cases refused with their chain.
- **SC-002**: The link guard test, the include check and the include check's self-test each pass in the gate's log.

## Assumptions

- The include check belongs to MG-848 (recorded as passed). The configure guard came with build decision B6 and has no id
  of its own. Nothing changes in the product or the tests here.
- "Complete" means every way of linking that the guard reads, as listed in story 1; a library loaded while the program runs
  is not a link and is outside this feature.
