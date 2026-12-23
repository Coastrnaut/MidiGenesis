# Feature Specification: Replacing a bundle never touches a neighbour (MG-3924)

**Feature Branch**: `feat/r7-g093-export`
**Created**: 2026-12-22
**Status**: Draft
**Input**: part e of MG-2119 (CAP-0502 AC-6). A write fault during a bundle replace, beside folders with similar names, leaves those
folders unchanged; section clips with colliding names get different folders. Test `backlog.cap_0502.ac06_replace_keeps_similar_folder`
(provisional name; the lead confirms it). The parts already written for this split (user story 5, FR-005, SC-005, plan §e, tasks
T014-T015) are in
[specs/2119-mg-2119-exported-midi-or-package-system-persist-part-2-of-2](../2119-mg-2119-exported-midi-or-package-system-persist-part-2-of-2/spec.md).

## Clarifications

### Session 2026-12-22

Answered with documented, reversible defaults (autonomous run, no owner question).

- Q: Which files does a failed replace stop after? → A: After each file the bundle writes, as listed by a first successful export
  of the same song, plus the failure at the swap; every point is one replace attempt.
- Q: What counts as a neighbour being unchanged? → A: The same relative file names and the same bytes of every file in it, compared
  before and after each attempt.
- Q: What does the test name provisional mean for this work? → A: The test is registered under the provisional name now; if the lead
  renames it at allocation, only the registration changes.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Replacing never touches a neighbour (Priority: P1)

A person keeps several exports in one folder: "song", "song 2", a hand-made "song.previous-x" and "song.partial-x". When an export
that replaces "song" fails part-way, every other folder must stay exactly as it was, so no earlier work is lost.

**Why this priority**: losing a neighbouring export is losing the person's work.

**Independent Test**: beside the bundle "song", keep the folders "song 2", "song.previous-x", "song.partial-x" and "Song" (where the
disk tells the two apart). Fail a replace of "song" after each file it writes and at the folder swap. Every neighbour keeps its file
list and bytes.

**Acceptance Scenarios**:

1. **Given** neighbour folders with similar names, **When** a replace of the bundle fails at any of its fault points, **Then** each
   neighbour's file list and bytes are unchanged.
2. **Given** the same neighbours, **When** the replace succeeds, **Then** they are unchanged too.
3. **Given** the check compares a neighbour that the test itself changed (planted fault `touch-neighbour`), **Then** the check fails.

### User Story 2 - Section clips with colliding names (Priority: P2)

**Independent Test**: a song with sections "Verse/1" and "Verse:1" is exported as section clips; an explicit clip list names both.

**Acceptance Scenarios**:

1. **Given** two sections named "Verse/1" and "Verse:1", **When** their section clips are listed, **Then** the folders the clips
   would be written to (`clips/<folder>/`) are two different names.
2. **Given** an explicit clip list with both names, **When** it is checked, **Then** it is refused as `duplicate name`.

### Edge Cases

- On a disk that does not tell "Song" from "song", the "Song" neighbour is not made, and the log says so.
- A neighbour folder that is a link is out of this check's scope: making a link needs rights a test runner may lack, and no
  existing test covers it (export.bundle_safety has no link case). The recovery code reads only real folders (it does not follow
  links); the gap is recorded in the report for a later id.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: A failed bundle replace MUST leave every other folder in the parent unchanged (the same relative file names and
  bytes), at every fault point: after each file the bundle writes, and at the swap.
- **FR-002**: A successful replace MUST leave every other folder unchanged.
- **FR-003**: Section names that map to the same folder MUST be kept apart by the section clips; an explicit clip list with two such
  names MUST be refused as `duplicate name`.
- **FR-004**: The check MUST fail for the planted fault `touch-neighbour`.
- **FR-005**: Product code changes only where the check finds a gap; exports keep their bytes; the test runs offline with no
  provider call and no spend.

### Key Entities

- **Neighbour**: a folder in the same parent as the bundle whose name resembles the bundle's.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 0 bytes change in the neighbour folders at every fault point.
- **SC-002**: 2 different clip folders for the two colliding section names; 1 refusal for the explicit list.

## Assumptions

- The fault points are the existing test switches of the bundle export (a failure after each written file, and a failure at the
  swap after the old bundle moved aside).
- MG-2119's other parts are separate ids.
