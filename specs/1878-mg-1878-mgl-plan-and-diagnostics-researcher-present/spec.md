# Feature Specification: Brief adherence by constraint load

**Feature Branch**: `feat/r7-g050-mgl`
**Created**: 2026-12-22
**Status**: Draft
**Input**: MG-1878 (CAP-0352). AC-1: "show brief adherence constraint load: adherence reported per number of
simultaneous constraints. Test backlog.cap_0352.ac01_show_brief_adherence_constraint_load [fail: Constraint count
ignored in the report.]"

## Clarifications

### Session 2026-12-22

Autonomous run: each answer is the recommended option, recorded as a reversible lead decision.

- Q: When a report has both a brief part and a song-versus-plan part, which one gives the load? → A: The brief part only.
- Q: Is the rate per load counted over fields or over songs? → A: Over fields (passed / given), plus the number of songs
  whose given fields all passed.
- Q: How is an input recognised as an adherence instrument report? → A: Its schema is
  `midigenesis.adherence_instrument/1`; anything else is skipped and listed.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Adherence per number of simultaneous constraints (Priority: P1)

A researcher has the adherence reports of many songs, each made for a brief that asks for some number of things at
once (tempo, metre, key, length, sections). The researcher wants one report that groups the songs by how many
constraints their brief gave and shows, per group, how many songs there are, how many constraints were given, how many
were met and the share met.

**Why this priority**: it is the whole acceptance; without the grouping the constraint count is ignored.

**Independent Test**: build adherence reports for authored songs and briefs that give 1, 2 and 3 constraints; the
report has one row per load with the right counts.

**Acceptance Scenarios**:

1. **Given** reports whose briefs give 1, 2 and 3 constraints, **When** the researcher asks for the load report,
   **Then** there is one row per load (ascending) with songs, given, passed and the rate passed / given.
2. **Given** two songs with the same load, **When** the report is made, **Then** they share one row and its counts are
   their sums.
3. **Given** a report that states no brief part, **When** the report is made, **Then** its load is counted from the
   song-versus-plan part, and the song's entry in the per-song listing says which part it came from.
4. **Given** a report with no given field, **When** the report is made, **Then** it is listed at load 0 with rate
   unknown, never counted as met.

### Edge Cases

- No reports: an empty row list and zero totals.
- A field with an unknown verdict (given but pass not stated) is given, not passed.
- A report that is not an adherence instrument report is refused by name in the result (listed as skipped with its
  index), never counted.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The report MUST count each song's constraint load as the number of given fields of its brief part
  (plan versus brief), or of its song-versus-plan part when it has no brief part.
- **FR-002**: The report MUST give one row per load, ascending, with: load, songs, given, passed, songs whose given
  fields all passed, and rate (passed / given, rounded to 6 decimals; unknown when given is 0).
- **FR-003**: The report MUST give totals (songs, given, passed, rate) and list the part each song was read from.
- **FR-004**: The report MUST skip inputs that are not adherence instrument reports (schema other than
  `midigenesis.adherence_instrument/1`), listing their positions.
- **FR-005**: The report MUST carry a note that the rate is descriptive: no claim that fewer constraints make better
  songs and no verdict changes.
- **FR-006**: The report reads only; it changes no verdict, writes nothing and contacts nothing.
- **FR-007**: The test `backlog.cap_0352.ac01_show_brief_adherence_constraint_load` MUST build reports of real compiled
  plans against authored briefs with different loads and detect a planted report that ignores the constraint count.

### Key Entities

- **Load row**: load, songs, given, passed, songs all passed, rate.
- **Load report**: schema, rows, totals, per-song part and load, skipped positions, note.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: For authored inputs with loads 1, 2 and 3, the report has exactly 3 rows with counts equal to hand-counted
  values.
- **SC-002**: The planted single-row report is detected as wrong by the test.
- **SC-003**: Running the report twice on the same inputs gives byte-identical output.

## Assumptions

- Inputs are reports of the existing adherence instrument (`midigenesis.adherence_instrument/1`); other report kinds
  are out of scope.
- A command or tool surface for researchers is out of scope for this part; the reader is a core function that CLI and
  MCP surfaces can call later.
