# Failure Class and Adherence Card Requirements Checklist: MG-3780

**Purpose**: Unit tests for the requirements of the failure classes and the adherence card
**Created**: 2026-12-20
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement-quality criterion met; it does not mean the code is done.

## Requirement Completeness

- [x] CHK001 - Is the closed list of classes stated in full, with label and advice for each? [Completeness, Spec §FR-001, Contract]
- [x] CHK002 - Are all studio entry points that start a generation named? [Completeness, Spec §FR-003]
- [x] CHK003 - Is the content of a card item (constraint, requested, actual, hard) defined? [Completeness, Spec §Clarifications]
- [x] CHK004 - Are the card's empty, all-met and not-runnable states defined? [Completeness, Spec §Edge Cases, FR-007]

## Requirement Clarity

- [x] CHK005 - Are the classification rules ordered and exact, with a catch-all for unknown codes? [Clarity, Spec §Clarifications, FR-002]
- [x] CHK006 - Is the status-line and notice wording fixed? [Clarity, Spec §Clarifications]
- [x] CHK007 - Is "the same as the CLI" tied to a named command and options? [Clarity, Spec §FR-006]

## Requirement Consistency

- [x] CHK008 - Do the four advice words (retry, shorten, fix) agree between spec, data model and contract? [Consistency]
- [x] CHK009 - Is the card's hidden rule consistent with the studio's empty-song rule (chords count as content)? [Consistency, Spec §FR-007, MG-3782]

## Acceptance Criteria Quality

- [x] CHK010 - Is "every failure gets the same text" made measurable (pairwise different texts)? [Measurability, Spec §SC-002]
- [x] CHK011 - Is the card parity criterion measurable item by item on a named fixture? [Measurability, Spec §SC-003, US2]

## Edge Cases, Non-Functional, Assumptions

- [x] CHK012 - Is a cancelled job excluded from classing? [Edge Case, Spec §Edge Cases]
- [x] CHK013 - Is it stated that advice never triggers an automatic resend? [Non-functional, Spec §Assumptions]
- [x] CHK014 - Is the scope boundary to other panels' refusals (MG-1077) stated? [Assumption, Spec §Assumptions]
- [x] CHK015 - Does the card have an accessible name? [Accessibility, Contract]

## Notes

- `/speckit-implement` reads this file; it does not change the markers.
