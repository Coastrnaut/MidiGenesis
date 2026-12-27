# Heard Checklist: shape, harmonize and restyle refuse a change that alters how region-locked bars sound

**Purpose**: Requirements quality of the shared refusal for the three commands
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

**Note**: `[x]` means that the reviewer found the requirement well written. It says nothing about the implementation.

## Requirement Completeness

- [x] CHK001 Is it specified for each of the three options of shape when it is refused? [Completeness, Spec §US1]
  - 1.1 for the tempo, 1.2 for the pedal and the expression.
- [x] CHK002 Are code, exit code and text of the refusal specified for all three commands? [Completeness, Spec §FR-002]
  - FR-002; the contract shows the line.
- [x] CHK003 Are the refusals that come first, and stay, listed? [Completeness, Spec §FR-003]
  - FR-003 lists five.
- [x] CHK004 Is it specified that nothing is written when a run is refused? [Completeness, Spec §US1, §FR-001]
  - 1.1 says no file; FR-001 puts the check before the first write.

## Requirement Clarity

- [x] CHK005 Is "heard as before" defined by the things that are compared? [Clarity, Spec §US1, data model]
  - The data model lists tempo, metre, key, controllers, bend and instrument.
- [x] CHK006 Is it clear which kinds of region lock protect against a pedal or an expression value? [Clarity, Spec §Edge Cases]
  - This was missing; added as an edge case.

## Requirement Consistency

- [x] CHK007 Does the early refusal for locked sections agree with the shared check? [Consistency, Spec §Clarifications]
  - First clarification: it stays, and why.
- [x] CHK008 Do FR-003 and FR-004 leave no change unassigned? [Consistency, Spec §FR-003, §FR-004]
  - Refused today: still refused. Accepted today: refused only when locked bars are heard otherwise.

## Scenario and Edge Case Coverage

- [x] CHK009 Is a change that ends before the locked bars addressed? [Coverage, Spec §Edge Cases]
  - First edge case.
- [x] CHK010 Is a lock on another track addressed, for the tempo and for controllers? [Coverage, Spec §Edge Cases]
  - Second edge case, both.
- [x] CHK011 Is an existing pedal or expression that the run takes away addressed? [Edge Case, Spec §Edge Cases]
  - This was missing; added as an edge case.
- [x] CHK012 Are unreadable region locks addressed? [Edge Case, Spec §Edge Cases]
  - Last edge case.

## Acceptance Criteria Quality

- [x] CHK013 Does each acceptance point of the ledger have a success criterion or a requirement? [Traceability, Spec §SC-001 to §SC-004]
  - AC-1 = SC-001, AC-2 = SC-002, AC-3 = 2.1, 2.2 and SC-004, AC-4 = FR-003, FR-005 and SC-003, AC-5 = FR-006.
- [x] CHK014 Can the requirement for harmonize and restyle be shown, although neither makes such a change? [Measurability, Spec §Clarifications]
  - Third clarification: planted change, recorded.

## Assumptions

- [x] CHK015 Is the boundary to the pending MG-2272 stated? [Assumption, Spec §Assumptions]
  - Second assumption: nothing of it is built here.

## Notes

- `/speckit-implement` reads the state of this list and does not change it.
