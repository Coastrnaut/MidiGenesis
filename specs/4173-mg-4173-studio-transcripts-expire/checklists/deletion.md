# Deletion Safety Checklist: Studio transcripts are deleted when their time is over

**Purpose**: Unit tests for the requirements on what is deleted, what stays, failure naming, the preview and
confirmation, and privacy and no-network rules
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

**Ownership**: `[x]` means the reviewer judged the requirement-quality question met; it does not mean the code is done.

## Requirement Completeness

- [ ] CHK001 Are all moments that run the expiry listed (start, folder change, after write, timer)? [Completeness, Spec §FR-001, §FR-002]
- [ ] CHK002 Is the exact set of files expiry may delete or rewrite defined? [Completeness, Spec §FR-007]
- [ ] CHK003 Are the files that must stay (foreign, other extensions, sub-folders, links, outside the folder, musical work) all named? [Completeness, Spec §FR-007, §FR-008]
- [ ] CHK004 Is every kind of named file in the note listed (could not be deleted, could not be shortened, date not readable, not a studio transcript)? [Completeness, Spec §FR-005]
- [ ] CHK005 Does the spec say what "Delete all transcripts" does with files that are not studio transcripts? [Completeness, Spec §FR-007, US3-AC3]
- [ ] CHK006 Does the spec say what happens when a new transcript would be written over a file of the same name that is not a studio transcript? [Gap]

## Requirement Clarity

- [ ] CHK007 Is "older than the retention" defined exactly, including the cut-off instant? [Clarity, Spec §FR-001, Edge Cases]
- [ ] CHK008 Is "a studio transcript written by the program" defined by checkable properties? [Clarity, Spec §FR-007]
- [ ] CHK009 Is "a readable end date" defined? [Clarity, Spec §Assumptions]
- [ ] CHK010 Are the counts in the question defined (files and entries, and which files count)? [Clarity, Spec §FR-004]

## Requirement Consistency

- [ ] CHK011 Do FR-003 (0 deletes everything) and FR-006 (undated entries stay) agree for retention 0? [Consistency, Spec §FR-003, §FR-006, Edge Cases]
- [ ] CHK012 Do FR-002 (no question at start or after a write) and FR-004 (asks before a lower retention deletes) agree? [Consistency, Spec §FR-002, §FR-004]
- [ ] CHK013 Do the stories and FR-002 use the same interval for the running check? [Consistency, Spec §US1, §FR-002]

## Acceptance Criteria Quality

- [ ] CHK014 Can "the question names the counts later deleted" be measured as an exact match? [Measurability, Spec §SC-002]
- [ ] CHK015 Is "byte-identical" stated for every planted file that must stay? [Measurability, Spec §SC-004, US3]

## Scenario Coverage

- [ ] CHK016 Is the decline path defined (retention kept, box restored, nothing deleted)? [Coverage, Spec §FR-004, US2-AC2]
- [ ] CHK017 Is a lower retention that deletes nothing covered? [Coverage, Spec §US2-AC4]
- [ ] CHK018 Is a failed write followed by later expiry covered? [Coverage, Edge Cases]

## Edge Case Coverage

- [ ] CHK019 Are a missing folder, a future date and an empty transcript file addressed? [Edge Case, Spec §Edge Cases]
- [ ] CHK020 Is a file that cannot even be read addressed? [Edge Case, Gap]
- [ ] CHK021 Is a failed rewrite required to leave the old entries whole and uncounted? [Edge Case, Spec §Edge Cases]

## Non-Functional Requirements

- [ ] CHK022 Is "no network, no provider" stated for expiry? [Privacy, Spec §FR-009]
- [ ] CHK023 Is it stated that the summary text holds file names only, never transcript content? [Privacy, Gap]

## Dependencies & Assumptions

- [ ] CHK024 Is the boundary with the workspace transcript vault (MG-180) stated? [Assumption, Spec §FR-008, Assumptions]
- [ ] CHK025 Is the predecessor (MG-179) and its file format named? [Dependency, Spec §Input, plan §Technical Context]

## Notes

- Items are judged one by one below each item's line after generation; a failing item is fixed in spec.md first.
