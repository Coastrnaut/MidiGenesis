# Requirements Quality Checklist: MG-3497 7/8 groupings by role

**Purpose**: Validate the MG-3497 requirements before the verification run
**Created**: 2026-12-21
**Feature**: [spec.md](../spec.md)

`[x]` means the reviewer judged the requirement-quality criterion satisfied; `/speckit-implement` reads these markers
but does not change them.

## Requirement Completeness

- [ ] CHK001 - Are the compared roles named, including how other parts join the comparison? [Completeness, Spec §Clarifications 2026-12-12]
- [ ] CHK002 - Is every count read from the notes listed (kicks, kick accents, snares, hats, hat accents)? [Completeness, Spec §FR-002]
- [ ] CHK003 - Are locked hats and the report of the rewrite specified? [Completeness, Spec §Clarifications]

## Requirement Clarity

- [ ] CHK004 - Is a "stated place" defined in measurable units with an example for both groupings? [Clarity, Spec §FR-006]
- [ ] CHK005 - Is the valid range of hats per unit and its refusal stated? [Clarity, Spec §FR-001, §Edge Cases]

## Requirement Consistency

- [ ] CHK006 - Are the exit codes the same in the spec and in the command's documentation? [Consistency, Spec §FR-005]
- [ ] CHK007 - Is "every kick and bass note kept" (AC-3) consistent with the rewrite replacing only hats? [Consistency, Spec §US1.3, §FR-003]

## Scenario and Edge Coverage

- [ ] CHK008 - Are bad groupings (different bar lengths, non-numeric, empty) covered with a code? [Edge Case, Spec §Edge Cases]
- [ ] CHK009 - Is the unchanged output at one hat per unit stated? [Edge Case, Spec §Edge Cases, §SC-002]

## Acceptance Criteria Quality

- [ ] CHK010 - Are the tests that must pass named, with who runs them? [Measurability, Spec §SC-001]
- [ ] CHK011 - Do the acceptance scenarios have Given, When and Then? [Measurability, Spec §US1]

## Notes

- Reviewed against spec.md, plan.md and research.md before `/speckit-analyze`.
