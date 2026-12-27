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

## Review notes (2026-12-22, per item)

- CHK001: Clarifications Q1 lists every compared input; FR-001.
- CHK002: FR-001 (missing and extra lines).
- CHK003: Edge Cases and FR-001 (retention facts, source, date); FR-001 now also names recipient_header (fixed in this commit).
- CHK004: contracts/notice-checks.md fixes the exact sentence; FR-002 states its content.
- CHK005: FR-004 and research.md map all seven parts to the words required.
- CHK006: Assumptions (MG-3449 definition, metadata source values).
- CHK007: FR-002 and Clarifications Q3 (after score_context, sent flag false).
- CHK008: FR-001 (empty result = current).
- CHK009: FR-003 and SC-002 agree (default flag off, 4 provider kinds unchanged).
- CHK010: US2/AC3 and FR-002 agree (only when the provider sends).
- CHK011: FR-004 uses the MG-2480 names metre and track_summaries.
- CHK012: SC-001..004 are counts.
- CHK013: FR-005 names the three planted faults and "caught".
- CHK014: Edge Cases (reordered lines stay current).
- CHK015: Edge Cases (empty summary passes).
- CHK016: US3/AC3 (title covered by the title line).
- CHK017: FR-005 (no provider, key or network).
- CHK018: FR-006 and Edge Cases (read-only; musical work untouched).
- CHK019: FR-007 and plan.md Constitution Check.
- CHK020: Assumptions (studio refresh is a split).
