# Own Files Checklist: A failed record from a cell removes only its own files

**Purpose**: Check that the requirements say clearly which files may be removed and which never
**Created**: 2026-12-25
**Feature**: [spec.md](../spec.md)

**Note**: Reviewer-owned. `[x]` means that the reviewer found the requirement's quality sufficient, not that the work is done.

## Requirement Completeness

- [ ] CHK001 Is every moment covered: before the header, after the header, after the first entry? [Completeness, Spec §FR-001, §FR-004, §FR-005]
- [ ] CHK002 Is replacing a foreign file covered as well as removing one? [Completeness, Spec §FR-003]
- [ ] CHK003 Is the folder itself covered, also when it was there before? [Completeness, Spec §FR-006]

## Requirement Clarity

- [ ] CHK004 Is "a file that this call created itself" defined so that a name alone is not enough? [Clarity, Spec Key Entities, §FR-004]
- [ ] CHK005 Is it clear what the person is told when something stays? [Clarity, Spec §FR-007]

## Requirement Consistency

- [ ] CHK006 Do FR-004 (remove own files) and FR-005 (remove nothing) say clearly which one wins? [Consistency]
- [ ] CHK007 Is the split of the work with MG-4747 stated? [Consistency, Clarifications]

## Acceptance Criteria Quality

- [ ] CHK008 Can "left untouched" be measured? [Measurability, Spec §SC-001]
- [ ] CHK009 Is "works when it is started again" part of the criteria? [Measurability, Spec §SC-002]

## Edge Case Coverage

- [ ] CHK010 Is an own file that was changed later covered? [Edge Case, Spec Edge Cases]
- [ ] CHK011 Is an own file that can't be removed covered? [Edge Case, Spec §FR-007]
- [ ] CHK012 Is it stated that a record made without a failure keeps its bytes? [Coverage, Spec §FR-008]
