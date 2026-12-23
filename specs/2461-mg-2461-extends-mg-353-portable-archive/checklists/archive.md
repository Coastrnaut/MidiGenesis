# Archive Requirements Checklist: MG-2461 Extends MG-353 Portable archive

**Purpose**: Unit tests for the requirements writing of MG-2461
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

**Ownership note**: `[x]` means the reviewer judged the requirements-quality criterion met, not that it is built.
`/speckit-implement` reads these markers but never changes them.

## Requirement Completeness

- [x] CHK001 - Are all entry roles of an archive enumerated? [Completeness, Spec §Key Entities]
- [x] CHK002 - Is the open-formats list given with a public definition per format? [Completeness, Spec §FR-003]
- [x] CHK003 - Are the writer and version fields named? [Completeness, Spec §FR-004]
- [x] CHK004 - Is the content of the plain reading guide specified? [Clarity, Spec §FR-005]

## Requirement Clarity

- [x] CHK005 - Is "self-contained, needing no re-execution" defined by what a reader can get with which plain tools? [Clarity, Spec §US1]
- [x] CHK006 - Are the render states (present, missing, empty song, over limit) defined? [Gap, Spec §FR-006]

## Requirement Consistency

- [x] CHK007 - Do the Edge Cases ("unknown entry reported, not refused") and FR-008/MG-354 ("unexpected entry refused") agree? [Conflict]
- [x] CHK008 - Is the statement that older parts keep their bytes consistent with the description being listed in the integrity list? [Consistency]

## Acceptance Criteria Quality

- [x] CHK009 - Does each AC have a named test and planted case? [Measurability, Spec §FR-009]
- [x] CHK010 - Are SC-001..SC-003 countable? [Measurability]

## Scenario and Edge Case Coverage

- [x] CHK011 - Is opening a pre-feature archive specified (no description line, render section from what it holds)? [Coverage, Spec §FR-007]
- [x] CHK012 - Is the case of more heads than the render limit specified? [Edge Case, Spec §US2]
- [x] CHK013 - Is it stated what an older program does with a new archive? [Gap]

## Non-Functional and Privacy

- [x] CHK014 - Is it stated that the description holds no paths, keys or transcripts? [Gap]
- [x] CHK015 - Is a size bound for the description stated? [Gap]
- [x] CHK016 - Are the studio display parts marked as a split? [Gap]

## Notes

- Review 2026-12-22: 16/16 ticked after fixes. CHK006: FR-006 names the four head states. CHK007: the edge case
  contradicted MG-354 (unknown names are refused); reworded to accepted-but-undescribed entries only. CHK013: edge case
  for older programs added. CHK014/CHK015: FR-010 (no paths, keys, prompts or transcripts; at most 64 KiB). CHK016:
  FR-011 studio split.
