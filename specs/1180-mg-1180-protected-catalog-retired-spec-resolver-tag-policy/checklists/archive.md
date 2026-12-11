# Archive Requirements Quality Checklist: Protected catalog, retired-spec resolver, tag policy

**Purpose**: Unit tests for the requirements of MG-1180 (catalog integrity, byte-exact resolution, fail-closed
behaviour, tag policy, protected paths, no deletion)
**Created**: 2026-12-11
**Feature**: [spec.md](../spec.md)

**Ownership**: `[x]` means the reviewer (the lead at merge) found the requirement-writing criterion met; it does not
mean implementation is done.

## Requirement Completeness

- [x] CHK001 - Are all fields of a retirement row named, each with a format rule? [Completeness, Spec §FR-001]
- [x] CHK002 - Is every source of the protected set named, and how rows join it? [Completeness, Spec §FR-002]
- [x] CHK003 - Are the finding codes for every failure of resolution and the catalog checks listed? [Completeness, Spec §FR-005, §FR-008]
- [x] CHK004 - Is the rollback of a retirement wave specified in terms of catalog rows? [Gap, Recovery, Spec Edge Cases]
- [x] CHK005 - Is the behaviour of the validators for features without retirement rows stated? [Completeness, Spec §FR-004]

## Requirement Clarity

- [x] CHK006 - Is "append-only" defined as an exact comparison against a named base revision? [Clarity, Spec §FR-003]
- [x] CHK007 - Is "archive tag" defined so that release tags are clearly outside the policy? [Clarity, Spec §FR-006]
- [x] CHK008 - Is "protected path" defined for folders as well as files (inside-a-folder rule)? [Clarity, Spec §FR-002]
- [x] CHK009 - Is "byte-identical resolution" stated with both SHA-256 and size? [Clarity, Spec §FR-004]

## Requirement Consistency

- [x] CHK010 - Do the spec's catalog fields, the data model and the CLI contract name the same fields and codes? [Consistency]
- [x] CHK011 - Are the approvals recorded in a way consistent with MG-1086's authorization record? [Consistency, Dependency]
- [x] CHK012 - Do the test names follow the plain-name rule (no round prefix) used by later Round 8 features? [Consistency, Plan]

## Acceptance Criteria Quality

- [x] CHK013 - Can each success criterion be measured from test logs or a single command output? [Measurability, Spec §SC-001..SC-005]
- [x] CHK014 - Does SC-002 name exactly which negative cases are counted? [Measurability, Spec §SC-002, §FR-008]

## Scenario and Edge Case Coverage

- [x] CHK015 - Are shallow or partial clones and later renames of retired folders covered? [Coverage, Spec Edge Cases]
- [x] CHK016 - Is a protected path changed in place (not retired) covered by a requirement? [Coverage, Gap]

## Non-Functional Requirements

- [x] CHK017 - Are exit codes, the time bound and the no-network rule stated as requirements? [Non-Functional, Spec §FR-005, §FR-013]

## Dependencies and Assumptions

- [x] CHK018 - Are the start conditions (rc.2, unpark, X06, owner amendment, MG-1003 and MG-1086 passed) stated? [Assumption]
- [x] CHK019 - Is the gating of the resolver as a product change, separate from docs work, stated? [Dependency, Spec §FR-011]

## Notes

- `/speckit-implement` reads checklist state and never changes markers.
