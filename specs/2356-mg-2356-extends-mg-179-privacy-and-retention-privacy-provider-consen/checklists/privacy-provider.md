# Privacy-provider Requirements Checklist: MG-2356

**Purpose**: Requirements quality for notice truthfulness, the rights condition and the composition disclosure
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement quality met; it does not mean the work is done.

## Requirement Completeness

- [x] CHK001 Are all inputs that the staleness check compares listed? [Completeness, Spec §Clarifications, §FR-001]
- [x] CHK002 Is the outcome for missing and extra lines specified, not only changed text? [Completeness, Spec §FR-001]
- [x] CHK003 Are retention facts, source and date in the comparison? [Completeness, Spec §Edge Cases]
- [x] CHK004 Is the exact wording of the rights line fixed? [Completeness, Spec §FR-002, contracts/notice-checks.md]
- [x] CHK005 Is the mapping from each sent summary part to notice words defined for all seven parts? [Completeness, Spec §FR-004, research.md]

## Requirement Clarity

- [x] CHK006 Is "imported material" defined by reference to an existing rule? [Clarity, Spec §Assumptions]
- [x] CHK007 Is the rights line's placement and sent flag stated? [Clarity, Spec §FR-002]
- [x] CHK008 Is "current" defined (empty result)? [Clarity, Spec §FR-001]

## Requirement Consistency

- [x] CHK009 Is FR-003 (unchanged by default) consistent with SC-002 (4 provider kinds)? [Consistency]
- [x] CHK010 Do US2/AC3 (offline: no rights line) and FR-002 (only when the provider sends) agree? [Consistency]
- [x] CHK011 Do the summary field names match MG-2480's (metre, track_summaries)? [Consistency, Spec §FR-004]

## Acceptance Criteria Quality

- [x] CHK012 Is each SC countable (11 of 11, 4 of 4, 3 of 3)? [Measurability, Spec §SC-001..004]
- [x] CHK013 Is each planted fault named with its expected outcome? [Measurability, Spec §FR-005]

## Scenario and Edge Case Coverage

- [x] CHK014 Is the reordered-lines case covered? [Edge Case, Spec §Edge Cases]
- [x] CHK015 Is the empty (offline) summary case covered for certification? [Edge Case, Spec §Edge Cases]
- [x] CHK016 Is the shared-title case covered by the title line? [Coverage, Spec §US3/AC3]

## Privacy and Non-Functional

- [x] CHK017 Is it stated that no provider, key or network is used in the checks and tests? [Privacy, Spec §FR-005]
- [x] CHK018 Is it stated that nothing is written and musical work is never removed? [Privacy, Spec §FR-006]
- [x] CHK019 Is the no-silent-fallback and consent rule left unchanged and said so? [Constitution, plan.md §Constitution Check]

## Dependencies and Scope

- [x] CHK020 Is the studio-window refresh named as a split for another slot? [Scope, Spec §Assumptions]

## Notes

- `/speckit-implement` reads this checklist but does not change its markers.
