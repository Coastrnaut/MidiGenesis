# Feature Specification: A refused evidence entry also ends with a failing exit code (MG-2085)

**Feature Branch**: `feat/done-main-2-0102` (ledger id MG-2085; written after the fact: the behaviour was already on main)

**Created**: 2027-01-02

**Status**: Draft, for an independent reader

**Input**: MG-2085, AC-1: "When mg_evidence refuses an evidence entry, the process exits with a non-zero code as well as printing the refusal." Fail: "The refusal is printed but the exit code is 0."

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A script notices that an entry was refused (Priority: P1)

A script starts an evidence entry through `mg_evidence` and goes on with the next step when the program reports success. If
the entry is refused, for example because it is sealed, the script must stop. It reads the exit code, not the printed text.

**Why this priority**: it is the whole request.

**Independent Test**: ask for a sealed entry in a planted folder; read the exit code and the printed refusal.

**Acceptance Scenarios**:

1. **Given** an entry that is on the sealed list, **When** a comparison run or a single run of it is asked for, **Then** the
   program prints a refusal that names the entry and ends with exit code 7.
2. **Given** an entry that is recorded as paid, **When** a single run, or a run of all entries limited to it, is asked for,
   **Then** it is refused in the same way. A comparison run does not refuse a paid entry, by design.
3. **Given** an entry that is neither sealed nor paid, **When** it is run, **Then** it runs and the exit code is 0.

### Edge Cases

- The sealed list is missing: the run is refused with exit code 7, not allowed.
- A status record cannot be read: the program ends with exit code 3, also not 0.
- A full run of all entries leaves sealed and paid entries out and records that. This is not a refusal.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: When `mg_evidence` refuses an entry, the process MUST end with exit code 7.
- **FR-002**: The same call MUST print the refusal with its code, and for a sealed or paid entry with the entry's id.
- **FR-003**: An entry that is allowed MUST still run and end with exit code 0, so that the code tells the two apart.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: Every planted refusal of an entry in the named tests ends with exit code 7 and a printed refusal; none with 0.
- **SC-002**: Every allowed entry that the sealed-entry tests run to its end finishes with exit code 0.

## Assumptions

- "Refuses an evidence entry" means the program declines to run an entry that was asked for by name. The proof covers the
  refusals of sealed and paid entries and of a missing sealed list. The refusals of sealed and paid entries and of a missing
  sealed list leave the program by the same way; a few others return exit code 7 themselves and are not part of this proof.
- Which entries are sealed or paid, and that nothing starts or is written, belongs to MG-2084 and MG-3810. This feature
  covers only the exit code beside the printed refusal and adds no code and no test.
- The test name in the ledger's acceptance, `backlog.cap_0486.ac01_exit_nonzero_on_entry_refusal`, does not exist; the tests
  named in the plan stand in for it.
