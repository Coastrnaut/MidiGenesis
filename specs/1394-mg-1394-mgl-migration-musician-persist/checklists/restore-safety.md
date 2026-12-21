# Restore Safety Checklist: Restore the copy made before a file upgrade (MG-1394)

**Purpose**: Requirements quality for file safety, refusals and keyboard use
**Created**: 2026-12-21
**Feature**: [spec.md](../spec.md)

**Note**: `[x]` means that the reviewer found the requirement well written, not that the code is done.

## Requirement Completeness

- [x] CHK001 Is it stated which files a restore may never write, move or delete? [Completeness, Spec §FR-003]
- [x] CHK002 Is every part of "checked completely" named? [Completeness, Spec §FR-001]
- [x] CHK003 Is it specified how the musician learns that a copy exists? [Completeness, Spec §FR-006]
- [x] CHK004 Is the result of cancelling at each question specified? [Gap, Edge Cases]

## Requirement Clarity

- [x] CHK005 Is "the same notes" defined so that two people would compare the same thing? [Clarity, Spec §Clarifications]
- [x] CHK006 Is "file version" explained in the musician's words? [Clarity, Spec §Clarifications]
- [x] CHK007 Is it clear that the restored song is upgraded again while the copy keeps the old file? [Clarity, Spec §Assumptions]

## Requirement Consistency

- [x] CHK008 Do the list rule and the "works as before" rule agree for songs without copies? [Consistency, Spec §FR-005]
- [x] CHK009 Are the studio and command-line rules the same? [Consistency, Spec §FR-007]

## Scenario and Edge Case Coverage

- [x] CHK010 Are damaged, too new, existing-target and target-inside-copy cases each given an outcome? [Coverage, Spec §Edge Cases]
- [x] CHK011 Is the state after a restore that stops in the middle specified? [Recovery, Spec §Edge Cases]
- [x] CHK012 Are requirements given for a song with several copies? [Coverage, Spec §Edge Cases]

## Non-Functional Requirements

- [x] CHK013 Are keyboard use and an accessible name required for the list? [Accessibility, Spec §FR-008]
- [x] CHK014 Is it required that messages carry no file paths? [Privacy, Spec §FR-004]

## Acceptance Criteria Quality

- [x] CHK015 Can each success criterion be measured without trusting the restore's own report? [Measurability, Spec §SC-001, §SC-002]

## Review notes

Reviewed 2026-12-21 against spec.md. CHK004 was not met: the cancel case was added to Edge Cases. All others were met as written.
