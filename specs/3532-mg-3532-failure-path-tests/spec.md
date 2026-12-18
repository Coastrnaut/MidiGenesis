# Feature Specification: Each failure, cancel and recovery path names its test

**Feature Branch**: `feat/mg-3532-3535` (folder `specs/3532-mg-3532-failure-path-tests`)

**Created**: 2026-12-18

**Status**: Draft

**Input**: MG-3532 (source RP-283, "End-user failure, cancel and recovery paths"). Known faults were fixed by MG-828 to
MG-835. A table lists every failure, cancel and recovery path of the studio, the song command line and the tool
servers, with the test that holds it and the guide section that describes it; a path without a test is shown as open.
A check fails when a named test does not exist.

## Clarifications

### Session 2026-12-18

- Q: Where does the table live? → A: tests/docs/failure_paths/failure-paths.tsv, beside its check, a data file that is
  not a counted document (the docs cap is unchanged); the guides are not edited.
- Q: How are multiple tests and the guide section written in a row? → A: Tests are separated by commas; the guide is
  `<file>#<heading text>`, with the heading text exactly as in the file (any heading level).
- Q: Should an open row that has a test but no guide section be allowed? → A: Yes; it is open with the reason "no
  guide section", and its tests are still checked.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A maintainer finds the test and guide section of any failure path (Priority: P1)

A maintainer changing crash recovery, cancellation, consent, budget refusal, offline fallback or a tool-server limit
wants to know which test protects the behaviour and which guide section promises it to people. They open one table and
find a row per path: what goes wrong (or what the person cancels or recovers), the test names and the guide section.

**Why this priority**: AC-1; today these links are spread over guides, the fault map and test files.

**Independent Test**: open the table; every studio, song command-line and tool-server failure, cancel and recovery path
named in the guides' failure sections has a row, and each row has either tests and a guide section, or is marked open
with a reason.

**Acceptance Scenarios**:

1. **Given** a path held by a test and described in a guide, **When** a reader reads its row, **Then** the row names
   the test (one or more registered test names) and the guide section (file and heading).
2. **Given** a path with no test, or with no guide section, **When** a reader reads its row, **Then** it is marked
   open with what is missing.
3. **Given** the table, **When** a reader counts rows by area, **Then** studio, song command line and tool servers each
   have rows for failure, cancel and recovery where such paths exist.

---

### User Story 2 - The table cannot silently point at a test that does not exist (Priority: P1)

**Why this priority**: AC-2; a renamed or deleted test would otherwise leave the table claiming protection that is
gone.

**Independent Test**: the check runs on the real table and passes; the six planted copies of SC-003 are each refused.

**Acceptance Scenarios**:

1. **Given** a row naming a test that is not registered in the build, **When** the check runs, **Then** it fails and
   names the row and the test.
2. **Given** a covered row whose guide heading is not in the named file, **When** the check runs, **Then** it fails
   and names the row and the heading.
3. **Given** an open row with no reason, or a covered row with no test, **When** the check runs, **Then** it fails.
4. **Given** the real table, **When** the check runs in the gate, **Then** it passes and prints the number of rows,
   covered and open.

### Edge Cases

- A path held by several tests lists them all; every one must exist.
- An open row may still name tests (for example, a test without a guide section); those tests must exist too.
- Guide headings are matched as whole heading text at any level, so a section renamed in a guide fails the check.
- The table holds only paths a person or a tool client meets (studio, song command line, tool servers); internal
  library faults are in the fault map (tests/reliability/fault-map.tsv) and are not repeated.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: A table MUST list the studio, song command-line and tool-server failure, cancel and recovery paths, one
  row each, with id, area, kind (failure, cancel or recovery), the path in plain words, the tests, the guide section,
  the status (covered or open) and, for open rows, the reason.
- **FR-002**: A covered row MUST name at least one test and one guide section.
- **FR-003**: An open row MUST give a reason naming what is missing (test, guide section or both).
- **FR-004**: A check (docs.failure_paths) MUST fail when any named test is not registered in the build, naming the
  row and the test.
- **FR-005**: The check MUST fail when a named guide file or heading does not exist, when a row is malformed, when an
  open row has no reason, or when a covered row lacks a test or a guide section.
- **FR-006**: The check MUST prove itself on planted copies of the table (one per refusal of FR-004 and FR-005)
  before it reports success.
- **FR-007**: The check MUST run in the gate's product test step (docs list of the gate scope) and need no network,
  provider or Python.
- **FR-008**: The table MUST NOT change product behaviour; no product code changes.

### Key Entities

- **Path row**: id, area (studio, cli, tools), kind (failure, cancel, recovery), path, tests, guide, status, reason.
- **Guide reference**: a guide file path and the exact text of one of its headings.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: Every covered row names tests that are all registered (0 unknown names) and an existing guide heading.
- **SC-002**: Each of the three areas has at least one failure row, and cancel and recovery rows where the guides
  describe such paths.
- **SC-003**: 6 of 6 planted defects are refused, each naming its row: unknown test, missing guide heading, missing
  guide file, malformed row, open row without a reason, covered row without a test.
- **SC-004**: The check finishes within 60 seconds in the gate.

## Assumptions

- "Every path" means every failure, cancel and recovery path that the end-user guides (docs/guides), the command-line
  reference (docs/cli) and the tool-server reference (docs/mcp) describe, plus paths with tests and no guide section,
  found by searching the registered test names; the table states this scope in its header.
- The check is a CMake script like docs.soundfont_limits, reading the build's test list with `ctest -N`.
- Paths are recorded as they are today; a missing test or guide section becomes an open row, not a fix under MG-3532.
