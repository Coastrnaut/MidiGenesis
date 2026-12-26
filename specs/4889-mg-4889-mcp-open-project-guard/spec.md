# Feature Specification: One plan is the same music through every door

**Feature Branch**: `feat/mg-4887-4889-mcp-true-music` (ledger id MG-4889)

**Created**: 2026-12-25

**Status**: Draft

**Input**: MG-4889: opening a plan file over MCP leaves the pad and bass guard off, while `mgl compile`, `midigenesis_ws import` and
`workspace.create_song` have it on. Turn it on and name what it repaired. One plan, one note hash through all four doors.
Evidence: SWEEP-AE, finding AE-2.

## Background (facts at c4f3744e99)

- The pad and bass guard (MG-1544) repairs a pad or bass line that stays on one pitch or one held note. It is on for every new song.
- `workspace.open_project` makes the music of a plan file without it. For a plan with such a line the assistant hears, judges and
  edits other notes than the person has, and the answer does not say so.
- A plan without such a line is the same music through all doors.

## Clarifications

### Session 2026-12-25

Autonomous run: each answer is a documented, reversible default, not an owner approval.

- Q: Can the assistant open a plan file with the guard off? → A: No new choice. A plan file holds no setting for it, and a new song has it on.
- Q: When are repairs named? → A: Whenever the opened plan has any, in the form that `generator.apply` uses. Without repairs the answer has no
  new field.
- Q: Is a project whose notes change through this a changed song? → A: No. Opening stores nothing and the file is only read; stored songs are
  not compiled again.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - The assistant works on the music that the person has (Priority: P1)

A person compiles a plan with a bass that stays on one pitch; the program repairs the line. Their assistant opens the same plan over
MCP and gets the same repaired notes, with a list of what was repaired.

**Why this priority**: otherwise the assistant's advice and edits are about music that the person never hears.

**Independent Test**: send one plan through the four doors and compare the notes.

**Acceptance Scenarios**:

1. **Given** a plan with a bass line that stays on one pitch, **When** it goes through `mgl compile`, `midigenesis_ws import`,
   `workspace.create_song` and `workspace.open_project`, **Then** all four give the same notes.
2. **Given** the same plan, **When** it is opened over MCP, **Then** the answer names each repaired line with track, section, bars and reasons.
3. **Given** a plan without such a line, **When** it is opened over MCP, **Then** the notes, the revision and the fields of the answer are as before.

### Edge Cases

- A line that cannot be repaired (a range of one pitch): the plan opens, and the answer names what is left.
- Notes written out in the plan: they are never repaired, as at the other doors.
- The plan is opened again unchanged: the same answer, repairs included.
- The file changed and is opened again (MG-4887): the repairs named are those of the new state.
- A draft made from the project and changed by regenerating keeps the guard on.
- The person turned the guard off at another door (`--no-guard-pad-bass`): the MCP music has the repair, and the answer names it.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Opening a plan file over MCP MUST use the pad and bass guard as a new song does.
- **FR-002**: One plan MUST give the same notes through `mgl compile`, `midigenesis_ws import`, `workspace.create_song` and
  `workspace.open_project`, each without a switch and with the same seed.
- **FR-003**: The answer of `workspace.open_project` MUST name every repair: track, section, engine, first bar, number of bars, reasons,
  and what could not be repaired.
- **FR-004**: Without a repair the answer MUST have no new field, and the notes and the revision MUST be as before.
- **FR-005**: No stored song, plan file, golden song or pinned hash changes.
- **FR-006**: No tool description and no guide text changes; the new field is described in the answer's own field descriptions.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 4 of 4 doors give one note hash for a plan with a stuck bass line.
- **SC-002**: 4 of 4 doors give one note hash for a plan without one, and its revision through MCP equals the one from before.
- **SC-003**: Every repaired line of the test plan is named: 2 of 2.
- **SC-004**: 0 golden songs and 0 pinned hashes change.

## Assumptions

- The repair itself is MG-1544's and stays as it is.
- An assistant that kept a revision id of a plan with a stuck line gets a new id after the update; it opens the project anew in every
  session, so no stored id is affected.
- The seed is 1 at all four doors unless one is given.
- The MCP resource summary is untouched.
