# Notice Checklist: Earlier sends from every place

**Purpose**: Are the places, the gaps and the words of the notice clearly required?
**Created**: 2026-12-29
**Feature**: [spec.md](../spec.md)

**Ownership**: `[x]` means that a reviewer found the requirement well written. It doesn't mean that the work is done.

## Requirement Completeness

- [ ] CHK001 Are all places where a send of a song is recorded named, and is it said which records name no song? [Completeness, Spec §Clarifications]
- [ ] CHK002 Is it required what happens when the location of a place isn't known? [Completeness, Spec §FR-004]
- [ ] CHK003 Is it required for both the studio and the command line which data folder is read? [Completeness, Spec §Clarifications]
- [ ] CHK004 Is the one new record described with what it holds and what it doesn't? [Completeness, Spec §FR-008]

## Requirement Clarity

- [ ] CHK005 Is "cut off" defined for each kind of record? [Clarity, Spec §Clarifications]
- [ ] CHK006 Is the condition for "No earlier send of this song is recorded." stated without exception? [Clarity, Spec §FR-005]
- [ ] CHK007 Is the difference between an empty place and one that can't be read defined, also for a missing folder? [Clarity, Spec §Edge Cases]

## Requirement Consistency

- [ ] CHK008 Do the texts of the contract agree with FR-002, FR-004, FR-005 and FR-006? [Consistency]
- [ ] CHK009 Is the treatment of a "told" cut-off call consistent with MG-5228? [Consistency, research §3]

## Scenario and Edge Case Coverage

- [ ] CHK010 Are the calls of the New song window covered for both AIs, also when the person changes the AI in between? [Coverage, Spec §FR-003]
- [ ] CHK011 Is a send that stands in two records of the song addressed? [Edge Case, Spec §FR-007]
- [ ] CHK012 Are copies of a song and sends from another computer addressed? [Edge Case]
- [ ] CHK013 Is a studio with its own profile addressed for the command line? [Edge Case, Spec §Clarifications]

## Acceptance Criteria Quality

- [ ] CHK014 Can SC-001 to SC-004 be measured without a real send? [Measurability]

## Dependencies & Assumptions

- [ ] CHK015 Is the dependency on MG-5228 stated with its reason? [Dependency, Spec §Assumptions]

## Notes

- `/speckit-implement` reads the boxes and doesn't change them.
