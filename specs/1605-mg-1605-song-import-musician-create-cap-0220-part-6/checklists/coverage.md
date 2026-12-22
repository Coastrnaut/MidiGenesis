# Coverage Requirements Quality Checklist: MG-1605

**Purpose**: Unit tests for the requirements of a coverage-only feature (traceability, planted fault, no-change rule)
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement-quality criterion met; it does not mean implementation is done.

## Requirement Completeness

- [ ] CHK001 - Is every merged acceptance line (AC-7, AC-8) named with what it is merged into? [Completeness, Spec §Background]
- [ ] CHK002 - Is the test that holds the merged lines named exactly as registered? [Completeness, Spec §FR-001]
- [ ] CHK003 - Is the place where the coverage is recorded stated, and who writes the ledger note? [Completeness, Spec §Clarifications]
- [ ] CHK004 - Is what happens when a merged line has no holding check defined? [Gap, Spec §Edge Cases]

## Requirement Clarity

- [ ] CHK005 - Is "held by" defined as specific check lines, not the test as a whole? [Clarity, Spec §FR-001]
- [ ] CHK006 - Is the planted fault described precisely enough to reproduce (location and effect)? [Clarity, Spec §FR-002]
- [ ] CHK007 - Is "no product change" bounded (code, stored formats, test, CMake)? [Clarity, Spec §FR-003]

## Requirement Consistency

- [ ] CHK008 - Is FR-001a (equal to AC-3) consistent with the ledger fail text for AC-7 and AC-8? [Consistency, Spec §FR-001a]
- [ ] CHK009 - Do the user story scenarios match the checks that MG-1602's test makes (labels, starts, markers)? [Consistency, Spec §US1]

## Acceptance Criteria Quality

- [ ] CHK010 - Are SC-001..SC-003 countable or binary? [Measurability, Spec §SC]
- [ ] CHK011 - Is the pass/fail swing of the planted fault stated in both directions? [Measurability, Spec §SC-002]

## Scenario and Edge Coverage

- [ ] CHK012 - Is the no-estimate route (the old route, stored songs unchanged) covered by a requirement? [Coverage, Spec §FR-004]

## Non-Functional and Dependencies

- [ ] CHK013 - Is the offline, no-provider, no-spend nature of the test stated? [Assumption, Spec §Assumptions]
- [ ] CHK014 - Is the dependency on MG-1602's passed record and registration stated? [Dependency, Spec §Assumptions]

## Notes

- `/speckit-implement` reads checklist state but does not change markers.
