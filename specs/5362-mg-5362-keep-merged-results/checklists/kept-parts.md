# Kept Parts Checklist: Finished parts are kept when their combined draft can't be saved

**Purpose**: Unit tests for the requirements: lost work, honest answers, unchanged normal runs
**Created**: 2026-12-30
**Feature**: [spec.md](../spec.md)

**Note**: `[x]` means that a reader who didn't write the spec judged the requirement to be well written. It doesn't mean that the code is done. The writer ticks nothing.
Ticks from the outside reader's report of f9e1934918, 2026-12-30: C:/GIT/MidiGenesis-tmp/closeout/reads-5362.md (sha256 e46aa94dfabd19d1…). CHK016 was "not met"; the
sentence is now the reader's own (spec, Assumptions), and is ticked from the second reading of 22497e83cd in the same report (now sha256 a7c7a7ae0252d504…).

## Lost work

- [x] CHK001 Is "finished part" defined so that held-back, refused and invalid answers can be told apart? [Clarity, Spec §Key Entities]
- [x] CHK002 Is every way named on which a group ends without a stored joined draft? [Completeness, Spec §FR-001, §FR-004, §Edge Cases, data-model.md]
- [x] CHK003 Is it specified what happens when storing one of the candidates fails as well? [Completeness, Spec §FR-002, §US1-2]
- [x] CHK004 Are the parts that come after the failed one covered, not only those before it? [Coverage, Spec §FR-004]
- [x] CHK005 Is it stated what is not covered (a program that is killed), and why? [Boundary, Spec §Edge Cases, §Assumptions]
- [x] CHK006 Is it said whether a part may be stored twice, and when? [Clarity, Spec §US3-2, §Edge Cases]

## Honest answers

- [x] CHK007 Is it specified which error the person gets when several writes fail? [Clarity, Spec §FR-003]
- [x] CHK008 Is it clear what N and M count in W1? [Clarity, Spec §Wording, data-model.md]
- [x] CHK009 Do the requirements for the group's report ("merged") and for the compose ("missing") agree with each other? [Consistency, Spec §Clarifications, §FR-005, §FR-006]
- [x] CHK010 Is it specified how the compose goes on after a moved draft, for later parts, for the review and for the named draft? [Completeness, Spec §FR-007, §FR-008]
- [x] CHK011 Is each new visible text given word for word and marked as waiting for the owner? [Completeness, Spec §Wording]

## Unchanged runs

- [x] CHK012 Can "the same as before" be measured, and is it said for what (song, report, checksums, number of candidates)? [Measurability, Spec §FR-009, §SC-003]
- [x] CHK013 Is it stated that nothing is sent, resent or booked, and by which measure? [Completeness, Spec §FR-010, §SC-004]
- [x] CHK014 Is the rule against writing over a newer draft stated without an exception? [Consistency, Spec §FR-005, §US2-1]

## Dependencies

- [x] CHK015 Are the overlaps with MG-5162, MG-4723 and MG-1237 named, with what stays where? [Dependencies, Spec §Assumptions, research.md]
- [x] CHK016 Is it said how likely each of the two faults is today, without making either sound more frequent than known? [Assumption, Spec §Assumptions]
