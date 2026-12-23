# Deletion Safety Checklist: Studio transcripts are deleted when their time is over

**Purpose**: Unit tests for the requirements on what is deleted, what stays, failure naming, the preview and
confirmation, and privacy and no-network rules
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

**Ownership**: `[x]` means the reviewer judged the requirement-quality question met; it does not mean the code is done.

## Requirement Completeness

- [x] CHK001 Are all moments that run the expiry listed (start, folder change, after write, timer)? [Completeness, Spec §FR-001, §FR-002]
  - Met: FR-001 (creation, folder change) and FR-002 (after each write, every 60 minutes).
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
  - Fixed: FR-004 now names files deleted whole, files shortened and entries.

## Requirement Consistency

- [x] CHK011 Do FR-003 (0 deletes everything) and FR-006 (undated entries stay) agree for retention 0? [Consistency, Spec §FR-003, §FR-006, Edge Cases]
  - Met: FR-006 applies while retention is above 0; FR-003 and Edge Cases cover 0.
- [x] CHK012 Do FR-002 (no question at start or after a write) and FR-004 (asks before a lower retention deletes) agree? [Consistency, Spec §FR-002, §FR-004]
  - Met: FR-002 forbids the question at start, after a write and on the timer; FR-004 asks only on a setting change.
- [x] CHK013 Do the stories and FR-002 use the same interval for the running check? [Consistency, Spec §US1, §FR-002]
  - Met: US1 text, US1-AC4 and FR-002 all say 60 minutes.

## Acceptance Criteria Quality

- [x] CHK014 Can "the question names the counts later deleted" be measured as an exact match? [Measurability, Spec §SC-002]
  - Met: SC-002 "exact file and entry counts later deleted".
- [x] CHK015 Is "byte-identical" stated for every planted file that must stay? [Measurability, Spec §SC-004, US3]
  - Met: SC-004 and the US3 independent test say byte-identical for every non-transcript planted file.

## Scenario Coverage

- [x] CHK016 Is the decline path defined (retention kept, box restored, nothing deleted)? [Coverage, Spec §FR-004, US2-AC2]
  - Met: FR-004 and US2-AC2 (old retention kept, box shows old value, nothing deleted).
- [x] CHK017 Is a lower retention that deletes nothing covered? [Coverage, Spec §US2-AC4]
  - Met: US2-AC4 and FR-004 ("MUST NOT ask").
- [x] CHK018 Is a failed write followed by later expiry covered? [Coverage, Edge Cases]
  - Met: Edge Cases, last bullet (the request stands; expiry runs on the next write or check).

## Edge Case Coverage

- [x] CHK019 Are a missing folder, a future date and an empty transcript file addressed? [Edge Case, Spec §Edge Cases]
  - Was missing the empty file; Edge Cases now say a studio transcript with no entries is deleted.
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

## Notes

- Judged one by one on 2026-12-22 against spec.md and plan.md (reviewer: this agent, asked by the lead). Eight items
  failed first (CHK004, 006, 008, 010, 019, 020, 021, 023); spec.md was fixed for each before it was ticked. 25/25.
