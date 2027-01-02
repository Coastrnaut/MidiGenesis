# Feature Specification: A request that never ends is given up after 30 seconds (MG-3117)

**Feature Branch**: `feat/small-4-0102` (ledger id MG-3117; the behaviour was already on main, this feature adds the missing test)

**Created**: 2027-01-02

**Status**: Draft, for an independent reader

**Input**: MG-3117: "Open pipe + timeout 10 gives the documented behaviour; ... planted run where it does not (test must reject)"

## Clarifications

### Session 2027-01-02

- Q: Is the planted run needed for acceptance, although it needs the owner's go-ahead? → A: it stays its own open task and is not claimed as done; the spec's own criteria don't depend on it.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - The program doesn't hang on a caller that forgot to finish (Priority: P1)

Another program sends a request to ours and forgets to close the connection. Ours waits for 30 seconds, as documented, then
says so and ends. A caller that stops it after 10 seconds finds the song as it was.

**Why this priority**: it is the whole request.

**Independent Test**: start both programs as they are built, send a request and leave the connection open.

**Acceptance Scenarios**:

1. **Given** half a request on an open connection, **When** 10 seconds have passed, **Then** both programs still wait and have said nothing.
2. **Given** the same, **When** 30 seconds have passed, **Then** each ends by itself before second 45, with exit 4 and the code `ws.command.timeout`, while the connection is still open.
3. **Given** a whole request on an open connection, **When** 30 seconds have passed, **Then** it is refused in the same way.
4. **Given** a program that is stopped from outside at 10 seconds, **When** the song is opened, **Then** it has the same latest version and is not in use.

### Edge Cases

- The same whole request on a closed connection is carried out: the open connection is the cause.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Both programs MUST end by themselves after the documented 30 seconds although the connection stays open.
- **FR-002**: They MUST then give exit 4, the code `ws.command.timeout` and the time limit, and MUST NOT carry out anything.
- **FR-003**: They MUST say nothing before the time limit.
- **FR-004**: Being stopped from outside while waiting MUST leave the song unchanged and free.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: Three waiting programs end between second 29 and second 45 with exit 4.
- **SC-002**: The latest version of all three songs is the same before and after, and none is in use.

## Assumptions

- "Timeout 10" means a caller that gives up after 10 seconds; the program's own limit is the documented 30.
- The test takes about 32 seconds, because it waits for the real limit.
- The planted run of the request (the direct end after a given-up read taken out) needs a changed program. It is written down for
  the owner's go-ahead and not part of the test.
