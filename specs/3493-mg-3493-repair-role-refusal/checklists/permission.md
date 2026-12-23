# Permission Requirements Checklist: MG-3493 Repair refused for a role without permission

**Purpose**: Unit tests for the requirements writing of MG-3493
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

**Ownership note**: `[x]` means the reviewer judged the requirements-quality criterion met, not that it is built.
`/speckit-implement` reads these markers but never changes them.

## Requirement Completeness

- [x] CHK001 - Is the permission rule stated so each role's outcome can be derived? [Completeness, Spec §FR-003]
- [x] CHK002 - Is the refusal's full content specified? [Completeness, Spec §Clarifications]
- [x] CHK003 - Is the order of the new check relative to MG-1057's refusals stated? [Completeness, Spec §FR-002]

## Requirement Clarity

- [x] CHK004 - Is the code name given exactly? [Clarity, Spec §FR-002]
- [x] CHK005 - Is "the person's result" defined so equality is checkable? [Clarity, Spec §FR-004]

## Requirement Consistency

- [x] CHK006 - Do the planted cases in the plan match the acceptance tests' meaning (they must fail through the same oracle)? [Consistency, Plan §Test plan]
- [x] CHK007 - Is the rule consistent with the role contracts' own limits? [Consistency, Assumption]

## Acceptance Criteria Quality

- [x] CHK008 - Is a named test and planted case given for each AC? [Measurability, Spec §FR-006]
- [x] CHK009 - Are SC-001..SC-003 countable? [Measurability]

## Scenario and Edge Case Coverage

- [x] CHK010 - Are unknown role ids covered? [Edge Case]
- [x] CHK011 - Is the case where the finding has no repair preview (repair.unavailable) for a non-permitted role covered? [Gap]
- [x] CHK012 - Is the audition path's exclusion stated? [Scope, Spec §Edge Cases]

## Non-Functional and Scope

- [x] CHK013 - Is offline / Qt-free / no provider stated? [Spec §FR-006]
- [x] CHK014 - Is it stated whether any studio or MCP surface changes? [Gap]

## Notes

- Review 2026-12-22: 14/14 ticked after fixes. CHK006: the plan's planted wording was unclear; rewritten (test-side
  stand-ins through the same expected-table comparison, no product test switch). CHK011: no-preview case added.
  CHK014: no surface changes stated in Edge Cases. CHK007: role.h says roles never mutate; the rule only narrows.
