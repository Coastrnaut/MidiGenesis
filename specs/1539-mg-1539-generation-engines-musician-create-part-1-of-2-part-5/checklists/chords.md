# Requirements Quality Checklist: lead engines follow chords

**Purpose**: Unit tests for the MG-1539 requirements | **Created**: 2026-12-12 | **Feature**: [spec.md](../spec.md)

Ownership: `[x]` = requirement text judged adequate by the feature author (autonomous run, 2026-12-12).

- [x] CHK001 - Is "lead engine" defined so the set is checkable? [Spec §Clarifications, FR-002]
- [x] CHK002 - Are "strong beat" and "chord tone" defined? [Spec §Clarifications]
- [x] CHK003 - Is the unreachable-chord-tone exception bounded exactly (a fourth, inside the register)? [Spec §FR-004]
- [x] CHK004 - Is the default-vs-mode question answered, with the byte-identity consequence and the open decision named? [Spec §Clarifications, FR-005]
- [x] CHK005 - Does a scenario prove the check catches an engine ignoring chords (AC-5 fail text)? [Spec §US1/AC2]
- [x] CHK006 - Are refusals and determinism covered? [Spec §US1/AC4-AC5]
- [x] CHK007 - Is the order of engine snap and shared snap stated? [Spec §Edge Cases, Contract]
- [x] CHK008 - Is what the shared snap may change bounded (pitch of strong-beat notes only)? [Spec §FR-003]
- [x] CHK009 - Are the user-facing switch and audit rows recorded as requests? [Spec §Assumptions, Plan]
- [x] CHK010 - Is "written, not run" recorded? [Spec §Assumptions]

## Notes
- All met as written.
