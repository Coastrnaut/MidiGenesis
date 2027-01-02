# Feature Specification: Four checks that a clean-up unregistered run again (MG-4267)

**Feature Branch**: `feat/done-main-0102` (ledger id MG-4267; written after the fact: the registrations were already on main)

**Created**: 2027-01-02

**Status**: Draft, for an independent reader

**Input**: MG-4267: "The checks of MG-1391, MG-2738, MG-3446 and MG-3447 exist but are no longer registered since cf1b87619f". AC-1: each of the four checks is registered and runs in the product tests. AC-2: each has a planted fault that it reports. AC-3: a check whose subject no longer exists is named with the reason instead of being registered. Ledger note of 2026-12-23: a fifth one, the runner case of MG-3154.

## Clarifications

### Session 2027-01-02

Answered by the author with a default that can be changed.

- Q: Does a check whose planted cases run in the gate, but whose real records are not on main, count as registered (AC-1) or as named with the reason (AC-3)? → A: both halves apply: the planted cases are registered, the run on real records is named (FR-002, FR-004).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A check that exists also runs (Priority: P1)

A clean-up removed the registrations of old checks and took four living ones with them. Their code stayed, so they
looked alive but never ran. A maintainer must be able to trust that each of them runs in the gate, or read why it does not.

**Why this priority**: it is the whole request.

**Independent Test**: look for each check's test in the gate's log.

**Acceptance Scenarios**:

1. **Given** the product tests, **When** the gate runs, **Then** the checks of MG-1391, MG-2738 and MG-3154 run on their real
   subject and pass.
2. **Given** the checks of MG-3446 and MG-3447, **When** the gate runs, **Then** their planted cases run and pass; the run on
   real records is named below as not registered, with the reason.
3. **Given** a planted fault in the subject of one of the four checks, **When** it runs, **Then** it reports that fault.

### Edge Cases

- A check whose real subject is not on main must say so and end with an error, never pass on nothing.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The checks of MG-1391, MG-2738 and the runner case of MG-3154 MUST be registered and run in the gate on their
  real subject.
- **FR-002**: The planted cases of MG-3446 and MG-3447 MUST run in the gate.
- **FR-003**: Each of the four checks named in AC-1 MUST have a planted fault that it reports. The runner case of MG-3154 is not one of
  the four: it compares the real files of two runs and has no planted fault of its own.
- **FR-004**: The real-record runs of MG-3446 and MG-3447 are not registered. Reason: the literature records and the review
  files left main on 2026-12-12 (amendments 001 of both) and live on `research/paper`. They are run there by hand.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 5 of 5 checks appear in the gate's log and passed: 3 on their real subject, 2 with their planted cases.
- **SC-002**: 2 of 2 real-record runs that are not registered are named with a reason.

## Assumptions

- AC-1 and AC-3 are read together: for MG-3446 and MG-3447 the part with a subject on main (the planted cases) is registered,
  the part without one is named. A reader who wants a test name of their own for each has to say so.
- The hand runs themselves, and the table of known broken rows, stay open in MG-3446 and MG-3447. This feature does not close
  those two, nor MG-2738.
- The file-name rule of MG-3457, asked for in the same ledger note, was dropped later, as a ledger note says, and is not part of this.
