# Own Files Checklist: A failed record from a cell removes only its own files

**Purpose**: Check that the requirements say clearly which files may be removed and which never
**Created**: 2026-12-25
**Feature**: [spec.md](../spec.md)

**Note**: Reviewer-owned. `[x]` means that the reviewer found the requirement's quality sufficient, not that the work is done.

**"g34d" beside a tick**: independent reader, yes, C:/GIT/MidiGenesis-tmp/closeout/reads-g34d.md, block 2 (kept as reads-g34d-block2.md, sha256 577f85c8a9), read at cd0451833d. Ticked by hand from that report on 2026-12-30.

## Requirement Completeness

- [x] CHK001 (g34d) Is every moment covered: before the header, after the header, after the first entry? [Completeness, Spec §FR-001, §FR-004, §FR-005]
- [x] CHK002 (g34d) Is replacing a foreign file covered as well as removing one? [Completeness, Spec §FR-003]
- [x] CHK003 (g34d) Is the folder itself covered, also when it was there before? [Completeness, Spec §FR-006]

## Requirement Clarity

- [x] CHK004 (g34d) Is "a file that this call created itself" defined so that a name alone is not enough? [Clarity, Spec Key Entities, §FR-004]
- [x] CHK005 (g34d) Is it clear what the person is told when something stays? [Clarity, Spec §FR-007]

## Requirement Consistency

- [x] CHK006 (g34d) Do FR-004 (remove own files) and FR-005 (remove nothing) say clearly which one wins? [Consistency]
- [x] CHK007 (g34d) Is the split of the work with MG-4747 stated? [Consistency, Clarifications]

## Acceptance Criteria Quality

- [x] CHK008 (g34d) Can "left untouched" be measured? [Measurability, Spec §SC-001]
- [x] CHK009 (g34d) Is "works when it is started again" part of the criteria? [Measurability, Spec §SC-002]

## Edge Case Coverage

- [x] CHK010 (g34d) Is an own file that was changed later covered? [Edge Case, Spec Edge Cases]
- [x] CHK011 (g34d) Is an own file that can't be removed covered? [Edge Case, Spec §FR-007]
- [x] CHK012 (g34d) Is it stated that a record made without a failure keeps its bytes? [Coverage, Spec §FR-008]
