# Privacy Checklist: A brief that the person cleaned is clean in every text of the writer request

**Purpose**: Are the requirements for the texts that leave the computer complete and clear?
**Created**: 2026-12-29
**Feature**: [spec.md](../spec.md)

**Ownership**: reviewer-owned. `[x]` means the reviewer found the requirement well written, not that the code is done. Ticks come only from a reader's written
report, named in the notes.

## Requirement Completeness

- [x] CHK001 Are all texts of the brief that a person or an AI may word freely listed, and is it said why the others can't hold a detail? [Completeness, Spec §FR-001, Clarifications]
- [x] CHK002 Is it specified what happens to a detail that is cut in the middle by the copied intent? [Edge Case, Spec §FR-004, US1-2]
- [x] CHK003 Are the effects of all four choices defined for a detail that isn't in the sentence? [Completeness, Spec §US2, §FR-008]
- [x] CHK004 Is it said that nothing is resent, booked or sent elsewhere because of the check? [Completeness, Spec §FR-011]

## Requirement Clarity

- [x] CHK005 Is "whole word, same spelling" clear enough to tell which repeats are replaced, also for a part of a name? [Clarity, Spec §FR-002]
- [x] CHK006 Is it unambiguous what a Keep covers and when the question comes again? [Clarity, Spec §FR-006]

## Requirement Consistency

- [x] CHK007 Do the requirements agree with MG-3450 on one question per sentence and run, and on counts in the records? [Consistency, Spec §FR-002, §FR-006, §FR-009]
- [x] CHK008 Is new visible wording named exactly once and marked as waiting for the owner? [Consistency, Spec §FR-008, W1]

## Acceptance Criteria Quality

- [x] CHK009 Can "holds none of the flagged words" be measured on the shown and the sent text? [Measurability, Spec §SC-001, §FR-005]
- [x] CHK010 Is "unchanged for a clean brief" stated so that it can be compared byte for byte? [Measurability, Spec §FR-010, §SC-004]

## Dependencies & Assumptions

- [x] CHK011 Are the limits of the check (common cues only) stated, so that no complete protection is promised? [Assumption, Spec §Assumptions]

## Notes

- `/speckit-implement` reads these boxes and doesn't change them.
- Ticked 2026-12-29 from `C:/GIT/MidiGenesis-tmp/closeout/reads-mg5360-checklists.md` (reading of 1e05064b1d). CHK003 and CHK005 were not met there. CHK008 was
  met, but its sentence W1 was replaced afterwards by W1 and W2, so it was read again. All three are ticked from
  the same file's "Second reading: ab3de840aa".
