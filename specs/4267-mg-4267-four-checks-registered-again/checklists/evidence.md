# Evidence Checklist: MG-4267

**Purpose**: are the requirements written so that the named proof can decide them? An independent reader ticks the boxes.
**Created**: 2027-01-02
**Feature**: [spec.md](../spec.md)

- [x] CHK001 Is it acceptable that MG-3446 and MG-3447 meet AC-1 with their planted cases under one shared test name? [Ambiguity, Spec Clarifications, FR-002]
- [x] CHK002 Is a planted fault named for each of the four checks (AC-2)? [Measurability, Plan table]
- [x] CHK003 Is each run that stays unregistered named with its reason and its command by hand (AC-3)? [Completeness, Spec FR-004]
- [x] CHK004 Is it stated that the fifth check, MG-3154, has no planted fault and why that is outside AC-2? [Consistency, Spec FR-003]
- [x] CHK005 Is it clear that MG-2738, MG-3446 and MG-3447 stay open? [Coverage, Spec Assumptions]
- [x] CHK006 Is each requirement tied to a test that has its own line in the gate's log? [Traceability, Plan table]
