# Scores Requirements Checklist: MG-3527

**Purpose**: Unit tests for the requirements on unknown reporting, composite exclusion, chart scorer byte identity,
descriptor versioning and golden migration
**Created**: 2026-12-18
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged that the requirement-quality criterion is met. It does not mean the work is
implemented.

## Requirement Completeness

- [ ] CHK001 - Is the exact missing-input condition defined for each of the four metrics? [Completeness, Spec "What this would change" table, FR-001]
- [ ] CHK002 - Are the reason strings fixed word for word, and the same in spec and contract? [Consistency, Spec §US1, contracts/metric-unknown.md]
- [ ] CHK003 - Is the format of a cap scope note defined, and is every capped metric named? [Clarity, Spec §FR-003, Research R4]
- [ ] CHK004 - Does the spec define which outputs a composite uses to list what it left out, and whether reasons travel with the list? [Ambiguity, Spec §FR-002, §US2]
- [ ] CHK005 - Is the set of chart scorer outputs and inputs under byte comparison named? [Completeness, Spec §FR-006, Research R2]

## Requirement Clarity and Consistency

- [ ] CHK006 - Is it stated where the old fallback value lives and who may read it, without contradicting "never a default"? [Consistency, Spec §FR-001, Clarifications]
- [ ] CHK007 - Are version 1 and version 2 of the descriptor rule each defined, with the default stated? [Clarity, Spec §FR-004, Research R3]
- [ ] CHK008 - Is the confidence-field exclusion stated consistently (spec, plan, data model)? [Consistency, Spec §FR-007]

## Acceptance Criteria Quality

- [ ] CHK009 - Is "one case per listed metric" mapped to named planted songs? [Measurability, Spec §US1, SC-001]
- [ ] CHK010 - Is the migration evidence defined (old and new values side by side, per affected composite and per descriptor rule)? [Measurability, Spec §FR-004, §FR-005]
- [ ] CHK011 - Is the stop condition for a chart byte mismatch stated as a requirement, not only in the plan? [Completeness, Spec §FR-006]

## Edge Cases

- [ ] CHK012 - Is the behaviour defined when every weighted metric of a composite is unknown? [Edge Case, Gap]
- [ ] CHK013 - Are empty and drums-only songs, and metrics already unknown for another reason, addressed? [Edge Case, Spec Edge Cases]

## Dependencies and Assumptions

- [ ] CHK014 - Is the assumption that the chart scorer's conditions contain the new ones stated, with the step that proves it before code changes? [Assumption, Spec Assumptions, Research R2]
- [ ] CHK015 - Are historical evidence records excluded from regeneration? [Dependency, Research R5]
- [ ] CHK016 - Are the follow-up candidates recorded as out of scope? [Scope, Spec Follow-up candidates]

## Notes

- `/speckit-implement` reads this checklist but does not change it.
