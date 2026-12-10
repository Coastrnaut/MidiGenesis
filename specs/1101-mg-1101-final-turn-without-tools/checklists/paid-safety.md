# Paid-Route Safety Requirements Checklist: Final turn without tools

**Purpose**: Unit tests for the requirements of MG-1101
**Created**: 2026-12-10
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement-quality criterion met; it does not mean the work is built.

## Requirement Completeness

- [ ] CHK001 - Is the number of extra requests bounded to exactly one per loop? [Completeness, Spec §FR-003]
- [ ] CHK002 - Is the content of the final request fully specified (what stays, what is removed, nothing added)? [Completeness, Spec §FR-002, §Clarifications]
- [ ] CHK003 - Are all final-reply outcomes enumerated with codes and reasons? [Completeness, Spec §FR-004, §FR-005]
- [ ] CHK004 - Is the budget reservation before the final send required, with the refusal behaviour? [Completeness, Spec §FR-006, §FR-007]
- [ ] CHK005 - Is the resume behaviour defined for both a recorded answer and a recorded dispatch without answer? [Completeness, Spec §FR-008]

## Requirement Clarity

- [ ] CHK006 - Is "worst case" of the final request defined (max output tokens at the provider price plus input estimate)? [Clarity, Spec §US3]
- [ ] CHK007 - Is it clear which callers turn the option on and that the default is off? [Clarity, Spec §FR-001, §Assumptions]
- [ ] CHK008 - Is the journal iteration number for the final request stated? [Clarity, Spec §FR-006]

## Requirement Consistency

- [ ] CHK009 - Is "never a retry" consistent across US2, FR-003 and the provider-refusal edge case? [Consistency]
- [ ] CHK010 - Is the success result for a valid final answer consistent between FR-004 and the Clarifications? [Consistency]

## Acceptance Criteria Quality

- [ ] CHK011 - Are send counts stated for every scenario (N+1, N, 0)? [Measurability, Spec §SC-001..004]
- [ ] CHK012 - Is "unchanged with the option off" measurable (tests and recorded fixtures)? [Measurability, Spec §SC-005]

## Scenario and Edge Case Coverage

- [ ] CHK013 - Are limit 1 and journal-less loops addressed? [Edge Case, Spec §Edge Cases]
- [ ] CHK014 - Is a provider refusing tool blocks without tools addressed without a fallback? [Edge Case, Spec §Edge Cases]

## Non-Functional (privacy, no silent switch)

- [ ] CHK015 - Is it stated that the final turn uses the same provider and model (no silent switch)? [Security, Spec §FR-002]
- [ ] CHK016 - Is it stated that no new user data reaches the provider in the final request? [Privacy, Spec §Clarifications]
- [ ] CHK017 - Are tests required to be mock only? [Security, Spec §FR-011]

## Dependencies

- [ ] CHK018 - Are MG-1078 (spy) and MG-1079 (reserve) named with what they provide? [Dependency, Spec §Input, §Assumptions]

## Notes

- `/speckit-implement` reads checklist state but does not modify markers.
