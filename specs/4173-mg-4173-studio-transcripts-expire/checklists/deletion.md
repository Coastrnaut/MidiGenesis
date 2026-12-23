# Deletion Safety Checklist: Studio transcripts are deleted when their time is over

**Purpose**: Unit tests for the requirements on what is deleted, what stays, failure naming, the preview and
confirmation, and privacy and no-network rules
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

**Ownership**: `[x]` means the reviewer judged the requirement-quality question met; it does not mean the code is done.

## Requirement Completeness

- [x] CHK001 Are all moments that run the expiry listed (start, folder change, after write, timer)? [Completeness, Spec §FR-001, §FR-002]
  - Reopened 2026-12-22 (reader a44): FR-002 now also requires the stored setting to be read again before each expiry and write.
  - Right (rechecks/round3-boxes-l.md): FR-001 start and folder change; FR-002 after each write, every 60 minutes, setting read again before each.
- [x] CHK002 Is the exact set of files expiry may delete or rewrite defined? [Completeness, Spec §FR-007]
  - Met: FR-007 limits it to regular .json files directly in the folder that are studio transcripts.
- [x] CHK003 Are the files that must stay (foreign, other extensions, sub-folders, links, outside the folder, musical work) all named? [Completeness, Spec §FR-007, §FR-008]
  - Met: FR-007 (other files, sub-folders, links, outside) and FR-008 (songs, projects, candidates, vault).
- [x] CHK004 Is every kind of named file in the note listed (could not be deleted, could not be shortened, date not readable, not a studio transcript)? [Completeness, Spec §FR-005]
  - Was missing "could not be read"; FR-005 now names files that could not be read, deleted or shortened, undated and foreign.
- [x] CHK005 Does the spec say what "Delete all transcripts" does with files that are not studio transcripts? [Completeness, Spec §FR-007, US3-AC3]
  - Met: FR-007 covers "Delete all transcripts"; US3-AC3 names it.
- [x] CHK006 Does the spec say what happens when a new transcript would be written over a file of the same name that is not a studio transcript? [Gap]
  - Was a gap; FR-010 added: the write is refused, reported and the file stays byte-identical.

## Requirement Clarity

- [x] CHK007 Is "older than the retention" defined exactly, including the cut-off instant? [Clarity, Spec §FR-001, Edge Cases]
  - Met: FR-001 "now minus N days"; Edge Cases: an entry exactly at the cut-off stays.
- [x] CHK008 Is "a studio transcript written by the program" defined by checkable properties? [Clarity, Spec §FR-007]
  - Fixed: FR-007 now lists version 1, session equal to the file name and a list of entries.
- [x] CHK009 Is "a readable end date" defined? [Clarity, Spec §Assumptions]
  - Met: Assumptions define the end date as write time plus retention.
- [x] CHK010 Are the counts in the question defined (files and entries, and which files count)? [Clarity, Spec §FR-004]
  - Reopened 2026-12-22 (lead ruling 3): FR-004 and FR-012 now also require the oldest and newest date.
  - Right (rechecks/round3-boxes-l.md): FR-004 files deleted whole, files shortened, entries, oldest and newest date; which files count: FR-007.

## Requirement Consistency

- [x] CHK011 Do FR-003 (0 deletes everything) and FR-006 (undated entries stay) agree for retention 0? [Consistency, Spec §FR-003, §FR-006, Edge Cases]
  - Reopened 2026-12-22 (lead ruling 3): FR-003 changed (0 deletes at start only under a confirmed 0).
  - Right (rechecks/round3-boxes-l.md): FR-006 holds only above 0; FR-003 and Edge Cases say undated ones go under 0.
- [x] CHK012 Do FR-002 (no question at start or after a write) and FR-004 (asks before a lower retention deletes) agree? [Consistency, Spec §FR-002, §FR-004]
  - Reopened 2026-12-22 (lead ruling 3): FR-002 now asks under an unconfirmed setting; FR-004 asks for any change that deletes.
  - Right (rechecks/round3-boxes-l.md): FR-002 no question only under a confirmed setting; FR-004 is about a new value; FR-012 the unconfirmed one.
- [x] CHK013 Do the stories and FR-002 use the same interval for the running check? [Consistency, Spec §US1, §FR-002]
  - Met: US1 text, US1-AC4 and FR-002 all say 60 minutes.

## Acceptance Criteria Quality

- [x] CHK014 Can "the question names the counts later deleted" be measured as an exact match? [Measurability, Spec §SC-002]
  - Reopened 2026-12-22: SC-002 and the new SC-007 now also cover the dates in the question.
  - Right (rechecks/round3-boxes-l.md): SC-002 exact counts later deleted; SC-007 the dates; no deletion while a question is open.
- [x] CHK015 Is "byte-identical" stated for every planted file that must stay? [Measurability, Spec §SC-004, US3]
  - Met: SC-004 and the US3 independent test say byte-identical for every non-transcript planted file.

## Scenario Coverage

- [x] CHK016 Is the decline path defined (retention kept, box restored, nothing deleted)? [Coverage, Spec §FR-004, US2-AC2]
  - Reopened 2026-12-22 (lead ruling 3): a second decline path (first start: no or closing, remembered per setting, FR-012, US4).
  - Right (rechecks/round3-boxes-l.md): FR-004 and US2-AC2; the second way in FR-012 and US4-AC3.
