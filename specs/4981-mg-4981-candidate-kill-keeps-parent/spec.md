# Feature Specification: A corrected candidate never loses the link to its original (MG-4981)

**Feature Branch**: `feat/small-3-0102` (ledger id MG-4981; MG-5278 built the repair, this feature adds the kill test)

**Created**: 2027-01-02

**Status**: Draft, for an independent reader

**Input**: MG-4981: "A kill between storing a corrected candidate and its lineage loses the link to its parent (passed MG-456)." AC-1: "after a planted kill at that point the candidate keeps its parent link."

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A correction survives a stop together with its origin (Priority: P1)

A person corrects a stored candidate. The program stores the corrected candidate and a link that says which original it came
from. If the program stops while storing, the person must not find a corrected candidate whose origin is lost.

**Why this priority**: it is the whole request, and it concerns stored work.

**Independent Test**: kill a program while it stores a correction in a song on disk; open the song again and look for a
corrected candidate without a link. In addition, let each store step fail once.

**Acceptance Scenarios**:

1. **Given** a correction is being stored, **When** any one of its store steps fails, **Then** no corrected candidate is in the
   song without its link.
2. **Given** such a failure, **When** the person asks for the same correction again, **Then** there is one corrected candidate
   with one link to its original.
3. **Given** a song in which an earlier version of the program left a corrected candidate without its link, **When** the
   person repeats the correction, **Then** that candidate gets its link and no second one is made.
4. **Given** a program that has written the corrected candidate but not yet its link, **When** it is killed at that moment and
   the song is opened again, **Then** there is no corrected candidate and no link; the same correction then gives one of each.
5. **Given** a program that has just stored a correction, **When** it is killed and the song is opened again, **Then** the
   corrected candidate is there with its link; the same correction adds nothing.

### Edge Cases

- The step succeeds but is reported as failed: a repeat finds the candidate with its link.
- Two windows store the same correction at once: one candidate, one link.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: A corrected candidate and the link to its original MUST be stored together or not at all, also when the
  program is killed between writing the one and the other.
- **FR-002**: After any single failed store step, a repeat MUST succeed with one corrected candidate and one link.
- **FR-003**: A corrected candidate that already lies in a song without its link MUST get the link on a repeat.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: With each of the three store steps failing once in turn, 0 corrected candidates are without a link.
- **SC-002**: After each of these failures, one repeat gives exactly one corrected candidate with exactly one link.
- **SC-003**: With a real kill at each of the two moments, before the link and after storing, the song on disk opens without a
  fault and holds 0 corrected candidates without a link; one repeat leaves exactly one corrected candidate with one link.

## Assumptions

- The moment named in the ledger now lies inside one store step: the candidate is written, its link is not, and nothing of the
  step is final yet. The kill is made there. "Keeps its parent link" then means that the song holds no corrected candidate,
  and that the repeat gives one with its link.
- A kill ends the program at once. A power cut or a fault of the disk is not imitated and not claimed.
- A stop before that step can leave an unused draft version that no list shows. No candidate is lost by it.
- MG-5278, recorded as passed, built the repair; MG-4981 is an earlier number for the same fault and adds the kill test. No
  program code changes.
