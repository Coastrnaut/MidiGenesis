# Requirements Quality Checklist: traced cantus harmonisation

**Purpose**: Unit tests for the MG-1541 requirements | **Created**: 2026-12-12 | **Feature**: [spec.md](../spec.md)

Ownership: `[x]` = requirement text judged adequate by the feature author (autonomous run, 2026-12-12).

- [x] CHK001 - Is the harmoniser named, so "with backtracking" is unambiguous? [Spec §Clarifications]
- [x] CHK002 - Is the full set of rule names listed, including the backtracking one? [Spec §Clarifications, FR-003]
- [x] CHK003 - Is it defined which rule a candidate breaking several gets? [Spec §FR-003, Contract]
- [x] CHK004 - Is equality of the traced and plain results required and measurable? [Spec §FR-002, SC-001]
- [x] CHK005 - Is the report size bounded with an honest total? [Spec §FR-004, Clarifications]
- [x] CHK006 - Is "next to the chosen result" given a concrete form (text order)? [Spec §FR-005, Contract]
- [x] CHK007 - Is the AC-7 failure (no rejected candidates shown) a scenario? [Spec §US1/AC2]
- [x] CHK008 - Are the error cases unchanged and stated? [Spec §US1/AC5, Edge Cases]
- [x] CHK009 - Are display surfaces outside the lane named as requests? [Spec §Assumptions, Plan]
- [x] CHK010 - Is "written, not run" recorded? [Spec §Assumptions]

## Notes
- All met as written.
