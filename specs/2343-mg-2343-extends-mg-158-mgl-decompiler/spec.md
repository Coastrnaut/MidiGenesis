# Feature Specification: A plan made from a finished song says that its engines are not run again (MG-2343)

**Feature Branch**: `feat/small-4-0102` (ledger id MG-2343; the behaviour was already on main, this feature adds the missing test)

**Created**: 2027-01-02

**Status**: Draft, for an independent reader

**Input**: MG-2343, AC-1: "Projection, loss warnings and note counts are tested. Recovering original engine needs provenance; source offers an explicit documentation alternative. (residual after MG-158)"

## User Scenarios & Testing *(mandatory)*

### User Story 1 - The person knows what the plan can't bring back (Priority: P1)

Someone turns a finished song back into a plan. The notes come back exactly, but the engines that once made them do not run
again. The reference says so, and so does the answer of the program.

**Why this priority**: it is what is left of the request; the rest was delivered by MG-158 and MG-1398.

**Independent Test**: write a small song with two engines back as a plan and compare notes, report and reference.

**Acceptance Scenarios**:

1. **Given** the language reference, **When** the reader looks up how a song becomes a plan, **Then** it says that recorded engine notes are kept, not re-run.
2. **Given** a song with two engines, **When** it is written back as a plan, **Then** the plan names no engine and the report says that two engines are not run again.
3. **Given** that plan, **When** it is compiled, **Then** the song has the same number of notes and the same notes.

### Edge Cases

- A project that still holds its first plan gives that plan back with its engines (MG-1398, its own test).

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The reference MUST say that recorded engine notes are kept and not run again.
- **FR-002**: A plan made from the notes alone MUST NOT name an engine, and the report MUST count the engines that are lost.
- **FR-003**: The plan MUST give back the same number of notes and the same notes.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: Two engines in the song, none in the plan, "2" in the report.
- **SC-002**: The reference with the opposite statement is refused, and one changed note is seen.

## Assumptions

- "Explicit documentation alternative" means: where the engine can't be recovered, the reference says so. This is the chosen way.
- The ledger has a note that MG-1398 covers this id; this test adds the link between the reference and the behaviour.
