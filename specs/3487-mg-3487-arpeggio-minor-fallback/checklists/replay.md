# Replay and Output Identity Checklist: Arpeggio without a chord follows the key's mode

**Purpose**: Review the requirements for old-song replay and unchanged output
**Created**: 2026-12-20
**Feature**: [spec.md](../spec.md)

**Ownership**: `[x]` means the reviewer found the requirement well written, not that the code is done.

## Requirement Completeness

- [x] CHK001 Is the third defined for scales with both thirds and with neither? [Completeness, Spec §FR-001]
- [x] CHK002 Is the replay rule defined for a stored song with and without the mark? [Completeness, Spec §FR-006]
- [x] CHK003 Is the behaviour of a plan file, which has no mark, defined? [Coverage, Spec §FR-007]

## Requirement Clarity

- [x] CHK004 Is "no chord" tied to one test (no chord event sounds at the step's tick)? [Clarity, Spec §Clarifications]
- [x] CHK005 Is it exact when a song carries the mark? [Clarity, Spec §FR-005]

## Requirement Consistency

- [x] CHK006 Do FR-002 (unchanged output) and FR-005 (mark) agree that unaffected songs keep their bytes? [Consistency]

## Acceptance Criteria Quality

- [x] CHK007 Can SC-001, SC-002 and SC-004 be measured by counting notes? [Measurability]
- [x] CHK008 Is it stated where changed goldens are listed? [Measurability, Spec §FR-003]

## Edge Case Coverage

- [x] CHK009 Is a recording that matches neither rule covered? [Edge Case, Spec §Edge Cases]
- [x] CHK010 Is an arpeggio that runs as another engine's fallback covered? [Edge Case, Spec §Edge Cases]
- [x] CHK011 Are the files that must not change named? [Coverage, Spec §FR-009]

## Notes

- `/speckit-implement` reads the checklist state and does not change it.
- Reviewed 2026-12-20: all 11 items are answered by the cited sections.
