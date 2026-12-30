# Feature Specification: The leftovers of passed features named in MG-4666 each get an answer

**Feature Branch**: `feat/mg-5232-mg4666-leftovers`

**Created**: 2026-12-29

**Status**: Draft

**Input**: MG-5232: functions without a caller and records named in MG-4666 research.md section 1 for MG-682, MG-1211, MG-3592, MG-3662 and MG-4048: each gets a note in its own folder (amendment) or its own id. AC-1: each of the five has a written disposition, an amendment named in its ledger notes or a new id; AC-2: no passed spec folder is edited except by a named amendment.

## What is wrong today

Five passed features promise something that the product doesn't do, or does in another way. MG-4666 found this and left it open. Someone who reads one of these specs takes the promise for a fact.

## Words

- **Disposition**: what is promised, what happens today, what that means for the person, and the decision: *accepted as it is*, *already repaired by another id*, or *own id*.
- **Ledger note**: the disposition in a few sentences, ready for the lead to copy into the notes of the passed feature.

## Clarifications

### Session 2026-12-29

These are the builder's decisions, each reversible, reported to the lead.

- Q: Is a disposition written as an amendment in the folder of the passed feature? → A: No. It stands in this folder, and the ledger note of the passed feature names it. So no passed folder is touched, and there is one place to read.
- Q: When does a leftover get its own id? → A: When a rule that protects money, notes or privacy isn't enforced. A function that nobody calls and that protects nothing is accepted with a note.
- Q: Are the unused functions removed? → A: Not here. This feature changes documents only.
- Q: Does this feature allocate ids? → A: No. It words the proposal; the lead allocates.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - The reader of a passed spec learns what holds today (Priority: P1)

The lead or a reviewer meets one of the five promises and finds in the ledger notes what became of it.

**Why this priority**: it is the whole feature.

**Independent Test**: for each of the five ids, look up the disposition and check its places in the code.

**Acceptance Scenarios**:

1. **Given** any of the five ids, **When** the reader opens the dispositions, **Then** there is exactly one entry with the promise, today's behaviour with file and line, the meaning for the person, the decision and the ledger note.
2. **Given** the list of places that send several paid requests for one action, which MG-4048 asked for, **When** the reader opens it, **Then** every place in the product code that hands a request to an AI is either in it or excluded with a reason.
3. **Given** the change is joined, **When** the reader compares the five passed folders with before, **Then** nothing in them has changed.

### Edge Cases

- A leftover that another id has repaired since: the disposition names that id and says that nothing is left.
- A place in the code has moved: the disposition names the revision it was read at.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Each of MG-682, MG-1211, MG-3592, MG-3662 and MG-4048 MUST have exactly one disposition with the parts named under Words.
- **FR-002**: Each disposition MUST name its places by file and line and the revision they were read at.
- **FR-003**: A leftover that leaves a rule about money, notes or privacy unenforced MUST be proposed as an own id, with a scope and acceptance criteria.
- **FR-004**: Each disposition MUST hold a ledger note that can be understood without opening the code.
- **FR-005**: The list for MG-4048 MUST name every product place that sends several paid requests for one action, whether the earlier answers are kept, and the id that sees to it; and the places looked at and left out, with the reason.
- **FR-006**: No file of a passed feature's folder and no program file MUST be changed.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 5 of 5 ids have a disposition.
- **SC-002**: The list for MG-4048 leaves 0 sending places of the product code unnamed.
- **SC-003**: The change touches 0 files outside this feature's folder.

## Assumptions

- The lead copies the ledger notes and binds MG-5357 (decided 2026-12-29). Until then AC-1 isn't met in full.
- Ruling 504 already accepted the leftover of MG-1211 as a recorded difference of an experiment tool.
- "Read" means read in the code. Nothing was built or run for this feature.
