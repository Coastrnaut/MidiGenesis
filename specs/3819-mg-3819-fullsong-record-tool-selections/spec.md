# Feature Specification: Full-song record separates generator output from explicit tool selections

**Feature Branch**: `feat/g-fullsong-repair`
**Created**: 2026-12-21
**Status**: Draft
**Input**: MG-3819 (split from MG-1144 criterion 2: the record separates native windows from model windows only)

## Clarifications

### Session 2026-12-21 (documented defaults, no question to the owner)

- Q: Does a draft of the answer that the model gives to the draft check make its notes a tool selection? → A: No. A check selects
  nothing; otherwise every note of a run with the check tool would count as a selection. A whole answer inside a tool call is
  ignored when origins are read.
- Q: Which tool calls of a window count when it needed several attempts? → A: All calls of the window up to the accepted answer.
- Q: How is a generator run recognised? → A: By its result: notes together with the record of how the program composed them. A
  list of tool names would miss new generator tools.
- Q: What do two equal notes in one answer get? → A: The same group; each is listed.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - See where the notes of a window came from (Priority: P1)

A researcher reads the record of a full-song study run. For every window it says which of the accepted notes came from a run of
a MidiGenesis generator, which the model picked through a tool call, and which it wrote only in its answer.

**Why this priority**: without it, notes composed by the program count as the model's own work in a comparison of the arms.

**Independent Test**: run one window with a scripted model that runs a generator, takes other notes from a tool, and answers
with both and one note more; read the record.

**Acceptance Scenarios**:

1. **Given** a scripted window whose answer holds notes a generator returned and notes the model took from another tool,
   **When** the run ends, **Then** the record lists the two groups apart and names the tools.
2. **Given** a note that no tool call of the window contained, **When** the run ends, **Then** it is listed as written in the
   answer.
3. **Given** a window composed by the native engine, **When** the run ends, **Then** all its notes are listed as generator output.
4. **Given** a window of an arm without tools, **When** the run ends, **Then** all its notes are listed as written in the answer.

### Edge Cases

- A note was returned by a generator and later put through another tool: it stays generator output, because it came from there.
- The model put a note through a tool and a later generator run returned the same note: it stays the model's selection.
- The model changed a generator note before answering: it is no longer the generator's note and is listed as written in the answer.
- A window whose answer was never accepted has no notes and no groups.
- An answer that was restored without running its tools: the record says that the tool calls are not all known.
- The model gives its whole draft to the draft check: the notes keep the group they had before that call.
- A failed tool call that repeats the notes it was given: the notes are still the model's selection.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The record of every window MUST put each note the accepted answer adds in exactly one group: generator, tool
  selection or answer.
- **FR-002**: A note belongs to the generator group when its first appearance in the window's tool calls is in the result of a
  generator run, or when the native engine composed the window.
- **FR-003**: A note belongs to the tool-selection group when its first appearance is in what the model gave to a tool, or in the
  result of a tool that is not a generator run. A whole draft answer given to a tool does not count.
- **FR-004**: Every other note belongs to the answer group.
- **FR-005**: Two notes are the same when start, duration, pitch and velocity are equal.
- **FR-006**: The record MUST name the tools behind the first two groups and list the notes by their number in the accepted answer.
  It MUST NOT hold track names or model text.
- **FR-007**: The record MUST say whether all tool calls of the window were seen.
- **FR-008**: Recording MUST NOT change what is offered, sent, returned by a tool, accepted or stored.
- **FR-009**: The groups appear in the study record (the runs that already hold the per-window checks). Other runs keep their
  result as it is.
- **FR-010**: Tests MUST use scripted answers only; no provider is contacted.

### Key Entities

- **Generator run**: a tool call whose result holds notes together with the record of how the program composed them.
- **Tool selection**: a note the model named in a tool call, or took from a tool that did not compose it.
- **Origin record**: per window, the three groups, the tool names and whether all calls were seen.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: In a window that uses both, 100% of the notes are in the right one of the three groups.
- **SC-002**: The three groups together have as many notes as the accepted answer, in every window.
- **SC-003**: Recording both kinds as written by the model makes `fullsong.record_tool_selections` fail.

## Assumptions

- "Explicit tool selection of the model" is read as: the model named the note in a tool call, or took it from a tool's result, and
  no generator had composed it before.
- The tool sets offered in the study today hold no generator, so in those runs only native windows have generator output. The test
  offers the real generator tool to a scripted model.
- The groups cover the notes an answer adds. The study tells the model to add notes only; a changed or removed note of the song is
  not listed.
- Equality is exact. A generator note that the model moved or changed counts as the model's.
- Depends on MG-1144 (the per-window record). Out of scope: offering generators in the study, MG-3817, MG-3818.
