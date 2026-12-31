# Output Checklist: analyze says why there is no chord-tone share

**Purpose**: are the requirements on the empty values, the reason and the unchanged output complete and clear?
**Created**: 2026-12-25
**Feature**: [spec.md](../spec.md)

**Note**: an outside reviewer owns the boxes. `[x]` means that the requirement is well written, not that the work is done.

## Requirement Completeness

- [x] CHK001 Is it stated for every value of a track whether it becomes empty or stays? [Completeness, Spec §FR-001, §FR-003]
- [x] CHK002 Is the exact text of the reason given? [Clarity, Spec §FR-002]

## Requirement Consistency

- [x] CHK003 Do FR-002 and FR-004 agree on when `reason` is present and when it is absent? [Consistency, Spec §FR-002, §FR-004]
- [x] CHK004 Is the strong-beat share, which the ledger's title doesn't name, included with a stated reason? [Consistency, Spec §Assumptions]

## Edge Case Coverage

- [x] CHK005 Is a true 0 told apart from a missing value? [Edge Case, Spec §Edge Cases]
- [x] CHK006 Are a song without melodic notes and a song without a strong-beat note covered? [Edge Case, Spec §Edge Cases]

## Acceptance Criteria Quality

- [x] CHK007 Can "the version before" in SC-002 be compared objectively? [Measurability, Spec §SC-002] (ticked by hand from the outside reader's `closeout/converge-small-g14.md`, read at df291d4928)
