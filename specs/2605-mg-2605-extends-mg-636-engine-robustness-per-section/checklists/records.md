# Fallback Record Requirements Quality Checklist: refusal stage and separate codes

**Purpose**: Validate the record requirements before implementation
**Created**: 2026-12-20
**Feature**: [spec.md](../spec.md)

**Ownership**: `[x]` means the reviewer judged the requirements-quality criterion met; it does not mean the code is done.

## Requirement Completeness

- [ ] CHK001 - Is the stage rule stated so that every possible code maps to exactly one stage? [Completeness, Spec §FR-001, §Edge Cases]
- [ ] CHK002 - Are both the success and the left-silent outcomes required to keep the original code, message and stage? [Completeness, Spec §FR-002, §US1 scenario 5]
- [ ] CHK003 - Is the compile row required to carry code and stage separately from the announcement code? [Completeness, Spec §FR-003]

## Requirement Clarity

- [ ] CHK004 - Are "validation codes" and "compiler codes" defined in terms a reader can map to actual code families? [Clarity, Spec §Assumptions]
- [ ] CHK005 - Is the announcement code named exactly? [Clarity, Spec §FR-003]

## Requirement Consistency

- [ ] CHK006 - Is the unchanged-behaviour promise (fallback still writes validation refusals) consistent with the criterion's "never masks"? [Consistency, Spec §Clarifications, §FR-002]
- [ ] CHK007 - Do the compiler and the song engine use one rule (no divergent classification)? [Consistency, Spec §FR-004]

## Acceptance Criteria Quality

- [ ] CHK008 - Is the failure the check must catch (a success that drops code or stage) stated? [Measurability, Spec §FR-006]
- [ ] CHK009 - Is the CTest name given exactly? [Traceability, Spec §FR-006]

## Scenario and Edge Case Coverage

- [ ] CHK010 - Are planted refusals of both stages covered, including an unknown engine? [Coverage, Spec §US1 scenarios 1-2]
- [ ] CHK011 - Is the no-fallback case covered (no record)? [Coverage, Spec §US1 scenario 4]
- [ ] CHK012 - Is the strict-compile path addressed? [Edge Case, Spec §Edge Cases]

## Non-Functional, Dependencies and Assumptions

- [ ] CHK013 - Are the unchanged surfaces (text, notes, JSON, notes of the score) listed? [Non-Functional, Spec §FR-005]
- [ ] CHK014 - Is the reason for not adding a JSON field recorded? [Assumption, Spec §Assumptions]
- [ ] CHK015 - Are MG-636 and the compile fallback rows named as dependencies? [Dependency, Spec §Dependencies]

## Notes

- `/speckit-implement` reads the checklist state; it does not change the markers.
