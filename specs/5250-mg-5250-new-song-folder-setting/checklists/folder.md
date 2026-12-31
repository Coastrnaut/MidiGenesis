# Folder Checklist: where new songs are saved

**Purpose**: An outside judge checks whether the requirements are complete, clear and testable. Questions about the text, not about the program.
**Created**: 2026-12-27
**Feature**: [spec.md](../spec.md)

**Note**: `[x]` means the reviewer found the requirement well written. It says nothing about finished work. The author ticks nothing here.

## Requirement Completeness

- [x] CHK001 (outside reader: `closeout/converge-4461-g12.md` second reading of MG-5250, met; new text read again in `closeout/box-verdicts-g14.md`, fourth batch) Is every way in which the program itself chooses a song's folder named, with the ones left out and why? [Completeness, Spec §FR-001, Clarifications]
- [x] CHK002 (outside reader: `closeout/converge-4461-g12.md` second reading of MG-5250, met; new text read again in `closeout/box-verdicts-g14.md`, fourth batch) Is it defined what a person sees in each of the three places: a good folder, a synced one, one that can't be used? [Completeness, Spec §FR-007 to FR-010]
- [x] CHK003 (outside reader: `closeout/converge-4461-g12.md` second reading of MG-5250, met; new text read again in `closeout/box-verdicts-g14.md`, fourth batch) Is a reason required for each folder that is refused? [Completeness, Spec §FR-005]

## Requirement Clarity

- [x] CHK004 (outside reader: `closeout/converge-4461-g12.md` second reading of MG-5250, met; new text read again in `closeout/box-verdicts-g14.md`, fourth batch) Is "can't be used" defined, so that two readers judge the same folder alike? [Clarity, Spec §FR-005, FR-010]
- [x] CHK005 (outside reader: `closeout/converge-4461-g12.md` second reading of MG-5250, met; FR-013 makes the case without a suggestion more explicit, per `closeout/box-verdicts-g14.md`, fourth batch) Is the suggested folder named exactly, with the case in which none is suggested? [Clarity, Spec §FR-008]
- [x] CHK006 (outside reader: `closeout/converge-4461-g12.md` second reading of MG-5250, met; new text read again in `closeout/box-verdicts-g14.md`, fourth batch) Is it clear when the folder is read: when a window opens or when a song is saved? [Clarity, Spec §FR-001, US1]
- [x] CHK007 (outside reader: `closeout/converge-4461-g12.md` second reading of MG-5250, met; new text read again in `closeout/box-verdicts-g14.md`, fourth batch) Is the difference between a folder that was filled in and one that was chosen clear for a kept draft? [Clarity, Spec §FR-011]

## Requirement Consistency

- [x] CHK008 (outside reader: `closeout/converge-4461-g12.md` second reading of MG-5250, met; new text read again in `closeout/box-verdicts-g14.md`, fourth batch) Do all three places judge "synced" by the one rule of today's warning? [Consistency, Spec §FR-007]
- [x] CHK009 (outside reader: `closeout/converge-4461-g12.md` second reading of MG-5250, met; new text read again in `closeout/box-verdicts-g14.md`, fourth batch) Does the one button mean the same in both places, or is the difference stated (stored, or for this song only)? [Consistency, Spec §FR-008]
- [x] CHK010 (outside reader: `closeout/converge-4461-g12.md` second reading of MG-5250, met; new text read again in `closeout/box-verdicts-g14.md`, fourth batch) Do the ledger's AC-1 to AC-3 each have a requirement or a success criterion? [Traceability, Spec §FR-001, FR-002, SC-001]

## Scenario and Edge Case Coverage

- [x] CHK011 (outside reader: `closeout/converge-4461-g12.md` second reading of MG-5250, met; new text read again in `closeout/box-verdicts-g14.md`, fourth batch) Is the way back covered when a paid song can't be saved, with the count of requests? [Recovery, Spec §US3, FR-010, SC-005]
- [x] CHK012 (outside reader: `closeout/converge-4461-g12.md` second reading of MG-5250, met; new text read again in `closeout/box-verdicts-g14.md`, fourth batch) Are a deleted folder, a missing drive, a damaged value and a missing Documents folder covered? [Coverage, Spec §Edge Cases]
- [x] CHK013 (outside reader: `closeout/converge-4461-g12.md` second reading of MG-5250, met; new text read again in `closeout/box-verdicts-g14.md`, fourth batch) Is it stated that no song is moved, and what happens to the songs in the old folder? [Coverage, Spec §FR-006, US1]

## Non-Functional Requirements

- [x] CHK014 (outside reader: `closeout/converge-4461-g12.md` second reading of MG-5250, met; new text read again in `closeout/box-verdicts-g14.md`, fourth batch) Is it stated where the path is kept and that it is never sent? [Privacy, Spec §FR-004]
- [x] CHK015 (outside reader: `closeout/converge-4461-g12.md` second reading of MG-5250, met; new text read again in `closeout/box-verdicts-g14.md`, fourth batch) Is the use by keyboard alone required for the new controls? [Accessibility, Spec §FR-003]

## Acceptance Criteria Quality

- [x] CHK016 (outside reader: `closeout/converge-4461-g12.md` second reading of MG-5250, met; new text read again in `closeout/box-verdicts-g14.md`, fourth batch) Can each success criterion fail, and does a planted fault exist for a way that ignores the setting? [Measurability, Spec §SC-001 to SC-005]
