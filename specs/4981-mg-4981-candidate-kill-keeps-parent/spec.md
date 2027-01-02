# Feature Specification: A corrected candidate never loses the link to its original (MG-4981)

**Feature Branch**: `feat/done-main-2-0102` (ledger id MG-4981; written after the fact: MG-5278 had already built it)

**Created**: 2027-01-02

**Status**: Draft, for an independent reader

**Input**: MG-4981: "A kill between storing a corrected candidate and its lineage loses the link to its parent (passed MG-456)." AC-1: "after a planted kill at that point the candidate keeps its parent link."

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A correction survives a stop together with its origin (Priority: P1)

A person corrects a stored candidate. The program stores the corrected candidate and a link that says which original it came
from. If the program stops while storing, the person must not find a corrected candidate whose origin is lost.

**Why this priority**: it is the whole request, and it concerns stored work.

**Independent Test**: let each store step of a correction fail once; after each, look for a corrected candidate without a link.

**Acceptance Scenarios**:

1. **Given** a correction is being stored, **When** any one of its store steps fails, **Then** no corrected candidate is in the
   song without its link.
2. **Given** such a failure, **When** the person asks for the same correction again, **Then** there is one corrected candidate
   with one link to its original.
3. **Given** a song in which an earlier version of the program left a corrected candidate without its link, **When** the
   person repeats the correction, **Then** that candidate gets its link and no second one is made.

### Edge Cases

- The step succeeds but is reported as failed: a repeat finds the candidate with its link.
- Two windows store the same correction at once: one candidate, one link.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: A corrected candidate and the link to its original MUST be stored together or not at all.
- **FR-002**: After any single failed store step, a repeat MUST succeed with one corrected candidate and one link.
- **FR-003**: A corrected candidate that already lies in a song without its link MUST get the link on a repeat.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: With each of the three store steps failing once in turn, 0 corrected candidates are without a link.
- **SC-002**: After each of these failures, one repeat gives exactly one corrected candidate with exactly one link.

## Assumptions

- The moment named in the ledger no longer exists: candidate and link are now stored in one step, so nothing can stop the
  program between them. The acceptance is therefore read as: no stop during storing leaves a candidate without its link.
- **For the reader to decide**: the proof lets a store step fail inside the test. No program was killed for this feature, and
  none is claimed. If the acceptance is read as needing a real kill, this feature is not finished.
- That a single store step on disk is kept whole or not at all is a property of the song store, not proved here.
- A stop before that step can leave an unused draft version that no list shows. No candidate is lost by it.
- MG-5278, recorded as passed, built this; MG-4981 is an earlier number for the same fault and adds no code and no test.
