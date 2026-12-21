# Tag Filter Requirements Checklist: MG-2542

**Purpose**: Unit tests for the requirements of this feature
**Created**: 2026-12-20
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement-quality criterion met; it does not mean the code is done.

## Requirement Completeness

- [x] CHK001 - Is the source of the offered tags defined? [Completeness, Spec §FR-001]
- [x] CHK002 - Is the combination with the other filters defined? [Completeness, Spec §FR-002]

## Requirement Clarity

- [x] CHK003 - Is it stated where a row shows its tags? [Clarity, Spec §FR-003, Clarifications]

## Requirement Consistency

- [x] CHK004 - Does the behaviour of a vanished tag match the other filters? [Consistency, Spec §Clarifications]

## Acceptance Criteria Quality

- [x] CHK005 - Can the filter's correctness be measured in both directions? [Measurability, Spec §SC-001]
- [x] CHK006 - Is "read only" measurable? [Measurability, Spec §SC-002]

## Edge Case Coverage

- [x] CHK007 - Are no tags, several tags and unreadable notes addressed? [Coverage, Spec §Edge Cases, FR-006]
- [x] CHK008 - Are keyboard and spoken-name requirements defined? [Coverage, Spec §FR-004]
