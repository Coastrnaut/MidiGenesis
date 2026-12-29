# Recovery Checklist: The recovery file of an unsaved song stays readable

**Purpose**: Judge whether the requirements protect the only copy of unsaved work
**Created**: 2026-12-23
**Feature**: [spec.md](../spec.md)

**Note**: `[x]` means that a reviewer who didn't write the spec finds the requirement well written. It doesn't mean that the code works.

## Requirement Completeness

- [x] CHK001 Is it stated what is left after a stop at any moment of the cutting? [Completeness, Spec §FR-003]
- [x] CHK002 Is it stated what happens when the file can't be replaced? [Completeness, Spec §FR-004]
- [x] CHK003 Are the requirements for an old file that is already too large stated? [Completeness, Spec §FR-001]

## Requirement Clarity

- [x] CHK004 Are both sizes given as numbers, and is it clear which one is for reading and which one for writing? [Clarity, Spec §FR-001, §FR-002]
- [x] CHK005 Is "unchanged song" defined by something that can be compared? [Clarity, Spec §FR-005]

## Requirement Consistency

- [x] CHK006 Do FR-002 and SC-002 agree for songs that are larger than 32 MiB? [Consistency, Spec §FR-002, §SC-002]
- [x] CHK007 Does FR-006 agree with the existing rule that a window deletes only its own recovery file? [Consistency, Spec §FR-006]

## Edge Case Coverage

- [x] CHK008 Is the remaining risk with two windows stated, and is it acceptable? [Coverage, Spec §Edge Cases]
- [x] CHK009 Is it stated how the person gets rid of a file that gives no song? [Coverage, Spec §Clarifications]

## Dependencies & Assumptions

- [x] CHK010 Is it marked which parts of the fault were run and which were only read? [Assumption, Spec §The fault in this version]
- [x] CHK011 Which public page names this behaviour, and does it change with this feature? [Completeness, Plan §Public pages]

## Notes

- 2026-12-28: CHK001, CHK002, CHK005, CHK006, CHK010 and CHK011 ticked by hand from the outside reader's written report
  C:/GIT/MidiGenesis-tmp/closeout/converge-4496-g15.md (§4, checklists/recovery.md), where the text it judged is unchanged. CHK007
  is not ticked although the report calls it met: FR-006 changed with ruling 510 (moved aside). CHK003, CHK004, CHK008 and CHK009
  carry the report's mending sentences and wait for the next reading.
- 2026-12-28 (second reading): CHK003, CHK004, CHK008 and CHK009 ticked by hand from the same report, section "The open boxes"
  (second reading of 4cae7df5f2), where the text it judged is unchanged. CHK007 stays open although the report calls it met: FR-006
  got more than the reader's F1 sentence (a newer version's file kept, each file read once) and FR-010 is new (ruling 511).
- 2026-12-28 (third reading): CHK007 ticked by hand from the same report, section "Third reading", (4) The boxes ("the window
  deletes only the file it has taken over, and only after the person's word or its own close or save"); FR-006 is unchanged since.
