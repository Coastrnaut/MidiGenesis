# Channel Requirements Checklist: Repeated channels in song plans

**Purpose**: Review whether the requirements are complete, clear and consistent
**Created**: 2026-12-12
**Feature**: [spec.md](../spec.md)

**Ownership**: `[X]` means the reviewer found the requirement well written. It does not mean the work is done. Reviewed by the feature builder on 2026-12-12 before
`/speckit-analyze`, as the repository rule asks.

## Requirement Quality

- [X] CHK001 Is the order defined in which channels are given, with and without free ones? [Clarity, Spec §FR-002]
- [X] CHK002 Is it defined what happens to tracks that name their channel? [Completeness, Spec §Edge Cases]
- [X] CHK003 Is the number of warnings defined? [Clarity, Spec §FR-003]
- [X] CHK004 Is "nothing changes for older plans" stated so that it can be measured? [Measurability, Spec §FR-004, §SC-002]
- [X] CHK005 Are the text form and the JSON form both covered, also when one is turned into the other? [Coverage, Spec §FR-001, §FR-005]
- [X] CHK006 Are wrong words and a repeated line addressed? [Edge Case, Spec §Edge Cases]
- [X] CHK007 Are the places that stay at 15 melodic tracks named? [Scope, Spec §Assumptions, §Relation to other features]

## Notes

- The spec was changed after a review on 2026-12-12 (two forms, kinds of lanes, channels, one tempo source, relation to other features). All items were read again against the
  new text.
