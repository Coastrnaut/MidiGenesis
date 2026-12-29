# Recording Safety Checklist: A take is kept on the track it was played for

**Purpose**: are the requirements complete and clear enough that no played notes are lost or land in the wrong place?
**Created**: 2026-12-28
**Feature**: [spec.md](../spec.md)

**Note**: For an outside reviewer. `[x]` means that the reviewer finds the requirement itself well written, not that it is built.

## Requirement Completeness

- [x] CHK001 (outside reader: `closeout/converge-4461-g12.md` second reading of MG-5279, met; confirmed in `closeout/box-verdicts-g14.md`, fourth batch) Is it defined to which track a take belongs, for every moment at which the arm can change? [Completeness, Spec §FR-001, §FR-002]
- [x] CHK002 (outside reader: `closeout/converge-4461-g12.md` second reading of MG-5279, met; confirmed in `closeout/box-verdicts-g14.md`, fourth batch) Is it defined what happens to the take in each case in which Keep is refused? [Completeness, Spec §FR-004, §FR-005]
- [x] CHK003 (outside reader: `closeout/converge-4461-g12.md` second reading of MG-5279, met; it now reads the finding-7 sentence, the reader's own proposal word for word, per `closeout/box-verdicts-g14.md`, fourth batch) Is it specified what the person reads in each refusal, and where? [Completeness, Spec §FR-004, §FR-005, §FR-006]

## Requirement Clarity

- [x] CHK004 (outside reader: `closeout/converge-4461-g12.md` second reading of MG-5279, met; confirmed in `closeout/box-verdicts-g14.md`, fourth batch) Is "another song" defined well enough for Undo, the history, a branch and a file opened again? [Clarity, Spec §Edge Cases, §Assumptions]
- [x] CHK005 (outside reader: `closeout/converge-4461-g12.md` second reading of MG-5279, met; confirmed in `closeout/box-verdicts-g14.md`, fourth batch) Is "gone" told apart from "locked"? [Clarity, Spec §FR-004]

## Requirement Consistency

- [x] CHK006 (outside reader: `closeout/converge-4461-g12.md` second reading of MG-5279, met; confirmed in `closeout/box-verdicts-g14.md`, fourth batch) Do the requirements agree with MG-522 FR-006, FR-008 and FR-012? [Consistency, Spec §FR-007, §Key Entities]
- [x] CHK007 (outside reader: `closeout/converge-4461-g12.md` second reading of MG-5279, met; confirmed in `closeout/box-verdicts-g14.md`, fourth batch) Is the difference from MG-4499's draft (the track is gone) named and explained? [Conflict, Spec §Clarifications]

## Acceptance Criteria Quality

- [x] CHK008 (outside reader: `closeout/converge-4461-g12.md` second reading of MG-5279, met; confirmed in `closeout/box-verdicts-g14.md`, fourth batch) Can SC-001 to SC-003 be measured without knowing how it is built? [Measurability, Spec §SC-001, §SC-002, §SC-003]

## Scenario Coverage

- [x] CHK009 (outside reader: `closeout/converge-4461-g12.md` second reading of MG-5279, met; confirmed in `closeout/box-verdicts-g14.md`, fourth batch) Are the way back scenarios (Undo, unlocking, returning to the song) defined for each refusal? [Coverage, Spec §US3]
- [x] CHK010 (outside reader: `closeout/converge-4461-g12.md` second reading of MG-5279, met; confirmed in `closeout/box-verdicts-g14.md`, fourth batch) Are the cases that still lose a take (closing, a crash) named as limits, each with where it is handled? [Coverage, Spec §Limits]

## Notes

- `/speckit-implement` reads these boxes and doesn't change them.
