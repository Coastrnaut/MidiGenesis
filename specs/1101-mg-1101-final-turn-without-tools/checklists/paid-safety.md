# Paid-Route Safety Requirements Checklist: Final turn without tools

**Purpose**: Unit tests for the requirements of MG-1101
**Created**: 2026-12-10
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement-quality criterion met; it does not mean the work is built.

## Requirement Completeness

- [x] CHK001 - Is the number of extra requests bounded to exactly one per loop? [Completeness, Spec §FR-003]
- [x] CHK002 - Is the content of the final request fully specified (what stays, what is removed, nothing added)? [Completeness, Spec §FR-002, §Clarifications]
- [x] CHK003 - Are all final-reply outcomes enumerated with codes and reasons? [Completeness, Spec §FR-004, §FR-005]
- [x] CHK004 - Is the budget reservation before the final send required, with the refusal behaviour? [Completeness, Spec §FR-006, §FR-007]
- [x] CHK005 - Is the resume behaviour defined for both a recorded answer and a recorded dispatch without answer? [Completeness, Spec §FR-008]

## Requirement Clarity

- [x] CHK006 - Is "worst case" of the final request defined (max output tokens at the provider price plus input estimate)? [Clarity, Spec §US3]
- [x] CHK007 - Is it clear which callers turn the option on and that the default is off? [Clarity, Spec §FR-001, §Assumptions]
- [x] CHK008 - Is the journal iteration number for the final request stated? [Clarity, Spec §FR-006]

## Requirement Consistency

- [x] CHK009 - Is "never a retry" consistent across US2, FR-003 and the provider-refusal edge case? [Consistency]
- [x] CHK010 - Is the success result for a valid final answer consistent between FR-004 and the Clarifications? [Consistency]

## Acceptance Criteria Quality

- [x] CHK011 - Are send counts stated for every scenario (N+1, N, 0)? [Measurability, Spec §SC-001..004]
- [x] CHK012 - Is "unchanged with the option off" measurable (tests and recorded fixtures)? [Measurability, Spec §SC-005]

## Scenario and Edge Case Coverage

- [x] CHK013 - Are limit 1 and journal-less loops addressed? [Edge Case, Spec §Edge Cases]
- [x] CHK014 - Is a provider refusing tool blocks without tools addressed without a fallback? [Edge Case, Spec §Edge Cases]

## Non-Functional (privacy, no silent switch)

- [x] CHK015 - Is it stated that the final turn uses the same provider and model (no silent switch)? [Security, Spec §FR-002]
- [x] CHK016 - Is it stated that no new user data reaches the provider in the final request? [Privacy, Spec §Clarifications]
- [x] CHK017 - Are tests required to be mock only? [Security, Spec §FR-011]

## Dependencies

- [x] CHK018 - Are MG-1078 (spy) and MG-1079 (reserve) named with what they provide? [Dependency, Spec §Input, §Assumptions]

## Notes

- Review 2026-12-10 (agent, before analyze): 18/18 met after one fix: CHK015 FR-002 now names the same provider and
  forbids another provider or a fallback.

- `/speckit-implement` reads checklist state but does not modify markers.
