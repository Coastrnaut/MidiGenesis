# Folder Checklist: where new songs are saved

**Purpose**: An outside judge checks whether the requirements are complete, clear and testable. Questions about the text, not about the program.
**Created**: 2026-12-27
**Feature**: [spec.md](../spec.md)

**Note**: `[x]` means the reviewer found the requirement well written. It says nothing about finished work. The author ticks nothing here.

## Requirement Completeness

- [ ] CHK001 Is every way in which the program itself chooses a song's folder named, with the ones left out and why? [Completeness, Spec §FR-001, Clarifications]
- [ ] CHK002 Is it defined what a person sees in each of the three places: a good folder, a synced one, one that can't be used? [Completeness, Spec §FR-007 to FR-010]
- [ ] CHK003 Is a reason required for each folder that is refused? [Completeness, Spec §FR-005]

## Requirement Clarity

- [ ] CHK004 Is "can't be used" defined, so that two readers judge the same folder alike? [Clarity, Spec §FR-005, FR-010]
- [ ] CHK005 Is the suggested folder named exactly, with the case in which none is suggested? [Clarity, Spec §FR-008]
- [ ] CHK006 Is it clear when the folder is read: when a window opens or when a song is saved? [Clarity, Spec §FR-001, US1]
- [ ] CHK007 Is the difference between a folder that was filled in and one that was chosen clear for a kept draft? [Clarity, Spec §FR-011]

## Requirement Consistency

- [ ] CHK008 Do all three places judge "synced" by the one rule of today's warning? [Consistency, Spec §FR-007]
- [ ] CHK009 Does the one button mean the same in both places, or is the difference stated (stored, or for this song only)? [Consistency, Spec §FR-008]
- [ ] CHK010 Do the ledger's AC-1 to AC-3 each have a requirement or a success criterion? [Traceability, Spec §FR-001, FR-002, SC-001]

## Scenario and Edge Case Coverage

- [ ] CHK011 Is the way back covered when a paid song can't be saved, with the count of requests? [Recovery, Spec §US3, FR-010, SC-005]
- [ ] CHK012 Are a deleted folder, a missing drive, a damaged value and a missing Documents folder covered? [Coverage, Spec §Edge Cases]
- [ ] CHK013 Is it stated that no song is moved, and what happens to the songs in the old folder? [Coverage, Spec §FR-006, US1]

## Non-Functional Requirements

- [ ] CHK014 Is it stated where the path is kept and that it is never sent? [Privacy, Spec §FR-004]
- [ ] CHK015 Is the use by keyboard alone required for the new controls? [Accessibility, Spec §FR-003]

## Acceptance Criteria Quality

- [ ] CHK016 Can each success criterion fail, and does a planted fault exist for a way that ignores the setting? [Measurability, Spec §SC-001 to SC-005]
