# Role Tools and Dispatch Record Requirements Checklist: MG-2172

**Purpose**: Unit tests for the requirements of the critic tool set and the role dispatch record
**Created**: 2026-12-19
**Feature**: [spec.md](../spec.md)

**Ownership**: `[x]` means the reviewer judged the requirement-quality criterion met; it does not mean the code is done.

## Requirement Completeness

- [ ] CHK001 - Are both new critic tools named with their registry names and classes? [Completeness, Spec §FR-001]
- [ ] CHK002 - Is the binding of each new tool (workspace, session or both) stated? [Completeness, Spec §FR-002, §FR-003]
- [ ] CHK003 - Is the full list of never-run reasons enumerated? [Completeness, Spec §FR-005]
- [ ] CHK004 - Is the set of roles that must be accounted for defined by a named source? [Completeness, Spec §Clarifications]
- [ ] CHK005 - Is the location and name of the dispatch section in the session record specified? [Completeness, Contract]

## Requirement Clarity

- [ ] CHK006 - Is the cap stated as a number, and is its relation to the owner's 20-tool rule explained? [Clarity, Spec §FR-001]
- [ ] CHK007 - Is "dispatched" defined (turn came, also with no proposal)? [Clarity, Spec §Edge Cases]
- [ ] CHK008 - Is the order of both lists specified? [Clarity, Spec §Clarifications, Data model]
- [ ] CHK009 - Is the precedence among several applicable reasons specified? [Clarity, Spec §FR-006a]

## Requirement Consistency

- [ ] CHK010 - Do the reasons in the clarifications, FR-005, FR-006a and the data model match exactly? [Consistency]
- [ ] CHK011 - Is the reviewer's treatment consistent between the edge cases and the clarifications? [Consistency]
- [ ] CHK012 - Is the critic's tool count in the plan (12) consistent with the cap requirement (at most 16)? [Consistency, Plan]

## Acceptance Criteria Quality

- [ ] CHK013 - Does each AC map to a named test with a stated failing (planted) case? [Measurability, Spec §SC-001..004]
- [ ] CHK014 - Are the four tested session states for the dispatch record named? [Measurability, Spec §US2]

## Scenario and Edge Case Coverage

- [ ] CHK015 - Are cancelled, awaiting-approval, failed and not-yet-run sessions covered by requirements? [Coverage, Spec §FR-005]
- [ ] CHK016 - Is the behaviour for an unknown or duplicated role in a record specified? [Edge Case, Spec §FR-007]
- [ ] CHK017 - Is the critique check's behaviour defined when the bound song cannot be read or the project id differs? [Exception Flow, Contract]

## Non-Functional, Privacy and Claims

- [ ] CHK018 - Is it stated that the model never chooses a project, session or path for the new tools? [Security, Spec §FR-002]
- [ ] CHK019 - Is the statistics-only content scope's effect on the new tools stated? [Privacy, Spec §Edge Cases]
- [ ] CHK020 - Is the no-benefit-claim rule stated as a requirement? [Claims, Spec §FR-008]
- [ ] CHK021 - Is offline, Qt-free operation of the dispatch record stated? [Constraint, Spec §Assumptions, Plan]

## Dependencies and Assumptions

- [ ] CHK022 - Are the predecessor features of the two tools (MG-747, MG-751) and the coordinator (MG-218) named? [Dependency]
- [ ] CHK023 - Is the effect on pinned goldens of the role tool sets acknowledged? [Dependency, Plan]

## Notes

- `/speckit-implement` reads the checklist state; it does not change the markers.
