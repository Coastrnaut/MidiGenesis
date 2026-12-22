# Archive Requirements Checklist: MG-2461 Extends MG-353 Portable archive

**Purpose**: Unit tests for the requirements writing of MG-2461
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

**Ownership note**: `[x]` means the reviewer judged the requirements-quality criterion met, not that it is built.
`/speckit-implement` reads these markers but never changes them.

## Requirement Completeness

- [ ] CHK001 - Are all entry roles of an archive enumerated? [Completeness, Spec §Key Entities]
- [ ] CHK002 - Is the open-formats list given with a public definition per format? [Completeness, Spec §FR-003]
- [ ] CHK003 - Are the writer and version fields named? [Completeness, Spec §FR-004]
- [ ] CHK004 - Is the content of the plain reading guide specified? [Clarity, Spec §FR-005]

## Requirement Clarity

- [ ] CHK005 - Is "self-contained, needing no re-execution" defined by what a reader can get with which plain tools? [Clarity, Spec §US1]
- [ ] CHK006 - Are the render states (present, missing, empty song, over limit) defined? [Gap, Spec §FR-006]

## Requirement Consistency

- [ ] CHK007 - Do the Edge Cases ("unknown entry reported, not refused") and FR-008/MG-354 ("unexpected entry refused") agree? [Conflict]
- [ ] CHK008 - Is the statement that older parts keep their bytes consistent with the description being listed in the integrity list? [Consistency]

## Acceptance Criteria Quality

- [ ] CHK009 - Does each AC have a named test and planted case? [Measurability, Spec §FR-009]
- [ ] CHK010 - Are SC-001..SC-003 countable? [Measurability]

## Scenario and Edge Case Coverage

- [ ] CHK011 - Is opening a pre-feature archive specified (no description line, render section from what it holds)? [Coverage, Spec §FR-007]
- [ ] CHK012 - Is the case of more heads than the render limit specified? [Edge Case, Spec §US2]
- [ ] CHK013 - Is it stated what an older program does with a new archive? [Gap]

## Non-Functional and Privacy

- [ ] CHK014 - Is it stated that the description holds no paths, keys or transcripts? [Gap]
- [ ] CHK015 - Is a size bound for the description stated? [Gap]
- [ ] CHK016 - Are the studio display parts marked as a split? [Gap]

## Notes

- Reviewed in a separate step after generation.
