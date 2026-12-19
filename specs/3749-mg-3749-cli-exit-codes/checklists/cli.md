# Exit-Code Contract Checklist: MG-3749

**Purpose**: Unit tests for the requirements of the exit-code contract
**Created**: 2026-12-19
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer found the requirement-quality criterion met; it does not mean the code is done.

## Requirement Completeness

- [ ] CHK001 - Is every command in scope named? [Completeness, Spec §FR-001]
- [ ] CHK002 - Is every exit code number given a meaning, including 3, 4, 6 and 7? [Completeness, Spec §FR-004, §Key Entities]
- [ ] CHK003 - Is the documentation of the codes in the usage text required? [Completeness, Spec §FR-007]

## Requirement Clarity

- [ ] CHK004 - Is "bad argument" defined by a list of concrete situations? [Clarity, Spec §FR-002]
- [ ] CHK005 - Is "refusal by a rule" distinguished from a malformed input file? [Clarity, Spec §FR-003, §Edge Cases]
- [ ] CHK006 - Is the treatment of request fields outside the contract versus fields that conflict with an option stated? [Clarity, Spec §Clarifications]

## Requirement Consistency

- [ ] CHK007 - Are the codes consistent with the codes MG-3748 uses for unknown lanes and selectors? [Consistency, Spec §Assumptions]
- [ ] CHK008 - Are the `chart check` verdict codes (5 fail, 7 unknown) reconciled with the table? [Consistency, Spec §Edge Cases]

## Scenario and Edge Case Coverage

- [ ] CHK009 - Is the case of a missing required option covered? [Coverage, Spec §Edge Cases]
- [ ] CHK010 - Is the automatic profile choice of `analyze` (no `--weights`) kept out of the failure rule? [Edge Case, Gap]

## Acceptance Criteria Quality

- [ ] CHK011 - Can SC-001..SC-003 be checked by exit codes and message text alone? [Measurability, Spec §SC-001..SC-003]
- [ ] CHK012 - Is the message content required for the bad-argument cases (the option, the value, the lane codes)? [Measurability, Spec §FR-005, §FR-006]

## Dependencies and Assumptions

- [ ] CHK013 - Are the out-of-scope commands named so the boundary is clear? [Assumption, Spec §Assumptions]
- [ ] CHK014 - Is the impact on existing callers (scripts that branch on 2, 4, 5) addressed? [Dependency, Gap]

## Notes

- `/speckit-implement` reads checklist state but does not modify markers.
