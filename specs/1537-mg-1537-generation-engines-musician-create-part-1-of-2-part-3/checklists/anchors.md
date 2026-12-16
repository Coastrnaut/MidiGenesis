# Requirements Quality Checklist: anchored melody

**Purpose**: Unit tests for the MG-1537 requirements | **Created**: 2026-12-12 | **Feature**: [spec.md](../spec.md)

Ownership: `[x]` = requirement text judged adequate by the feature author (autonomous run, 2026-12-12).

- [x] CHK001 - Are "the melody rules" named concretely (range, leap limit, chord tones, scale)? [Spec §Clarifications, FR-003, FR-004]
- [x] CHK002 - Is it stated which rules anchors are exempt from and which they are not? [Spec §Clarifications]
- [x] CHK003 - Is "kept" defined (start, length, pitch, velocity unchanged)? [Spec §FR-002]
- [x] CHK004 - Are off-beat and short anchors covered? [Spec §Clarifications, FR-002]
- [x] CHK005 - Is the infeasible case defined with a code and a single retry? [Spec §FR-005, Clarifications]
- [x] CHK006 - Are invalid, out-of-range and overlapping anchors defined with codes and an order? [Spec §FR-005, Contract]
- [x] CHK007 - Does each AC-3 failure mode (moved, dropped, range, leap) map to a scenario? [Spec §US1/AC1-AC3]
- [x] CHK008 - Is determinism and byte identity of existing strategies stated? [Spec §FR-006]
- [x] CHK009 - Is the no-anchor case defined? [Spec §Edge Cases]
- [x] CHK010 - Are the out-of-lane input surfaces and "written, not run" recorded? [Spec §Assumptions, Plan]

## Notes
- All met as written.
