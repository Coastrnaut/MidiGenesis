# Paid Work Requirements Checklist: A paid batch can be taken up again

**Purpose**: Are the requirements about sending, approval and visibility complete and clear?
**Created**: 2026-12-25
**Feature**: [spec.md](../spec.md)

**Ownership**: for an outside judge. `[x]` means that the judge finds the requirement well written, not that the work is done.

## Sending

- [ ] CHK001 Is it specified for every button which songs it may send, and how often? [Completeness, Spec §FR-005, §FR-007]
- [ ] CHK002 Is every action that must not send anything listed? [Completeness, Spec §FR-004]
- [ ] CHK003 Is the treatment of a song with no certain outcome the same in opening, Resume, Release and Rerun? [Consistency, Spec §US3]
- [ ] CHK004 Is the preset answer of each question about paid work specified as the harmless one? [Clarity, Spec §US3, §FR-009]
- [ ] CHK005 Is the case of another program making the same batch covered? [Coverage, Spec §FR-011]

## Approval

- [ ] CHK006 Are all reasons for an approval that no longer holds listed? [Completeness, Spec §FR-006]
- [ ] CHK007 Is it clear that approving again is not a start? [Clarity, Spec §FR-006, Clarifications]
- CHK008 (is an unreadable approval distinguished from a first start?) moved to MG-5424 with User Story 2, amendments/001.md, 2026-12-31
- [ ] CHK009 Is new wording about approval kept apart until the owner's yes? [Dependency, Spec §Assumptions]

## Files

- [ ] CHK010 Is it specified which files must fit together, and that the message names the one that doesn't? [Completeness, Spec §FR-003]
- [ ] CHK011 Is the case of a folder from before this feature specified without a guess? [Edge Case, Spec §Edge Cases]

## Visibility

- [ ] CHK012 Is it specified when "Show the batch" appears and when it goes? [Clarity, Spec §FR-008, §US4]
- [ ] CHK013 Is it specified what closing the studio says and does while songs are under way? [Completeness, Spec §FR-009]
- [ ] CHK014 Is the change of MG-4852's rule about Resume after Stop stated? [Consistency, Spec §FR-005]
- [ ] CHK015 Can SC-001 to SC-004 be measured by counting songs, presses and visible controls? [Measurability, Spec §SC-001..SC-004]

## Notes

- `/speckit-implement` reads these boxes and doesn't change them.
