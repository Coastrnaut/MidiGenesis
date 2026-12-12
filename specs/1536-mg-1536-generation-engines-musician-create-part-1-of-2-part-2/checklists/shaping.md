# Requirements Quality Checklist: expression shaping

**Purpose**: Unit tests for the MG-1536 requirements | **Created**: 2026-12-12 | **Feature**: [spec.md](../spec.md)

Ownership: `[x]` = requirement text judged adequate by the feature author (autonomous run, 2026-12-12).

- [x] CHK001 - Is "without changing any pitch" made testable (count, order, pitch of note i)? [Spec §US1/AC1, FR-002]
- [x] CHK002 - Is each strategy's shaping rule stated for a given part? [Spec §FR-003, Contract]
- [x] CHK003 - Is the gap between AC-2's list (tempo map, pedal, controllers) and what is shaped stated honestly? [Spec §Clarifications, Assumptions]
- [x] CHK004 - Is the treatment of chords and durations specified? [Spec §Edge Cases, Research R2]
- [x] CHK005 - Are refusals (outside bars, infeasible bars, unknown id) defined with codes? [Spec §FR-005]
- [x] CHK006 - Is the planted failure aligned with the fail text ("generates its own line")? [Spec §US1/AC3]
- [x] CHK007 - Is byte identity of the existing strategies a requirement and a success criterion? [Spec §FR-006, SC-003]
- [x] CHK008 - Is the result order defined so callers can match notes? [Contract, Research R3]
- [x] CHK009 - Are the out-of-lane parts (command/tool, follow-up kinds, audit rows) named? [Plan §Requests]
- [x] CHK010 - Is "written, not run" recorded? [Spec §Assumptions, Plan §V]

## Notes
- All met as written (spec written with the clarify answers in place).
