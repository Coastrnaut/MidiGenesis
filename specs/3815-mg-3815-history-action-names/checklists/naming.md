# History Action Naming Requirements Quality Checklist: MG-3815

**Purpose**: Unit tests for the requirements on names, keys and restored content of the history actions
**Created**: 2026-12-21
**Feature**: [spec.md](../spec.md)

`[x]` means the reviewer judged the requirement quality met; it does not mean the code is done.

## Requirement Completeness

- [x] CHK001 Are all history actions that must differ listed by name? [Completeness, Spec §US1 scenario 1, §SC-001]
- [x] CHK002 Are the exact keys of the changed action given? [Completeness, Spec §FR-002]
- [x] CHK003 Are the places where the names appear listed (menu, palette, keyboard reference)? [Completeness, Spec §FR-001]
- [x] CHK004 Are the words of each description given? [Completeness, contracts/history-actions.md]

## Requirement Clarity and Consistency

- [x] CHK005 Is "previous version" defined as the version before the last change? [Clarity, Spec §FR-004]
- [x] CHK006 Do FR-006 (names and keys stay) and FR-002 (new keys) agree? [Consistency, Clarifications]
- [x] CHK007 Is it clear which of the actions add a version? [Clarity, data-model.md]

## Scenario and Edge Case Coverage

- [x] CHK008 Are cancelling, choosing the current version, nothing to undo and a song without workspace covered? [Coverage, Edge Cases]
- [x] CHK009 Is it stated that no earlier version may be lost? [Coverage, Spec §FR-005]

## Acceptance Criteria and Non-Functional

- [x] CHK010 Can every success criterion be counted? [Measurability, Spec §SC-001..003]
- [x] CHK011 Is use by keyboard alone required for both actions? [Accessibility, Spec §US2]

## Notes

- Reviewed 2026-12-21 by the feature agent before analyze: 11/11 met. CHK006: FR-006 is about names and keys that exist
  today; Restore version had no keys, so FR-002 does not contradict it.
