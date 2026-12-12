# Guard Rule and Trace Checklist: MG-2739

**Purpose**: requirements quality of the deleted-returned rule and the AC trace
**Created**: 2026-12-12
**Ownership**: `[x]` = reviewer judged the item met (lead brief: agent evaluates before analyze).

## Completeness

- [x] CHK001 Is the full list of guarded names (14 + 1) and, for each, its deleting feature and successor required? [Spec §FR-002]
- [x] CHK002 Is the defect line format specified, including the rule tag? [Spec §FR-001, data-model]
- [x] CHK003 Are all four source acceptance items required in the trace with a test or owner each? [Spec §FR-005, SC-003]

## Clarity

- [x] CHK004 Is "name match" defined (last path part, whole name, case-insensitive)? [Spec §Edge Cases, Clarifications]
- [x] CHK005 Is the choice not to restore the two scripts stated with its reason? [Clarifications, Assumptions]

## Consistency

- [x] CHK006 Is the docs rule's list kept separate so its behaviour is unchanged? [Spec §Edge Cases, research.md]
- [x] CHK007 Are CTest names, pass patterns and the allowlist stated as unchanged? [Spec §FR-004]

## Coverage

- [x] CHK008 Are hits inside allowed places (docs/lab, tests/r6/runner) and look-alike non-hits both covered? [Spec §US1, FR-003]
- [x] CHK009 Is the real-tree outcome (0 defects) stated as measurable? [Spec §SC-002]

## Notes

- 9/9 evaluated against spec.md, plan.md, research.md on 2026-12-12.
