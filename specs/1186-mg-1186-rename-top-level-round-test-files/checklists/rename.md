# Rename Requirements Checklist: top-level round test files

**Purpose**: Unit tests for the requirements of MG-1186 (names, readers, unchanged test list, path map, frozen files, ratchet)
**Created**: 2026-12-10
**Feature**: [spec.md](../spec.md)

**Note**: `[x]` means the reviewer judged the requirement-quality item met; it does not mean the work is implemented.

## Requirement Completeness

- [ ] CHK001 - Are the 22 old paths and their new names listed in the spec folder so "a name describing what it tests" is decided before implement? [Completeness, Spec §FR-001]
- [ ] CHK002 - Are all live readers enumerated (include sites with their counts, batch-file comments, live docs)? [Completeness, Spec §FR-002]
- [ ] CHK003 - Is the path map's file name consistent with the shared folder's naming rule for engineering files (`engineering-*`)? [Consistency, Spec §FR-004, Clarifications]
- [ ] CHK004 - Is the treatment of docs/lab mentions outside docs/lab/engineering (research-owned) stated? [Gap, Spec §FR-002, §FR-005]

## Requirement Clarity

- [ ] CHK005 - Is "two CMake include sites" accurate, or does FR-002 need the true count of include lines? [Clarity, Spec §FR-002]
- [ ] CHK006 - Is "content changes only in comments and internal variable names" bounded so test names, labels and commands are explicitly excluded? [Clarity, Spec §FR-001, §FR-003]
- [ ] CHK007 - Is "by the number of removed live lines" for the ratchet defined against a named measurement (MG-1184 inventory before and after)? [Clarity, Spec §FR-006]
- [ ] CHK008 - Is the question of whether the round3_ux include is live resolved in the spec or plan with evidence? [Ambiguity, Edge Cases, Clarifications]

## Requirement Consistency

- [ ] CHK009 - Do the counts agree everywhere (22 files; the backlog scope line says 21)? [Consistency, Spec §FR-001, §SC-001]
- [ ] CHK010 - Does FR-006 ("0 live matches for the paths and include lines") agree with the edge case that 14 test-name lines keep round markers until MG-1165? [Consistency, Spec §FR-006, Edge Cases]
- [ ] CHK011 - Are FR-007 and the Clarifications on inactive includes the same rule? [Consistency, Spec §FR-007]

## Acceptance Criteria Quality

- [ ] CHK012 - Is SC-002 tied to a named preset and to both the count and the sorted name list? [Measurability, Spec §SC-002, §FR-003]
- [ ] CHK013 - Is SC-004 measurable by a named command (`mg_ledger registration-unchanged`, `mg_ledger validate`)? [Measurability, Spec §SC-004, US2]
- [ ] CHK014 - Is SC-001's "carry a round marker" defined by MG-1184's word lists? [Clarity, Spec §SC-001]

## Scenario and Edge Case Coverage

- [ ] CHK015 - Is the name-collision case covered with a rule for choosing another name? [Coverage, Edge Cases]
- [ ] CHK016 - Are registration-listed or hash-pinned files covered with a check before renaming? [Coverage, Edge Cases]
- [ ] CHK017 - Are files that register no test (comment-only) covered? [Gap, Edge Case]

## Dependencies and Assumptions

- [ ] CHK018 - Are the dependencies on MG-1184/1185 (inventory, ratchet) and MG-1033 (names) stated? [Dependency, Assumptions]
- [ ] CHK019 - Is the assumption that Linux and macOS register the same file set stated? [Assumption]
