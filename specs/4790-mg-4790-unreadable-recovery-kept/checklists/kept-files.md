# Kept Files Checklist: A recovery file the studio cannot read is kept and named

**Purpose**: Requirements-quality review for lost work, two windows and wording
**Created**: 2026-12-25
**Feature**: [spec.md](../spec.md)

**Note**: `[x]` means that the reviewer found the requirement well written. It says nothing about the code. Left open for an outside judge.

## Requirement Completeness

- [ ] CHK001 Are all kinds of unreadable file listed, each with its reason for the person? [Completeness, Spec §FR-001, T2]
- [ ] CHK002 Are requirements defined for every moment at which the studio writes or deletes the file? [Completeness, Spec §FR-004]
- [ ] CHK003 Is it specified what happens when the file cannot be renamed, and when no other name is free? [Coverage, Spec §FR-006]
- [ ] CHK004 Is it specified how the person gets the song back from a set-aside file? [Completeness, Spec §FR-003, T5]

## Requirement Clarity

- [ ] CHK005 Is the name of the set-aside file exact, with its range of numbers? [Clarity, Spec §FR-002]
- [ ] CHK006 Is "looked at again" tied to a stated condition? [Clarity, Spec §FR-004]
- [ ] CHK007 Are the wait for the other window and its outcome stated in numbers? [Clarity, Spec §FR-007]
- [ ] CHK008 Is the reading limit stated for a record and for a whole file? [Clarity, Spec §FR-008]

## Requirement Consistency

- [ ] CHK009 Do the Save and close scenarios agree with "never deleted" and with the message rules? [Consistency, Spec §US3-3, §FR-004, §FR-005]
- [ ] CHK010 Do the owner texts agree with the cases renamed, not renamed and autosave off? [Consistency, Spec §Owner texts, §FR-006]
- [ ] CHK011 Is the border to MG-4355 and MG-4459 stated without a gap in which a file is lost? [Consistency, Spec §Assumptions]

## Scenario and Edge Case Coverage

- [ ] CHK012 Are the empty file, the folder, the open song folder and the smoke test covered? [Edge Case, Spec §Edge Cases]
- [ ] CHK013 Is the window's own failed autosave covered? [Edge Case, Spec §FR-010]
- [ ] CHK014 Is a kill after the renaming covered by a scenario? [Recovery, Spec §US1-2]

## Acceptance Criteria Quality

- [ ] CHK015 Can each success criterion be measured by comparing bytes or counting messages? [Measurability, Spec §SC-001..SC-005]
- [ ] CHK016 Does every guarded rule name a plant that would turn a test red? [Traceability, Spec §FR-001..FR-008]

## Added 2026-12-26 for the design on MG-4877

- [ ] CHK017 Is "can't be opened now" separated from "can't be read" by a stated rule, and does each side have its outcome? [Clarity, Spec §FR-004, §US3-1, §US3-2]
- [ ] CHK018 Is it specified what happens to a file that changes between the first look and the renaming? [Edge Case, Spec §FR-005, §Edge Cases]
- [ ] CHK019 Are all recovery names covered, also the ones of second and later windows, and several unreadable files in one start? [Coverage, Spec §US2-3, §Clarifications]
- [ ] CHK020 Is the change to MG-4877's FR-014 stated in both directions, so that the two specs don't contradict each other? [Consistency, Spec §Functional Requirements]
- [ ] CHK021 Is the way back complete for each reason: newer version, too large, damaged, can't be opened, not renamed? [Completeness, Spec §FR-006, T4 to T7]
- [ ] CHK022 Are the two named limits (a readable record behind a newer one; no clean-up) acceptable and stated where a reader looks for them? [Assumption, Spec §Assumptions]

## Notes

- The spec was rewritten on 2026-12-26. CHK002, CHK003, CHK006, CHK007, CHK008, CHK011 and CHK013 were written for the first design: MG-4877 now
  owns the writing, the second name, the turn of two windows and the reading limit. Judge them against the new text, or mark them as gone.

- `/speckit-implement` reads the state of these boxes and does not change it.
