# Rule-set Requirements Checklist: MG-3670

**Purpose**: Unit tests for the requirements of the judge rule sets, guards and facts
**Created**: 2026-12-17
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement's quality met, not that code is done.

## Requirement Completeness

- [x] CHK001 - Are both rule set names and the default stated? [Completeness, Spec §FR-001, Clarifications]
- [x] CHK002 - Is the unreadable rule given for both sets with exact counts (>4, 1-4, any)? [Clarity, Spec §FR-002]
- [x] CHK003 - Is every harness hold rule listed with its per-profile thresholds? [Completeness, Spec §FR-003]
- [x] CHK004 - Are the facts listed with their values, including the full tuning table? [Completeness, Spec §FR-006]
- [x] CHK005 - Is the record of the rule set per song and per hold specified? [Completeness, Spec §FR-005]

## Requirement Clarity and Consistency

- [x] CHK006 - Is "unreadable line" defined against the product check (errors) and "warning" likewise? [Clarity, Assumptions, research R2]
- [x] CHK007 - Is the MIDI byte difference under judge-400 stated, so it cannot be mistaken for midi-export output? [Consistency, Spec §FR-004]
- [x] CHK008 - Do the clarifications agree with FR-002 (warnings guard separate, never holds)? [Consistency, Spec §FR-002]
- [x] CHK009 - Is the constants hash stated to differ between the sets? [Clarity, Spec §FR-005]

## Scenario and Edge Coverage

- [x] CHK010 - Are compiler refusal and no-notes cases under judge-400 covered? [Edge Case, Spec §Edge Cases]
- [x] CHK011 - Is an unknown rule set name covered? [Edge Case, Spec §Edge Cases]
- [x] CHK012 - Is the override of the unreadable guard covered without changing the set? [Coverage, Clarifications]
- [x] CHK013 - Is a song with no guitar notes covered for tuning? [Edge Case, Assumptions]

## Acceptance and Non-functional

- [x] CHK014 - Is there a measurable test target per rule and profile? [Measurability, Spec §SC-002]
- [x] CHK015 - Are offline, no-model, Qt-free and no-Python constraints stated? [Non-functional, Spec §FR-007]

## Notes

- Reviewed against spec, plan and research on 2026-12-17; all items met.
