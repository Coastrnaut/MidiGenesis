# Reference and Labels Requirements Quality Checklist: MG-887

**Purpose**: Requirements quality for amendment A2, the two labels and the reference change
**Created**: 2026-12-06
**Feature**: [spec.md](../spec.md)

Note: `[x]` means the reviewer judged the requirement-quality item met; `/speckit-implement` reads these markers only.

## Requirement Completeness

- [x] CHK001 Is the deciding definitions text quoted (TD 9 step 4 and V8 item 3)? [Completeness, Spec §FR-001]
- [x] CHK002 Are both affected passages named by full id with the label change for each? [Completeness, Spec §FR-002]
- [x] CHK003 Is the meaning of r under version 2 defined without reference to an implementation? [Clarity, Spec §Clarifications]
- [x] CHK004 Is the location of amendment A2 and its relation to A1 stated? [Completeness, Spec §Clarifications]
- [x] CHK005 Are the protocol additions (section 9 entry, version row, change-log row, frozen hashes) listed? [Completeness, Spec §FR-004]

## Consistency and Scope

- [x] CHK006 Is "the other 19 labels byte-identical" consistent with FR-005 and SC-002? [Consistency]
- [x] CHK007 Is the version-bump rule of the MG-887 scope reflected (a checker changes -> reference version 3)? [Consistency, Spec §Clarifications]
- [x] CHK008 Is the held-degree-5 case explicitly out of scope? [Scope, Spec §Edge Cases]
- [x] CHK009 Is the dev-only effect (no test-split number moves) stated measurably? [Measurability, Spec §SC-003]

## Scenario Coverage

- [x] CHK010 Are negative scenarios for step 4 required (outer voice, chord other than I (i))? [Coverage, Spec §US2]
- [x] CHK011 Is version 1 non-change required for both fixtures and reference output? [Coverage, Spec §US1, §US2]

## Dependencies and Assumptions

- [x] CHK012 Is the research recheck cited with its commit and file? [Assumption, Spec §Input]
- [x] CHK013 Is the clean-room constraint (no C++ checker read) and the Python-only location stated? [Non-Functional, Plan §Summary]
- [x] CHK014 Is the boundary with MG-882's own A1 text stated (A1 not edited here)? [Assumption, Spec §Assumptions]

## Review 2026-12-06

All 14 items reviewed against spec, plan and contract; 14/14 met (CHK013 is stated in the plan summary and the constitution check).
