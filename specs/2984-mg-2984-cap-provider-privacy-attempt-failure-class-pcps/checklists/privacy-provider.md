# Privacy and Provider Requirements Checklist: MG-2984 attempt response class

**Purpose**: Unit tests for the requirements of the attempt response class (served model honesty, mock labelling, hidden
reasoning, planted-fault oracle)
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

**Ownership note**: `[x]` means the reviewer judged the requirement-quality item satisfied; it does not mean code is done.

## Requirement Completeness

- [ ] CHK001 - Is every class of FR-001 defined with the response condition that selects it? [Completeness, Spec §FR-001]
- [ ] CHK002 - Is the order of the class decision stated, so a response matching two conditions gets one class? [Completeness, Spec §FR-001]
- [ ] CHK003 - Are the runtime fields (kind, mock flag, provider name, attempt time) all named? [Completeness, Spec §FR-003]
- [ ] CHK004 - Is the failure kind and code requirement limited to failed attempts? [Completeness, Spec §FR-005]

## Requirement Clarity

- [ ] CHK005 - Is "served model" defined as the model the response reported, distinct from the requested one? [Clarity, Spec §FR-002]
- [ ] CHK006 - Is the value shown when no model was reported stated exactly (`unreported`)? [Clarity, Spec §FR-002]
- [ ] CHK007 - Is "visible byte count" defined by unit (UTF-8 bytes) and by what is excluded (hidden reasoning)? [Clarity, Spec §FR-004]
- [ ] CHK008 - Is the unknown attempt time value stated (-1, never 0)? [Clarity, Spec §Edge Cases]

## Requirement Consistency

- [ ] CHK009 - Is the tool-call rule consistent between the edge cases and FR-001 (a cut answer with tool calls is truncated)? [Consistency, Spec §Clarifications]
- [ ] CHK010 - Is the mock rule consistent between User Story 2 and FR-003? [Consistency, Spec §FR-003]

## Acceptance Criteria Quality

- [ ] CHK011 - Are the success criteria countable (6 of 6 classes, 2 of 2 planted records, 0 provider calls)? [Measurability, Spec §SC-001..SC-003]
- [ ] CHK012 - Are both planted faults the test must reject named? [Acceptance Criteria, Spec §FR-007]

## Privacy, Provider and Mock Rules

- [ ] CHK013 - Does the spec state that no provider call is made and no key read in the check? [Coverage, Spec §FR-007]
- [ ] CHK014 - Does the spec state that hidden reasoning content is never read, counted or copied? [Coverage, Spec §Edge Cases]
- [ ] CHK015 - Are length limits on names reported by the server stated, so the record cannot be filled by a hostile server? [Edge Case, Spec §Edge Cases]
- [ ] CHK016 - Is it stated that the synthetic fixtures are not evidence of a real run? [Assumption, Spec §Assumptions]

## Dependencies and Scope

- [ ] CHK017 - Is it stated that no existing output or record changes in this id (wiring is later)? [Scope, Spec §Clarifications]

## Notes

- `/speckit-implement` reads checklist state; it does not change the markers.