- [x] CHK017 Is a lower retention that deletes nothing covered? [Coverage, Spec §US2-AC4]
  - Reopened 2026-12-22: FR-004 now asks for any new value that deletes, not only a lower one; US2-AC5 narrowed.
  - Right (rechecks/round3-boxes-l.md): US2-AC4, FR-004 "when the change deletes nothing, it MUST NOT ask".
- [x] CHK018 Is a failed write followed by later expiry covered? [Coverage, Edge Cases]
  - Met: Edge Cases, last bullet (the request stands; expiry runs on the next write or check).

## Edge Case Coverage

- [x] CHK019 Are a missing folder, a future date and an empty transcript file addressed? [Edge Case, Spec §Edge Cases]
  - Reopened 2026-12-22 (reader a44): new edge cases (a 0 never really stored, the open question, a damaged answer).
  - Right (rechecks/round3-boxes-l.md): Edge Cases name the missing folder, the future date, no entries, and the new cases.
- [x] CHK020 Is a file that cannot even be read addressed? [Edge Case, Gap]
  - Was a gap; Edge Cases and FR-005 now name a file that cannot be read and leave it in place.
- [x] CHK021 Is a failed rewrite required to leave the old entries whole and uncounted? [Edge Case, Spec §Edge Cases]
  - Fixed: Edge Cases say the entries stay and are not counted as removed.

## Non-Functional Requirements

- [x] CHK022 Is "no network, no provider" stated for expiry? [Privacy, Spec §FR-009]
  - Met: FR-009.
- [x] CHK023 Is it stated that the summary text holds file names only, never transcript content? [Privacy, Gap]
  - Was a gap; FR-005 now says the note holds file names and counts only.

## Dependencies & Assumptions

- [x] CHK024 Is the boundary with the workspace transcript vault (MG-180) stated? [Assumption, Spec §FR-008, Assumptions]
  - Met: FR-008 and Assumptions exclude the MG-180 vault.
- [x] CHK025 Is the predecessor (MG-179) and its file format named? [Dependency, Spec §Input, plan §Technical Context]
  - Met: Input and Key Entities name MG-179; plan Technical Context names format version 1.

## Reader a44 and the lead's ruling 3 (2026-12-22, open)

- [x] CHK026 Is "really stored" defined by checkable conditions for each unreadable case (file, version, key, value, range)? [Completeness, Spec §FR-011, §SC-005]
  - Right (rechecks/round3-boxes-l.md): FR-011 file read without error, version 1 stored, whole number 0 to 365; SC-005 names the 6 cases.
- [x] CHK027 Is it stated that a setting that cannot be used never counts as "off", and what the person is told, and how often? [Clarity, Spec §FR-011, US5]
  - Right (rechecks/round3-boxes-l.md): FR-011 deletes nothing in every other case, what the note says, "once, however often the check runs".
- [x] CHK028 Is the re-read of the stored setting required before every expiry and every write, in both directions of a change? [Coverage, Spec §FR-002, §SC-006, US5]
  - Right (rechecks/round3-boxes-l.md): FR-002 "each expiry and each write MUST first read"; both directions US5-AC2 and AC3, SC-006.
- [x] CHK029 Is "confirmed setting" defined, and is it consistent across FR-002, FR-003, FR-004 and FR-012? [Consistency, Spec §FR-012, Clarifications]
  - Right (rechecks/round3-boxes-l.md): FR-012 first sentence and Clarifications; FR-002, 003, 004 use the same word. (FR-001 lacked it, see R6; it has it now.)
- [x] CHK030 Are yes, no and closing the question each given an outcome, and is "not asked again until the setting changes" bounded? [Coverage, Spec §FR-012, US4]
  - Changed 2026-12-22 (lead ruling 4): FR-012 now holds back only the named entries, with the time of the no, an unreadable time, the kept count and the delete control; US4-AC3..7.
  - Right (rechecks/round3-boxes-l.md): FR-012 yes, no, closing; bounded by "until the person changes the setting"; US4-AC2 to AC7.
- [x] CHK031 Is it stated that saving another preference keeps the stored retention and the answers? [Completeness, Spec §FR-013]
  - Right (rechecks/round3-boxes-l.md): FR-013, US5-AC3.
- [x] CHK032 Is it stated where the person's answer is kept, and that it holds no transcript content? [Privacy, Spec §Assumptions]
  - Right (rechecks/round3-boxes-l.md): Assumptions (studio preferences, never transcript content); it leaves out the time of the no, which FR-012 has.

## Notes

- Judged one by one on 2026-12-22 against spec.md and plan.md (reviewer: this agent, asked by the lead). Eight items
  failed first (CHK004, 006, 008, 010, 019, 020, 021, 023); spec.md was fixed for each before it was ticked. 25/25.
- 2026-12-22, after reader a44 and the lead's ruling 3: CHK001, 010, 011, 012, 014, 016, 017 and 019 reopened and
  CHK026..032 added, all open for a reader. The ticks above were set by script earlier (reported to the lead).
- 2026-12-23: the open boxes were judged by the independent reader of rechecks/round3-boxes-l.md (at 556753f787); the
  verdict stands under each box. The reader also drew CHK004, 008, 024 and 025 of the ticked ones: right.
