# Equivalence and CLI Contract Checklist: studio theory fixtures check, write-manifest, check-definitions (MG-926)

**Purpose**: Unit tests for the requirements of the check port (same problem strings, planted cases, verdicts, exit
codes, inputs) before analyze and implement
**Created**: 2026-12-07
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement-quality criterion met; it does not mean the code is done.

## Requirement Completeness

- [x] CHK001 - Are all validity.py problem sources of `check` enumerated (definitions, files, set hash, labels, counts, regeneration)? [Completeness, Spec §FR-001]
- [x] CHK002 - Are the seven `check` self-test cases and three `check-definitions` cases named with their expected reasons? [Completeness, Spec §US1, §US2, §FR-002, §FR-003]
- [x] CHK003 - Are write-manifest's refusal conditions and its carried fields specified? [Completeness, Spec §FR-004, §Clarifications]
- [x] CHK004 - Is every result field specified per action? [Completeness, Spec §FR-005]
- [x] CHK005 - Are exit and error codes given for every failure? [Completeness, Spec §FR-006]
- [x] CHK006 - Is the evidence log named? [Completeness, Spec §FR-010]

## Requirement Clarity

- [x] CHK007 - Is "same problem strings" defined as identical text and order? [Clarity, Spec §FR-001]
- [x] CHK008 - Is the verdict convention (outcome with exit 0) stated and justified? [Clarity, Spec §Assumptions]
- [x] CHK009 - Is the planted byte case's expected reason given literally? [Clarity, Spec §US1, §SC-001]

## Requirement Consistency

- [x] CHK010 - Do the exit codes in the stories, FR-006 and the contract agree (0 verdicts, 5 refusal)? [Consistency]
- [x] CHK011 - Is write-manifest's output location consistent between the story, clarification and FR-004 (under --out, never the repository)? [Consistency]

## Acceptance Criteria Quality

- [x] CHK012 - Is every success criterion a mechanical comparison or a named CTest? [Measurability, Spec §SC-001..005]
- [x] CHK013 - Is the write-manifest byte compare against the committed manifest and dev files an acceptance criterion? [Acceptance Criteria, Spec §SC-003]

## Scenario and Edge Case Coverage

- [x] CHK014 - Are labels without note lists and labels claiming existing pieces covered? [Edge Case, Spec §Edge Cases]
- [x] CHK015 - Is the >200 problem case addressed? [Edge Case, Spec §Edge Cases]
- [x] CHK016 - Is the no-regeneration mode defined for the self test and for planted copies? [Coverage, Spec §Clarifications]

## Non-Functional, Independence and Inputs

- [x] CHK017 - Is independence from the product checker and key estimator stated, with the frozen Pearson procedure distinguished from the product estimator? [Completeness, Spec §FR-007, §FR-003]
- [x] CHK018 - Is the absence of clock, host and absolute path stated? [Completeness, Spec §FR-005]
- [x] CHK019 - Are test inputs restricted to the committed tree and planted copies? [Coverage, Spec §FR-009]
- [x] CHK020 - Is a performance target given for the regenerating check? [Non-Functional, Spec §SC-005]

## Dependencies and Assumptions

- [x] CHK021 - Is the dependency on MG-924's generator and detector documented? [Dependency, Spec §Input]
- [x] CHK022 - Is the continued role of validity.py as reference until MG-963..965 stated? [Assumption, Spec §Assumptions]

## Notes

- Evaluated by the group agent right after generation; spec fixes in the same step (FR-005 check fields, SC-005).
