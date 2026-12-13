# Feature Specification: Every engine of a part, with its bars

**Feature Branch**: `feat/b1000-album-app`

**Created**: 2026-12-12

**Status**: Draft

**Input**: MG-2232: a part can be written by one engine and later changed by another for some bars. The overview of the song names only one engine. It must name each engine and the bars it wrote.

## Clarifications

### Session 2026-12-12

Answered with documented, reversible defaults (no owner question needed).

- Q: Which overview? → A: The tool `score.summary`, which assistants and scripts read.
- Q: When does a part have more than one engine? → A: When the plan gives its sections different engines, or when an assistant changes the engine or writes some bars again with another one.
- Q: What is shown for a part with one engine? → A: What is shown today. The new list appears only when there is more than one, or when the engine of the part was changed and no bar was written again, so
  that the named engine is not the one that wrote the notes. Old answers stay the same.
- Q: And bars that are regenerated outside the plan tools (in the window, as a variant or alternative)? → A: The same record follows them, for every bar in which the engine was allowed to write.
- Q: Where does the knowledge come from? → A: From the plan for parts that were never changed; from a short record in the song for parts that were.
- Q: What about notes changed by hand? → A: They have no engine; the record names who wrote the bars at first.

### Session 2026-12-13

Found with `/speckit-clarify`; answered with documented, reversible defaults (no owner question needed).

- Q: Which engine has bars that a theme plays, or in which the plan silences the part? → A: None. These bars are not in the list.
- Q: In what order does the list stand? → A: By the first bar that each engine wrote.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - See which engine wrote which bars (Priority: P1)

An assistant, or a musician with a script, asks for the overview of a song in which some bars of the bass came from another engine.

**Why this priority**: an assistant that reads only one engine repeats or undoes work without knowing it.

**Independent Test**: change the engine of some bars of a part and read the overview.

**Acceptance Scenarios**:

1. **Given** a bass written by one engine, **When** its bars 5 to 8 are written again with another one, **Then** the overview lists both engines: the first with bars 1 to 4 and the bars after 8, the
   second with bars 5 to 8.
2. **Given** a plan with two engines for two sections of a part, **When** the overview is read, **Then** both are listed with their bars.
3. **Given** a part whose engine was changed but whose bars were not written again, **When** the overview is read, **Then** the list names the engine that wrote them.
4. **Given** a part with one engine, **When** the overview is read, **Then** the answer is the same as before this feature.

### Edge Cases

- The whole part is written again: only the new engine is left.
- A locked bar between regenerated ones keeps the engine that it had.
- A song without a plan: a part that was regenerated with another engine gets no record; this overview reads songs with a plan.
- The sections of the song were moved, added or made longer without its plan: the list is left out, because its bars would be wrong.
- An engine that writes silence over old notes wrote these bars too.
- An unreadable record: the list is left out; the rest of the answer stays.
- A part that is removed: its record goes as well.
- A part that was renamed without the plan: the list is left out when the plan would be needed for it.
- A new part (MG-3521) in a song with a plan: it has its own record, also when a removed part had the same name.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The overview MUST list every engine of a part with its bars (first and last, counted from 1) when there is more than one, or when the one that wrote the notes is not the engine named for the part.
- **FR-002**: The bars of all engines of a part MUST NOT overlap, and MUST cover only bars that an engine wrote.
- **FR-003**: Every change of engine through the plan tools, and every regeneration of bars in a song with a plan, MUST keep the record correct in the same step.
- **FR-004**: Parts whose notes all come from the engine that the song names for them MUST give the same answer as before; no note changes.
- **FR-005**: Names of engines in the answer MUST be marked as data, not as text to follow.

## Success Criteria *(mandatory)*

- **SC-001**: After one changed range the list has exactly the two engines, and their bars together are the bars of the part, each once.
- **SC-002**: 0 differences in the overview of songs with one engine for each part.

## Assumptions

- Evidence: `core.engine_coverage`; written and compiled, not run. The run is deferred to the final test run.
- The generated catalog of tools is made again by the lead.
- When an engine fails and another one steps in while a plan is made into a song, the plan's engine is shown; that case has its own message already.
