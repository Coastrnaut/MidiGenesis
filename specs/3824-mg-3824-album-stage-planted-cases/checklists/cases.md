# Cases Checklist: Album stage planted cases

**Purpose**: Quality of the requirements for the cases, their labels and the index
**Created**: 2026-12-21
**Feature**: [spec.md](../spec.md)

**Ownership**: `[x]` means the reviewer found the requirement well written. It does not mean the work is done.

## Requirement Completeness

- [x] CHK001 Are the 14 cases named by a rule, so that a missing one is known? [Completeness, Spec §FR-001, data-model]
- [x] CHK002 Is the rule of every measure written down? [Completeness, Spec §FR-004]
- [x] CHK003 Is it stated what a reader learns about a case that cannot be expressed? [Completeness, Spec §FR-003]

## Requirement Clarity

- [x] CHK004 Is the tolerance of the tempo comparison a number? [Clarity, Spec §FR-004 table]
- [x] CHK005 Is it clear which text a sha256 covers when line ends differ between platforms? [Clarity, data-model]
- [x] CHK006 Is "place" defined for songs, joins and pairs? [Clarity, data-model]

## Requirement Consistency

- [x] CHK007 Do the four labels agree between Edge Cases and FR-005? [Consistency, Spec §FR-005]
- [x] CHK008 Is the difference from MG-1161's "one folder per case" explained? [Conflict, Spec §Clarifications]

## Scenario and Edge Case Coverage

- [x] CHK009 Is the label defined when an album declares only one of the two parts of A4? [Edge Case, Spec §FR-005]
- [x] CHK010 Is it defined what happens to a changed index with an old version? [Coverage, Spec §FR-002]
- [x] CHK011 Is a shared album motif kept apart from a copied hook? [Edge Case, Spec §Edge Cases]

## Acceptance Criteria, Dependencies

- [x] CHK012 Can every success criterion be measured by a count? [Measurability, Spec §SC-001 to SC-004]
- [x] CHK013 Are the missing key-relation case and the meaning of H1 named as limits? [Assumption, Spec §Assumptions]
- [x] CHK014 Are names, audio and holdout material excluded? [Completeness, Spec §FR-006]

## Notes

- `/speckit-implement` reads the state of this list and does not change it.
- Reviewed 2026-12-21: CHK009 was not met; the edge case now says how the two parts of A4 count. All other items were met.
