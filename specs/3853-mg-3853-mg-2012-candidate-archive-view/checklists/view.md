# View Checklist: candidate archive view (MG-3853)

**Purpose**: Requirement quality of the archive view, the not_draft fixture, opening as a draft, refusals,
keyboard/accessibility, read only/offline and evidence
**Created**: 2026-12-21
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement-quality item satisfied; it does not mean the code is done.

## Requirement Completeness

- [x] CHK001 - Are the columns of a kept-member row (place, candidate, branch, highest similarity) all specified? [Completeness, Spec §FR-002]
- [x] CHK002 - Is the wording of each left-out reason (similar, not_draft, content) and its code specified? [Completeness, Spec §FR-003]
- [x] CHK003 - Is the not_draft fixture defined well enough to build (what is stored, which branch)? [Completeness, Spec §FR-006]
- [x] CHK004 - Are the steps of "Open as draft" (re-check the branch head, then ask the studio to open it) stated? [Completeness, Spec §FR-004]
- [x] CHK005 - Are the status texts after choosing, after a refusal and after opening named? [Gap, Contract]

## Requirement Clarity

- [x] CHK006 - Is "highest similarity to another member" defined, including the one-member case? [Clarity, Spec §FR-002, Edge Cases]
- [x] CHK007 - Is the similarity limit's range, step, default and meaning (at or above is too alike) stated? [Clarity, Spec §FR-001]
- [x] CHK008 - Is "the candidates shown" defined as the filtered rows in shown order? [Clarity, Spec §Clarifications]
- [x] CHK009 - Is the precision of similarity values fixed (three decimals)? [Clarity, Spec §FR-002]

## Requirement Consistency

- [x] CHK010 - Do the spec's branch-switch wording (FR-005, Clarifications) and the research decision R2 agree? [Consistency]
- [x] CHK011 - Are the reason codes the same in spec, contract and data model (similar, not_draft, content, archive.moved)? [Consistency]
- [x] CHK012 - Are the key letters in the spec and the contract the same and free of the browser's existing letters? [Consistency, Spec §US3]

## Acceptance Criteria Quality

- [x] CHK013 - Is SC-001's expected count (4 kept, 2 similar, 1 not_draft) stated against a named fixture? [Measurability, Spec §SC-001]
- [x] CHK014 - Is "nothing is written" measurable (the event count is unchanged)? [Measurability, Spec §US2]
- [x] CHK015 - Is a planted fault named that the evidence must catch? [Measurability, Spec §SC-004]

## Scenario and Edge Case Coverage

- [x] CHK016 - Are the no-candidate and one-candidate cases covered? [Coverage, Edge Cases]
- [x] CHK017 - Is a member whose branch moved after the choice covered with its code? [Coverage, Spec §US2]
- [x] CHK018 - Is a refused choice (unreadable record, bad limit) covered with its code and an unchanged table? [Coverage, Spec §FR-009]
- [x] CHK019 - Is the behaviour for a selected left-out row (Open as draft disabled, why) specified? [Coverage, Spec §US2]
- [x] CHK020 - Is a refused branch switch in the studio covered? [Coverage, Spec §FR-005]

## Non-Functional Requirements

- [x] CHK021 - Are keyboard route, accessible names and descriptions required for every new control? [Accessibility, Spec §FR-007]
- [x] CHK022 - Is each row's accessible text required to state the whole row in words, never colour alone? [Accessibility, Spec §US3]
- [x] CHK023 - Are read only and offline (no write, no provider) stated? [Privacy, Spec §FR-008]
- [x] CHK024 - Is a size bound stated for the choice (the library's 100 candidates within 1 s)? [Performance, Plan]

## Dependencies & Assumptions

- [x] CHK025 - Is the existing MG-1456 archive table and its test stated as unchanged? [Assumption, Spec §Assumptions]
- [x] CHK026 - Is the dependency on MG-2012's library (unchanged rule) and MG-382's branch switch stated? [Dependency, Spec §Assumptions, Research R2]
- [x] CHK027 - Are the evidence tests named (core check and GUI slot names)? [Traceability, Plan]

## Notes

- `/speckit-implement` reads checklist state but does not change markers.
