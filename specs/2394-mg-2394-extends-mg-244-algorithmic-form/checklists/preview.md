# Template Preview Requirements Checklist: MG-2394

**Purpose**: Unit tests for the requirements of the kept line in the form-template preview
**Created**: 2026-12-20
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement-quality item satisfied; it does not mean implementation is done.

## Requirement Completeness

- [ ] CHK001 - Are all kept features (preset, key, tempo, metre, instruments) listed with their exact wording? [Completeness, Spec §FR-001]
- [ ] CHK002 - Is the value for a song without a preset defined? [Edge Case, Spec §US1 scenario 3]
- [ ] CHK003 - Is the singular wording for a one-track song defined? [Edge Case, Gap]
- [ ] CHK004 - Is it required that the kept values are data as well as text? [Completeness, Spec §FR-003]

## Requirement Clarity

- [ ] CHK005 - Are key spelling, tempo rounding and line position defined? [Clarity, Spec §Clarifications]
- [ ] CHK006 - Is "preset" defined as a concrete stored value? [Clarity, Spec §Assumptions]

## Requirement Consistency

- [ ] CHK007 - Is the claim "kept" consistent with what is really kept (the stored plan is explicitly not claimed)? [Consistency, Spec §Edge Cases, §FR-002]
- [ ] CHK008 - Are the template names in the stories and success criteria the real catalogue ids? [Consistency, Spec §US1, §SC-001]

## Acceptance Criteria Quality

- [ ] CHK009 - Does the acceptance scenario give the exact expected line for the planted song? [Measurability, Spec §US1 scenario 1]
- [ ] CHK010 - Is the planted-revert failure of backlog.r8_121.ac01 stated? [Acceptance Criteria, Spec §US1 scenario 5]

## Scenario and Edge Coverage

- [ ] CHK011 - Are metre mismatch, tempo changes and key changes addressed? [Coverage, Spec §Edge Cases]
- [ ] CHK012 - Is it required that every other preview line, storing and locks stay unchanged? [Compatibility, Spec §FR-004]

## Non-Functional

- [ ] CHK013 - Are determinism and the GUI-free core stated? [Non-Functional, Spec §FR-005, §SC-003]

## Notes

- `/speckit-implement` reads checklist state but does not modify markers.
